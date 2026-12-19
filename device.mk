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

LOCAL_PATH := device/samsung/kyleproxx

# Proprietary files
$(call inherit-product, vendor/samsung/kyleproxx/kyleproxx-vendor.mk)

# Shipped with Android 4.2.2: non-Treble, no /vendor partition
PRODUCT_SHIPPING_API_LEVEL := 17

# Soong namespace (shims/, sensors/)
PRODUCT_SOONG_NAMESPACES += $(LOCAL_PATH)

# Overlays
DEVICE_PACKAGE_OVERLAYS += $(LOCAL_PATH)/overlay

# Screen
PRODUCT_AAPT_CONFIG := normal
PRODUCT_AAPT_PREF_CONFIG := hdpi
TARGET_SCREEN_HEIGHT := 800
TARGET_SCREEN_WIDTH := 480

# Memory: 768 MB RAM
$(call inherit-product, frameworks/native/build/phone-hdpi-512-dalvik-heap.mk)

PRODUCT_PROPERTY_OVERRIDES += \
    ro.config.low_ram=true \
    ro.config.max_starting_bg=4 \
    ro.sys.fw.bg_apps_limit=12 \
    dalvik.vm.madvise-random=true \
    dalvik.vm.dex2oat-threads=2 \
    dalvik.vm.image-dex2oat-threads=2 \
    ro.sys.fw.dex2oat_thread_count=2

# Ramdisk
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/rootdir/fstab.hawaii_ss_kyleprods:$(TARGET_COPY_OUT_ROOT)/fstab.hawaii_ss_kyleprods \
    $(LOCAL_PATH)/rootdir/init.hawaii_ss_kyleprods.rc:$(TARGET_COPY_OUT_ROOT)/init.hawaii_ss_kyleprods.rc \
    $(LOCAL_PATH)/rootdir/init.bcm2166x.usb.rc:$(TARGET_COPY_OUT_ROOT)/init.bcm2166x.usb.rc \
    $(LOCAL_PATH)/rootdir/init.log.rc:$(TARGET_COPY_OUT_ROOT)/init.log.rc \
    $(LOCAL_PATH)/rootdir/ueventd.hawaii_ss_kyleprods.rc:$(TARGET_COPY_OUT_ROOT)/ueventd.hawaii_ss_kyleprods.rc

# Audio
PRODUCT_PACKAGES += \
    android.hardware.audio@2.0-impl \
    audio.primary.kyleproxx \
    android.hardware.audio.effect@2.0-impl \
    audio.a2dp.default \
    audio.r_submix.default \
    audio.usb.default

# The KitKat USB HAL puts dump in Pie's get_microphones slot.
# Select Pie's USB HAL before libhardware tries audio.usb.hawaii.
PRODUCT_PROPERTY_OVERRIDES += ro.hardware.audio.usb=default

PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/a2dp_audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/a2dp_audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/audio_policy_volumes.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio_policy_volumes.xml \
    frameworks/av/services/audiopolicy/config/default_volume_tables.xml:$(TARGET_COPY_OUT_VENDOR)/etc/default_volume_tables.xml \
    frameworks/av/services/audiopolicy/config/r_submix_audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/r_submix_audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/usb_audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/usb_audio_policy_configuration.xml

# Bluetooth
PRODUCT_PACKAGES += \
    android.hardware.bluetooth@1.0-impl \
    android.hardware.bluetooth@1.0-service \
    libbt-vendor

# Camera (HAL1 camera.hawaii through the legacy provider)
PRODUCT_PACKAGES += \
    android.hardware.camera.provider@2.4-impl \
    camera.device@1.0-impl \
    camera.hawaii_wrapper \
    libion \
    Snap

PRODUCT_PROPERTY_OVERRIDES += \
    camera2.portability.force_api=1 \
    ro.hardware.camera=hawaii_wrapper \
    ro.hardware.audio.primary=kyleproxx

# Charger
PRODUCT_PACKAGES += \
    charger_res_images

# DRM
PRODUCT_PACKAGES += \
    android.hardware.drm@1.0-impl \
    android.hardware.drm@1.0-service

# Filesystem tools
PRODUCT_PACKAGES += \
    e2fsck \
    fsck.f2fs \
    mkfs.f2fs

# GNSS (gps.hawaii + glgps)
PRODUCT_PACKAGES += \
    android.hardware.gnss@1.0-impl \
    android.hardware.gnss@1.0-service

# Graphics (HWC1 hwcomposer.hawaii through hwc2on1adapter).
# The allocator and composer are passthrough: gralloc.hawaii only allocates in a process
# where the VideoCore driver has set up its memory allocator (SurfaceFlinger),
# as on KitKat; in standalone services allocation failed and the composer could not
# import SurfaceFlinger's buffers (presentOrValidate NoResources/BadParameter).
PRODUCT_PACKAGES += \
    android.hardware.graphics.allocator@2.0-impl \
    android.hardware.graphics.composer@2.1-impl \
    android.hardware.graphics.mapper@2.0-impl \
    android.hardware.renderscript@1.0-impl

PRODUCT_PROPERTY_OVERRIDES += \
    ro.opengles.version=131072 \
    debug.hwui.renderer=opengl \
    ro.sf.disable_hwc_overlays=1 \
    debug.hwui.use_buffer_age=false \
    ro.zygote.disable_gl_preload=true \
    ro.egl.destroy_after_detach=true

