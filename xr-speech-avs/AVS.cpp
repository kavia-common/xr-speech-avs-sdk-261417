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

#include <curl/curl.h>
#include <rapidjson/document.h>
#include <VoiceToApps/VideoSkillJsonUtils.h>
#if defined(ENABLE_SMART_SCREEN_SUPPORT)
#include "SmartScreen/SmartScreen.h"
#endif

#include "AVS.h"

#define AVS_EVENT_ENDPOINT "https://api.amazonalexa.com/v3/events"
#define AVS_HTTP_AUTH_HEADER "Authorization: Bearer "
#define AVS_HTTP_TYPE_HEADER "Content-Type: application/json"

WPEFramework::SmartScreen *AvsSmartScreen;

void AVS_Initialize()
{
	if(AvsSmartScreen == NULL)
	{
		AvsSmartScreen = new WPEFramework::SmartScreen();
	}
}

void AVS_DeInitialize()
{
	if(AvsSmartScreen)
	{
		delete AvsSmartScreen;
	}
	
}

void Voice_Start()
{
	if(AvsSmartScreen)
	{
		AvsSmartScreen->Start();
	}
}

void Voice_Stop()
{

	if(AvsSmartScreen)
	{	
		AvsSmartScreen->Stop();
	}
	
}

void Voice_Data(const uint32_t seq,const uint8_t dataBuffer[], const uint16_t length)
{
	if(AvsSmartScreen)
	{	
		AvsSmartScreen->Data(seq,dataBuffer,length);
	}
	
}
bool Voice_send_msg_to_server(const char *msg)
{
	rapidjson::Document doc;
	std::string payload = msg;
	std::string curlData;
	std::string BearerToken;
	std::string AuthHeader = AVS_HTTP_AUTH_HEADER;
        std::string EventEndpoint;
	rapidjson::Value::ConstMemberIterator Payload_It;
        rapidjson::Value::ConstMemberIterator EventPayload_It;
	rapidjson::Value::ConstMemberIterator Event_It;
	rapidjson::Value::ConstMemberIterator Endpoint_It;
	rapidjson::Value::ConstMemberIterator Scope_It;
	if(parseJSONString(payload, &doc)==true) {
                if (!findJSONNode(doc, "msgPayload", &Payload_It)) {
                        XLOGD_ERROR("parse msgPayload ERR: reason=msgPayloadTagMissing\n");
                        return false;
                }

                if (!retrieveValue(Payload_It->value, "endpoint", &EventEndpoint)) {
                        EventEndpoint = AVS_EVENT_ENDPOINT;
                }
                
		if (!retrieveValue(Payload_It->value, "eventPayload", &curlData)) {
			XLOGD_ERROR("parse msgPayload ERR: reason=msgPayloadTagMissing\n");
			return false;
		}
		// extract msg payload
		if (!findJSONNode(Payload_It->value, "eventPayload", &EventPayload_It)) {
			XLOGD_ERROR("parse msgPayload ERR: reason=payloadTagMissing\n");
			return false;
		}
		// extract event
		if (!findJSONNode(EventPayload_It->value, "event", &Event_It)) {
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
		}
		else
		{
			AuthHeader.append(BearerToken);
			XLOGD_DEBUG("Auth token %s\n",AuthHeader.c_str());
		}
	}
	else
	{
		return false;
	}

	if(!(curlData.empty()))
	{

		CURL * curl=NULL;
		CURLcode res;
		struct curl_slist * headers = NULL;
		curl = curl_easy_init();
		if(curl==NULL){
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
			XLOGD_ERROR("curl_easy_perform() failed: %s\n",curl_easy_strerror(res));
			curl_easy_cleanup(curl);
			return false;
		}else{
    			long response_code;
    			curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response_code);
			XLOGD_DEBUG("Event sent to the endpoint, response received id: %ld\n",response_code);
		}
   		curl_easy_cleanup(curl);
   		return true;
	}
        else
        {
                return false;
        }

}
