# Inherit from the proprietary version
-include vendor/samsung/kyleproxx/BoardConfigVendor.mk

# Platform
TARGET_ARCH                                 := arm
TARGET_NO_BOOTLOADER                        := true
TARGET_BOARD_PLATFORM                       := hawaii
TARGET_CPU_ABI                              := armeabi-v7a
TARGET_CPU_ABI2                             := armeabi
TARGET_ARCH_VARIANT                         := armv7-a-neon
TARGET_CPU_VARIANT                          := cortex-a9
ARCH_ARM_HAVE_ARMV7A                        := true
ARCH_ARM_HAVE_VFP                           := true
ARCH_ARM_HAVE_NEON                          := true
TARGET_BOOTLOADER_BOARD_NAME                := hawaii
# Version 8 of the binder protocol, as in the kernel
TARGET_USES_64_BIT_BINDER                   := true

# Assert
TARGET_OTA_ASSERT_DEVICE                    := kyleprods,kylepro,S7582,S7580,GT-S7582,GT-S7580,hawaii

# Kernel
BOARD_MKBOOTIMG_ARGS                        := --kernel_offset 0x00008000 --ramdisk_offset 0x01000000 --tags_offset 0x00000100
BOARD_KERNEL_BASE                           := 0x82000000
BOARD_KERNEL_PAGESIZE                       := 4096
BOARD_KERNEL_IMAGE_NAME                     := zImage
BOARD_RAMDISK_OFFSET                        := 0x01000000
ifeq ($(BUILD_TWRP),true)
    TARGET_KERNEL_CONFIG                    := bcm21664_hawaii_ss_kyleproxx_rev00_recovery_defconfig
else
    TARGET_KERNEL_CONFIG                    := bcm21664_hawaii_ss_kyleprods_rev00_lineage_defconfig
endif
TARGET_KERNEL_SOURCE                        := kernel/samsung/kyleproxx

# Kernel toolchain
KERNEL_TOOLCHAIN                            := $(abspath prebuilts/gcc/linux-x86/arm/arm-eabi-4.7/bin)
KERNEL_TOOLCHAIN_PREFIX                     := arm-eabi-

# Prepare the apps in the build, so that the phone doesn't have to do it
WITH_DEXPREOPT_BOOT_IMG_AND_SYSTEM_SERVER_ONLY := false

# Releasetools
TARGET_RELEASETOOLS_EXTENSIONS              := device/samsung/kyleproxx/releasetools

# Partition size
BOARD_BOOTIMAGE_PARTITION_SIZE              := 8388608
# //Fake Values to workaround build
BOARD_RECOVERYIMAGE_PARTITION_SIZE          := 10279424
# //
# The recovery is larger since 8.1, gzip does not make it small enough
LZMA_RAMDISK_TARGETS                        := recovery
# Put the images into the package as they were built: releasetools would compress the
# recovery with gzip again, and that one does not fit
BOARD_CUSTOM_BOOTIMG                        := true
BOARD_SYSTEMIMAGE_PARTITION_SIZE            := 1200283648
BOARD_SYSTEMIMAGE_JOURNAL_SIZE              := 0
# Actual size is 2382364672
# Reduced by 16384 to fix device encryption.
BOARD_USERDATAIMAGE_PARTITION_SIZE          := 2382348288
BOARD_CACHEIMAGE_PARTITION_SIZE             := 209715200
BOARD_CACHEIMAGE_FILE_SYSTEM_TYPE           := ext4
BOARD_FLASH_BLOCK_SIZE                      := 262144

# Bluetooth
BOARD_HAVE_BLUETOOTH                        := true
BOARD_HAVE_BLUETOOTH_BCM                    := true
BOARD_BLUETOOTH_BDROID_BUILDCFG_INCLUDE_DIR := device/samsung/kyleproxx/bluetooth
BOARD_CUSTOM_BT_CONFIG                      := device/samsung/kyleproxx/bluetooth/libbt_vndcfg.txt

