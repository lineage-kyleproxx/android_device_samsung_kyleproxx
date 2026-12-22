# SPDX-License-Identifier: Apache-2.0
# Power (early suspend: power.hawaii writes on/mem to /sys/power/state)
PRODUCT_PACKAGES += \
    android.hardware.power@1.0-impl \
    android.hardware.power@1.0-service \
    power.hawaii

# Sensors
PRODUCT_PACKAGES += \
    android.hardware.sensors@1.0-impl \
    android.hardware.sensors@1.0-service \
    sensors.hawaii_wrapper

PRODUCT_PROPERTY_OVERRIDES += \
    ro.hardware.sensors=hawaii_wrapper

# Vibrator (timed_output)
PRODUCT_PACKAGES += \
    android.hardware.vibrator@1.0-impl \
    vibrator.default

# Shims
PRODUCT_PACKAGES += \
    libshim_atomic \
    libshim_gps \
    libshim_icu \
    libshim_omx \
    libshim_ril \
    libshim_vectorimpl
