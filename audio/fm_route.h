// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <pthread.h>
#include <tinyalsa/asoundlib.h>

// The audio HAL owns /dev/snd. No device node permissions for applications.
static int fm_route(int level) {
    static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
    static int saved = -1;
    int result = -EIO;
    if (level < 0 || level > 14) return -EINVAL;
    pthread_mutex_lock(&lock);
    struct mixer *m = mixer_open(0);
    if (!m) goto out;
    struct mixer_ctl *sw = mixer_get_ctl_by_name(m, "FM-SWT");
    struct mixer_ctl *vol = mixer_get_ctl_by_name(m, "FM-VOL-LEVEL");
    struct mixer_ctl *sel = mixer_get_ctl_by_name(m, "FM-SEL");
    struct mixer_ctl *mute = mixer_get_ctl_by_name(m, "FM-HST-MUT");
    if (!sw || !vol) goto out;
    if (!level) goto off;
    if (!sel || !mute || mixer_ctl_get_value(sel, 0) != 1 ||
        mixer_ctl_get_value(mute, 0) != 0) goto off;
    if (saved < 0) {
        int initial = mixer_ctl_get_value(vol, 0);
        if (initial < 0 || initial > 14 || mixer_ctl_get_value(sw, 0) != 0) goto out;
        saved = initial;
        if (mixer_ctl_set_value(sw, 0, 1)) goto off;
    }
    if (mixer_ctl_get_value(sw, 0) != 1 || mixer_ctl_set_value(vol, 0, level) ||
        mixer_ctl_get_value(vol, 0) != level) goto off;
    result = 0;
    goto out;
off:
    if (saved >= 0) {
        if (mixer_ctl_set_value(sw, 0, 0) || mixer_ctl_set_value(vol, 0, saved)) goto out;
        saved = -1;
    }
    if (!level) result = 0;
out:
    if (m) mixer_close(m);
    pthread_mutex_unlock(&lock);
    return result;
}
