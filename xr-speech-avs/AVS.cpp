/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2022 RDK Management
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * Copyright 2020 Metrological
 * Licensed under the Apache License, Version 2.0
 *
 */

#include <cstdlib>
#include <cstdint>
#include <sys/types.h>
#include <sqlite3.h>
#include <thread>

#include <curl/curl.h>
#include <rapidjson/document.h>
#include <rapidjson/istreamwrapper.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/filereadstream.h>
#include <VoiceToApps/VideoSkillJsonUtils.h>
#include <IPCServerSampleApp/SampleApplicationReturnCodes.h>
#if defined(ENABLE_SMART_SCREEN_SUPPORT)
#include "SmartScreen/SmartScreen.h"
#endif

#include "AVS.h"
#include "nopoll_listener.h"

#define AVS_EVENT_ENDPOINT_PATH "/v3/events"
#define AVS_HTTP_AUTH_HEADER "Authorization: Bearer "
#define AVS_HTTP_TYPE_HEADER "Content-Type: application/json"

std::string AvsGatewayURL("https://api.amazonalexa.com");
SmartScreen *AvsSmartScreen;

int get_avs_gateway(char* DBpath);

char* getAVSmiscDatabase(void)
{
    using namespace rapidjson;
    std::string avsMiscDB("");

    XLOGD_ERROR("Parsing '%s' for miscDatabase.db\n", ALEXA_CLIENT_CONFIG);
    std::ifstream ifs (ALEXA_CLIENT_CONFIG, std::ifstream::in);

    if (ifs.is_open()) {
        IStreamWrapper isw { ifs };
        Document doc {};
        doc.ParseStream(isw);

        if (!doc.HasParseError() && doc.IsObject()
                && doc.HasMember("miscDatabase") && doc["miscDatabase"].IsObject()
                && doc["miscDatabase"].GetObject().HasMember("databaseFilePath")) {
            const Value& miscDatabase = doc["miscDatabase"];
            avsMiscDB = miscDatabase["databaseFilePath"].GetString();
            XLOGD_ERROR("Got miscDatabase databaseFilePath as '%s'\n", avsMiscDB.c_str());
        }
    }
    return (char*)avsMiscDB.c_str();
}

void AVSIPCAppThreadFun(void)
{
    if(AvsSmartScreen)
    {
        AvsSmartScreen->Initialize();
        //AvsSmartScreen.reset();
    }
}

void AVS_Initialize()
{
    if (AvsSmartScreen == NULL) {
        AvsSmartScreen = new SmartScreen();
        if (AvsSmartScreen == NULL) {
            XLOGD_ERROR("AVS_Initialize SmartScreen object re-create failed.");
            // TODO: clean up trigger ?
        } else {
            AvsSmartScreen->AVSAppThread = std::thread(AVSIPCAppThreadFun);
        }
    }
    XLOGD_ERROR("Using AVS_MISC_DB_PATH as '%s'\n", getAVSmiscDatabase());
    get_avs_gateway(getAVSmiscDatabase());
}

void AVS_DeInitialize()
{
    if (AvsSmartScreen) {
        if (!AvsSmartScreen->Deinitialize()) {
            XLOGD_ERROR("AvsSmartScreen->Deinitialize() failed.");
        }
        
        if (AvsSmartScreen->AVSAppThread.joinable()) {
            XLOGD_DEBUG("AVSAppThread.joinable(), joining...");
            AvsSmartScreen->AVSAppThread.join();
        }

        delete AvsSmartScreen;
    }
}

void Voice_Start()
{
    if (AvsSmartScreen) {
        AvsSmartScreen->Start();
    }
}

void Voice_Stop()
{
    if (AvsSmartScreen) {
        AvsSmartScreen->Stop();
    }
}


void Voice_Data(const uint32_t seq, const uint8_t dataBuffer[], const uint16_t length)
{
    if (AvsSmartScreen) {
        AvsSmartScreen->Data(seq, dataBuffer, length);
    }
}


