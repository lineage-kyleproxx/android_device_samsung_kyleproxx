# SPDX-License-Identifier: Apache-2.0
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

# Keep Q SkiaGL as the default. See README for the experimental opengl mode.
PRODUCT_PROPERTY_OVERRIDES += \
    ro.opengles.version=131072 \
    debug.hwui.renderer=skiagl \
    ro.sf.disable_hwc_overlays=1 \
    debug.hwui.use_buffer_age=false \
    ro.zygote.disable_gl_preload=true \
    ro.egl.destroy_after_detach=true

# Lights
PRODUCT_PACKAGES += \
    android.hardware.light@2.0-impl \
    lights.hawaii

# Memtrack
PRODUCT_PACKAGES += \
    android.hardware.memtrack@1.0-impl \
    android.hardware.memtrack@1.0-service \
    memtrack.hawaii
