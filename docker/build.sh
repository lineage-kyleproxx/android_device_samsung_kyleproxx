#!/bin/bash
# build.sh <make arguments>: runs make for kyleproxx in a container with the tools of that time.
# Start it in the top folder of the source. Once before that:
#   docker build -t los16-build device/samsung/kyleproxx/docker
[ -f build/envsetup.sh ] || { echo "start this in the top folder of the source"; exit 1; }
mkdir -p "$HOME/.ccache" .home
exec docker run --rm -v "$PWD:/src" -v "$HOME/.ccache:/ccache" \
    -v /etc/passwd:/etc/passwd:ro -v /etc/group:/etc/group:ro \
    -e USER="$(id -un)" -e HOME=/src/.home -e USE_CCACHE=1 -e CCACHE_DIR=/ccache \
    -e BUILD_GO -e WITH_AURORA -e AURORA_VERSION \
    -u "$(id -u):$(id -g)" -w /src los16-build bash -c 'export LC_ALL=C
        source build/envsetup.sh >/dev/null && lunch lineage_kyleproxx-userdebug >/dev/null &&
        make -j"$(nproc)" "$@"' _ "$@"
