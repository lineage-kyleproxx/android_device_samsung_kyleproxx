# GT-S7580 FM receiver bring-up

The BCM4330 supports silent tuning tests and an experimental two-second
headset test. There is no FM app, scanning, or RDS yet. The generic Lineage Broadcom FM
backend expects /dev/radio0, which this device tree does not provide.

The device patch in patches/system/bt adds an explicit Bluetooth diagnostic.
It uses the active stack's vendor command queue, never opens ttyS0, and
requires both KYLEPROXX_FM_DIAGNOSTICS and ro.debuggable=1. Ordinary dumps
do not initiate FM commands. The register protocol is a hypothesis for the
shipped B1 firmware. See the [Broadcom register reference and example HCI
traces](https://github.com/mikereidis/spirit2_free/tree/71911f76ad310afe94e70bfc8b3c8b82ce62ac5e/jni/tnr).

## On the phone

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

The test supplies simulated command completions and checks input validation,
read-only probes, busy receivers, tuning, cleanup, and late responses.
