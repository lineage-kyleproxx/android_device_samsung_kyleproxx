#!/bin/bash
#
# Copyright (C) 2026 The LineageOS Project
#
# SPDX-License-Identifier: Apache-2.0
#
# Applies the kyleproxx patches on top of a LineageOS 16.0 tree.
# Safe to run again: already applied patches are skipped.

set -e

PATCHES_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
TOP="${ANDROID_BUILD_TOP:-$(cd "$PATCHES_DIR/../../../.." && pwd)}"

PROJECTS="
system/core
frameworks/native
frameworks/av
vendor/lineage
kernel/samsung/kyleproxx
"

for project in $PROJECTS; do
    [ -d "$PATCHES_DIR/$project" ] || continue
    if [ ! -d "$TOP/$project" ]; then
        echo "!! $project is missing in $TOP"
        exit 1
    fi
    for patch in "$PATCHES_DIR/$project"/*.patch; do
        # git mailinfo unfolds wrapped headers and strips the [PATCH] prefix
        subject="$(git mailinfo /dev/null /dev/null < "$patch" | sed -n 's/^Subject: //p')"
        if git -C "$TOP/$project" log --format=%s -n 200 | grep -qxF "$subject"; then
            echo "-- $project: already applied: $subject"
            continue
        fi
        echo "++ $project: $subject"
        git -C "$TOP/$project" am -3 -q "$patch" || {
            echo "!! failed to apply $(basename "$patch") to $project"
            git -C "$TOP/$project" am --abort || true
            exit 1
        }
    done
done

echo "All kyleproxx patches applied."
