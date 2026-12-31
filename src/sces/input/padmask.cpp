/* The boot executable's copy of the developers' pad layer
 * (docs/source_files.md, "The pad layer"): sets the mode mask (the game's
 * Input::SetModes).  GCC 2.8.1, as the Makefile says. */

#include "input.h"

void Input::SetModes(int mask) { s_modes = mask; }
