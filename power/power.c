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
 * Power HAL for the hawaii 3.4 kernel, which still uses Android early suspend.
 *
 * On that kernel, writing "mem" to /sys/power/state requests early suspend
 * (panel off through FB_EARLYSUSPEND, touch off, CPU capped) and "on" ends it.
 * Pie's libsuspend only ever writes "mem", so after the first screen-off the
 * panel stayed blank and the system stayed capped. PowerManagerService calls
 * setInteractive(true) after it has stopped autosuspend when the screen turns
 * on, and setInteractive(false) before it starts autosuspend when it turns
 * off, so writing the matching state here restores the KitKat behaviour.
 */

#define LOG_TAG "PowerHAL"

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

#include <hardware/hardware.h>
#include <hardware/power.h>
#include <log/log.h>

#define SYS_POWER_STATE "/sys/power/state"

static void write_power_state(const char *state) {
    int fd = open(SYS_POWER_STATE, O_WRONLY | O_CLOEXEC);
    if (fd < 0) {
        ALOGE("open %s: %s", SYS_POWER_STATE, strerror(errno));
        return;
    }
    ssize_t len = (ssize_t)strlen(state);
    if (TEMP_FAILURE_RETRY(write(fd, state, len)) != len) {
        ALOGE("write '%s' to %s: %s", state, SYS_POWER_STATE, strerror(errno));
    }
    close(fd);
}

static void power_init(struct power_module *module __unused) {
}

static void power_set_interactive(struct power_module *module __unused, int on) {
    write_power_state(on ? "on" : "mem");
}

static void power_hint(struct power_module *module __unused, power_hint_t hint __unused,
                       void *data __unused) {
}

static struct hw_module_methods_t power_module_methods = {
    .open = NULL,
};

struct power_module HAL_MODULE_INFO_SYM = {
    .common = {
        .tag = HARDWARE_MODULE_TAG,
        .module_api_version = POWER_MODULE_API_VERSION_0_2,
        .hal_api_version = HARDWARE_HAL_API_VERSION,
        .id = POWER_HARDWARE_MODULE_ID,
        .name = "hawaii power HAL (early suspend)",
        .author = "The LineageOS Project",
        .methods = &power_module_methods,
    },
    .init = power_init,
    .setInteractive = power_set_interactive,
    .powerHint = power_hint,
};
