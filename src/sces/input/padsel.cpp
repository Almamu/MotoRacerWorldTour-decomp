/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): every button of every port in use
 * released to its handler (the game's InputEvents::ReleaseAll). GCC 2.8.1, as
 * the Makefile says. */

#include "input.h"

void InputEvents::ReleaseAll(void *portHandlers, void *context) {
  InputHandler *handlers = (InputHandler *)portHandlers;
  int i;

  for (i = 0; i < Input::s_portCount; i++) {
    if ((s_pollMask >> i) & 1) {
      switch (Input::s_pads.type[i]) {
      case INPUT_TYPE_DIGITAL:
        if (Input::s_modes & INPUT_MODE_DIGITAL) {
          ReleaseDigital(i, &handlers[i], context);
        }
        s_digitalHeld[i] = 0;
        break;
      case INPUT_TYPE_ANALOG:
        if (Input::s_modes & INPUT_MODE_ANALOG) {
          ReleaseAnalog(i, &handlers[i], context);
        }
        s_analogHeld[i] = 0;
        break;
      }
    }
  }
}
