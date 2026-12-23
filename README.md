# LineageOS 17.1 for Samsung Galaxy Trend Plus GT-S7580

Experimental Android 10 Go bring-up for the single-SIM GT-S7580 (kyleproxx).
The board and some recoveries use the name kyleprods. Dual-SIM variants are
outside the scope of this target. The Android image still needs a complete
build and hardware testing. SELinux is permissive during bring-up.

## Build in a dedicated checkout

The framework patches change the 32-bit ARM Parcel layout to match the
Broadcom binaries. Keep this checkout and its build outputs separate from
other products and from LineageOS 16.0. Configure your Git identity before
applying the patches.

```sh
repo init -u https://github.com/LineageOS/android.git -b lineage-17.1
curl --create-dirs -fL https://raw.githubusercontent.com/lineage-kyleproxx/android_device_samsung_kyleproxx/lineage-17.1/local_manifest.xml -o .repo/local_manifests/kyleproxx.xml
repo sync -c -j4
bash device/samsung/kyleproxx/patches/apply.sh --check
bash device/samsung/kyleproxx/patches/apply.sh
source build/envsetup.sh
lunch lineage_kyleproxx-userdebug
mka bacon
```

The check tests all projects before any patch is applied. Already applied
patches are skipped. A failed check means the checkout is missing a project,
has local changes or has diverged from the reviewed sources. Inspect the
reported project before continuing. Kernel changes are on the kernel branch.

## Port layout

* BoardConfig.mk selects ARMv7 Cortex-A9, 32-bit Binder and the board files
  under board/. The boot ramdisk contains the first-stage fstab. Android
  mounts the ext4 system image on the original partition layout. Vendor
  files live under system/vendor and APEX packages are flattened.
* device.mk assembles the product fragments. product/go.mk inherits the
  Android 10 Go defaults for low RAM, ART, hardware features and networking.
  The 3.4 kernel lacks PSI. The fstab requests 256 MiB of zram swap.
* The vendor makefiles use the LineageOS 17.1 extraction tools with the
  existing proprietary files. The camera, radio and other legacy HALs
  retain device-specific adapters.
* patches/ contains patches grouped by upstream project. The platform changes
  cover legacy ELF text relocations, Parcel, EGL and composition, OMX,
  Samsung RIL, USB gadgets and Soong flags. App and Bluetooth changes
  cover wired FM, Jelly video links, Recorder and USB settings.

## First hardware checks

Confirm boot.img fits 8 MiB and the expanded system image fits 1,200,283,648
bytes. Back up the current system, data and EFS before testing. Keep a
known-working recovery and restore image available. Check first-stage mounts,
ADB and system_server before testing individual peripherals.

```sh
adb shell getprop sys.boot_completed
adb shell getprop ro.build.version.sdk
adb shell getprop ro.config.low_ram
adb shell cat /proc/swaps
adb shell lshal
adb logcat -b all -d > kyleproxx-q.log
```

Expect boot completion 1, SDK 29, low RAM true and an active zram device.
Check display wake, calls and mobile data, storage, media capture and playback,
Wi-Fi, Bluetooth, FM with wired headphones, sensors, GPS and USB on the phone.
Results on Android 9 do not establish Android 10 compatibility.

## Experimental OpenGL mode on Android 10

The frameworks/base and external/skia patches are a partial port of Pie's
BakedOpRenderer framebuffer clear logic. The default is still skiagl.
Selecting opengl enables direct GLES clears and up to one opaque, solid,
pixel-aligned background covering at least half the window per frame.
The mode shares Q's EGL context, display lists, layers and WebView integration.
Text, images and complex operations still use SkiaGL. This does not restore
Pie's FrameBuilder. Extra GL flushes may make some workloads slower.

Build both patches together with the normal patch script. On a userdebug
build, test in a freshly started Settings process before changing any boot
defaults. The property also affects other newly started HWUI processes.

```sh
adb shell setprop debug.hwui.renderer opengl
adb shell am force-stop com.android.settings
adb shell am start -W -a android.settings.SETTINGS
adb shell dumpsys gfxinfo com.android.settings reset
```

Look for "HWUI OpenGL hybrid pipeline" in logcat for the new process.
The message confirms mode selection. Individual operations can fall back.
Scroll through Settings repeatedly, check for missing backgrounds, stale
pixels, incorrect clips and flicker, then collect frame statistics.

```sh
adb shell dumpsys gfxinfo com.android.settings framestats > opengl.txt
adb shell setprop debug.hwui.renderer skiagl
adb shell am force-stop com.android.settings
adb shell am start -W -a android.settings.SETTINGS
adb shell dumpsys gfxinfo com.android.settings reset
```

Repeat the same gestures and save the comparison using
`adb shell dumpsys gfxinfo com.android.settings framestats > skiagl.txt`.
Reboot to return all processes to the build default.
