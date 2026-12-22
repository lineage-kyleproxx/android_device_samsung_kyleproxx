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

# full_base_telephony.mk would overwrite the Go handheld feature set.
$(call inherit-product, $(SRC_TARGET_DIR)/product/aosp_base.mk)
$(call inherit-product, $(SRC_TARGET_DIR)/product/telephony.mk)
PRODUCT_PROPERTY_OVERRIDES += keyguard.no_require_sim=true
$(call inherit-product, vendor/lineage/config/common_mini_phone.mk)
$(call inherit-product, device/samsung/kyleproxx/device.mk)

PRODUCT_NAME := lineage_kyleproxx
PRODUCT_DEVICE := kyleproxx
PRODUCT_BRAND := samsung
PRODUCT_MANUFACTURER := samsung
PRODUCT_MODEL := GT-S7580
PRODUCT_CHARACTERISTICS := phone

# Keep the original hardware identity for the legacy HALs.
PRODUCT_BUILD_PROP_OVERRIDES += PRODUCT_NAME=kyleproxx TARGET_DEVICE=kyleprods
