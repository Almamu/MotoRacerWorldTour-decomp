/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md): sets the mode mask (the game's InputSetModes). Not
 * Sony's code; GCC 2.8.1, as the Makefile says. */

#include "input.h"

extern int gInputModes;

void InputSetModes(int mask) { gInputModes = mask; }
