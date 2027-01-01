# What to test on the phone

In this order, as later points need the earlier ones. The phone starts with SELinux permissive.

## Logs
```sh
$ adb wait-for-device; adb logcat -b all > logcat.txt      # from the first second
$ adb shell dmesg > dmesg.txt
$ adb shell lshal > lshal.txt                              # which HALs are there
$ adb shell ls -l /data/tombstones
```
If it restarts before adb is there: start TWRP right afterwards and copy `/proc/last_kmsg`.

## List

| # | Test | Good sign | Look here if not |
|---|---|---|---|
| 1 | Start until the animation | Animation visible | `logcat -s SurfaceFlinger hawaii.hwcomposer hawaii.gralloc libhgl libuip-v3d` |
| 2 | Setup appears | `sys.boot_completed` is 1 | `Waited one second for` in logcat names a HAL that is in `manifest.xml` but not running |
| 3 | adb | `adb shell` works | `getprop sys.usb.ffs.aio_compat` has to be 1 |
| 4 | Turn the screen off and on ten times | Picture at once, no stutter | `dmesg` for `nt35510`, `ist30xx` |
| 5 | Battery level, charging, charging while off | Right values | `dumpsys battery` |
| 6 | Wi-Fi: connect, restart, connect again | Same MAC address each time | `dmesg` for `dhd`, `logcat -s wpa_supplicant` |
| 7 | Wi-Fi hotspot, USB tethering | Other device has internet | `logcat -s hostapd` |
| 8 | Bluetooth: switch on, pair, play music | Finds devices | `logcat -s bt_vendor bt_hwcfg` |
| 9 | Internal storage and SD card, photos in Gallery | Files readable | `dmesg` for `sdcardfs` |
| 10 | Sounds, headset, recording | | `logcat -s audio_hw_hawaii` |
| 11 | Camera: both, photo, flash, video | Video plays afterwards | `logcat -s CameraService hawaii.camera` |
| 12 | Video in the browser | `OMX.hawaii.video.h264.decoder` in logcat | `logcat -s OMXMaster ACodec h264dec vcehw` |
| 13 | SIM, call, SMS, mobile data | | `logcat -b radio` |
| 14 | GPS outdoors | Position after some minutes | `logcat -s gps_hawaii` |
| 15 | Rotation, compass, proximity in a call | | `logcat -s hawaii.sensors`, `dumpsys sensorservice` |
| 16 | Lineage navigation bar on | Keys below the screen are off | `logcat -s vendor.lineage.touch@1.0-service.kyleproxx` |
| 17 | `free -h` | About 384 MB of swap, and a part of it used later | `dmesg` for `zram` |

## If it stops without an error
Something waits. After a minute, while it hangs:
```sh
$ adb root
$ adb shell 'for p in surfaceflinger system_server bootanimation; do debuggerd -b $(pidof $p); done' > stacks.txt
$ adb shell dumpsys SurfaceFlinger > sf.txt
$ adb shell dmesg > dmesg.txt
```

## If the picture is wrong
These help to find the part at fault, without a new build:
```sh
$ adb shell service call SurfaceFlinger 1008 i32 1          # no overlays: hwcomposer
$ adb shell setprop debug.hwui.renderer opengl              # then adb shell stop; start
```
Android 9 draws apps with Skia through OpenGL ES (`skiagl`), 8.1 did it directly. If the second
command helps, the driver stumbles over something only Skia does.

## Before SELinux enforces
```sh
$ adb shell dmesg | grep 'avc: denied'
```
after all tests above. Add rules for what is listed, then revert the kernel commit
*Start with SELinux permissive*.
