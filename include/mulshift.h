#ifndef MULSHIFT_H
#define MULSHIFT_H

// (a * b) >> s on the 64-bit product, as the game's asm macro does it:
// the high word shifted left by 32 - s, or'd with the low word shifted
// right by s (and `sub`, not `subu`). Volatile, as the original's: GCC
// then loads a constant shift again for each use (Motor::SpeedToRpm). The tab
// after `mult` lets maspsx see it and put in the nops a preceding mfhi or
// mflo needs (chunk_15's CobjetMotoHumain::SteerDigital).
#define MULSHIFT(a, b, s)                                                      \
  ({                                                                           \
    int r_, t_;                                                                \
    __asm__ volatile("mult\t%2, %3\n\t"                                        \
                     "ori %1, $0, 32\n\t"                                      \
                     "sub %1, %1, %4\n\t"                                      \
                     "mfhi %0\n\t"                                             \
                     "sllv %0, %0, %1\n\t"                                     \
                     "mflo %1\n\t"                                             \
                     "srlv %1, %1, %4\n\t"                                     \
                     "or %0, %0, %1"                                           \
                     : "=&r"(r_), "=&r"(t_)                                    \
                     : "r"(a), "r"(b), "r"(s));                                \
    r_;                                                                        \
  })

// HI and LO driven by hand, as the game's math does it: the divide or the
// multiply in one statement, each result moved out in its own, so GCC
// schedules other work between them (vecmath's MathDiv64, Matrix::RotationXYZ).
// A C division compiles to one insn, its quotient and remainder moved out
// together; a 64-bit product goes through a register pair.
#define DIV(a, b) __asm__ volatile("div\t$0,%0,%1" : : "r"(a), "r"(b))
#define DIVU(a, b) __asm__ volatile("divu\t$0,%0,%1" : : "r"(a), "r"(b))
#define MULT(a, b) __asm__ volatile("mult\t%0, %1" : : "r"(a), "r"(b))
#define MULTU(a, b) __asm__ volatile("multu\t%0, %1" : : "r"(a), "r"(b))
#define MFLO(x) __asm__ volatile("mflo %0" : "=r"(x))
#define MFHI(x) __asm__ volatile("mfhi %0" : "=r"(x))
// A square's 64 bits, signed or unsigned, as the game's asm macro: two nops
// before the mflo
#define SQR64(lo, hi, x)                                                       \
  __asm__ volatile("mult %2, %2\n\tnop\n\tnop\n\tmflo %0\n\tmfhi %1"           \
                   : "=r"(lo), "=r"(hi)                                        \
                   : "r"(x))
#define SQRU64(lo, hi, x)                                                      \
  __asm__ volatile("multu %2, %2\n\tnop\n\tnop\n\tmflo %0\n\tmfhi %1"          \
                   : "=r"(lo), "=r"(hi)                                        \
                   : "r"(x))

#endif
