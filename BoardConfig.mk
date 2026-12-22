#
# Copyright (C) 2019-2026 The LineageOS Project
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#      http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#

DEVICE_PATH := device/samsung/kyleproxx
BOARD_VENDOR := samsung
include vendor/samsung/kyleproxx/BoardConfigVendor.mk

# Platform
TARGET_BOARD_PLATFORM := hawaii
TARGET_BOOTLOADER_BOARD_NAME := hawaii
TARGET_NO_BOOTLOADER := true
TARGET_NO_RADIOIMAGE := true

# Architecture
TARGET_ARCH := arm
TARGET_ARCH_VARIANT := armv7-a-neon
TARGET_CPU_ABI := armeabi-v7a
TARGET_CPU_ABI2 := armeabi
TARGET_CPU_VARIANT := cortex-a9
TARGET_CPU_SMP := true

# Binder: the 3.4 kernel only speaks the 32-bit binder protocol (version 7)
TARGET_USES_64_BIT_BINDER := false

# Some GT-S7580 recoveries identify the shared board as kyleprods.
TARGET_OTA_ASSERT_DEVICE := kylepro,kyleproxx,kyleprods,S7580,GT-S7580
TARGET_SUPPORTS_32_BIT_APPS := true
TARGET_SUPPORTS_64_BIT_APPS := false
TARGET_SCREEN_WIDTH := 480
TARGET_SCREEN_HEIGHT := 800

include $(DEVICE_PATH)/board/kernel.mk
include $(DEVICE_PATH)/board/storage.mk
include $(DEVICE_PATH)/board/hardware.mk
include $(DEVICE_PATH)/board/compat.mk
include $(DEVICE_PATH)/board/recovery.mk

# Limit preoptimization on the 1.12 GiB system partition.
MALLOC_SVELTE := true
WITH_DEXPREOPT_BOOT_IMG_AND_SYSTEM_SERVER_ONLY := true
