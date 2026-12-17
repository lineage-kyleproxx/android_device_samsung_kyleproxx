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

#define LOG_TAG "camera_wrapper"

#include <dlfcn.h>
#include <errno.h>
#include <string.h>

#include <mutex>

#include <hardware/camera.h>
#include <hardware/camera_common.h>
#include <hardware/hardware.h>
#include <log/log.h>

namespace {

constexpr char kVendorHalPath[] = "/system/vendor/lib/hw/camera.hawaii.so";

// The vendor module is a KitKat camera_module_t with module API 1.0:
// hw_module_t followed by exactly these two entry points.
struct legacy_camera_module_t {
    hw_module_t common;
    int (*get_number_of_cameras)(void);
    int (*get_camera_info)(int camera_id, struct camera_info* info);
};

// The API 1.0 camera_info: facing and orientation only.
struct legacy_camera_info {
    int facing;
    int orientation;
};

std::once_flag gLoadOnce;
legacy_camera_module_t* gVendorModule = nullptr;

void loadVendorHal() {
    void* handle = dlopen(kVendorHalPath, RTLD_NOW);
    if (handle == nullptr) {
        ALOGE("failed to load %s: %s", kVendorHalPath, dlerror());
        return;
    }
    gVendorModule = static_cast<legacy_camera_module_t*>(
            dlsym(handle, HAL_MODULE_INFO_SYM_AS_STR));
    if (gVendorModule == nullptr) {
        ALOGE("%s has no %s", kVendorHalPath, HAL_MODULE_INFO_SYM_AS_STR);
        dlclose(handle);
        return;
    }
    ALOGI("loaded '%s' (module API %#x)", gVendorModule->common.name,
          gVendorModule->common.module_api_version);
}

bool vendorLoaded() {
    std::call_once(gLoadOnce, loadVendorHal);
    return gVendorModule != nullptr;
}

int wrapper_get_number_of_cameras() {
    if (!vendorLoaded()) return 0;
    return gVendorModule->get_number_of_cameras();
}

int wrapper_get_camera_info(int camera_id, struct camera_info* info) {
    if (!vendorLoaded()) return -ENODEV;

    // Let the HAL fill a struct with room to spare, then copy what an API
    // 1.0 HAL defines; the newer fields get safe defaults.
    union {
        struct camera_info full;
        legacy_camera_info legacy;
    } tmp;
    memset(&tmp, 0, sizeof(tmp));
    int ret = gVendorModule->get_camera_info(camera_id, &tmp.full);
    if (ret != 0) return ret;

    memset(info, 0, sizeof(*info));
    info->facing = tmp.legacy.facing;
    info->orientation = tmp.legacy.orientation;
    info->device_version = CAMERA_DEVICE_API_VERSION_1_0;
    info->static_camera_characteristics = nullptr;
    info->resource_cost = 100;
    info->conflicting_devices = nullptr;
    info->conflicting_devices_length = 0;
    return 0;
}

int wrapper_open(const hw_module_t* /* module */, const char* id, hw_device_t** device) {
    if (!vendorLoaded()) return -ENODEV;
    // The device keeps pointing at the vendor module, which is what the
    // HAL's own close() and internal bookkeeping expect.
    return gVendorModule->common.methods->open(&gVendorModule->common, id, device);
}

hw_module_methods_t camera_module_methods = {
    .open = wrapper_open,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) camera_module_t HAL_MODULE_INFO_SYM = {
    .common = {
        .tag = HARDWARE_MODULE_TAG,
        .module_api_version = CAMERA_MODULE_API_VERSION_1_0,
        .hal_api_version = HARDWARE_HAL_API_VERSION,
        .id = CAMERA_HARDWARE_MODULE_ID,
        .name = "hawaii camera API 1.0 wrapper",
        .author = "The LineageOS Project",
        .methods = &camera_module_methods,
        .dso = nullptr,
        .reserved = {0},
    },
    .get_number_of_cameras = wrapper_get_number_of_cameras,
    .get_camera_info = wrapper_get_camera_info,
    .set_callbacks = nullptr,
    .get_vendor_tag_ops = nullptr,
    .open_legacy = nullptr,
    .set_torch_mode = nullptr,
    .init = nullptr,
    .reserved = {0},
};
