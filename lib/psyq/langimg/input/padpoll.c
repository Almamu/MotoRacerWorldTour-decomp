/* The game's pad layer (its second object, lib/psyq/langimg/input/): the frame's poll, from the game's
 * modules (chunk_26): a change of handler, each port's change of controller type, its actuators once
 * it's ready, and its buttons' events to the handler. Not Sony's code; GCC 2.91.66 (docs/libraries.md). */

#include "pad2.h"

void func_800AFC0C(H *h, int arg);
int func_800AF3A8(int port, H *h, int arg, int test);
int func_800AF700(int port, H *h, int arg, int test);

int func_800AFD38(H *h, int arg) {
    Ev ev;
    int ret;
    int i;
    int state;
    int ok;

    ret = 0;
    if (D_800C3C64 == 0) {
        return 0;
    }
    if (D_800C3C78 != 0 && D_800C3C78 != h) {
        func_800AFC0C(D_800C3C78, D_800DE414);
        D_800C3C78 = h;
        D_800DE414 = arg;
    }
    for (i = 0; i < D_800DE360; i++) {
        if ((D_800C3C70 >> i) & 1) {
            if (D_800DE340.type[i] != D_800DE368.type[i]) {
                if (h[i].type != 0) {
                    if (!(D_800C3C74 & 4) && D_800DE340.type[i] == 4) {
                        D_800DE340.type[i] = 0;
                    }
                    if (!(D_800C3C74 & 0x10) && D_800DE340.type[i] == 7) {
                        D_800DE340.type[i] = 0;
                    }
                    D_800DE340.state[i] = 0;
                    ev.val = D_800DE340.type[i];
                    h[i].type(&ev, arg, h[i].id);
                }
                D_800DE368.type[i] = D_800DE340.type[i];
            }
            if (D_800DE340.state[i] == 0) {
                state = PadGetState(D_800DE358[i]);
                if (state == 2) {
                    D_800DE340.state[i] = 1;
                } else if (state == 6) {
                    ok = PadSetActAlign(D_800DE358[i], D_800C3BBC) != 0;
                    D_800C3C44[i] = func_800AE7C8(i);
                    if (D_800C3C4C[i] != -1 && func_800AE800(i, D_800C3C4C[i]) != -1) {
                        D_800C3C4C[i] = -1;
                    }
                    if (ok) {
                        D_800DE340.state[i] = 1;
                    }
                }
            }
            switch (D_800DE340.type[i]) {
            case 4:
                if (D_800C3C74 & 4) {
                    if (func_800AF3A8(i, &h[i], arg, 0)) {
                        ret = 1;
                    }
                }
                break;
            case 7:
                if (D_800C3C74 & 0x10) {
                    if (func_800AF700(i, &h[i], arg, 0)) {
                        ret = 1;
                    }
                }
                break;
            default:
                D_800DE410 = func_800AE964(i);
                break;
            }
        }
    }
    return ret;
}
