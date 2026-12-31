#ifndef LANGIMG_SPADSTACK_H
#define LANGIMG_SPADSTACK_H

/* The stack moved to the scratchpad (0x1F800000) around calls that use a
 * lot of it: $sp saved in gSpadStackSave, set to a place in the scratchpad
 * (0x1F8003F8, 0x1F800400), then read back.
 *
 * The save and the restore are C, through a register variable for $sp: GCC
 * then splits gSpadStackSave's address and keeps its %hi in a saved register,
 * as the original does. The new value is an asm with $sp as its output, so the
 * scheduler can move other instructions around it but GCC can't split the
 * constant (chunk_35's CModuleMr3::BikesFrame, docs/matching_techniques.md). */

// The scratchpad's address (1 KB of fast RAM)
enum { SCRATCHPAD = 0x1F800000 };

extern int gSpadStackSave[]; // $sp while on the scratchpad's stack
extern "C" {
// f called with the arguments that follow on the scratchpad's stack, $sp and
// $ra saved by hand (hand-written, src/langimg/helpers.s)
void SpadStackCall(void *f, ...);
}

#define SPAD_STACK(top)                                                        \
  {                                                                            \
    register int sp_ __asm__("$29");                                           \
    gSpadStackSave[0] = sp_;                                                   \
    __asm__("li\t%0, %1" : "=r"(sp_) : "i"(top));                              \
  }

#define SPAD_STACK_END()                                                       \
  {                                                                            \
    register int sp_ __asm__("$29");                                           \
    sp_ = gSpadStackSave[0];                                                   \
  }

#endif
