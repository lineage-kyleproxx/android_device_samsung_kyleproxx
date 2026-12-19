// SPDX-License-Identifier: Apache-2.0
package org.lineageos.kylefm;

interface IKyleFm {
    const int OFF = 0;
    const int MUTE = 1;
    const int PLAY = 2;
    // A frequency in kHz selects a channel and returns its raw RSSI.
    int control(int value);
}
