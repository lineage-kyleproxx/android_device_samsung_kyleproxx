#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Run with sh from the host. No ALSA or Bluetooth access.
set -eu
script=$(dirname "$0")/listen.sh
tmp=$(mktemp -d)
trap 'rm -f "$tmp/log"; rmdir "$tmp"' EXIT
id() { echo 0; }
getprop() { echo 1; }
cat() { echo "$jack"; }
tinymix() {
    if [ "$1" = -v ]; then
        case "$2" in
            FM-SWT) echo "$sw" ;;
            FM-SEL) echo "$sink" ;;
            FM-HST-MUT) echo Off ;;
            FM-VOL-LEVEL) echo "$vol" ;;
            *) return 1 ;;
        esac
    else
        echo "$*" >> "$tmp/log"
        case "$1 $2" in
            "FM-SWT 1") sw=On ;;
            "FM-SWT 0") sw=Off ;;
            "FM-VOL-LEVEL 1") [ "$broken" = no ] || return 1; vol=1 ;;
            "FM-VOL-LEVEL 7") vol=7 ;;
            *) return 1 ;;
        esac
    fi
}
dumpsys() {
    [ "$sw:$vol:$4" = On:1:--kyle-fm=listen:97600 ] || return 1
    echo "FM: I2S enabled for 2 seconds"
    echo "FM: test complete, receiver off"
}
run_test() {
    : > "$tmp/log"
    sw=Off vol=7 jack=$1 sink=$2 broken=$3
    set -- 97600
    ( . "$script" )
}
if run_test 0 1 no; then exit 1; fi
[ ! -s "$tmp/log" ]
if run_test 1 4 no; then exit 1; fi
[ ! -s "$tmp/log" ]
expected='FM-SWT 1
FM-VOL-LEVEL 1
FM-SWT 0
FM-VOL-LEVEL 7'
if run_test 1 1 yes; then exit 1; fi
[ "$(command cat "$tmp/log")" = "$expected" ]
run_test 2 1 no
[ "$(command cat "$tmp/log")" = "$expected" ]
echo "FM route tests passed"
