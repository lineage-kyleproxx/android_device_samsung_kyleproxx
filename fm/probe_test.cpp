// SPDX-License-Identifier: Apache-2.0
// Stand in for the Pie Bluetooth stack. Build against patched btif/src.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <string>
#include <unistd.h>

struct tBTM_VSC_CMPL {
    uint16_t opcode, param_len;
    uint8_t* p_param_buf;
};
static bool running = true, debug = true;
struct Stack {
    bool get_stack_is_running() { return running; }
} stack;
static Stack* stack_manager_get_interface() { return &stack; }
static bool osi_property_get_bool(const char*, bool) { return debug; }
static int calls, writes, power, offset, status, flags = 1;
static int audioWrites, failAt, audioValue;
static bool app;
static bool malformed, drop;
static void (*late)(tBTM_VSC_CMPL*);

static void BTM_VendorSpecificCommand(uint16_t op, uint8_t len, uint8_t* p,
                                      void (*done)(tBTM_VSC_CMPL*)) {
    ++calls;
    assert(op == 0xfc15 && len >= 3);
    if (drop) { late = done; return; }
    uint8_t reply[5] = {static_cast<uint8_t>(status), p[0], p[1], 0, 0};
    tBTM_VSC_CMPL event{op, 3, reply};
    if (p[1]) {
        assert(len == 3 && p[1] == 1 && (p[2] == 1 || p[2] == 2));
        int value = 0;
        switch (p[0]) {
            case 0: value = power; break;
            case 10: value = offset; break;
            case 15: value = 72; break;
            case 18: value = flags; break;
            default: assert(false);
        }
        reply[3] = value & 255;
        reply[4] = value >> 8;
        event.param_len += p[2];
    } else {
        ++writes;
        switch (p[0]) {
            case 0: power = p[2]; break;
            case 1: assert(p[2] == 2); break;
            case 5:
                assert(power && len == 4 && p[3] == 0);
                ++audioWrites;
                audioValue = p[2];
                if (!app) assert(p[2] == (audioWrites == 2 ? 0x2c : 0x2e));
                if (audioWrites == failAt) reply[0] = 1;
                break;
            case 9: assert(p[2] == 1); break;
            case 10: assert(len == 4); offset = p[2] | (p[3] << 8); break;
            default: assert(false);
        }
    }
    if (malformed) event.param_len = 2;
    done(&event);
}

#include "kyle_fm.h"

static bool reports(const char* arg, const char* expected) {
    FILE* out = tmpfile();
    assert(out);
    kyle_fm::run(fileno(out), arg);
    rewind(out);
    char data[1024] = {};
    size_t n = fread(data, 1, sizeof(data)-1, out);
    fclose(out);
    return n && std::string(data).find(expected) != std::string::npos;
}

int main() {
    for (auto bad : {"", "listen:", "listen:probe", "listen:97601", "87400", "108100", "87501", "89900x", "-90100"})
        assert(reports(bad, "use probe"));
    debug = false;
    assert(reports("probe", "disabled"));
    debug = true;
    running = false;
    assert(reports("probe", "Bluetooth off"));
    running = true;
    assert(!calls);
    assert(reports("probe", "power=0x00"));
    power = 1;
    assert(reports("88500", "power=0x01"));
    power = 0;
    status = 1;
    assert(reports("88500", "HCI status=0x01"));
    status = 0;
    malformed = true;
    assert(reports("88500", "malformed"));
    malformed = false;
    assert(!writes);
    assert(reports("88500", "tuned=88500 kHz RSSI_raw=72"));
    assert(offset == 0x5fb4 && power == 0);
    flags = 2;
    assert(reports("108000", "tune failed") && !power);
    assert(reports("listen:97600", "tune failed") && !power && !audioWrites);
    flags = 1;
    failAt = 2;
    assert(reports("listen:97600", "I2S failed") && !power && audioWrites == 3);
    audioWrites = failAt = 0;
    assert(reports("listen:97600", "test complete") && !power && audioWrites == 3);
    app = true;
    auto control = kyle_fm::interface.control;
    assert(control(2) < 0 && control(97601) < 0 && !power);
    power = 1;
    assert(control(97600) < 0 && !control(0) && power);
    power = 0;
    flags = 2;
    assert(control(97600) < 0 && !power);
    flags = 1;
    assert(control(97600) == 72 && power && offset == 33600 && audioValue == 46);
    assert(reports("listen:97600", "busy") && power);
    assert(!control(2) && audioValue == 44);
    assert(!control(1) && audioValue == 46);
    assert(control(87500) == 72 && offset == 23500);
    assert(control(108000) == 72 && offset == 44000);
    failAt = audioWrites + 1;
    assert(control(2) < 0);
    assert(!control(0) && !power && audioValue == 46);
    drop = true;
    assert(reports("probe", "timeout"));
    assert(reports("probe", "busy"));
    late(nullptr);
    drop = false;
    assert(reports("probe", "power=0x00"));
    puts("FM probe tests passed");
}
