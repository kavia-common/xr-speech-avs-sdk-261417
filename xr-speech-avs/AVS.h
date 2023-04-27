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

#pragma once
#include <cstdint>
#ifdef __cplusplus
extern "C" {
#endif

void AVS_Initialize();
void AVS_DeInitialize();

void Voice_Start();
void Voice_Stop();
void Voice_Data(const uint32_t seq,const uint8_t dataBuffer[], const uint16_t length);
bool Voice_send_msg_to_server(const char *msg);
void set_avs_gateway(const char *GatewayURL);
void avs_server_msg(const char *message, unsigned long length);

#ifdef __cplusplus
}
#endif

