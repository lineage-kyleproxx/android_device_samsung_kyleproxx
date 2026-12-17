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
 * glgps reaches the sensor service through the KitKat SensorManager API:
 *
 *   SensorManager& sm = Singleton<SensorManager>::getInstance();  // inline
 *   sp<SensorEventQueue> q = sm.createEventQueue();
 *
 * The inline getInstance() would allocate a KitKat-sized SensorManager and
 * call a constructor that no longer exists. Instead, Singleton's static
 * members are defined here and sInstance is set to a properly constructed
 * SensorManager before glgps' main() runs, so the blob never allocates one.
 */

#define LOG_TAG "libshim_gps"

#include <new>

#include <pthread.h>

#include <log/log.h>
#include <sensor/SensorEventQueue.h>
#include <sensor/SensorManager.h>
#include <utils/String16.h>
#include <utils/String8.h>

using android::SensorEventQueue;
using android::SensorManager;
using android::sp;
using android::String16;
using android::String8;

#include <stdlib.h>

#include <openssl/ssl.h>

// BoringSSL only provides CRYPTO_malloc as a macro for OPENSSL_malloc.
#undef CRYPTO_malloc

extern "C" {

// OpenSSL 1.0 entry points that BoringSSL only has as macros or not at all.
// glgps never imports CRYPTO_free, so the memory is its own (the OpenSSL
// 1.0 locking-callback array): plain malloc keeps any free() of it valid.
__attribute__((visibility("default"))) void* CRYPTO_malloc(int num, const char* /* file */,
                                                          int /* line */) {
    return num > 0 ? malloc(num) : nullptr;
}

// SSLv3 is gone; negotiate the best available protocol instead.
__attribute__((visibility("default"))) const SSL_METHOD* SSLv3_client_method(void) {
    return SSLv23_client_method();
}

// Singleton<SensorManager>::sLock / ::sInstance. They are private members
// of the template now, so define them through their mangled names.
// android::Mutex is a plain pthread_mutex_t, as it was in KitKat.
__attribute__((visibility("default")))
pthread_mutex_t _ZN7android9SingletonINS_13SensorManagerEE5sLockE = PTHREAD_MUTEX_INITIALIZER;
__attribute__((visibility("default")))
SensorManager* _ZN7android9SingletonINS_13SensorManagerEE9sInstanceE = nullptr;

// SensorManager::SensorManager(): never reached, sInstance is always set.
__attribute__((visibility("default"))) void _ZN7android13SensorManagerC1Ev(void* /* self */) {
    LOG_ALWAYS_FATAL("legacy SensorManager() constructor called");
}

// sp<SensorEventQueue> SensorManager::createEventQueue()
// ARM EABI: the returned sp<> is constructed in place at *ret (r0), this in r1.
__attribute__((visibility("default"))) void _ZN7android13SensorManager16createEventQueueEv(
        sp<SensorEventQueue>* ret, SensorManager* self) {
    new (ret) sp<SensorEventQueue>(self->createEventQueue(String8(""), 0));
}

}  // extern "C"

__attribute__((constructor)) static void shim_gps_init() {
    pthread_mutex_lock(&_ZN7android9SingletonINS_13SensorManagerEE5sLockE);
    if (_ZN7android9SingletonINS_13SensorManagerEE9sInstanceE == nullptr) {
        _ZN7android9SingletonINS_13SensorManagerEE9sInstanceE =
                &SensorManager::getInstanceForPackage(String16("glgps"));
    }
    pthread_mutex_unlock(&_ZN7android9SingletonINS_13SensorManagerEE5sLockE);
}
