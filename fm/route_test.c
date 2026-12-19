// SPDX-License-Identifier: Apache-2.0
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "../audio/fm_route.h"

struct mixer { int card; };
struct mixer_ctl { int value; };
static struct mixer card;
static struct mixer_ctl sw, vol, sel, mute;
static int fail_volume;

struct mixer *mixer_open(unsigned int index) { return index ? NULL : &card; }
void mixer_close(struct mixer *m) { assert(m == &card); }
struct mixer_ctl *mixer_get_ctl_by_name(struct mixer *m, const char *name) {
    assert(m == &card);
    if (!strcmp(name, "FM-SWT")) return &sw;
    if (!strcmp(name, "FM-SEL")) return &sel;
    if (!strcmp(name, "FM-HST-MUT")) return &mute;
    if (!strcmp(name, "FM-VOL-LEVEL")) return &vol;
    return NULL;
}
int mixer_ctl_get_value(struct mixer_ctl *ctl, unsigned int id) {
    assert(!id);
    return ctl->value;
}
int mixer_ctl_set_value(struct mixer_ctl *ctl, unsigned int id, int value) {
    assert(!id);
    if (ctl == &vol && fail_volume) { fail_volume = 0; return -1; }
    ctl->value = value;
    return 0;
}

int main(void) {
    vol.value = 7;
    sel.value = 4;
    assert(fm_route(1) && !sw.value);
    sel.value = 1;
    sw.value = 1;
    assert(fm_route(1) && sw.value && !fm_route(0) && sw.value);
    sw.value = 0;
    fail_volume = 1;
    assert(fm_route(1) && !sw.value && vol.value == 7);
    assert(!fm_route(1) && sw.value && vol.value == 1);
    assert(!fm_route(14) && vol.value == 14);
    assert(fm_route(15) && vol.value == 14);
    assert(!fm_route(0) && !sw.value && vol.value == 7);
    puts("FM route tests passed");
}
