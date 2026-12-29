#ifndef MATCH_H
#define MATCH_H

/* Named forms of the workarounds that make code match when plain C can't
 * (docs/matching_techniques.md, "The match.h macros"). Use these rather
 * than spelling the asm out, and say at the use what it fixes. */

/* Stores the word v at p, which may be unaligned, through the assembler's
 * usw macro (swl + swr). GCC sees one opaque instruction, so it can't
 * schedule other instructions between the two halves or move them across
 * it; the original's loops keep their order around the store that way
 * (LzssDecompress). */
#define STORE_UNALIGNED(p, v)                                                  \
  __asm__ volatile("usw %0, 0(%1)" : : "r"(v), "r"(p))

/* A second name for a symbol another object defines (the assembler's .set,
 * at file scope), so the link needs no linker script for it: references to
 * name are relocations against symbol. For a global one chunk needs both as
 * one of its small ($gp) externs and not (maspsx goes by the name:
 * gBikeSuffix_far in chunk_27a), and for the names GCC gives a call where the
 * function has another (a destructor, the exception runtime's __throw). */
#define SECOND_NAME(name, symbol) __asm__(".set " name ", " symbol)

/* An empty asm statement: no instruction, but neither the scheduler nor the
 * delay slot filler (reorg) moves insns across it (RenderVertex::SubdivTri's
 * first store after the prologue's, RenderVertex::SubdivQuad's last before the
 * epilogue's). The delay slot filler doesn't take insns from past it. After a
 * conditional branch, the insn that follows stays where it is (and goes into
 * the next jump's slot) instead of being hoisted into the branch's slot, which
 * then keeps its nop (RenderVertex::FaceOnScreen: the branch to the last return
 * 0 and the return 1 after it). */
#define DELAY_SLOT_BARRIER() __asm__("")

/* The return of a function the original leaves without setting its result:
 * its caller uses whatever $v0 holds (an empty function's caller tests it;
 * SndWorldAddNote's, the note its last call returned). It returns $v0,
 * which an empty asm statement says it set: no instruction, and the code is
 * the same (the function returns int: a short would be extended). Without
 * a return statement, -Wall warns. A block, not a do-while: the loop's
 * notes change the epilogue's schedule. */
#define RETURN_V0()                                                            \
  {                                                                            \
    register int v0_ asm("$2");                                                \
    __asm__("" : "=r"(v0_));                                                   \
    return v0_;                                                                \
  }

/* An empty asm statement that clobbers the register r ("$7"): GCC forgets what
 * it held, so it moves the value into it again for the next call, as the
 * original does where GCC sees the argument still there
 * (RenderVertex::SubdivQuad's fourth argument, RenderVertex::SubdivTri's
 * third). */
#define CLOBBER_REG(r) __asm__ volatile("" : : : r)

/* A workaround: an empty asm statement that reads and writes x, so GCC no
 * longer knows what x holds. Use it on a copy (T c = src; OPAQUE(c);) when
 * the original keeps the copy in a register of its own and GCC coalesces it
 * with its source or CSE treats the two as equal (FontTextWidth's string,
 * copied out of $a1 at the entry so the width can take $a1). */
#define OPAQUE(x) __asm__("" : "+r"(x))

/* A workaround: an empty volatile asm statement that reads x, so x stays live
 * up to it. No instruction; the value isn't changed. Where local alloc ties a
 * dying local to the register of what it's computed into (combine_regs: the
 * input local, the output new, the input dying there), a later read breaks
 * the last condition and the two get registers of their own (chunk_43's
 * MotoAiPickLane: the lane index and its scaled copy). */
#define KEEP_LIVE(x) __asm__ volatile("" : : "r"(x))

/* KEEP_LIVE with a "g" operand: x stays live up to here, but reload may hand
 * the asm x's memory slot or, for a pseudo with a constant equivalence (a
 * pointer set once to a symbol), the symbol itself, so unlike KEEP_LIVE it
 * never loads anything into a register for it: no instruction at all. The
 * value still counts as used, so loop.c builds its givs from it and it stays
 * a spilled pseudo that reload rematerialises where the original does
 * (chunk_31's CollProbeFloor: the probe tables' pointers, kept live past both
 * loops). */
#define KEEP_LIVE_G(x) __asm__ volatile("" : : "g"(x))

/* A division with HI and LO driven by hand: the divide in one asm statement,
 * each result moved out in its own, so GCC schedules other work between them
 * and keeps a constant divisor in a register (timer.cpp's TimeSplit,
 * strutil.cpp's). A C division by a variable compiles to one insn, its
 * quotient and remainder moved out together; by a constant, to a multiply by
 * its reciprocal. */
#define DIVU_START(a, b) __asm__ volatile("divu\t$0,%0,%1" : : "r"(a), "r"(b))
#define DIV_START(a, b) __asm__ volatile("div\t$0,%0,%1" : : "r"(a), "r"(b))
#define QUOTIENT_TO(x) __asm__ volatile("mflo %0" : "=r"(x))
#define REMAINDER_TO(x) __asm__ volatile("mfhi %0" : "=r"(x))

#endif
