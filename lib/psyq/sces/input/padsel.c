/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * every button of every port in use released to its handler (the game's
 * InputReleaseAll). Not Sony's code; GCC 2.8.1, as the Makefile says. */

#include "pad2.h"

extern unsigned short gInputDigital[]; /* each port's digital buttons */
extern unsigned short gInputAnalog[];  /* each port's analog buttons */
extern unsigned char gInputPollMask;   /* the ports to poll */
extern int gInputModes;                /* the modes taken */
extern PadTypes gInputPads;
extern int gInputPortCount; /* ports in use */

void InputDigitalRelease(int port, H *h, int arg);
void InputAnalogRelease(int port, H *h, int arg);

void InputReleaseAll(H *h, int arg) {
    int i;

    for (i = 0; i < gInputPortCount; i++) {
        if ((gInputPollMask >> i) & 1) {
            switch (gInputPads.type[i]) {
            case 4:
                if (gInputModes & 4) {
                    InputDigitalRelease(i, &h[i], arg);
                }
                gInputDigital[i] = 0;
                break;
            case 7:
                if (gInputModes & 0x10) {
                    InputAnalogRelease(i, &h[i], arg);
                }
                gInputAnalog[i] = 0;
                break;
            }
        }
    }
}
