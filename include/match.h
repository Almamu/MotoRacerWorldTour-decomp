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

/* An empty asm statement: no instruction, but the delay slot filler (reorg)
 * doesn't take insns from past it. After a conditional branch, the insn that
 * follows stays where it is (and goes into the next jump's slot) instead of
 * being hoisted into the branch's slot, which then keeps its nop
 * (func_80094368: the branch to the last return 0 and the return 1 after it). */
#define DELAY_SLOT_BARRIER() __asm__ volatile("")

#endif
