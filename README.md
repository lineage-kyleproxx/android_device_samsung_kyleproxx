# LineageOS 16.0 device tree for Samsung Galaxy Trend Plus / S Duos 2 (kyleproxx)

GT-S7580 (kylepro) and GT-S7582 (kyleprods). Android 9, non-Treble, 32-bit binder.

| | |
|---|---|
| SoC | Broadcom BCM21664T "Hawaii" (Kona), 2x Cortex-A9 @ 1.2 GHz |
| RAM | 768 MB |
| GPU | Broadcom VideoCore IV |
| Display | 480x800 NT35510 (TFT), 240 dpi |
| Storage | 4 GB eMMC |
| Connectivity | BCM4330 (Wi-Fi, Bluetooth, FM), HSPA+, GPS |
| Sensors | BMC150 (accelerometer + compass), GP2AP002 (proximity) |
| PMU | BCM59054 |
| Touch | IST3032 |
| Shipped | Android 4.2.2 |

See [LineageOS FM Radio](fm/README.md) for headset playback and tuner diagnostics.

## Repositories

All trees live in https://github.com/lineage-kyleproxx (branch `lineage-16.0`);
see `local_manifest.xml`. The kernel is the BroadcomOreo 3.4.113 kernel
(`lineage-15.1`) plus one commit (seccomp, vndbinder, tmpfs xattrs, dtc build
fix); `apply.sh` skips that patch when the kernel already has it.

Framework patches needed on top of lineage-16.0 (in `patches/`):

| Project | Patch | Needed for |
|---|---|---|
| system/core | legacy f_adb interface | adb: the kernel has no FunctionFS |
| frameworks/native | disable ashmem tracking | libbrcm_ril allocates `Parcel` with the KitKat size |
| frameworks/native | EGL BGRA workaround (bug 10194508) | VideoCore EGL renders only to its native visual |
| frameworks/av | Broadcom Hawaii OMX | HW video codecs (YUYV reporting, no operating-rate) |
| vendor/lineage | soong switches | turns the three items above on from BoardConfig |

Everything else from the BroadcomOreo lineage-15.1 forks is either already
upstream, replaced by a shim in `shims/`, or not needed on Pie.

## Build

```
repo init -u https://github.com/LineageOS/android.git -b lineage-16.0
curl -o .repo/local_manifests/kyleproxx.xml --create-dirs \
  https://raw.githubusercontent.com/lineage-kyleproxx/android_device_samsung_kyleproxx/lineage-16.0/local_manifest.xml
repo sync -c -j4
bash device/samsung/kyleproxx/patches/apply.sh
source build/envsetup.sh
breakfast kyleproxx
brunch kyleproxx
```

TWRP: `BUILD_TWRP=true` selects the recovery defconfig and TWRP fstab.

## Notes

- SELinux is permissive (`androidboot.selinux=permissive`); the policy in
  `sepolicy/` compiles and passes the Pie neverallow checks.
- `sensors.hawaii_wrapper` presents the KitKat sensors HAL as API 1.3.
- RIL: AOSP rild + Samsung libril (`hardware/samsung`) + stock
  `libbrcm_ril.so` from GT-S7580 (single SIM).
