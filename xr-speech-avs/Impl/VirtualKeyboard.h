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
 * Licensed under the Apache License, Version 2.0
 *
 */

#ifndef __AVS_VIRTUAL_KEYINPUT__
#define __AVS_VIRTUAL_KEYINPUT__

#include <map>
#include <string>
#include <iostream>

#ifdef __cplusplus
extern "C"
{
#endif

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>

#include <libevdev/libevdev.h>
#include <libevdev/libevdev-uinput.h>
#include <rdkx_logger.h>

#ifdef __cplusplus
}
#endif

#if 0
   // For future reference.
   KEY_MUTE
   KEY_VOLUMEDOWN
   KEY_VOLUMEUP
   KEY_POWER
   KEY_PAUSE
   KEY_STOP
   KEY_CALC
   KEY_SLEEP
   KEY_WAKEUP
   KEY_BACK
   KEY_FORWARD
   KEY_NEXTSONG
   KEY_PLAYPAUSE
   KEY_PREVIOUSSONG
   KEY_SEARCH
#endif

using namespace std;

namespace avsvirtualkeyinput {
    class virtualkeyinput {
        public:
            virtualkeyinput():
                virtualInputDeviceName("rdkAVSVirtualKeyboard")
                , device (nullptr)
                , ui_device (nullptr)
            {
                int err;

                // Ref: https://github.com/whot/libevdev/blob/master/include/linux/input-event-codes.h
                keys.insert(make_pair("UP", KEY_UP));
                keys.insert(make_pair("DOWN", KEY_DOWN));
                keys.insert(make_pair("LEFT", KEY_LEFT));
                keys.insert(make_pair("RIGHT", KEY_RIGHT));
                keys.insert(make_pair("SELECT", KEY_ENTER));
                keys.insert(make_pair("BACK", KEY_BACKSPACE)); // KEY_ESC
                keys.insert(make_pair("PAGE_UP", KEY_PAGEUP));
                keys.insert(make_pair("PAGE_DOWN", KEY_PAGEDOWN));
                //playback control keys
                keys.insert(make_pair("Play", KEY_PLAY));
                keys.insert(make_pair("Pause", KEY_PAUSE));
                keys.insert(make_pair("Rewind", KEY_REWIND));
                keys.insert(make_pair("FastForward", KEY_FASTFORWARD));
                keys.insert(make_pair("Next", KEY_NEXTSONG));
                keys.insert(make_pair("Previous", KEY_PREVIOUSSONG));
                keys.insert(make_pair("StartOver", KEY_RESTART));
                

                device = libevdev_new();
                if (device) {
                    libevdev_set_name(device,virtualInputDeviceName.c_str());
                    std::cout << __func__ << ":" << __LINE__ << " libevdev_set_name done." << std::endl;

                    /* Register supported keys. */
                    libevdev_enable_event_type(device, EV_KEY);
                    for (auto itr = keys.begin(); itr != keys.end(); ++itr) {
                        libevdev_enable_event_code(device, EV_KEY, itr->second, nullptr);
                    }
                    libevdev_enable_event_type(device, EV_REL);

                    err = libevdev_uinput_create_from_device(device, LIBEVDEV_UINPUT_OPEN_MANAGED, &ui_device);
                    if (err != 0) {
                        libevdev_free(device);
                        throw std::system_error(-err, std::generic_category());
                    } else {
                        std::cout << __func__ << ":" << __LINE__ << " Created node : " << libevdev_uinput_get_devnode(ui_device) << std::endl;
                    }
                } else {
                    std::cout << __func__ << ":" << __LINE__ << " libevdev_new() failed. Aborting." << std::endl;
                    std::abort();
                }
            }

            ~virtualkeyinput()
            {
                std::cout << __func__ << ":" << __LINE__ << std::endl;
                if(ui_device) {
                    libevdev_uinput_destroy(ui_device);
                }
                if (device) {
                    libevdev_free(device);
                }
            }

            bool keyPress(string KeyAction)
            {
                bool ret = false;
                auto Iter = keys.find(KeyAction);
                if( Iter != keys.end() ) {
                    ret = ((sendEvent(EV_KEY, Iter->second, 1) == 0)? true : false);
                }
                return ret;
            }

            bool keyRelease(string KeyAction)
            {
                bool ret = false;
                auto Iter = keys.find(KeyAction);
                if( Iter != keys.end() ) {
                    ret = ((sendEvent(EV_KEY, Iter->second, 0) == 0)? true : false);
                }
                return ret;
            }

            bool keyPressRelease(string KeyAction)
            {
                bool ret = false;
                auto Iter = keys.find(KeyAction);
                if( Iter != keys.end() ) {
                    if (sendEvent(EV_KEY, Iter->second, 1)) { ret = false; }
                    if (sendEvent(EV_KEY, Iter->second, 0)) { ret = false; }
                    ret = true;
                }
                return ret;
                
            }

        private:
            /* @function: send the corresponding keyCode and SYN
             * @return: 0 if success; else respective error code.
             */
            int sendEvent(uint type, uint code, int value)
            {
                int retVal = libevdev_uinput_write_event(ui_device, type, code, value);
                if (0 == retVal) {
                    retVal = libevdev_uinput_write_event(ui_device, EV_SYN, SYN_REPORT, 0);
                }
                return retVal;
            }

        private:
            libevdev* device;
            libevdev_uinput* ui_device;
            std::string virtualInputDeviceName;
            map<string, uint> keys;
    };
}

#endif /* __AVS_VIRTUAL_KEYINPUT__ */

