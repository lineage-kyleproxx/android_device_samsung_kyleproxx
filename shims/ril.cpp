/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#define LOG_TAG "libshim_ril"

#include <errno.h>
#include <net/if.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

#include <binder/Parcel.h>
#include <log/log.h>

#define SHIM extern "C" __attribute__((visibility("default")))

/* Removed from libnetutils; libbrcm_ril uses it to set the PDP MTU. */
SHIM int ifc_set_mtu(const char* name, int mtuSz) {
    int sock = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
    if (sock < 0) {
        ALOGE("ifc_set_mtu: socket failed: %s", strerror(errno));
        return -1;
    }

    struct ifreq ifr;
    memset(&ifr, 0, sizeof(ifr));
    strlcpy(ifr.ifr_name, name, IFNAMSIZ);
    ifr.ifr_mtu = mtuSz;

    int ret = ioctl(sock, SIOCSIFMTU, &ifr);
    if (ret < 0) {
        ALOGE("ifc_set_mtu(%s, %d): SIOCSIFMTU failed: %s", name, mtuSz, strerror(errno));
    }
    close(sock);
    return ret;
}

/*
 * status_t Parcel::writeString16(const uint16_t* str, size_t len)
 * (char16_t used to be a typedef of uint16_t)
 */
SHIM android::status_t _ZN7android6Parcel13writeString16EPKtj(android::Parcel* parcel,
                                                             const uint16_t* str,
                                                             size_t len) {
    return parcel->writeString16(reinterpret_cast<const char16_t*>(str), len);
}
