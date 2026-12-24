#!/bin/bash
# SPDX-License-Identifier: Apache-2.0
# A dedicated LineageOS 17.1 checkout is required (32-bit Parcel ABI).
set -euo pipefail
patches=$(cd "$(dirname "$0")" && pwd)
top=${ANDROID_BUILD_TOP:-$(cd "$patches/../../../.." && pwd)}
declare -a pending=()
# Check every project before changing anything. Test actual content, not subjects.
projects=(art bionic external/skia frameworks/av frameworks/base frameworks/native hardware/samsung
          packages/apps/{Bluetooth,FMRadio,Jelly,Recorder,Settings}
          system/bt system/core vendor/lineage)
series=()
for project in "${projects[@]}"; do
    series+=("$project/0001-kyleproxx-q.patch")
done
# Independent follow-up patches also apply to already patched trees.
series+=(frameworks/native/0002-hawaii-framebuffer.patch)
series+=(packages/apps/Jelly/0002-build-video-activity.patch)
for rel in "${series[@]}"; do
    project=${rel%/*}
    file="$patches/$rel"
    [[ -f "$file" ]] || { echo "Missing patch for $project" >&2; exit 1; }
    src=$top/$project
    [[ -d "$src" ]] || { echo "Missing project $project" >&2; exit 1; }
    if (cd "$src" && git apply --no-index --reverse --check "$file" 2>/dev/null); then
        echo "Already applied: $rel"
        continue
    fi
    (cd "$src" && git apply --no-index --check "$file")
    if [[ -e "$src/.git" ]]; then
        git -C "$src" diff --cached --quiet || { echo "Staged changes in $project" >&2; exit 1; }
    fi
    pending+=("$rel")
done
[[ ${1:-} != --check ]] || exit 0
for rel in "${pending[@]}"; do
    src=$top/${rel%/*}
    echo "Applying $rel"
    if [[ -e "$src/.git" ]]; then
        git -C "$src" am -q "$patches/$rel"
    else
        (cd "$src" && git apply --no-index "$patches/$rel")
    fi
done
