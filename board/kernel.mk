# SPDX-License-Identifier: Apache-2.0

# Kernel
BOARD_KERNEL_BASE := 0x82000000
BOARD_KERNEL_PAGESIZE := 4096
BOARD_KERNEL_IMAGE_NAME := zImage
BOARD_KERNEL_CMDLINE := androidboot.selinux=permissive
BOARD_MKBOOTIMG_ARGS := --kernel_offset 0x00008000 --ramdisk_offset 0x01000000 --tags_offset 0x00000100
TARGET_KERNEL_CLANG_COMPILE := false
TARGET_KERNEL_SOURCE := kernel/samsung/kyleproxx
TARGET_KERNEL_ARCH := arm
TARGET_KERNEL_HEADER_ARCH := arm
ifeq ($(BUILD_TWRP),true)
    TARGET_KERNEL_CONFIG := bcm21664_hawaii_ss_kyleproxx_rev00_recovery_defconfig
else
    TARGET_KERNEL_CONFIG := bcm21664_hawaii_ss_kyleprods_rev00_lineage_defconfig
endif
