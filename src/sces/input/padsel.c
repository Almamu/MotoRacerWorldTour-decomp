/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): every button of every port in use
 * released to its handler (the game's InputReleaseAll). GCC 2.8.1, as the
 * Makefile says. */

#include "input.h"

void InputReleaseAll(void *portHandlers, void *context) {
  InputHandler *handlers = portHandlers;
  int i;

  for (i = 0; i < gInputPortCount; i++) {
    if ((gInputPollMask >> i) & 1) {
      switch (gInputPads.type[i]) {
      case INPUT_TYPE_DIGITAL:
        if (gInputModes & INPUT_MODE_DIGITAL) {
          InputDigitalRelease(i, &handlers[i], context);
        }
        gInputDigitalHeld[i] = 0;
        break;
      case INPUT_TYPE_ANALOG:
        if (gInputModes & INPUT_MODE_ANALOG) {
          InputAnalogRelease(i, &handlers[i], context);
        }
        gInputAnalogHeld[i] = 0;
        break;
      }
    }
  }
}
