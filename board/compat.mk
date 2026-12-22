# SPDX-License-Identifier: Apache-2.0

# Manifest
DEVICE_MANIFEST_FILE := $(DEVICE_PATH)/manifest.xml
DEVICE_MATRIX_FILE := $(DEVICE_PATH)/compatibility_matrix.xml

# SELinux
BOARD_VENDOR_SEPOLICY_DIRS += $(DEVICE_PATH)/sepolicy

# Shims (see shims/ for what each one restores)
# One "<library>|<shim>" entry per shim: the linker splits entries on ' ' and ':'
TARGET_LD_SHIM_LIBS := \
    /system/vendor/lib/egl/libGLES_hawaii.so|libshim_atomic.so \
    /system/vendor/lib/egl/libGLES_hawaii.so|libshim_icu.so \
    /system/vendor/lib/hw/gralloc.hawaii.so|libshim_atomic.so \
    /system/vendor/lib/hw/hwcomposer.hawaii.so|libshim_atomic.so \
    /system/vendor/lib/libuip.so|libshim_atomic.so \
    /system/vendor/lib/libBrcmOMX_Component.so|libshim_atomic.so \
    /system/vendor/lib/libBrcmOMX_Component.so|libshim_omx.so \
    /system/vendor/lib/hw/camera.hawaii.so|libshim_atomic.so \
    /system/vendor/lib/hw/camera.hawaii.so|libshim_vectorimpl.so \
    /system/vendor/lib/hw/audio.primary.hawaii.so|libshim_vectorimpl.so \
    /system/vendor/lib/libbrcm_ril.so|libshim_ril.so \
    /system/vendor/bin/glgps|libshim_gps.so
