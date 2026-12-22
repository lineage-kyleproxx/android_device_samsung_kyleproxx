# SPDX-License-Identifier: Apache-2.0
# Bluetooth
PRODUCT_PACKAGES += \
    android.hardware.bluetooth@1.0-impl \
    android.hardware.bluetooth@1.0-service \
    libbt-vendor

# GNSS (gps.hawaii + glgps)
PRODUCT_PACKAGES += \
    android.hardware.gnss@1.0-impl \
    android.hardware.gnss@1.0-service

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
PRODUCT_PACKAGES += FMRadio

# Wired FM bring-up on eng and userdebug builds only.
PRODUCT_PACKAGES_DEBUG += kyle-fm-listen tinymix
