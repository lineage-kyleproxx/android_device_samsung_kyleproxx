#
# Copyright (C) 2026 The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#
LOCAL_PATH := $(call my-dir)

# Turns the menu and back keys below the screen off while Android shows its own
include $(CLEAR_VARS)
LOCAL_MODULE := vendor.lineage.touch@1.0-service.kyleproxx
LOCAL_INIT_RC := vendor.lineage.touch@1.0-service.kyleproxx.rc
LOCAL_PROPRIETARY_MODULE := true
LOCAL_MODULE_RELATIVE_PATH := hw
LOCAL_MODULE_TAGS := optional
LOCAL_SRC_FILES := service.cpp
LOCAL_CFLAGS := -Wall -Wextra -Werror
LOCAL_SHARED_LIBRARIES := libbase libhidlbase libhidltransport libutils vendor.lineage.touch@1.0
include $(BUILD_EXECUTABLE)
