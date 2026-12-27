/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * the frame's poll (the game's func_800AFD38): a change of handler, each
 * port's change of controller type, its actuators once it's ready, and its
 * buttons' events to the handler. Not Sony's code; GCC 2.8.1, as the Makefile
 * says. */

#include "pad2.h"

typedef struct PadSys {
    int n;
    signed char type[4];
    int state[2];
} PadSys;

extern unsigned char D_801BFDA4[]; /* the actuators' alignment */
extern int D_801BFE2C[];           /* each port's mode */
extern int D_801BFE34[];           /* each port's main mode to set, or -1 */
extern int D_801BFE3C;             /* started */
extern unsigned char D_801BFE48;   /* the ports to poll */
extern int D_801BFE4C;             /* the modes taken */
extern void *D_801BFE50;           /* the handlers last polled */
extern PadSys D_801CE6C0;
extern int D_801CE6D8[];    /* the ports' numbers */
extern int D_801CE6E0;      /* ports in use */
extern PadTypes D_801CE6E8; /* the types the handlers were last told (n unused) */
extern int D_801CE778;
extern int D_801CE77C; /* their argument */

int PadGetState(int port);
int PadSetActAlign(int port, unsigned char *data);
int func_8013E8D4(int port);
int func_8013E90C(int port, int mode);
int func_8013EBF4(int port);
void func_8013F914(H *h, int arg);
/* Unlike the game's, these take no test flag ($a3 is left as it is). */
int func_8013F204(int port, H *h, int arg);
int func_8013F4E0(int port, H *h, int arg);

int func_8013FA3C(H *h, int arg) {
    Ev ev;
    int ret;
    int i;
    int state;
    int ok;

    ret = 0;
    if (D_801BFE3C == 0) {
        return 0;
    }
    if (D_801BFE50 != 0 && D_801BFE50 != h) {
        func_8013F914(D_801BFE50, D_801CE77C);
        D_801BFE50 = h;
        D_801CE77C = arg;
    }
    for (i = 0; i < D_801CE6E0; i++) {
        if ((D_801BFE48 >> i) & 1) {
            if (D_801CE6C0.type[i] != D_801CE6E8.type[i]) {
                if (h[i].type != 0) {
                    if (!(D_801BFE4C & 4) && D_801CE6C0.type[i] == 4) {
                        D_801CE6C0.type[i] = 0;
                    }
                    if (!(D_801BFE4C & 0x10) && D_801CE6C0.type[i] == 7) {
                        D_801CE6C0.type[i] = 0;
                    }
                    D_801CE6C0.state[i] = 0;
                    ev.val = D_801CE6C0.type[i];
                    h[i].type(&ev, arg, h[i].id);
                }
                D_801CE6E8.type[i] = D_801CE6C0.type[i];
            }
            if (D_801CE6C0.state[i] == 0) {
                state = PadGetState(D_801CE6D8[i]);
                if (state == 2) {
                    D_801CE6C0.state[i] = 1;
                } else if (state == 6) {
                    ok = PadSetActAlign(D_801CE6D8[i], D_801BFDA4) != 0;
                    D_801BFE2C[i] = func_8013E8D4(i);
                    if (D_801BFE34[i] != -1 && func_8013E90C(i, D_801BFE34[i]) != -1) {
                        D_801BFE34[i] = -1;
                    }
                    if (ok) {
                        D_801CE6C0.state[i] = 1;
                    }
                }
            }
            switch (D_801CE6C0.type[i]) {
            case 4:
                if (D_801BFE4C & 4) {
                    if (func_8013F204(i, &h[i], arg)) {
                        ret = 1;
                    }
                }
                break;
            case 7:
                if (D_801BFE4C & 0x10) {
                    if (func_8013F4E0(i, &h[i], arg)) {
                        ret = 1;
                    }
                }
                break;
            default:
                D_801CE778 = func_8013EBF4(i);
                break;
            }
        }
    }
    return ret;
}
