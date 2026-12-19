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
bionic
system/core
system/bt
frameworks/native
frameworks/av
hardware/samsung
packages/apps/Bluetooth
packages/apps/FMRadio
packages/apps/Settings
packages/apps/Jelly
packages/apps/Recorder
vendor/lineage
kernel/samsung/kyleproxx
"

for project in $PROJECTS; do
    [ -d "$PATCHES_DIR/$project" ] || continue
    if [ ! -d "$TOP/$project" ]; then
        echo "!! $project is missing in $TOP"
        exit 1
    fi
    if git -C "$TOP/$project" rev-parse --git-dir > /dev/null 2>&1; then
        use_git=true
    else
        # e.g. .repo was deleted: the project is plain files, use patch(1)
        use_git=false
        echo "-- $project: not a git repository, using patch -p1"
    fi
    for patch in "$PATCHES_DIR/$project"/*.patch; do
        # git mailinfo unfolds wrapped headers and strips the [PATCH] prefix
        subject="$(git mailinfo /dev/null /dev/null < "$patch" | sed -n 's/^Subject: //p')"
        if $use_git; then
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
        else
            if patch -d "$TOP/$project" -p1 -R --dry-run -f -s < "$patch" > /dev/null 2>&1; then
                echo "-- $project: already applied: $subject"
                continue
            fi
            echo "++ $project: $subject"
            patch -d "$TOP/$project" -p1 -N -f -s --no-backup-if-mismatch < "$patch" || {
                echo "!! failed to apply $(basename "$patch") to $project"
                exit 1
            }
        fi
    done
done

echo "All kyleproxx patches applied."
