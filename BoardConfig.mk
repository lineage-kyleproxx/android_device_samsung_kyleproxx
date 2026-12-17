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

# Inherit from the proprietary version
-include vendor/samsung/kyleproxx/BoardConfigVendor.mk

BOARD_VENDOR := samsung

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

# Assert
TARGET_OTA_ASSERT_DEVICE := kyleprods,kylepro,kyleproxx,S7582,S7580,GT-S7582,GT-S7580,hawaii

# Kernel
BOARD_KERNEL_BASE := 0x82000000
BOARD_KERNEL_PAGESIZE := 4096
BOARD_KERNEL_IMAGE_NAME := zImage
BOARD_KERNEL_CMDLINE := androidboot.selinux=permissive
BOARD_MKBOOTIMG_ARGS := --kernel_offset 0x00008000 --ramdisk_offset 0x01000000 --tags_offset 0x00000100
TARGET_KERNEL_SOURCE := kernel/samsung/kyleproxx
TARGET_KERNEL_ARCH := arm
TARGET_KERNEL_HEADER_ARCH := arm
ifeq ($(BUILD_TWRP),true)
    TARGET_KERNEL_CONFIG := bcm21664_hawaii_ss_kyleproxx_rev00_recovery_defconfig
else
    TARGET_KERNEL_CONFIG := bcm21664_hawaii_ss_kyleprods_rev00_lineage_defconfig
endif

# Partitions
BOARD_BOOTIMAGE_PARTITION_SIZE := 8388608
BOARD_RECOVERYIMAGE_PARTITION_SIZE := 16777216 
BOARD_SYSTEMIMAGE_PARTITION_SIZE := 1200283648
BOARD_SYSTEMIMAGE_JOURNAL_SIZE := 0
# Real size is 2382364672, minus 16384 for the encryption footer
BOARD_USERDATAIMAGE_PARTITION_SIZE := 2382348288
BOARD_CACHEIMAGE_PARTITION_SIZE := 209715200
BOARD_CACHEIMAGE_FILE_SYSTEM_TYPE := ext4
BOARD_FLASH_BLOCK_SIZE := 131072
TARGET_USERIMAGES_USE_EXT4 := true
TARGET_USERIMAGES_USE_F2FS := true
# No vendor partition: Pie installs vendor files to /system/vendor

# Filesystem
BOARD_ROOT_EXTRA_FOLDERS := efs

# Audio
USE_XML_AUDIO_POLICY_CONF := 1

# Bluetooth
BOARD_HAVE_BLUETOOTH := true
BOARD_HAVE_BLUETOOTH_BCM := true
BOARD_BLUETOOTH_BDROID_BUILDCFG_INCLUDE_DIR := $(DEVICE_PATH)/bluetooth
BOARD_CUSTOM_BT_CONFIG := $(DEVICE_PATH)/bluetooth/libbt_vndcfg.txt

# Camera (legacy HAL1 module, camera.hawaii)
TARGET_HAS_LEGACY_CAMERA_HAL1 := true

# Charger
BOARD_CHARGER_ENABLE_SUSPEND := true
BOARD_CHARGER_SHOW_PERCENTAGE := true

# Display
TARGET_SCREEN_HEIGHT := 800
TARGET_SCREEN_WIDTH := 480
TARGET_USES_ION := true
# Broadcom's EGL only renders correctly to the native visual it reports (BGRA)
BOARD_EGL_WORKAROUND_BUG_10194508 := true
TARGET_RUNNING_WITHOUT_SYNC_FRAMEWORK := true
TARGET_FORCE_HWC_FOR_VIRTUAL_DISPLAYS := true
TARGET_RECOVERY_PIXEL_FORMAT := BGRA_8888

# Framework ABI compatibility for the KitKat-era blobs
# - Parcel must keep its old size: libbrcm_ril/libsecril-client allocate it
TARGET_DISABLE_ASHMEM_TRACKING := true
# - Broadcom OMX components: YUYV reporting, no operating-rate/priority
TARGET_USES_BRCM_HAWAII_OMX := true

# Lights
TARGET_PROVIDES_LIBLIGHT := true

# Legacy USB gadget (no FunctionFS in this kernel)
TARGET_USES_LEGACY_ADB_INTERFACE := true

# Linker
TARGET_NEEDS_PLATFORM_TEXT_RELOCATIONS := true

# Manifest
DEVICE_MANIFEST_FILE := $(DEVICE_PATH)/manifest.xml
DEVICE_MATRIX_FILE := $(DEVICE_PATH)/compatibility_matrix.xml
DEVICE_FRAMEWORK_MANIFEST_FILE := system/libhidl/vintfdata/manifest_healthd_exclude.xml

# Malloc: use the low-memory allocator config (768 MB RAM)
MALLOC_SVELTE := true

# Dexpreopt
ifeq ($(HOST_OS),linux)
  ifneq ($(TARGET_BUILD_VARIANT),eng)
    WITH_DEXPREOPT ?= true
    WITH_DEXPREOPT_BOOT_IMG_AND_SYSTEM_SERVER_ONLY ?= true
  endif
endif

# Recovery
ifeq ($(BUILD_TWRP),true)
    TARGET_RECOVERY_FSTAB := $(DEVICE_PATH)/rootdir/twrp.fstab.hawaii_ss_kyleprods
