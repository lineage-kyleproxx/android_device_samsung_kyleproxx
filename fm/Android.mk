# SPDX-License-Identifier: Apache-2.0
LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_MODULE := kyle-fm-interface
LOCAL_SRC_FILES := src/org/lineageos/kylefm/IKyleFm.aidl
LOCAL_AIDL_INCLUDES := $(LOCAL_PATH)/src
include $(BUILD_STATIC_JAVA_LIBRARY)

# Include the mixer test on debugging builds only.
include $(CLEAR_VARS)
LOCAL_MODULE := kyle-fm-listen
LOCAL_MODULE_CLASS := EXECUTABLES
LOCAL_MODULE_TAGS := optional
LOCAL_SRC_FILES := listen.sh
include $(BUILD_PREBUILT)