void set_avs_gateway(const char *GatewayURL)
{
    rapidjson::Document doc;
    std::string payload = GatewayURL;
    rapidjson::Value::ConstMemberIterator Directive_It;
    rapidjson::Value::ConstMemberIterator Payload_It;

    if (parseJSONString(payload, &doc) == true) {
        // extract directive
        if (!findJSONNode(doc, "directive", &Directive_It)) {
            XLOGD_ERROR("parse msgPayload ERR: reason=DirectiveTagMissing\n");
            return;
        }
        // extract payload
        if (!findJSONNode(Directive_It->value, "payload", &Payload_It)) {
            XLOGD_ERROR("parse msgPayload ERR: reason=payloadTagMissing\n");
            return;
        }
        // extract gateway
        if (!retrieveValue(Payload_It->value, "gateway", &AvsGatewayURL)) {
            XLOGD_ERROR("parse msgPayload ERR: reason=GatewayTagMissing\n");
            return;
        }
    }
    XLOGD_DEBUG("Gateway URL updated %s\n", AvsGatewayURL.c_str());
}

static int SqlReadCallback(void* data, int argc, char** argv, char** azColName)
{
    rapidjson::Document doc;
    std::string value;

    XLOGD_DEBUG("SQL Read Callback!\n");

    if (argc == 2) {
        if (argv[1] != NULL) {
            value = argv[1];
            if (parseJSONString(value, &doc) == true) {
                retrieveValue(doc, "gatewayURL", &AvsGatewayURL);
                XLOGD_DEBUG("Gateway URL..!!! %s\n", AvsGatewayURL.c_str());
            }
        }
    }
    return 0;
}

int get_avs_gateway(char* DBpath)
{
    sqlite3* DB = nullptr;
    int ret = 0;
    string data("CALLBACK FUNCTION");
    string sql("SELECT * FROM avsGatewayManager_verificationState;");

    ret = sqlite3_open(DBpath, &DB);
    if (!ret) {
        XLOGD_DEBUG("Opened Database Successfully!\n");
        int rc = sqlite3_exec(DB, sql.c_str(), SqlReadCallback, (void*)data.c_str(), NULL);
        if (rc != SQLITE_OK) {
            XLOGD_ERROR("Error SELECT\n");
            /* Reset to default */
            AvsGatewayURL = "https://api.amazonalexa.com";
            ret = 0;
        } else {
            XLOGD_DEBUG("Operation OK!\n");
        }
        sqlite3_close(DB);
    } else {
        XLOGD_ERROR("Error open DB: %s\n",sqlite3_errmsg(DB));
    }

    return (((ret != 0)?0:-1));
}

