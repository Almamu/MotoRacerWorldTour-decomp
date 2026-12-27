/* The boot executable's copy of the developers' pad layer (docs/libraries.md):
 * sets the mode mask (the game's InputSetModes). Not Sony's code; GCC 2.8.1, as the Makefile says. */

#include "input.h"

extern int D_801BFE4C;

void func_8013F908(int mask) {
    D_801BFE4C = mask;
}
