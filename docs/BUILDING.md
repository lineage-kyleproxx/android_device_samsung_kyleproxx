# Building and installing

## Get the source
Install *git-lfs* first and run `git lfs install`: the WebView of LineageOS is stored with it.
```sh
$ mkdir los16 && cd los16
$ repo init -u https://github.com/LineageOS/android -b lineage-16.0 --git-lfs
$ mkdir -p .repo/local_manifests
$ cp <device tree>/docs/kyleproxx.xml .repo/local_manifests/
$ repo sync
```
`kyleproxx.xml` expects the five `lineage-16.0` branches at `Kyleproxx-opensource`. Change `fetch`
in it if they are somewhere else. No patches have to be applied.

## Build
```sh
$ docker build -t los16-build device/samsung/kyleproxx/docker
$ HOME=$PWD/.home device/samsung/kyleproxx/aurora/build.sh --licenses   # once, for Aurora Store
$ device/samsung/kyleproxx/docker/build.sh bacon
```
  - `WITH_AURORA=false` in front of the command leaves Aurora Store out
  - `BUILD_GO=true` builds the variant for little memory

Without the container: `source build/envsetup.sh && lunch lineage_kyleproxx-userdebug && make bacon`.

To build only what this port changed, which finds most mistakes early:
```sh
$ mmm hardware/broadcom/hawaii hardware/broadcom/hawaii-gles device/samsung/kyleproxx
$ make selinux_policy
$ make bootimage
```

## Check the sizes before installing
```sh
$ ls -l out/target/product/kyleproxx/{boot,recovery}.img
```
Both partitions have **8,388,608 bytes**. Don't install an image that is larger.

## Install
1. Make a backup of `EFS` in TWRP and copy it to a computer. It holds the IMEI.
2. Install the zip with TWRP. It has the kernel and the `dhd.ko` that belongs to it.
3. For the first start, wipe data and cache: it keeps problems of an update apart from problems of
   the port.

To go back, install the zip of `lineage-15.1` and wipe data again.

To try only another `boot.img`, also replace `/system/vendor/lib/modules/dhd.ko` with the one from
the same build, or Wi-Fi won't start.
