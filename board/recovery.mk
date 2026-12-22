# SPDX-License-Identifier: Apache-2.0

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
