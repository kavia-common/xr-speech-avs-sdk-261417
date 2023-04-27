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
 *
 */

#pragma once
#include <nopoll.h>
#ifdef __cplusplus
extern "C" {
#endif
void listener_on_message (noPollCtx * ctx, noPollConn * conn, noPollMsg * msg, noPollPtr user_data);
void process_text_msg(const char *msg, int lenght);
bool no_poll_send_msg(char *message, unsigned long length);
bool no_poll_send_text_msg(char *message, unsigned long length);
bool no_poll_send_bin_msg(const uint8_t *message, unsigned long length);
bool Initialize_Client(void);
void Deinitialize_client(void);
bool Check_Connection_Status(void);
bool retrigger_connection(void);
#ifdef __cplusplus
}
#endif

