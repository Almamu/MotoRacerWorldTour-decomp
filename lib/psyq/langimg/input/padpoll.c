/* The game's pad layer (its second object, lib/psyq/langimg/input/): the frame's poll, from the game's
 * modules (chunk_26): a change of handler, each port's change of controller type, its actuators once
 * it's ready, and its buttons' events to the handler. Not Sony's code; GCC 2.91.66 (docs/libraries.md). */

#include "pad2.h"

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
                    if (InputDigitalEvents(i, &h[i], arg, 0)) {
                        ret = 1;
                    }
                }
                break;
            case 7:
                if (gInputModes & 0x10) {
                    if (InputAnalogEvents(i, &h[i], arg, 0)) {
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
