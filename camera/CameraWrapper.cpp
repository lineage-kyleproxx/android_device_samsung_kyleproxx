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

#include "Recording.h"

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

// ---- device callbacks ----
//
// The Broadcom CallbackNotifier comes from the emulator camera HAL and calls
// get_memory(fd, size, num, NULL): KitKat's CameraHardwareInterface ignored
// the cookie, but Pie's CameraDevice::sGetMemory casts it to its CameraDevice
// and mediaserver crashed on the first preview frame. Hand the HAL our own
// callbacks and put the framework's cookie back in when the HAL drops it.
// Only one camera streams at a time, so the most recently registered set of
// callbacks is the one in use.

struct callback_set {
    camera_notify_callback notify = nullptr;
    camera_data_callback data = nullptr;
    camera_data_timestamp_callback data_timestamp = nullptr;
    camera_request_memory get_memory = nullptr;
    void* user = nullptr;
};

std::mutex gCallbackLock;
callback_set gCallbacks;

callback_set currentCallbacks() {
    std::lock_guard<std::mutex> lock(gCallbackLock);
    return gCallbacks;
}

void* cookie(const callback_set& cb, void* user) {
    return user != nullptr ? user : cb.user;
}

camera_memory_t* cb_get_memory(int fd, size_t buf_size, unsigned int num_bufs, void* user) {
    callback_set cb = currentCallbacks();
    if (cb.get_memory == nullptr) return nullptr;
    if (recording::starting && fd == -1 && buf_size == sizeof(recording::Descriptor) &&
        num_bufs == 1) {
        return recording::allocate(recording::starting);
    }
    return cb.get_memory(fd, buf_size, num_bufs, cookie(cb, user));
}

void cb_notify(int32_t msg_type, int32_t ext1, int32_t ext2, void* user) {
    callback_set cb = currentCallbacks();
    if (cb.notify != nullptr) cb.notify(msg_type, ext1, ext2, cookie(cb, user));
}

void cb_data(int32_t msg_type, const camera_memory_t* data, unsigned int index,
             camera_frame_metadata_t* metadata, void* user) {
    callback_set cb = currentCallbacks();
    if (cb.data != nullptr) cb.data(msg_type, data, index, metadata, cookie(cb, user));
}

// Per-device state: our copy of the HAL's ops table, so set_callbacks and
// close can be intercepted without touching the HAL's static table.
struct wrapped_device {
    camera_device_ops_t ops;
    camera_device_ops_t* real_ops;
    int (*real_close)(hw_device_t*);
};

std::mutex gDeviceLock;
struct device_entry {
    camera_device_t* dev;
    wrapped_device* state;
};
device_entry gDevices[4];

wrapped_device* findDevice(camera_device_t* dev) {
    std::lock_guard<std::mutex> lock(gDeviceLock);
    for (auto& e : gDevices) {
        if (e.dev == dev) return e.state;
    }
    return nullptr;
}

// Pie gets planar frames. Only the vendor side uses metadata: the stock
// library logs DISABLED but returns ENOSYS when asked for raw callbacks.
int wrapper_store_metadata(camera_device_t* dev, int enable) {
    if (enable) return -EINVAL;
    wrapped_device* w = findDevice(dev);
    if (!w) return -ENODEV;
    auto store = w->real_ops->store_meta_data_in_buffers;
    return store ? store(dev, 1) : -ENOSYS;
}

int wrapper_start_recording(camera_device_t* dev) {
    wrapped_device* w = findDevice(dev);
    if (!w) return -ENODEV;
    if (!w->real_ops->start_recording || !w->real_ops->release_recording_frame)
        return -ENOSYS;
    recording::starting = dev;
    int status = w->real_ops->start_recording(dev);
    recording::starting = nullptr;
    return status;
}

void wrapper_release_frame(camera_device_t* dev, const void* opaque) {
    auto slot = recording::take(dev, opaque);
    wrapped_device* w = findDevice(dev);
    if (slot && w) w->real_ops->release_recording_frame(dev, &slot->desc);
}

