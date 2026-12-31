/* The game's pad layer (its second object, src/langimg/input/): the
 * frame's poll, from the game's modules (chunk_26): a change of handler, each
 * port's change of controller type, its actuators once it's ready, and its
 * buttons' events to the handler. GCC 2.91.66
 * (docs/source_files.md, "The pad layer"). */

#include "input.h"
#include <libpad.h>

int InputPoll(void *portHandlers, void *context) {
  InputHandler *handlers = portHandlers;
  Ev event;
  int handled;
  int i;
  int state;
  int aligned;

  handled = 0;
  if (gInputReady == 0) {
    return 0;
  }
  if (gInputHandlers != 0 && gInputHandlers != handlers) {
    InputReleaseAll(gInputHandlers, gInputContext);
    gInputHandlers = handlers;
    gInputContext = context;
  }
  for (i = 0; i < gInputPortCount; i++) {
    if ((gInputPollMask >> i) & 1) {
      if (gInputPads.type[i] != gInputToldTypes.type[i]) {
        if (handlers[i].typeChanged != 0) {
          if (!(gInputModes & INPUT_MODE_DIGITAL) &&
              gInputPads.type[i] == INPUT_TYPE_DIGITAL) {
            gInputPads.type[i] = INPUT_TYPE_NONE;
          }
          if (!(gInputModes & INPUT_MODE_ANALOG) &&
              gInputPads.type[i] == INPUT_TYPE_ANALOG) {
            gInputPads.type[i] = INPUT_TYPE_NONE;
          }
          gInputPads.ready[i] = 0;
          event.value = gInputPads.type[i];
          handlers[i].typeChanged(&event, context, handlers[i].user);
        }
        gInputToldTypes.type[i] = gInputPads.type[i];
      }
      if (gInputPads.ready[i] == 0) {
        state = PadGetState(gInputPorts.port[i]);
        if (state == PadStateFindCTP1) {
          gInputPads.ready[i] = 1;
        } else if (state == PadStateStable) {
          aligned = PadSetActAlign(gInputPorts.port[i], gInputActAlign) != 0;
          gInputPortModes[i] = InputPortMode(i);
          if (gInputMainModes[i] != -1 &&
              InputSetMainMode(i, gInputMainModes[i]) != -1) {
            gInputMainModes[i] = -1;
          }
          if (aligned) {
            gInputPads.ready[i] = 1;
          }
        }
      }
      switch (gInputPads.type[i]) {
      case INPUT_TYPE_DIGITAL:
        if (gInputModes & INPUT_MODE_DIGITAL) {
          if (InputDigitalEvents(i, &handlers[i], context, 0)) {
            handled = 1;
          }
        }
        break;
      case INPUT_TYPE_ANALOG:
        if (gInputModes & INPUT_MODE_ANALOG) {
          if (InputAnalogEvents(i, &handlers[i], context, 0)) {
            handled = 1;
          }
        }
        break;
      default:
        gInputLastPads = InputCheckPort(i);
        break;
      }
    }
  }
  return handled;
}
