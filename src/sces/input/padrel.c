/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): the digital buttons all released to
 * a handler (the game's InputDigitalRelease). GCC 2.8.1, as the Makefile says.
 */

#include "input.h"

void InputDigitalRelease(int port, InputHandler *handler, void *context) {
  Ev event;
  unsigned int i;
  InputCallback *callbacks;

  i = 0;
  port &= 0xF;
  callbacks = handler->digital;
  event.held = 0;
  event.pressed = 0;
  event.released = gInputDigitalHeld[port];
  event.heldBefore = gInputDigitalHeld[port];
  do {
    if (callbacks[i] != 0 && (gInputDigitalHeld[port] & gInputButtonBits[i])) {
      event.value = INPUT_RELEASED;
      gInputDigitalHeld[port] &= ~gInputButtonBits[i];
      callbacks[i](&event, context, handler->user);
    }
    i++;
  } while (i < INPUT_DIGITAL_KEYS);
}