void cb_data_timestamp(int64_t timestamp, int32_t msg_type, const camera_memory_t* data,
                       unsigned int index, void* user) {
    callback_set cb = currentCallbacks();
    void* target = cookie(cb, user);
    if (msg_type != CAMERA_MSG_VIDEO_FRAME) {
        if (cb.data_timestamp) cb.data_timestamp(timestamp, msg_type, data, index, target);
        return;
    }
    auto slot = recording::find(data);
    if (!slot) {
        ALOGE("Unknown video descriptor, dropping frame");
        return;
    }
    auto image = index == 0 && cb.data_timestamp
            ? recording::copyFrame(*slot, cb.get_memory, target) : nullptr;
    if (!image) {
        wrapped_device* w = findDevice(slot->dev);
        if (w && slot->desc.frame)
            w->real_ops->release_recording_frame(slot->dev, &slot->desc);
        return;
    }
    recording::publish(*slot);
    cb.data_timestamp(timestamp, msg_type, image, 0, target);
}

void wrapper_set_callbacks(struct camera_device* dev, camera_notify_callback notify_cb,
                           camera_data_callback data_cb,
                           camera_data_timestamp_callback data_cb_timestamp,
                           camera_request_memory get_memory, void* user) {
    wrapped_device* w = findDevice(dev);
    if (w == nullptr) return;
    {
        std::lock_guard<std::mutex> lock(gCallbackLock);
        gCallbacks.notify = notify_cb;
        gCallbacks.data = data_cb;
        gCallbacks.data_timestamp = data_cb_timestamp;
        gCallbacks.get_memory = get_memory;
        gCallbacks.user = user;
    }
    w->real_ops->set_callbacks(dev, notify_cb ? cb_notify : nullptr,
                               data_cb ? cb_data : nullptr,
                               data_cb_timestamp ? cb_data_timestamp : nullptr,
                               get_memory ? cb_get_memory : nullptr, user);
}

int wrapper_close(hw_device_t* device) {
    camera_device_t* dev = reinterpret_cast<camera_device_t*>(device);
    wrapped_device* w = nullptr;
    {
        std::lock_guard<std::mutex> lock(gDeviceLock);
        for (auto& e : gDevices) {
            if (e.dev == dev) {
                w = e.state;
                e.dev = nullptr;
                e.state = nullptr;
                break;
            }
        }
    }
    if (w == nullptr) return -EINVAL;
    // The HAL's close() may look at its own ops table, so hand it back first.
    dev->ops = w->real_ops;
    int ret = w->real_close(device);
    delete w;
    return ret;
}

int wrapper_open(const hw_module_t* /* module */, const char* id, hw_device_t** device) {
    if (!vendorLoaded()) return -ENODEV;
    // The device keeps pointing at the vendor module, which is what the
    // HAL's own close() and internal bookkeeping expect.
    int ret = gVendorModule->common.methods->open(&gVendorModule->common, id, device);
    if (ret != 0 || *device == nullptr) return ret;

    camera_device_t* dev = reinterpret_cast<camera_device_t*>(*device);
    wrapped_device* w = new wrapped_device;
    w->real_ops = dev->ops;
    w->ops = *dev->ops;
    w->ops.set_callbacks = wrapper_set_callbacks;
    w->ops.store_meta_data_in_buffers = wrapper_store_metadata;
    w->ops.start_recording = wrapper_start_recording;
    w->ops.release_recording_frame = wrapper_release_frame;
    w->real_close = dev->common.close;

    {
        std::lock_guard<std::mutex> lock(gDeviceLock);
        device_entry* slot = nullptr;
        for (auto& e : gDevices) {
            if (e.dev == nullptr) {
                slot = &e;
                break;
            }
        }
        if (slot == nullptr) {
            // Out of slots: leave this device unwrapped rather than fail.
            ALOGW("too many open cameras, not wrapping camera %s", id);
            delete w;
            return 0;
        }
        slot->dev = dev;
        slot->state = w;
    }
    dev->ops = &w->ops;
    dev->common.close = wrapper_close;
    return 0;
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
