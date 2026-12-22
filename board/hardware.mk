# SPDX-License-Identifier: Apache-2.0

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
TARGET_USES_ION := true
# Broadcom's EGL only renders correctly to the native visual it reports (BGRA)
BOARD_EGL_WORKAROUND_BUG_10194508 := true
TARGET_RUNNING_WITHOUT_SYNC_FRAMEWORK := true
TARGET_FORCE_HWC_FOR_VIRTUAL_DISPLAYS := true
TARGET_RECOVERY_PIXEL_FORMAT := BGRA_8888

# Framework ABI compatibility for the KitKat-era blobs
# - Broadcom OMX components: YUYV reporting, no operating-rate/priority
TARGET_USES_BRCM_HAWAII_OMX := true

# Lights
TARGET_PROVIDES_LIBLIGHT := true

# RIL: Samsung libril (HIDL) in front of the stock libbrcm_ril.so.
# The Samsung libril only switches modem-specific CDMA signal handling on
# BOARD_MODEM_TYPE; xmm6262 is the closest match for this GSM/WCDMA modem.
BOARD_PROVIDES_LIBRIL := true
BOARD_MODEM_TYPE := xmm6262
# Samsung's libril needs its vendor request/unsol IDs in ril.h; this header
# includes the stock one and adds them (see ril/include/telephony/ril.h)
TARGET_SPECIFIC_HEADER_PATH := $(DEVICE_PATH)/ril/include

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
