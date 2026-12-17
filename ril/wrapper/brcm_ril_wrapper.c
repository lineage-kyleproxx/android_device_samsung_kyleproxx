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

/*
 * Wrapper around the stock KitKat libbrcm_ril.so.
 *
 * The Broadcom RIL's onStateRequest takes the SIM id, 1-based, and returns
 * state[simId - 1]. Single-SIM libril calls onStateRequest() without an
 * argument, so the blob indexed its table with whatever was left in r0 and
 * rild crashed (SIGSEGV in radioStateChangedInd) as soon as the telephony
 * framework connected. This wrapper passes SIM 1 explicitly; everything
 * else is forwarded unchanged.
 */

#define LOG_TAG "BrcmRilWrapper"

#include <dlfcn.h>
#include <stddef.h>

#include <log/log.h>

#define REAL_RIL_PATH "/system/vendor/lib/libbrcm_ril.so"

/* Layout of RIL_RadioFunctions (unchanged from RIL v6 to v12). */
typedef struct {
    int version;
    void *onRequest;
    void *onStateRequest;
    void *supports;
    void *onCancel;
    void *getVersion;
} radio_functions_t;

typedef const radio_functions_t *(*ril_init_t)(const void *env, int argc, char **argv);
typedef int (*brcm_state_request_t)(int sim_id);

static radio_functions_t s_functions;
static brcm_state_request_t s_real_state_request;

/* Called as onStateRequest() or onStateRequest(RIL_SOCKET_1); either way SIM 1. */
static int wrapped_state_request(void) {
    return s_real_state_request(1);
}

const radio_functions_t *RIL_Init(const void *env, int argc, char **argv) {
    void *handle = dlopen(REAL_RIL_PATH, RTLD_NOW);
    if (handle == NULL) {
        ALOGE("dlopen %s failed: %s", REAL_RIL_PATH, dlerror());
        return NULL;
    }

    ril_init_t real_init = (ril_init_t)dlsym(handle, "RIL_Init");
    if (real_init == NULL) {
        ALOGE("RIL_Init not found in %s", REAL_RIL_PATH);
        return NULL;
    }

    const radio_functions_t *real = real_init(env, argc, argv);
    if (real == NULL) {
        ALOGE("real RIL_Init returned NULL");
        return NULL;
    }

    s_functions = *real;
    s_real_state_request = (brcm_state_request_t)real->onStateRequest;
    s_functions.onStateRequest = (void *)wrapped_state_request;

    ALOGI("wrapped %s (RIL version %d)", REAL_RIL_PATH, real->version);
    return &s_functions;
}
