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

# GT-S7580 shipped on API 17. Keep the pre-Treble vendor layout.
PRODUCT_SHIPPING_API_LEVEL := 17
PRODUCT_SOONG_NAMESPACES += device/samsung/kyleproxx
DEVICE_PACKAGE_OVERLAYS += device/samsung/kyleproxx/overlay
PRODUCT_AAPT_CONFIG := normal
PRODUCT_AAPT_PREF_CONFIG := hdpi
PRODUCT_PROPERTY_OVERRIDES += ro.sf.lcd_density=240

$(call inherit-product, device/samsung/kyleproxx/product/go.mk)
$(call inherit-product, device/samsung/kyleproxx/product/boot.mk)
$(call inherit-product, device/samsung/kyleproxx/product/media.mk)
$(call inherit-product, device/samsung/kyleproxx/product/display.mk)
$(call inherit-product, device/samsung/kyleproxx/product/connectivity.mk)
$(call inherit-product, device/samsung/kyleproxx/product/hardware.mk)
$(call inherit-product, device/samsung/kyleproxx/product/features.mk)
$(call inherit-product, vendor/samsung/kyleproxx/kyleproxx-vendor.mk)
