#!/system/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Debug-only CAPH route. Never switch sinks or change the normal media volume.
fail() { echo "FM: $*" >&2; exit 1; }
read_ctl() { tinymix -v "$1"; }
check_ctl() {
    actual=$(read_ctl "$1") || fail "cannot read $1"
    [ "$actual" = "$2" ] || fail "$1 is '$actual', expected '$2'"
}
[ "$(id -u)" = 0 ] && [ "$(getprop ro.debuggable)" = 1 ] || fail "requires adb root on a debug build"
freq=${1:-97600}
case "$freq" in
    [89][0-9][0-9]00|10[0-8][0-9]00) ;;
    *) fail "use 87500..108000 kHz in 100 kHz steps" ;;
esac
[ "$freq" -ge 87500 ] && [ "$freq" -le 108000 ] || fail "frequency outside FM band"
case "$(cat /sys/class/switch/h2w/state)" in
    1|2) ;;
    *) fail "wired headset not detected" ;;
esac
check_ctl FM-SWT Off
check_ctl FM-SEL 1
check_ctl FM-HST-MUT Off
old=$(read_ctl FM-VOL-LEVEL) || fail "cannot read FM volume"
case "$old" in [0-9]|1[0-4]) ;; *) fail "unknown volume '$old'" ;; esac
cleanup() {
    trap - EXIT HUP INT TERM
    tinymix FM-SWT 0 && check_ctl FM-SWT Off || fail "cannot disable FM route"
    tinymix FM-VOL-LEVEL "$old" || fail "cannot restore FM level"
    check_ctl FM-VOL-LEVEL "$old"
    echo "FM: headset route off, volume restored"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM
tinymix FM-SWT 1 || fail "cannot enable FM route"
check_ctl FM-SWT On
tinymix FM-VOL-LEVEL 1 || fail "cannot set FM level"
check_ctl FM-VOL-LEVEL 1
check_ctl FM-SEL 1
result=$(dumpsys -t 6 bluetooth_manager "--kyle-fm=listen:$freq" | grep 'FM:') ||
    fail "no Bluetooth diagnostic response"
echo "$result"
case "$result" in
    *"FM: I2S enabled"*"FM: test complete, receiver off"*) ;;
    *) fail "listen test incomplete" ;;
esac
