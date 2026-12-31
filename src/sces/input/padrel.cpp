/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): the digital buttons all released to
 * a handler (the game's InputEvents::ReleaseDigital). GCC 2.8.1, as the
 * Makefile says.
 */

#include "input.h"

void InputEvents::ReleaseDigital(int port, InputHandler *handler,
                                 void *context) {
  Ev event;
  unsigned int i;
  InputCallback *callbacks;

  i = 0;
  port &= 0xF;
  callbacks = handler->digital;
  event.held = 0;
  event.pressed = 0;
  event.released = s_digitalHeld[port];
  event.heldBefore = s_digitalHeld[port];
  do {
    if (callbacks[i] != 0 && (s_digitalHeld[port] & s_buttonBits[i])) {
      event.value = INPUT_RELEASED;
      s_digitalHeld[port] &= ~s_buttonBits[i];
      callbacks[i](&event, context, handler->user);
    }
    i++;
  } while (i < INPUT_DIGITAL_KEYS);
}
