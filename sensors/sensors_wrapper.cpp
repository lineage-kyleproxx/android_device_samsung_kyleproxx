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

#define LOG_TAG "sensors_wrapper"

#include <dlfcn.h>
#include <errno.h>
#include <string.h>

#include <deque>
#include <mutex>
#include <vector>

#include <hardware/hardware.h>
#include <hardware/sensors.h>
#include <log/log.h>

namespace {

constexpr char kVendorHalPath[] = "/system/vendor/lib/hw/sensors.hawaii.so";
// Slowest rate offered for continuous sensors: 5 Hz.
constexpr int32_t kDefaultMaxDelayUs = 200000;

std::once_flag gLoadOnce;
sensors_module_t* gVendorModule = nullptr;
std::mutex gListLock;
std::vector<sensor_t> gSensorList;

struct wrapper_device {
    sensors_poll_device_1 device;  // must stay the first member
    sensors_poll_device_t* vendor;
    std::mutex lock;
    std::deque<int> pendingFlushes;
};

// KitKat-era HALs leave the fields added in API 1.3 zeroed: fill them in.
void fixupSensor(sensor_t* s) {
    uint32_t mode = SENSOR_FLAG_CONTINUOUS_MODE;
    const char* stringType = nullptr;

    switch (s->type) {
        case SENSOR_TYPE_ACCELEROMETER:
            stringType = SENSOR_STRING_TYPE_ACCELEROMETER;
            break;
        case SENSOR_TYPE_MAGNETIC_FIELD:
            stringType = SENSOR_STRING_TYPE_MAGNETIC_FIELD;
            break;
        case SENSOR_TYPE_ORIENTATION:
            stringType = SENSOR_STRING_TYPE_ORIENTATION;
            break;
        case SENSOR_TYPE_MAGNETIC_FIELD_UNCALIBRATED:
            stringType = SENSOR_STRING_TYPE_MAGNETIC_FIELD_UNCALIBRATED;
            break;
        case SENSOR_TYPE_GRAVITY:
            stringType = SENSOR_STRING_TYPE_GRAVITY;
            break;
        case SENSOR_TYPE_LINEAR_ACCELERATION:
            stringType = SENSOR_STRING_TYPE_LINEAR_ACCELERATION;
            break;
        case SENSOR_TYPE_ROTATION_VECTOR:
            stringType = SENSOR_STRING_TYPE_ROTATION_VECTOR;
            break;
        case SENSOR_TYPE_PROXIMITY:
            stringType = SENSOR_STRING_TYPE_PROXIMITY;
            // The framework only picks a wake-up proximity sensor by default.
            mode = SENSOR_FLAG_ON_CHANGE_MODE | SENSOR_FLAG_WAKE_UP;
            break;
        case SENSOR_TYPE_LIGHT:
            stringType = SENSOR_STRING_TYPE_LIGHT;
            mode = SENSOR_FLAG_ON_CHANGE_MODE;
            break;
        default:
            break;
    }

    if (s->stringType == nullptr) s->stringType = stringType ? stringType : "";
    if (s->requiredPermission == nullptr) s->requiredPermission = "";
    if (s->flags == 0) s->flags = mode;
    if (s->maxDelay == 0 && (mode & SENSOR_FLAG_MASK_REPORTING_MODE) ==
                                    SENSOR_FLAG_CONTINUOUS_MODE) {
        s->maxDelay = kDefaultMaxDelayUs;
    }
    if ((mode & SENSOR_FLAG_MASK_REPORTING_MODE) == SENSOR_FLAG_ON_CHANGE_MODE) {
        s->minDelay = 0;
    }
    // No hardware FIFO on this platform.
    s->fifoReservedEventCount = 0;
    s->fifoMaxEventCount = 0;
}

void loadVendorHal() {
    void* handle = dlopen(kVendorHalPath, RTLD_NOW);
    if (handle == nullptr) {
        ALOGE("failed to load %s: %s", kVendorHalPath, dlerror());
        return;
    }
    gVendorModule = static_cast<sensors_module_t*>(dlsym(handle, HAL_MODULE_INFO_SYM_AS_STR));
    if (gVendorModule == nullptr) {
        ALOGE("%s has no %s", kVendorHalPath, HAL_MODULE_INFO_SYM_AS_STR);
        dlclose(handle);
        return;
    }
}

// The stock module initially advertises only proximity. Its poll device
// constructor appends the three Bosch sensors during open().
void cacheSensorList() {
    std::lock_guard<std::mutex> l(gListLock);
    if (!gSensorList.empty()) return;

    sensor_t const* list = nullptr;
    int count = gVendorModule->get_sensors_list(gVendorModule, &list);
    for (int i = 0; i < count && list != nullptr; i++) {
        sensor_t s = list[i];
        fixupSensor(&s);
        gSensorList.push_back(s);
        ALOGI("sensor %d: '%s' type %d handle %d", i, s.name, s.type, s.handle);
    }
}

inline wrapper_device* toWrapper(void* dev) {
    return reinterpret_cast<wrapper_device*>(dev);
}

int wrapper_close(hw_device_t* dev) {
    wrapper_device* w = toWrapper(dev);
    int ret = w->vendor->common.close(&w->vendor->common);
    delete w;
    return ret;
}

int wrapper_activate(sensors_poll_device_t* dev, int handle, int enabled) {
    wrapper_device* w = toWrapper(dev);
    return w->vendor->activate(w->vendor, handle, enabled);
}

int wrapper_setDelay(sensors_poll_device_t* dev, int handle, int64_t ns) {
    wrapper_device* w = toWrapper(dev);
    return w->vendor->setDelay(w->vendor, handle, ns);
}

int wrapper_poll(sensors_poll_device_t* dev, sensors_event_t* data, int count) {
    wrapper_device* w = toWrapper(dev);
    {
        std::lock_guard<std::mutex> l(w->lock);
        int n = 0;
        while (n < count && !w->pendingFlushes.empty()) {
            sensors_event_t* ev = &data[n++];
            memset(ev, 0, sizeof(*ev));
            ev->version = META_DATA_VERSION;
            ev->type = SENSOR_TYPE_META_DATA;
            ev->meta_data.what = META_DATA_FLUSH_COMPLETE;
            ev->meta_data.sensor = w->pendingFlushes.front();
            w->pendingFlushes.pop_front();
        }
        if (n > 0) return n;
    }
    return w->vendor->poll(w->vendor, data, count);
}

int wrapper_batch(sensors_poll_device_1* dev, int handle, int /* flags */, int64_t period_ns,
                  int64_t /* max_report_latency_ns */) {
    wrapper_device* w = toWrapper(dev);
    // Without a FIFO, batching degenerates to setting the sampling period.
    return w->vendor->setDelay(w->vendor, handle, period_ns);
}

int wrapper_flush(sensors_poll_device_1* dev, int handle) {
    wrapper_device* w = toWrapper(dev);
    for (const sensor_t& s : gSensorList) {
        if (s.handle != handle) continue;
        if ((s.flags & SENSOR_FLAG_MASK_REPORTING_MODE) == SENSOR_FLAG_ONE_SHOT_MODE) {
            return -EINVAL;
        }
        std::lock_guard<std::mutex> l(w->lock);
        w->pendingFlushes.push_back(handle);
        return 0;
    }
    return -EINVAL;
}

int open_sensors(const hw_module_t* module, const char* id, hw_device_t** device) {
    std::call_once(gLoadOnce, loadVendorHal);
    if (gVendorModule == nullptr) return -ENODEV;

    hw_device_t* vendorDevice = nullptr;
    int ret = gVendorModule->common.methods->open(&gVendorModule->common, id, &vendorDevice);
    if (ret != 0 || vendorDevice == nullptr) {
        ALOGE("vendor sensors HAL open failed: %d", ret);
        return ret != 0 ? ret : -ENODEV;
    }

    cacheSensorList();
    wrapper_device* w = new wrapper_device();
    memset(&w->device, 0, sizeof(w->device));
    w->vendor = reinterpret_cast<sensors_poll_device_t*>(vendorDevice);

    w->device.common.tag = HARDWARE_DEVICE_TAG;
    w->device.common.version = SENSORS_DEVICE_API_VERSION_1_3;
    w->device.common.module = const_cast<hw_module_t*>(module);
    w->device.common.close = wrapper_close;
    w->device.activate = wrapper_activate;
    w->device.setDelay = wrapper_setDelay;
    w->device.poll = wrapper_poll;
    w->device.batch = wrapper_batch;
    w->device.flush = wrapper_flush;

    *device = &w->device.common;
    return 0;
}

int get_sensors_list(sensors_module_t* /* module */, sensor_t const** list) {
    std::lock_guard<std::mutex> l(gListLock);
    *list = gSensorList.empty() ? nullptr : gSensorList.data();
    return static_cast<int>(gSensorList.size());
}

hw_module_methods_t sensors_module_methods = {
    .open = open_sensors,
};

}  // namespace

extern "C" __attribute__((visibility("default"))) sensors_module_t HAL_MODULE_INFO_SYM = {
    .common = {
        .tag = HARDWARE_MODULE_TAG,
        .module_api_version = SENSORS_MODULE_API_VERSION_0_1,
        .hal_api_version = HARDWARE_HAL_API_VERSION,
        .id = SENSORS_HARDWARE_MODULE_ID,
        .name = "hawaii sensors API 1.3 wrapper",
        .author = "The LineageOS Project",
        .methods = &sensors_module_methods,
        .dso = nullptr,
        .reserved = {0},
    },
    .get_sensors_list = get_sensors_list,
    .set_operation_mode = nullptr,
};
