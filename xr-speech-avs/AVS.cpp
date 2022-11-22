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
#include <stdint.h>
#include <sqlite3.h>
#include <thread>

#include <curl/curl.h>
#include <rapidjson/document.h>
#include <VoiceToApps/VideoSkillJsonUtils.h>
#include <IPCServerSampleApp/SampleApplicationReturnCodes.h>
#if defined(ENABLE_SMART_SCREEN_SUPPORT)
#include "SmartScreen/SmartScreen.h"
#endif

#include "AVS.h"

#define AVS_EVENT_ENDPOINT_PATH "/v3/events"
#define AVS_HTTP_AUTH_HEADER "Authorization: Bearer "
#define AVS_HTTP_TYPE_HEADER "Content-Type: application/json"
#define AVS_MISC_DB_PATH "/root/AVS/db/miscDatabase.db"

std::string AvsGatewayURL("https://api.amazonalexa.com");
SmartScreen *AvsSmartScreen;

int get_avs_gateway(char* DBpath);

void AVSIPCAppThreadFun(void)
{
    std::thread::id threadID = std::this_thread::get_id();
    alexaClientSDK::sampleApplications::ipcServerSampleApp::SampleAppReturnCode returnCode = alexaClientSDK::sampleApplications::ipcServerSampleApp::SampleAppReturnCode::OK;
    do {
        if (AvsSmartScreen && AvsSmartScreen->Initialize()) {
            XLOGD_DEBUG("[%lu] Thread AVS Initialized\n", std::hash<std::thread::id>()(threadID));
            returnCode = AvsSmartScreen->run();
            XLOGD_DEBUG("[%lu] AVS run exited...invoking AVS reset.\n", std::hash<std::thread::id>()(threadID));
            AvsSmartScreen->reset();
        } else {
            XLOGD_ERROR("[%lu] SmartScreen object or AvsSmartScreen->Initialize() failed.", std::hash<std::thread::id>()(threadID));
            returnCode = alexaClientSDK::sampleApplications::ipcServerSampleApp::SampleAppReturnCode::RESTART;
        }
    } while (alexaClientSDK::sampleApplications::ipcServerSampleApp::SampleAppReturnCode::RESTART == returnCode);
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

    get_avs_gateway(AVS_MISC_DB_PATH);
}

void AVS_DeInitialize()
{
    if (AvsSmartScreen) {
        AvsSmartScreen->reset();
        if (!AvsSmartScreen->Deinitialize()) {
            XLOGD_ERROR("AvsSmartScreen->Deinitialize() failed.");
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
    rapidjson::Value::ConstMemberIterator Payload_It;
    rapidjson::Value::ConstMemberIterator Event_It;
    rapidjson::Value::ConstMemberIterator Endpoint_It;
    rapidjson::Value::ConstMemberIterator Scope_It;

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
        if (!findJSONNode(Payload_It->value, "event", &Event_It)) {
            XLOGD_ERROR("parse msgPayload ERR: reason=EventTagMissing\n");
            return false;
        }
        // extract endpoint
        if (!findJSONNode(Event_It->value, "endpoint", &Endpoint_It)) {
            XLOGD_ERROR("parse msgPayload ERR: reason=EndpointTagMissing\n");
            return false;
        }
        if (!findJSONNode(Endpoint_It->value, "scope", &Scope_It)) {
            XLOGD_ERROR("parse msgPayload ERR: reason=ScopeTagMissing\n");
            return false;
        }

        if (!retrieveValue(Scope_It->value, "token", &BearerToken)) {
            XLOGD_ERROR("parse msgPayload ERR: reason=TokenTagMissing\n");
            return false;
        } else {
            AuthHeader.append(BearerToken);
            XLOGD_DEBUG("Auth token %s\n", AuthHeader.c_str());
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
        /* Check for errors */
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

