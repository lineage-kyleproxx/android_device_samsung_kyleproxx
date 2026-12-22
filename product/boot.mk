# SPDX-License-Identifier: Apache-2.0
# First-stage init discovers /fstab.$hardware before /system exists.
PRODUCT_COPY_FILES += \
    device/samsung/kyleproxx/rootdir/fstab.hawaii_ss_kyleprods:$(TARGET_COPY_OUT_RAMDISK)/fstab.hawaii_ss_kyleprods \
    device/samsung/kyleproxx/rootdir/fstab.hawaii_ss_kyleprods:$(TARGET_COPY_OUT_ROOT)/fstab.hawaii_ss_kyleprods \
    device/samsung/kyleproxx/rootdir/init.hawaii_ss_kyleprods.rc:$(TARGET_COPY_OUT_ROOT)/init.hawaii_ss_kyleprods.rc \
    device/samsung/kyleproxx/rootdir/init.bcm2166x.usb.rc:$(TARGET_COPY_OUT_ROOT)/init.bcm2166x.usb.rc \
    device/samsung/kyleproxx/rootdir/init.log.rc:$(TARGET_COPY_OUT_ROOT)/init.log.rc \
    device/samsung/kyleproxx/rootdir/ueventd.hawaii_ss_kyleprods.rc:$(TARGET_COPY_OUT_ROOT)/ueventd.hawaii_ss_kyleprods.rc

# Charger
PRODUCT_PACKAGES += \
    charger_res_images

# Filesystem tools
PRODUCT_PACKAGES += \
    e2fsck \
    fsck.f2fs \
    mkfs.f2fs

# Health: vendor service (default) + healthd (backup), the Android 10
# default for upgrading devices
PRODUCT_PACKAGES += \
    android.hardware.health@2.0-service

# Keymaster (software)
PRODUCT_PACKAGES += \
    android.hardware.keymaster@3.0-impl \
    android.hardware.keymaster@3.0-service

# USB
PRODUCT_PACKAGES += \
    com.android.future.usb.accessory
