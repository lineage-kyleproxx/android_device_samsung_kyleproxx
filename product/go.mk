# SPDX-License-Identifier: Apache-2.0
# Q supplies the low_ram property, Go feature XML, in-process networking,
# ART profiles and reduced Java debug information as one product.
$(call inherit-product, $(SRC_TARGET_DIR)/product/go_defaults.mk)

PRODUCT_PROPERTY_OVERRIDES += \
    ro.config.max_starting_bg=4 \
    ro.sys.fw.bg_apps_limit=12 \
    dalvik.vm.dex2oat-threads=2 \
    dalvik.vm.image-dex2oat-threads=2 \
    ro.sys.fw.dex2oat_thread_count=2 \
    ro.lmk.use_psi=false \
    ro.ksm.default=1
