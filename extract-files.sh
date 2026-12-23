#!/bin/bash
#
# Copyright (C) 2016 The CyanogenMod Project
# Copyright (C) 2017-2026 The LineageOS Project
#
# SPDX-License-Identifier: Apache-2.0
#

set -e

DEVICE=kyleproxx
VENDOR=samsung

# Load extract_utils and do some sanity checks
MY_DIR="${BASH_SOURCE%/*}"
if [[ ! -d "$MY_DIR" ]]; then MY_DIR="$PWD"; fi

LINEAGE_ROOT="${LINEAGE_ROOT:-$MY_DIR/../../..}"

HELPER="$LINEAGE_ROOT"/vendor/lineage/build/tools/extract_utils.sh
if [ ! -f "$HELPER" ]; then
    echo "Unable to find helper script at $HELPER"
    exit 1
fi
. "$HELPER"

# Default to sanitizing the vendor folder before extraction
CLEAN_VENDOR=true

while [ "$1" != "" ]; do
    case $1 in
        -n | --no-cleanup )     CLEAN_VENDOR=false
                                ;;
        -s | --section )        shift
                                SECTION=$1
                                CLEAN_VENDOR=false
                                ;;
        * )                     SRC=$1
                                ;;
    esac
    shift
done

if [ -z "$SRC" ]; then
    SRC=adb
fi

# Initialize the helper
setup_vendor "$DEVICE" "$VENDOR" "$LINEAGE_ROOT" false "$CLEAN_VENDOR"

extract "$MY_DIR"/proprietary-files.txt "$SRC" "$SECTION"

# Android Q exposes ICU through libandroidicu in the runtime APEX.
GLES="$LINEAGE_ROOT/vendor/$VENDOR/$DEVICE/proprietary/vendor/lib/egl/libGLES_hawaii.so"
if [ -f "$GLES" ]; then
    python3 "$MY_DIR/shims/fix-gles-icu.py" "$GLES"
fi

# The KitKat OMX registry discovers libOMX.* filenames with scandir().
OMX_CORE="$LINEAGE_ROOT/vendor/$VENDOR/$DEVICE/proprietary/vendor/lib/libBrcmOMX_Core.so"
if [ -f "$OMX_CORE" ]; then
    python3 "$MY_DIR/libstagefrighthw/fix-omx-path.py" "$OMX_CORE"
fi

# glgps: keep its state under /data/gps and find its certificate in /vendor
GLCONFIG="$LINEAGE_ROOT"/vendor/"$VENDOR"/"$DEVICE"/proprietary/vendor/etc/gps/glconfig.xml
sed -i \
    -e 's|acNvStoDir="/data/"|acNvStoDir="/data/gps/"|' \
    -e 's|acLtoDir="/data/"|acLtoDir="/data/gps/"|' \
    -e 's|ctrlPipe="/data/glgpsctrl"|ctrlPipe="/data/gps/glgpsctrl"|' \
    -e 's|gpslogdPipePath="/data/system/.gpslogd.pipe"|gpslogdPipePath="/data/gps/.gpslogd.pipe"|' \
    -e 's|tlsCertPath="/system/bin/gps.cer"|tlsCertPath="/system/vendor/etc/gps/gps.cer"|' \
    "$GLCONFIG"

"$MY_DIR"/setup-makefiles.sh