# Connectivity - Wi-Fi
BOARD_HAVE_SAMSUNG_WIFI                     := true
BOARD_WLAN_DEVICE                           := bcmdhd
BOARD_WPA_SUPPLICANT_DRIVER                 := NL80211
WPA_SUPPLICANT_VERSION                      := VER_0_8_X
BOARD_WPA_SUPPLICANT_PRIVATE_LIB            := lib_driver_cmd_$(BOARD_WLAN_DEVICE)
BOARD_HOSTAPD_DRIVER                        := NL80211
BOARD_HOSTAPD_PRIVATE_LIB                   := lib_driver_cmd_$(BOARD_WLAN_DEVICE)
WIFI_DRIVER_FW_PATH_PARAM                   := "/sys/module/dhd/parameters/firmware_path"
WIFI_DRIVER_FW_PATH_STA                     := "/vendor/etc/wifi/bcmdhd_sta.bin"
WIFI_DRIVER_FW_PATH_AP                      := "/vendor/etc/wifi/bcmdhd_apsta.bin"
WIFI_DRIVER_FW_PATH_P2P                     := "/vendor/etc/wifi/bcmdhd_p2p.bin"
WIFI_DRIVER_MODULE_PATH                     := "/vendor/lib/modules/dhd.ko"
WIFI_DRIVER_MODULE_NAME                     := "dhd"
WIFI_DRIVER_MODULE_ARG                      := "firmware_path=/vendor/etc/wifi/bcmdhd_sta.bin nvram_path=/vendor/etc/wifi/nvram_net.txt"
WIFI_BAND                                   := 802_11_ABG
TARGET_FS_CONFIG_GEN                        := device/samsung/kyleproxx/config.fs

# LightHAL
TARGET_PROVIDES_LIBLIGHT                    := true

# Resolution
TARGET_SCREEN_HEIGHT                        := 800
TARGET_SCREEN_WIDTH                         := 480

# Hardware rendering
TARGET_RUNNING_WITHOUT_SYNC_FRAMEWORK       := true
TARGET_FORCE_HWC_FOR_VIRTUAL_DISPLAYS       := true

# Charger
BOARD_CHARGER_ENABLE_SUSPEND                := true

# RIL
SIM_COUNT                                   := 2

# Camera
TARGET_HAS_LEGACY_CAMERA_HAL1               := true

# Recovery
# Compile with BUILD_TWRP=true when build TWRP recovery
ifeq ($(BUILD_TWRP),true)
    TARGET_RECOVERY_FSTAB                   := device/samsung/kyleproxx/rootdir/twrp.fstab.hawaii_ss_kyleprods
else
    TARGET_RECOVERY_FSTAB                   := device/samsung/kyleproxx/rootdir/fstab.hawaii_ss_kyleprods
endif
TARGET_USE_CUSTOM_LUN_FILE_PATH             := /sys/class/android_usb/android0/f_mass_storage/lun/file
TARGET_USERIMAGES_USE_EXT4                  := true
TARGET_USERIMAGES_USE_F2FS                  := true
TARGET_RECOVERY_PIXEL_FORMAT                := BGRA_8888
BOARD_HAS_NO_MISC_PARTITION                 := true
BOARD_RECOVERY_HANDLES_MOUNT                := true
BOARD_USES_MMCUTILS                         := true
BOARD_USE_USB_MASS_STORAGE_SWITCH           := true
BOARD_SUPPRESS_EMMC_WIPE                    := true
TARGET_RECOVERY_DENSITY                     := hdpi

# TWRP
DEVICE_RESOLUTION                           := 480x800
TW_MAX_BRIGHTNESS                           := 255
TW_CUSTOM_BATTERY_PATH                      := /sys/class/power_supply/battery
TW_BRIGHTNESS_PATH                          := /sys/class/backlight/panel/brightness
RECOVERY_SDCARD_ON_DATA                     := true
TW_NO_REBOOT_BOOTLOADER                     := true
TW_INCLUDE_CRYPTO                           := true
RECOVERY_GRAPHICS_USE_LINELENGTH            := true
TW_INTERNAL_STORAGE_PATH                    := /data/media
TW_INTERNAL_STORAGE_MOUNT_POINT             := sdcard
TW_EXTERNAL_STORAGE_PATH                    := /external_sd
TW_EXTERNAL_STORAGE_MOUNT_POINT             := external_sd
TW_DEFAULT_EXTERNAL_STORAGE                 := true
TW_EXCLUDE_SUPERSU                          := true
TW_NO_CPU_TEMP                              := true
BOARD_HAS_NO_REAL_SDCARD                    := true
HAVE_SELINUX                                := true

# LineageHW
BOARD_HARDWARE_CLASS                        := hardware/samsung/lineagehw/ device/samsung/kyleproxx/lineagehw/

# HIDL
DEVICE_MANIFEST_FILE                        := device/samsung/kyleproxx/manifest.xml

# SELinux
BOARD_SEPOLICY_DIRS += \
    device/samsung/kyleproxx/sepolicy