else
    TARGET_RECOVERY_FSTAB := $(DEVICE_PATH)/rootdir/fstab.hawaii_ss_kyleprods
endif
TARGET_RECOVERY_DENSITY := hdpi
BOARD_HAS_NO_MISC_PARTITION := true
BOARD_HAS_NO_SELECT_BUTTON := true
BOARD_SUPPRESS_EMMC_WIPE := true

# RIL: Samsung libril (HIDL) in front of the stock libbrcm_ril.so.
# The Samsung libril only switches modem-specific CDMA signal handling on
# BOARD_MODEM_TYPE; xmm6262 is the closest match for this GSM/WCDMA modem.
BOARD_PROVIDES_LIBRIL := true
BOARD_MODEM_TYPE := xmm6262
# Samsung's libril needs its vendor request/unsol IDs in ril.h; this header
# includes the stock one and adds them (see ril/include/telephony/ril.h)
TARGET_SPECIFIC_HEADER_PATH := $(DEVICE_PATH)/ril/include

# SELinux
BOARD_SEPOLICY_DIRS += $(DEVICE_PATH)/sepolicy

# Shims (see shims/ for what each one restores)
# One "<library>|<shim>" entry per shim: the linker splits entries on ' ' and ':'
TARGET_LD_SHIM_LIBS := \
    /system/vendor/lib/egl/libGLES_hawaii.so|libshim_atomic.so \
    /system/vendor/lib/egl/libGLES_hawaii.so|libshim_icu.so \
    /system/vendor/lib/hw/gralloc.hawaii.so|libshim_atomic.so \
    /system/vendor/lib/hw/hwcomposer.hawaii.so|libshim_atomic.so \
    /system/vendor/lib/libuip.so|libshim_atomic.so \
    /system/vendor/lib/libBrcmOMX_Component.so|libshim_atomic.so \
    /system/vendor/lib/libBrcmOMX_Component.so|libshim_omx.so \
    /system/vendor/lib/hw/camera.hawaii.so|libshim_atomic.so \
    /system/vendor/lib/hw/camera.hawaii.so|libshim_vectorimpl.so \
    /system/vendor/lib/hw/audio.primary.hawaii.so|libshim_vectorimpl.so \
    /system/vendor/lib/libbrcm_ril.so|libshim_ril.so \
    /system/vendor/bin/glgps|libshim_gps.so

# Wi-Fi (BCM4330, bcmdhd built as a module)
BOARD_HAVE_SAMSUNG_WIFI := true
BOARD_WLAN_DEVICE := bcmdhd
BOARD_WLAN_DEVICE_REV := bcm4330_b1
WPA_SUPPLICANT_VERSION := VER_0_8_X
WPA_SUPPLICANT_USE_HIDL := true
BOARD_WPA_SUPPLICANT_DRIVER := NL80211
BOARD_WPA_SUPPLICANT_PRIVATE_LIB := lib_driver_cmd_$(BOARD_WLAN_DEVICE)
BOARD_HOSTAPD_DRIVER := NL80211
BOARD_HOSTAPD_PRIVATE_LIB := lib_driver_cmd_$(BOARD_WLAN_DEVICE)
WIFI_BAND := 802_11_ABG
WIFI_DRIVER_MODULE_PATH := "/system/vendor/lib/modules/dhd.ko"
WIFI_DRIVER_MODULE_NAME := "dhd"
WIFI_DRIVER_MODULE_ARG := "firmware_path=/system/vendor/etc/wifi/bcmdhd_sta.bin nvram_path=/system/vendor/etc/wifi/nvram_net.txt"
WIFI_DRIVER_MODULE_AP_ARG := "firmware_path=/system/vendor/etc/wifi/bcmdhd_apsta.bin nvram_path=/system/vendor/etc/wifi/nvram_net.txt"
WIFI_DRIVER_FW_PATH_PARAM := "/sys/module/dhd/parameters/firmware_path"
WIFI_DRIVER_FW_PATH_STA := "/system/vendor/etc/wifi/bcmdhd_sta.bin"
WIFI_DRIVER_FW_PATH_AP := "/system/vendor/etc/wifi/bcmdhd_apsta.bin"
WIFI_DRIVER_FW_PATH_P2P := "/system/vendor/etc/wifi/bcmdhd_p2p.bin"

# TWRP (build with BUILD_TWRP=true)
ifeq ($(BUILD_TWRP),true)
DEVICE_RESOLUTION := 480x800
TW_THEME := portrait_mdpi
TW_MAX_BRIGHTNESS := 255
TW_BRIGHTNESS_PATH := /sys/class/backlight/panel/brightness
TW_CUSTOM_BATTERY_PATH := /sys/class/power_supply/battery
TW_INTERNAL_STORAGE_PATH := /data/media
TW_INTERNAL_STORAGE_MOUNT_POINT := sdcard
TW_EXTERNAL_STORAGE_PATH := /external_sd
TW_EXTERNAL_STORAGE_MOUNT_POINT := external_sd
TW_DEFAULT_EXTERNAL_STORAGE := true
TW_NO_REBOOT_BOOTLOADER := true
TW_HAS_DOWNLOAD_MODE := true
TW_INCLUDE_CRYPTO := true
TW_NO_CPU_TEMP := true
RECOVERY_SDCARD_ON_DATA := true
RECOVERY_GRAPHICS_USE_LINELENGTH := true
endif