bool Voice_send_msg_to_server(const char *msg)
{
    rapidjson::Document doc;
    std::string payload = msg;
    std::string EventEndpoint = AvsGatewayURL;
    std::string curlData = "";
    std::string BearerToken = "";
    std::string AuthHeader = AVS_HTTP_AUTH_HEADER;
    std::string EventData = "";
    std::string NameSpaceData = "";
    rapidjson::Value::ConstMemberIterator Payload_It;
    rapidjson::Value::ConstMemberIterator Event_It;
    rapidjson::Value::ConstMemberIterator Header_It;


    EventEndpoint.append(AVS_EVENT_ENDPOINT_PATH);
    if (parseJSONString(payload, &doc) == true) {
        if (!retrieveValue(doc, "msgPayload", &curlData)) {
            XLOGD_ERROR("parse msgPayload ERR: reason=msgPayloadTagMissing\n");
            return false;
        }
        // extract msg payload
        if (!findJSONNode(doc, "msgPayload", &Payload_It)) {
            XLOGD_ERROR("parse msgPayload ERR: reason=payloadTagMissing\n");
            return false;
        }
        // extract event
        if (!retrieveValue(Payload_It->value, "event", &EventData)) {
            XLOGD_ERROR("parse msgPayload ERR: reason=EventTagMissing\n");
            return false;
        }
        if(strcmp(EventData.c_str(),"ResetAVS") == 0){
           XLOGD_INFO("AVS Reset Login....!!!\n");

           if (AvsSmartScreen) {
              AvsSmartScreen->ResetLogin();
           }
           return true; 
        }
        if(strcmp(EventData.c_str(),"Skip Alexa Login") == 0){
           XLOGD_INFO("AVS skip Login....!!!\n");

           std::string param = "{\"state_reporter\":\"login\",\"state\":\"User request to disable Alexa\"}";
           avs_server_msg(param.c_str(), (unsigned long)param.length());
           
           return true; 
        }
        // check for volumechange event
        if (!findJSONNode(Payload_It->value, "event", &Event_It)) {
            XLOGD_ERROR("parse Header ERR: reason=HeaderTagMissing\n");
            return false;
        }
        
        if (!findJSONNode(Event_It->value, "header", &Header_It)) {
            XLOGD_ERROR("parse Header ERR: reason=HeaderTagMissing\n");
            return false;
        }
        
        if (!retrieveValue(Header_It->value, "namespace", &NameSpaceData)) {
            XLOGD_ERROR("parse Namespace ERR: reason=NamespaceTagMissing\n");
            return false;
        }
        
        if(strcmp(NameSpaceData.c_str(),"Speaker") == 0){
           XLOGD_INFO("Change speaker setting....!!!\n");
           
            int64_t volume = 0;
            bool mute;
            rapidjson::Value::ConstMemberIterator EventPayload_It;
            rapidjson::Value::ConstMemberIterator Volume_It;
            rapidjson::Value::ConstMemberIterator Mute_It;
            
            if (!findJSONNode(Event_It->value, "payload", &EventPayload_It)) {
                XLOGD_ERROR("parse payload ERR: reason=PayloadTagMissing\n");
                return false;
            }
            
            if (!findJSONNode(EventPayload_It->value, "volume", &Volume_It)) {
                XLOGD_ERROR("parse Volume ERR: reason=VolumeTagMissing\n");
                return false;
            }
            if (Volume_It->value.IsInt64()) {
                volume = Volume_It->value.GetInt64();
            }
            else{
                return false;
            }

            if (!findJSONNode(EventPayload_It->value, "muted", &Mute_It)) {
                XLOGD_ERROR("parse Muted ERR: reason=MutedTagMissing\n");
                return false;
            }
            
            if (Mute_It->value.IsBool()) {
                mute = Mute_It->value.GetBool();
            }
            else{
                return false;
            }

            if (AvsSmartScreen) {
                AvsSmartScreen->ChangeVolume((int8_t)volume,mute);
            }
            return true; 
        }
        
        if (AvsSmartScreen) {
            BearerToken = AvsSmartScreen->GetBearerToken();
            AuthHeader.append(BearerToken);
            XLOGD_DEBUG("Auth token ....!!!%s\n", AuthHeader.c_str());
        }
        else
        {
            return false;
        }
    } else {
        return false;
    }
    if (!(curlData.empty())) {
        CURL * curl = NULL;
        CURLcode res;
        struct curl_slist * headers = NULL;
        curl = curl_easy_init();
        if (curl == NULL){
            XLOGD_ERROR("curl init failed\n");
            return false;
        }
        headers = curl_slist_append(headers, AuthHeader.c_str());
        headers = curl_slist_append(headers, AVS_HTTP_TYPE_HEADER);
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_URL, EventEndpoint.c_str());
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, curlData.c_str());
        res = curl_easy_perform(curl);
        // Check for errors
        if (res != CURLE_OK){
            XLOGD_ERROR("curl_easy_perform() failed: %s\n", curl_easy_strerror(res));
            curl_easy_cleanup(curl);
            return false;
        } else {
            long response_code = CURLE_OK;
            curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response_code);
            XLOGD_DEBUG("Event sent to the endpoint, response received id: %ld\n", response_code);
        }
        curl_easy_cleanup(curl);
    } else {
        return false;
    }
    return true;
}

void avs_server_msg(const char *message, unsigned long length)
{
    char json_msg[length+30];
    bzero(json_msg,sizeof(json_msg));
    snprintf(json_msg, sizeof(json_msg), "{\"xr_speech_avs\":%s}", message);
    
    if(!(no_poll_send_msg(json_msg,(unsigned long)strlen(json_msg))))
    {
        XLOGD_ERROR("send server msg failed\n");
    }
    
}

