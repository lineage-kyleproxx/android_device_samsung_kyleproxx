# SPDX-License-Identifier: Apache-2.0
# Audio
PRODUCT_PACKAGES += \
    android.hardware.audio@2.0-impl \
    audio.primary.kyleproxx \
    android.hardware.audio.effect@2.0-impl \
    audio.a2dp.default \
    audio.r_submix.default \
    audio.usb.default

# The KitKat USB HAL puts dump in the platform's get_microphones slot.
# Select the platform's USB HAL before libhardware tries audio.usb.hawaii.
PRODUCT_PROPERTY_OVERRIDES += ro.hardware.audio.usb=default ro.hardware.audio.primary=kyleproxx

PRODUCT_COPY_FILES += \
    device/samsung/kyleproxx/configs/audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/a2dp_audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/a2dp_audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/audio_policy_volumes.xml:$(TARGET_COPY_OUT_VENDOR)/etc/audio_policy_volumes.xml \
    frameworks/av/services/audiopolicy/config/default_volume_tables.xml:$(TARGET_COPY_OUT_VENDOR)/etc/default_volume_tables.xml \
    frameworks/av/services/audiopolicy/config/r_submix_audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/r_submix_audio_policy_configuration.xml \
    frameworks/av/services/audiopolicy/config/usb_audio_policy_configuration.xml:$(TARGET_COPY_OUT_VENDOR)/etc/usb_audio_policy_configuration.xml

# Keep HAL1 through the passthrough provider in Android 10's standalone cameraserver.
# TARGET_HAS_LEGACY_CAMERA_HAL1 would move the service to mediaserver
# and conflict with platform camera service ownership.
PRODUCT_PACKAGES += \
    android.hardware.camera.provider@2.4-impl \
    camera.device@1.0-impl \
    camera.hawaii_wrapper \
    libion \
    Snap

# The mini phone profile omits Recorder.
PRODUCT_PACKAGES += Recorder

PRODUCT_PROPERTY_OVERRIDES += \
    camera2.portability.force_api=1 \
    ro.hardware.camera=hawaii_wrapper

# DRM
PRODUCT_PACKAGES += \
    android.hardware.drm@1.0-impl \
    android.hardware.drm@1.0-service

# Media
PRODUCT_PACKAGES += \
    libstagefrighthw

PRODUCT_COPY_FILES += \
    device/samsung/kyleproxx/configs/media_codecs.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_audio.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_google_audio.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_telephony.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_google_telephony.xml \
    frameworks/av/media/libstagefright/data/media_codecs_google_video_le.xml:$(TARGET_COPY_OUT_VENDOR)/etc/media_codecs_google_video_le.xml

PRODUCT_PROPERTY_OVERRIDES += \
    media.stagefright.legacyencoder=true \
    media.stagefright.less-secure=true

# Extra syscalls needed by the Broadcom OMX components in mediacodec
PRODUCT_COPY_FILES += \
    device/samsung/kyleproxx/seccomp_policy/mediacodec.policy:$(TARGET_COPY_OUT_VENDOR)/etc/seccomp_policy/mediacodec.policy