# Health: vendor service (default) + healthd (backup), the Android 9
# default for upgrading devices
PRODUCT_PACKAGES += \
    android.hardware.health@2.0-service

# Keymaster (software)
PRODUCT_PACKAGES += \
    android.hardware.keymaster@3.0-impl \
    android.hardware.keymaster@3.0-service

# Lights
PRODUCT_PACKAGES += \
    android.hardware.light@2.0-impl \
    lights.hawaii

# Media
PRODUCT_PACKAGES += \
    libstagefrighthw

PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/configs/media_codecs.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_audio.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_google_audio.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_telephony.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_google_telephony.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_video_le.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_google_video_le.xml

PRODUCT_PROPERTY_OVERRIDES += \
    media.stagefright.legacyencoder=true \
    media.stagefright.less-secure=true

# Extra syscalls needed by the Broadcom OMX components in mediacodec
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/seccomp_policy/mediacodec.policy:$(TARGET_COPY_OUT_VENDOR)/etc/seccomp_policy/mediacodec.policy

# Memtrack
PRODUCT_PACKAGES += \
    android.hardware.memtrack@1.0-impl \
    android.hardware.memtrack@1.0-service \
    memtrack.hawaii

# Permissions
PRODUCT_COPY_FILES += \
    frameworks/native/data/etc/handheld_core_hardware.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/handheld_core_hardware.xml \
    frameworks/native/data/etc/android.hardware.bluetooth_le.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.bluetooth_le.xml \
    frameworks/native/data/etc/android.hardware.camera.flash-autofocus.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.flash-autofocus.xml \
    frameworks/native/data/etc/android.hardware.camera.front.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.camera.front.xml \
    frameworks/native/data/etc/android.hardware.location.gps.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.location.gps.xml \
    frameworks/native/data/etc/android.hardware.sensor.accelerometer.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.accelerometer.xml \
    frameworks/native/data/etc/android.hardware.sensor.compass.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.compass.xml \
    frameworks/native/data/etc/android.hardware.sensor.proximity.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.sensor.proximity.xml \
    frameworks/native/data/etc/android.hardware.telephony.gsm.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.telephony.gsm.xml \
    frameworks/native/data/etc/android.hardware.touchscreen.multitouch.distinct.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.touchscreen.multitouch.distinct.xml \
    frameworks/native/data/etc/android.hardware.usb.accessory.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.usb.accessory.xml \
    frameworks/native/data/etc/android.hardware.wifi.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.wifi.xml \
    frameworks/native/data/etc/android.hardware.wifi.direct.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.hardware.wifi.direct.xml \
    frameworks/native/data/etc/android.software.sip.voip.xml:$(TARGET_COPY_OUT_VENDOR)/etc/permissions/android.software.sip.voip.xml

# Power (early suspend: power.hawaii writes on/mem to /sys/power/state)
PRODUCT_PACKAGES += \
    android.hardware.power@1.0-impl \
    android.hardware.power@1.0-service \
    power.hawaii

# Radio (Samsung libril + stock libbrcm_ril.so)
PRODUCT_PACKAGES += \
    libbrcm_ril_wrapper \
    libril \
    librilutils \
    rild

PRODUCT_PROPERTY_OVERRIDES += \
    rild.libpath=/system/vendor/lib/libbrcm_ril_wrapper.so \
    vendor.rild.libpath=/system/vendor/lib/libbrcm_ril_wrapper.so \
    ro.ril.telephony.mqanelements=6 \
    ro.telephony.default_network=0 \
    ro.telephony.call_ring.multiple=false \
    persist.radio.multisim.config=none \
    ro.multisim.simslotcount=1 \
    mobiledata.interfaces=rmnet0 \
    ro.ril.hsxpa=1 \
    ro.ril.gprsclass=10

# Sensors
PRODUCT_PACKAGES += \
    android.hardware.sensors@1.0-impl \
    android.hardware.sensors@1.0-service \
    sensors.hawaii_wrapper

PRODUCT_PROPERTY_OVERRIDES += \
    ro.hardware.sensors=hawaii_wrapper

# Shims
PRODUCT_PACKAGES += \
    libshim_atomic \
    libshim_gps \
    libshim_icu \
    libshim_omx \
    libshim_ril \
    libshim_vectorimpl

# USB
PRODUCT_PACKAGES += \
    com.android.future.usb.accessory

# Vibrator (timed_output)
PRODUCT_PACKAGES += \
    android.hardware.vibrator@1.0-impl \
    vibrator.default

# Wi-Fi
PRODUCT_PACKAGES += \
    android.hardware.wifi@1.0-service \
    hostapd \
    libwpa_client \
    macloader \
    wificond \
    wifiloader \
    wpa_supplicant \
    wpa_supplicant.conf

PRODUCT_PROPERTY_OVERRIDES += \
    wifi.interface=wlan0

$(call inherit-product-if-exists, hardware/broadcom/wlan/bcmdhd/config/config-bcm.mk)

# Misc
PRODUCT_PROPERTY_OVERRIDES += \
    ro.ksm.default=1 \
    ro.sf.lcd_density=240 \
    ro.config.nocheckin=1 \
    ro.com.google.locationfeatures=1 \
    ro.com.google.networklocation=1

PRODUCT_PACKAGES += FMRadio

# Wired FM bring-up on eng and userdebug builds only.
PRODUCT_PACKAGES_DEBUG += kyle-fm-listen tinymix
