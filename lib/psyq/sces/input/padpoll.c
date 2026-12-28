/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * the frame's poll (the game's InputPoll): a change of handler, each
 * port's change of controller type, its actuators once it's ready, and its
 * buttons' events to the handler. Not Sony's code; GCC 2.8.1, as the Makefile
 * says. */

#include "pad2.h"

extern unsigned char gInputActAlign[]; /* the actuators' alignment */
extern int gInputPortModes[];          /* each port's mode */
extern int gInputMainModes[];          /* each port's main mode to set, or -1 */
extern int gInputReady;                /* InputInit took the controllers found */
extern unsigned char gInputPollMask;   /* the ports to poll */
extern int gInputModes;                /* the modes taken */
extern void *gInputHandlers;           /* the handlers last polled */
extern PadSys gInputPads;
extern int gInputPorts[];        /* the ports' numbers */
extern int gInputPortCount;      /* ports in use */
extern PadTypes gInputToldTypes; /* the types the handlers were last told (n unused) */
extern int gInputLastPads;
extern int gInputHandlerArg; /* their argument */

int PadGetState(int port);
int PadSetActAlign(int port, unsigned char *data);
int InputPortMode(int port);
int InputSetMainMode(int port, int mode);
int InputCheckPort(int port);
void InputReleaseAll(H *h, int arg);
/* Unlike the game's, these take no test flag ($a3 is left as it is). */
int InputDigitalEvents(int port, H *h, int arg);
int InputAnalogEvents(int port, H *h, int arg);

int InputPoll(H *h, int arg) {
    Ev ev;
    int ret;
    int i;
    int state;
    int ok;

    ret = 0;
    if (gInputReady == 0) {
        return 0;
    }
    if (gInputHandlers != 0 && gInputHandlers != h) {
        InputReleaseAll(gInputHandlers, gInputHandlerArg);
        gInputHandlers = h;
        gInputHandlerArg = arg;
    }
    for (i = 0; i < gInputPortCount; i++) {
        if ((gInputPollMask >> i) & 1) {
            if (gInputPads.type[i] != gInputToldTypes.type[i]) {
                if (h[i].type != 0) {
                    if (!(gInputModes & 4) && gInputPads.type[i] == 4) {
                        gInputPads.type[i] = 0;
                    }
                    if (!(gInputModes & 0x10) && gInputPads.type[i] == 7) {
                        gInputPads.type[i] = 0;
                    }
                    gInputPads.state[i] = 0;
                    ev.val = gInputPads.type[i];
                    h[i].type(&ev, arg, h[i].id);
                }
                gInputToldTypes.type[i] = gInputPads.type[i];
            }
            if (gInputPads.state[i] == 0) {
                state = PadGetState(gInputPorts[i]);
                if (state == 2) {
                    gInputPads.state[i] = 1;
                } else if (state == 6) {
                    ok = PadSetActAlign(gInputPorts[i], gInputActAlign) != 0;
                    gInputPortModes[i] = InputPortMode(i);
                    if (gInputMainModes[i] != -1 && InputSetMainMode(i, gInputMainModes[i]) != -1) {
                        gInputMainModes[i] = -1;
                    }
                    if (ok) {
                        gInputPads.state[i] = 1;
                    }
                }
            }
            switch (gInputPads.type[i]) {
            case 4:
                if (gInputModes & 4) {
                    if (InputDigitalEvents(i, &h[i], arg)) {
                        ret = 1;
                    }
                }
                break;
            case 7:
                if (gInputModes & 0x10) {
                    if (InputAnalogEvents(i, &h[i], arg)) {
                        ret = 1;
                    }
                }
                break;
            default:
                gInputLastPads = InputCheckPort(i);
                break;
            }
        }
    }
    return ret;
}
