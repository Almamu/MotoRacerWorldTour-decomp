/* The game's pad layer (its second object, lib/psyq/langimg/input/): which controllers vibrate, and setting their motors.
 * Not Sony's code; GCC 2.91.66 (docs/libraries.md). */

#include "pad2.h"

void func_800B0258(int flags) {
    D_800C3C7C = flags;
}

int func_800B0264(int port) {
    PadBuf *base;
    PadBuf *p;
    int ret;

    base = D_800DE2F8;
    p = &base[port];

    ret = 0;
    if (p->status == 0) {
        if (PadInfoMode(D_800DE358[port], 2, 0) != 0) {
            ret = D_800C3C7C & 1;
        } else if ((p->type >> 4) == 7) {
            if (D_800C3C7C & 2) {
                ret = 1;
            }
        }
    }
    return ret;
}

int func_800B031C(int port, int level) {
    PadBuf *base;
    PadBuf *p;

    if (D_800C3BB0 == 0) {
        return 0;
    }
    base = D_800DE2F8;
    p = &base[port];
    if (p->status != 0) {
        return 0;
    }
    if (PadInfoMode(D_800DE358[port], 2, 0) != 0) {
        if (D_800C3C7C & 1) {
            D_800DE350[port] = level;
        }
        return 1;
    }
    if ((p->type >> 4) == 7) {
        if (D_800C3C7C & 2) {
            D_800DE350[port] = ((level & 1) << 8) | 0x40;
        }
        return 1;
    }
    D_800DE350[port] = 0;
    return 0;
}
