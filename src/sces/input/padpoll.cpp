/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): the frame's poll (the game's
 * InputEvents::Poll): a change of handler, each port's change of controller
 * type, its actuators once it's ready, and its buttons' events to the handler.
 * GCC 2.8.1, as the Makefile says. */

#include "input.h"
#include <libpad.h>

int InputEvents::Poll(void *portHandlers, void *context) {
  InputHandler *handlers = (InputHandler *)portHandlers;
  Ev event;
  int handled;
  int i;
  int state;
  int aligned;

  handled = 0;
  if (Input::s_ready == 0) {
    return 0;
  }
  if (s_handlers != 0 && s_handlers != handlers) {
    ReleaseAll(s_handlers, s_context);
    s_handlers = handlers;
    s_context = context;
  }
  for (i = 0; i < Input::s_portCount; i++) {
    if ((s_pollMask >> i) & 1) {
      if (Input::s_pads.type[i] != Input::s_toldTypes.type[i]) {
        if (handlers[i].typeChanged != 0) {
          if (!(Input::s_modes & INPUT_MODE_DIGITAL) &&
              Input::s_pads.type[i] == INPUT_TYPE_DIGITAL) {
            Input::s_pads.type[i] = INPUT_TYPE_NONE;
          }
          if (!(Input::s_modes & INPUT_MODE_ANALOG) &&
              Input::s_pads.type[i] == INPUT_TYPE_ANALOG) {
            Input::s_pads.type[i] = INPUT_TYPE_NONE;
          }
          Input::s_pads.ready[i] = 0;
          event.value = Input::s_pads.type[i];
          handlers[i].typeChanged(&event, context, handlers[i].user);
        }
        Input::s_toldTypes.type[i] = Input::s_pads.type[i];
      }
      if (Input::s_pads.ready[i] == 0) {
        state = PadGetState(Input::s_ports.port[i]);
        if (state == PadStateFindCTP1) {
          Input::s_pads.ready[i] = 1;
        } else if (state == PadStateStable) {
          aligned = PadSetActAlign(Input::s_ports.port[i],
                                   InputRumble::s_actAlign) != 0;
          Input::s_portModes[i] = Input::PortMode(i);
          if (Input::s_mainModes[i] != -1 &&
              Input::SetMainMode(i, Input::s_mainModes[i]) != -1) {
            Input::s_mainModes[i] = -1;
          }
          if (aligned) {
            Input::s_pads.ready[i] = 1;
          }
        }
      }
      switch (Input::s_pads.type[i]) {
      case INPUT_TYPE_DIGITAL:
        if (Input::s_modes & INPUT_MODE_DIGITAL) {
          if (Digital(i, &handlers[i], context)) {
            handled = 1;
          }
        }
        break;
      case INPUT_TYPE_ANALOG:
        if (Input::s_modes & INPUT_MODE_ANALOG) {
          if (Analog(i, &handlers[i], context)) {
            handled = 1;
          }
        }
        break;
      default:
        s_lastPads = Input::CheckPort(i);
        break;
      }
    }
  }
  return handled;
}
