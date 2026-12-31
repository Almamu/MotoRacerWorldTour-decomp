/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): the digital buttons' events to a
 * handler's callbacks (the game's InputDigitalEvents, without its test flag).
 *  GCC 2.8.1, as the Makefile says. */

#include "input.h"

int InputDigitalEvents(int port, InputHandler *handler, void *context) {
  Ev event;
  int handled;
  unsigned int i;
  InputCallback *callbacks;
  unsigned short previous;
  unsigned short held;
  unsigned short *buttons;

  handled = 0;
  previous = gInputDigitalHeld[port];
  buttons = InputButtons(port, 1);
  port &= 0xF;
  held = *buttons;
  event.port = port;
  event.held = held;
  event.pressed = held & (previous ^ held);
  event.released = previous & (previous ^ held);
  event.heldBefore = previous;
  callbacks = handler->digital;
  if (buttons != 0) {
    if (handler->digital[INPUT_DIGITAL_KEYS - 1] != 0) {
      handler->digital[INPUT_DIGITAL_KEYS - 1](&event, context, handler->user);
    }
    for (i = 0; i < INPUT_DIGITAL_KEYS; i++) {
      if (callbacks[i] != 0) {
        if (held & gInputButtonBits[i]) {
          if (previous & gInputButtonBits[i]) {
            event.value = INPUT_HELD;
            callbacks[i](&event, context, handler->user);
            handled = 1;
            if (gInputStopAtFirst) {
              break;
            }
          } else {
            event.value = INPUT_PRESSED;
            gInputDigitalHeld[port] |= gInputButtonBits[i];
            callbacks[i](&event, context, handler->user);
            handled = 1;
            if (gInputStopAtFirst) {
              break;
            }
          }
        } else if (previous & gInputButtonBits[i]) {
          event.value = INPUT_RELEASED;
          gInputDigitalHeld[port] &= ~gInputButtonBits[i];
          callbacks[i](&event, context, handler->user);
          handled = 1;
          if (gInputStopAtFirst) {
            break;
          }
        }
      } else {
        gInputDigitalHeld[port] |= held & gInputButtonBits[i];
      }
    }
  } else {
    gInputLastPads = InputCheckPort(port);
  }
  return handled;
}
