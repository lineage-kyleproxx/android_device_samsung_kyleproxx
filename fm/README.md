# LineageOS FM Radio on the GT-S7580

The product includes the official LineageOS 16 FMRadio package
(`com.android.fmradio`). Apply the device patches from the Android source root
before building. The Lineage manifest already includes packages/apps/FMRadio.
The generic Broadcom backend expects /dev/radio0, which this device lacks.
Leave BOARD_HAVE_BCM_FM unset.

The official app binds to a system-UID restricted interface in the Bluetooth
process. Bluetooth owns the BCM4330 UART and serializes tuning with its debug
tests. The primary audio HAL routes I2S to the wired headset through CAPH.
The app needs neither shell commands nor direct mixer access. The temporary
libbt-fm.so from the listening test lacks this interface. Reboot to remove
that bind mount before testing the integrated build.

## Device checks

1. Enable Bluetooth and insert a wired headset. Open FM Radio. On first
   launch it starts at 97.6 MHz, the locally verified station. Check for
   sustained audio beyond two seconds. Start with earpieces out.
2. With media volume above zero, FM starts at level 1. Media volume changes
   adjust the FM level by the same number of steps. Zero mutes playback.
3. Tune manually, save a favorite, try seek and scan, then cancel a scan.
   The 172 raw RSSI threshold is provisional. Check weak stations and false
   positives against local broadcasts.
4. Test audio focus during calls, notification stop, headset removal and
   disabling Bluetooth. Verify FM-SWT goes Off and the old level returns.
   Check normal Bluetooth playback afterward.
5. The handset test confirmed 97.6 MHz audio with the temporary diagnostic.
   The integrated app still needs these hardware checks. Speaker output,
   FM recording and RDS are unsupported.

## Debug diagnostics

The device patch in patches/system/bt adds an explicit Bluetooth diagnostic.
It uses the active stack's vendor command queue, never opens ttyS0, and
requires both KYLEPROXX_FM_DIAGNOSTICS and ro.debuggable=1. Ordinary dumps
do not initiate FM commands. The register protocol is a hypothesis for the
shipped B1 firmware. See the [Broadcom register reference and example HCI
traces](https://github.com/mikereidis/spirit2_free/tree/71911f76ad310afe94e70bfc8b3c8b82ce62ac5e/jni/tnr).

### On the phone

Build eng or userdebug after running the normal patches/apply.sh. An old
system image will ignore these arguments. Connect wired headphones as an
antenna and enable Bluetooth. Keep it on throughout the test. Avoid active
Bluetooth calls or streaming during initial controller testing.

First check the power register without writing anything.

    adb shell dumpsys bluetooth_manager --kyle-fm=probe | findstr /C:"FM:"

Only continue if the result includes power=0x00. A nonzero value is left
alone. A status error or malformed response means we must check the firmware
protocol. No output means the diagnostic may not have been reached.

Replace 99500 with a strong local station in kHz. Repeat with a vacant
channel for comparison. The supported test range is 87500–108000 in steps
of 100 kHz.

    adb shell dumpsys bluetooth_manager --kyle-fm=99500 | findstr /C:"FM:"
    adb shell dumpsys bluetooth_manager --kyle-fm=probe | findstr /C:"FM:"

Look for tune completion, matching frequency, raw RSSI, and power returning
to zero. RSSI is an uncalibrated register reading. A successful tune alone
does not establish reception. No sound is expected. On a timeout or
unconfirmed shutdown, cycle Bluetooth before retrying. Check Bluetooth
pairing and playback again after testing.

## Experimental wired audio

On the GT-S7580 the known 97.6 MHz station returned 177 versus 165–167 at
87.7, 94.5 and 105.5 MHz. These are single samples. Listen for recognizable
program audio to verify reception.

Use a new eng or userdebug image with both Bluetooth patches. Enable Bluetooth,
stop calls and media, and connect wired headphones. Keep the earpieces away
from your ears initially. The actual loudness at FM level 1 is unknown.

    adb root
    adb wait-for-device
    adb shell kyle-fm-listen 97600
    adb shell dumpsys bluetooth_manager --kyle-fm=probe | findstr /C:"FM:"

The helper requires an idle FM route already set to the headset. It requests
level 1 of 14 and restores the previous level after disabling the route.
The stack requests I2S output for two seconds after tuning, then mutes and
powers down. Check for receiver off, route off and power=0x00. A successful
command confirms controller replies only. Report sound, static or silence
along with all FM lines. If interrupted, check tinymix FM-SWT and use
adb shell tinymix FM-SWT 0 if still On. Cycle Bluetooth if power-off fails.

## Host regression test

From the patched Android source root, run

    g++ -std=c++14 -Wall -Wextra -Werror -pthread -Isystem/bt/btif/src device/samsung/kyleproxx/fm/probe_test.cpp -o /tmp/kyle-fm-test
    /tmp/kyle-fm-test
    sh device/samsung/kyleproxx/fm/listen_test.sh
    gcc -Wall -Wextra -Werror -pthread -Iexternal/tinyalsa/include device/samsung/kyleproxx/fm/route_test.c -o /tmp/kyle-route-test
    /tmp/kyle-route-test

The test supplies simulated command completions and checks input validation,
read-only probes, busy receivers, tuning, cleanup, and late responses.
