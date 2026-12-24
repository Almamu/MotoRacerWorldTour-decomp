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
#define STORE_UNALIGNED(p, v) __asm__ volatile("usw %0, 0(%1)" : : "r"(v), "r"(p))

/* An empty asm statement: no instruction, but neither the scheduler nor the
 * delay slot filler (reorg) moves insns across it (func_80093DA0's first
 * store after the prologue's, func_80093FFC's last before the epilogue's).
 * The delay slot filler doesn't take insns from past it. After a conditional branch, the insn that
 * follows stays where it is (and goes into the next jump's slot) instead of
 * being hoisted into the branch's slot, which then keeps its nop
 * (func_80094368: the branch to the last return 0 and the return 1 after it). */
#define DELAY_SLOT_BARRIER() __asm__ volatile("")

/* An empty asm statement that clobbers the register r ("$7"): GCC forgets what
 * it held, so it moves the value into it again for the next call, as the
 * original does where GCC sees the argument still there (func_80093FFC's
 * fourth argument, func_80093DA0's third). */
#define CLOBBER_REG(r) __asm__ volatile("" : : : r)

/* A workaround: an empty asm statement that reads and writes x, so GCC no
 * longer knows what x holds. Use it on a copy (T c = src; OPAQUE(c);) when
 * the original keeps the copy in a register of its own and GCC coalesces it
 * with its source or CSE treats the two as equal (func_800803C4's string,
 * copied out of $a1 at the entry so the width can take $a1). */
#define OPAQUE(x) __asm__("" : "+r"(x))

#endif
