/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * every button of every port in use released to its handler (the game's
 * InputReleaseAll). Not Sony's code; GCC 2.8.1, as the Makefile says. */

#include "pad2.h"

extern unsigned short D_801BFE40[]; /* each port's digital buttons */
extern unsigned short D_801BFE44[]; /* each port's analog buttons */
extern unsigned char D_801BFE48;    /* the ports to poll */
extern int D_801BFE4C;              /* the modes taken */
extern PadTypes D_801CE6C0;
extern int gInputPortCount; /* ports in use */

void InputDigitalRelease(int port, H *h, int arg);
void InputAnalogRelease(int port, H *h, int arg);

void InputReleaseAll(H *h, int arg) {
    int i;

    for (i = 0; i < gInputPortCount; i++) {
        if ((D_801BFE48 >> i) & 1) {
            switch (D_801CE6C0.type[i]) {
            case 4:
                if (D_801BFE4C & 4) {
                    InputDigitalRelease(i, &h[i], arg);
                }
                D_801BFE40[i] = 0;
                break;
            case 7:
                if (D_801BFE4C & 0x10) {
                    InputAnalogRelease(i, &h[i], arg);
                }
                D_801BFE44[i] = 0;
                break;
            }
        }
    }
}
