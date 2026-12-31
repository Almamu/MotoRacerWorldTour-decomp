/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): the digital buttons' events to a
 * handler's callbacks (the game's InputEvents::Digital, without its test flag).
 *  GCC 2.8.1, as the Makefile says. */

#include "input.h"

int InputEvents::Digital(int port, InputHandler *handler, void *context) {
  Ev event;
  int handled;
  unsigned int i;
  InputCallback *callbacks;
  unsigned short previous;
  unsigned short held;
  unsigned short *buttons;

  handled = 0;
  previous = s_digitalHeld[port];
  buttons = InputButtons::Read(port, 1);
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
        if (held & s_buttonBits[i]) {
          if (previous & s_buttonBits[i]) {
            event.value = INPUT_HELD;
            callbacks[i](&event, context, handler->user);
            handled = 1;
            if (s_stopAtFirst) {
              break;
            }
          } else {
            event.value = INPUT_PRESSED;
            s_digitalHeld[port] |= s_buttonBits[i];
            callbacks[i](&event, context, handler->user);
            handled = 1;
            if (s_stopAtFirst) {
              break;
            }
          }
        } else if (previous & s_buttonBits[i]) {
          event.value = INPUT_RELEASED;
          s_digitalHeld[port] &= ~s_buttonBits[i];
          callbacks[i](&event, context, handler->user);
          handled = 1;
          if (s_stopAtFirst) {
            break;
          }
        }
      } else {
        s_digitalHeld[port] |= held & s_buttonBits[i];
      }
    }
  } else {
    s_lastPads = Input::CheckPort(port);
  }
  return handled;
}
