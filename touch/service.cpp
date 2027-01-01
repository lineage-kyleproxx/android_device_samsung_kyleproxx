/*
 * Copyright (C) 2026 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */
#define LOG_TAG "vendor.lineage.touch@1.0-service.kyleproxx"

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/strings.h>
#include <hidl/HidlTransportSupport.h>
#include <vendor/lineage/touch/1.0/IKeyDisabler.h>

using ::android::OK;
using ::android::sp;
using ::android::base::ReadFileToString;
using ::android::base::Trim;
using ::android::base::WriteStringToFile;
using ::android::hardware::Return;
using ::vendor::lineage::touch::V1_0::IKeyDisabler;

static const char kPath[] = "/sys/class/sec/sec_touchkey/keypad_enable";

/** Turns the menu and back keys below the screen off while Android shows its own. */
struct KeyDisabler : public IKeyDisabler {
    /* true: the keys are off */
    Return<bool> isEnabled() override {
        std::string value;
        return ReadFileToString(kPath, &value) && Trim(value) == "0";
    }

    Return<bool> setEnabled(bool enabled) override {
        if (!WriteStringToFile(enabled ? "0" : "1", kPath)) {
            PLOG(ERROR) << kPath;
            return false;
        }
        return true;
    }
};

int main() {
    android::hardware::configureRpcThreadpool(1, true /* callerWillJoin */);

    /* Always there, even if the file is not: Android waits for what the manifest names. */
    sp<IKeyDisabler> keys = new KeyDisabler;
    if (keys->registerAsService() != OK) {
        LOG(ERROR) << "can't register the service";
        return 1;
    }
    android::hardware::joinRpcThreadpool();
    return 1;
}
