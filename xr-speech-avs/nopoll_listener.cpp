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
 */


#include <rdkx_logger.h>
#include <openssl/err.h>

#include <rapidjson/document.h>
#include <rapidjson/istreamwrapper.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/filereadstream.h>
#include <VoiceToApps/VideoSkillJsonUtils.h>

#include <cstdint>
#include <sys/types.h>
#include <stdbool.h>
#include "AVS.h"
#include "nopoll_listener.h"

noPollConn *send_conn = nullptr;

void __nopoll_regression_on_close (noPollCtx * ctx, noPollConn * conn, noPollPtr user_data)
{
    if(send_conn){
        send_conn = nullptr;
    }
    return;
}

nopoll_bool on_connection_opened (noPollCtx * ctx, noPollConn * conn, noPollPtr user_data)
{
    /* set connection close */
    nopoll_conn_set_on_close (conn, __nopoll_regression_on_close, NULL);

    if (! nopoll_conn_set_sock_block (nopoll_conn_socket (conn), nopoll_false)) {
        XLOGD_ERROR("ERROR: failed to configure non-blocking state to connection..\n");
        return nopoll_false;
    } /* end if */
    
    if(send_conn == nullptr){
        send_conn = conn;
    }
    return nopoll_true;
}

noPollMsg * previous_msg = NULL;


void listener_on_message (noPollCtx * ctx, noPollConn * conn, noPollMsg * msg, noPollPtr user_data)
{
   bool text = false;
   bool invalid = false;
   static bool expecting_fragment_frame = false;
   noPollMsg  * aux;
   
   if(!expecting_fragment_frame){
    noPollOpCode opcode = nopoll_msg_opcode(msg);
    switch(opcode) {
      case NOPOLL_TEXT_FRAME: {
         XLOGD_DEBUG("Received Text Frame...\n");
         text = true;
         break;
      }
      case NOPOLL_BINARY_FRAME: {
         XLOGD_DEBUG("Received Text Binary...\n");
         break;
      }
      default: {
         XLOGD_DEBUG("Received Invalid format..\n");
         invalid = true;
         break;
      }
    }
   }
    if(invalid)
    {
      return;
    }

    if (nopoll_msg_is_fragment (msg)) {
        /* call to join this message */
        aux          = previous_msg;
        previous_msg = nopoll_msg_join (previous_msg, msg);
        nopoll_msg_unref (aux);
        if (! nopoll_msg_is_final (msg)) {
                        expecting_fragment_frame = true;
            XLOGD_DEBUG("Frame fragment received..\n");
            return;
        } /* end if */
        expecting_fragment_frame = false;
        if(text){
            process_text_msg((const char *)nopoll_msg_get_payload(previous_msg),nopoll_msg_get_payload_size(previous_msg));
        }
        else{
            int length = nopoll_msg_get_payload_size(previous_msg);
            uint8_t audio_buffer[length];
            memset(audio_buffer, 0, sizeof(audio_buffer));
            if (sizeof(audio_buffer) >= length) {
                memcpy(audio_buffer, (const uint8_t *)nopoll_msg_get_payload(previous_msg), length);
                /***AVS DATA***/
                Voice_Data(0, audio_buffer, length);
            }
        }
        /* release reference */
        nopoll_msg_unref (previous_msg);
        previous_msg = NULL;

        return;
    }


    if(text){
            process_text_msg((const char *)nopoll_msg_get_payload(msg),nopoll_msg_get_payload_size(msg));
        }
    else{
        int length = nopoll_msg_get_payload_size(msg);
        uint8_t audio_buffer[length];
        memset(audio_buffer, 0, sizeof(audio_buffer));
        if (sizeof(audio_buffer) >= length) {
            memcpy(audio_buffer, (const uint8_t *)nopoll_msg_get_payload(msg), length);
            /***AVS DATA***/
            Voice_Data(0, audio_buffer, length);
        }
    }
   
    nopoll_msg_unref(msg);
    return;
    
}

void process_text_msg(const char *msg, int lenght)
{
    rapidjson::Document doc;
    std::string payload = msg;
    std::string msgType = "";
    
    if (parseJSONString(payload, &doc) == true) {
        if (retrieveValue(doc, "msgType", &msgType)) {
            //XLOGD_ERROR("parse msgPayload ERR: reason=msgPayloadTagMissing\n");
            if(msgType.compare("init") == 0)
            {
                Voice_Start();
            }
            else if(msgType.compare("endOfStream") == 0)
            {
                Voice_Stop();
            }
        }
        else{
            Voice_send_msg_to_server(msg);
        }
    }
}

bool no_poll_send_msg(char *message, unsigned long length)
{
    unsigned long bytes_sent = nopoll_conn_send_text (send_conn, message, length);
    XLOGD_DEBUG("no_poll_send_msg: bytes_sent %ld , lenght %ld .....message %s...\n", bytes_sent, length, message);
    if ( bytes_sent != length) {
        return false;
    } 
    return true;
    
}

int main (void)
{
    xlog_init(XLOG_MODULE_ID_VSDK, NULL, 0);
    noPollConn     * listener;
    XLOGD_DEBUG("no poll server initializing...\n");
    /* create the context */
    noPollCtx *ctx = nopoll_ctx_new ();
    /* call to create a listener */
    listener = nopoll_listener_new (ctx, NP_LISTEN_ADDR, SDT_WS_PORT);
    if (! nopoll_conn_is_ok (listener)) {
        XLOGD_ERROR("ERROR: Expected to find proper listener connection status, but found..\n");
        return -1;
    }

    XLOGD_DEBUG("noPoll listener started at: %s:%s (refs: %d)..\n", nopoll_conn_host (listener), nopoll_conn_port (listener), nopoll_conn_ref_count (listener));
    /* configure ssl context creator */
    /* nopoll_ctx_set_ssl_context_creator (ctx, ssl_context_creator, NULL); */

    /* set on message received */
    nopoll_ctx_set_on_msg (ctx, listener_on_message, NULL);

    /* set on open */
    nopoll_ctx_set_on_open (ctx, on_connection_opened, NULL);
    
    //Initialize AVS
    AVS_Initialize();
    
    /* process events */
    nopoll_loop_wait (ctx, 0);

    /* unref connection */
    nopoll_conn_close (listener);
        /* finish */
    if (previous_msg) {
        nopoll_msg_unref (previous_msg);
    } /* end if */

    nopoll_ctx_unref (ctx);

    /* call to release all pending memory allocated as a
     * consequence of using nopoll (especially TLS) */
    nopoll_cleanup_library ();

    return 0;
}