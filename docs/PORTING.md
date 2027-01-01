# From LineageOS 15.1 to 16.0 (Android 8.1 to 9)

What changed in each of the five repositories since `lineage-15.1`, and why. The short hashes are
commits on `lineage-16.0`; their messages say a little more.

**State:** everything below is checked against the source of Android 9 as far as that works without
a phone (see [How it was checked](#how-it-was-checked)). No complete build has been made, and
nothing has started on a phone yet.

## At a glance

| Repository | Changes | Would `lineage-15.1` have built? |
|---|---|---|
| `android_device_samsung_kyleproxx` | 16 commits and these documents | No: product not found, overlay, SELinux policy |
| `android_kernel_samsung_kyleproxx` | 16 commits, 12 of them from `lineage-20.0` | Yes, but with problems at run time |
| `android_hardware_broadcom_hawaii` | 2 fixes, tests | No: video decoder |
| `android_hardware_broadcom_hawaii-gles` | 2 commits from `lineage-20.0`, tests | No: clash over `bool` |
| `android_vendor_samsung_kyleproxx` | 1 file removed | Yes |

## Device tree

### Needed for the build
| Commit | Change | Reason |
|---|---|---|
| `53a4b52` | `AndroidProducts.mk`; `lineage.mk` is now `lineage_kyleproxx.mk` | `lunch` only finds products that are listed there |
| `1b1de7a` | Removed `config_dozeAfterScreenOff` from the overlay | The setting is gone; an overlay of something missing stops the build |
| `f16df3b` | SELinux policy | `dac_override` is forbidden for almost every program, and the camera rule is part of Android now. Types of files in `/data` need `core_data_file_type` |
| `008eadf` | The path of the kernel compiler is relative | `ANDROID_BUILD_TOP` is not set in every step |
| `133e16a` | `make_f2fs`, `TrebuchetQuickStep` instead of the old names; no `make_ext4fs` | Renamed or removed in Android 9 |
| `ffb41ff` | Namespace in the Telephony overlay | It was misspelled, and newer XML parsers refuse it |

### Needed for the start
| Commit | Change | Reason |
|---|---|---|
| `e37da7a` | `health@2.0-service` instead of `health@1.0-impl` and `libhealthd.hawaii` | `system_server` asks for version 2.0 and does not start without it |
| `127312c` | `configstore@1.1` in the manifest | SurfaceFlinger reads there that the phone has no sync framework. Without the entry it asks once and may be too early |
| `046e38e` | fstab: `max_comp_streams`, no `length=` for `/data` | `zramstreams` is unknown now. The negative length was taken for the size when formatting f2fs; Android leaves room for the encryption footer by itself |

### Removed
Aurora Store, with its build script: 15.1 built it from its latest source as a system app.

### Needed for a function
| Commit | Change | Reason |
|---|---|---|
| `aaac6d6` | Bluetooth HAL as a service | The chip is switched on through `rfkill`, which needs `CAP_NET_ADMIN`. The Bluetooth app no longer has it |
| `0045258` | Wi-Fi: new arguments for `wpa_supplicant`, folders in `/data/vendor/wifi`, `hostapd` in the manifest, no more `config.fs` | See below |
| `f2c640f` | `sys.usb.ffs.aio_compat=1`, for the recovery too | `adbd` uses asynchronous I/O, which FunctionFS of this kernel lacks |
| `48edfa7` | A small HAL (`touch/`) for the keys below the screen | LineageOS 16.0 dropped the Java classes of the device |
| `520d48b` | `BOARD_CUSTOM_BOOTIMG` | The packaging scripts would compress the recovery with gzip again, and it would not fit |

**About Wi-Fi:** in 8.1 the service got its capabilities from its file (`config.fs`). In 9, `init`
hands them out and limits the program to exactly those. As the file also asked for `DAC_OVERRIDE`,
the kernel would have refused to start it. That capability was there for the MAC address in
`/efs/wifi`, so the Wi-Fi service now owns that folder instead.

### Found on the phone
- Wi-Fi switched itself off again: `Failed to open wlan fw path param: Permission denied`. 15.1 gave
  the Wi-Fi service `DAC_OVERRIDE` in `config.fs`, which was removed for Android 9 (see above), and
  that right went with it. Now `init` gives `firmware_path` of `dhd.ko` to user `wifi` once the
  driver is loaded, and the service needs no such right.

## Kernel

Taken from `lineage-20.0` with the original authors (`git cherry-pick -x`):

| Commit | Change | Why Android 9 profits |
|---|---|---|
| `2b8c4052` | `PTRACE_GETREGSET` on ARM | `crash_dump` reads registers only this way: without it, native crashes have no backtrace |
| `54843d57` | Look up a gateway in the route's own table | Otherwise Wi-Fi can connect without a default route |
| `d34e3b45` | No endless loop when removing a memory cgroup | Restarts could hang |
| `d39c673b` | Cache flush page by page | Avoids random crashes in code compiled by ART |
| `2eb1aea7`, `ae9aace5` | `getrandom()` | Used by the C library when it exists |
| `2018692d` | `MemAvailable` | Apps were told that no memory is left |
| `d896e596`, `3516c3c6` | SELinux classes of netlink sockets | The policy of Android 9 names them |
| `93b9863d`, `07a0b510` | Fixes for `kthread_worker` and `af_unix` | Memory errors, lost socket options |
| `78641714` | `INET_DIAG_DESTROY` | `netd` closes connections of a lost network |

New:

| Commit | Change | Reason |
|---|---|---|
| `43d93e16` | `LBDAF`, `TMPFS_XATTR` | `mke2fs` sets `huge_file`; such a filesystem can't be mounted writable without `LBDAF` |
| `80d2975c` | `androidboot.selinux=permissive` | For the first tests. The bootloader drops the command line of `boot.img`, so it is in the kernel. Revert it to enforce the policy |
| `083f8540` | `yylloc` in dtc | Links with GCC 10 and newer |

`LBDAF` changes structures, so **`dhd.ko` has to come from the same build as the kernel**.

Left out on purpose: the binder for Android 13, `memfd_create()` (nothing in 9 needs it) and
turning off real time groups (9 has no cpu cgroups without a budget).

## Hardware support and OpenGL ES

- `hawaii` `73dac7d`: `handlePortSettingsChange()` got the color format as a new argument. The old
  call passed the crop mode in its place.
- `hawaii` `5d2b0b1`: `libstagefrighthw` no longer asks for C++11. The media and HIDL headers of
  Android 9 need C++14; the first complete build stopped here.
- `hawaii-gles` `41e1653`: its own `bool` clashed with the one of the C library; `-w` is not allowed
  any more.
- `hawaii-gles` `13a4579`: a comparison that was always true made every depth format report 24 bits
  of depth and 8 of stencil.
- Tests in both (`d19a9f7`, `28f6ddf`) and for Widevine (`c55267f`): windows are changed with
  `SurfaceComposerClient::Transaction`, and `MediaCodec` uses `MediaCodecBuffer`.

Gralloc, camera, audio, GPS, sensors, lights and RIL needed no change.

### The first start stopped before the boot animation

Android 9 no longer has the SurfaceFlinger for version 1 of the hwcomposer interface that 8.1 used
here. It talks to ours through `HWC2On1Adapter`. That led to two faults, found with the first log
from a phone:

1. The adapter sets all layers back to "compose with GLES" before every frame. Our hwcomposer only
   decided anew if the layers had moved, so every second frame of the animation went to GLES, while
   the hwcomposer still took itself to be in charge and did not show the result. It now decides for
   every frame (`hawaii`, `hwcomposer.cpp`).
2. `eglSwapBuffers()` of this GLES driver takes the next buffer at once. SurfaceFlinger had two
   buffers for its own picture: one on the screen, one just queued. The second frame through GLES
   waited for a free one for ever, and with it `system_server`. There are three now
   (`NUM_FRAMEBUFFER_SURFACE_BUFFERS`, device tree).

The second fault would also have stopped the phone with the first one fixed, as soon as something
needs GLES, such as night light or a dimmed background.

## Vendor files

Only the template for `wpa_supplicant` went away (`c4ef6db`), as Android 9 reads another one.
`glgps`, `bkmgrd` and the Widevine library stay: all functions they import still exist, and the
plugin interface of Widevine has the same layout in 8.1 and 9.

## Compared with the first port to Android 9

The port from December 2026 used the closed KitKat libraries. Many of its workarounds have no
counterpart here:

| Workaround of the first port | Here |
|---|---|
| Patches for bionic, system/core, frameworks/native, frameworks/av | None |
| Wrappers for RIL, audio, camera and sensors | Not needed, these are built from source |
| Shims for VectorImpl, ICU, atomics and others | One, `glgps-compat`, already in 15.1 |
| `power.hawaii` against early suspend | The kernel has no early suspend any more |
| Bluetooth and Wi-Fi services as root | Normal users: this kernel has ambient capabilities |
| 32 bit binder with a corrected structure | 64 bit binder, which is not affected |
| Fix for the rights of shared storage | Already in this sdcardfs |

What the first port found on the phone and was carried over: `LBDAF`, `health@2.0`, `configstore`
in the manifest, and SELinux set in the kernel.

## How it was checked

| Check | Result |
|---|---|
| All modules of `hawaii`, `hawaii-gles` and the device tree compiled with Android 9's compiler (clang-4691093), headers and flags | All installed modules compile; of the test programs, `audio_loop_test` was not checked as it needs generated code |
| Kernel with `arm-eabi-4.7`, `kyleprods` configuration | `zImage` 5,077,848 bytes, `dhd.ko` |
| SELinux policy for user, userdebug, eng and recovery | Compiles, no `neverallow` violated. Built with a newer `checkpolicy` |
| Labels of files | Compile, no duplicates, all types have the attributes that Android's tests ask for |
| Makefiles | Read without errors, all files to copy exist |
| Overlays and manifest | Valid XML, every name exists in Android 9 |
| Functions that the closed programs import | Compared with bionic, libutils, BoringSSL and protobuf of Android 9 |
| Complete build | Succeeds since `hawaii` `5d2b0b1` |
| First start on a phone | Kernel, init and the services start; stopped at the first frames, see above |
| Second start, with only the two corrected files copied to the phone | Boots, three buffers in the log |
| Android 9's `HWC2On1Adapter` with our `hwc_prepare()`, run on a PC | Before: every second of 6 frames through GLES and not shown. After: none |

Not checked: the container, and the functions of the phone, see `TESTING.md`.

## Open points

1. **The recovery may be too large.** The partition has 8,388,608 bytes, the kernel alone takes
   5,077,848. `BOARD_RECOVERYIMAGE_PARTITION_SIZE` is larger than the partition, as in 15.1, so the
   build does not complain. Keep TWRP until the size is known.
2. **The system may be too large.** All apps are compiled in advance as in 15.1. If it does not fit,
   set `WITH_DEXPREOPT_BOOT_IMG_AND_SYSTEM_SERVER_ONLY` to `true`.
3. **SELinux is permissive.** When enforcing, `macloader` can probably not write `/data/.cid.info`
   any more; the Wi-Fi driver does not use that file.
4. Calls and mobile data had not been tested in 15.1 either.
