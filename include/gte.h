#ifndef GTE_H
#define GTE_H

// The GTE (coprocessor 2), as the game's code drives it: single moves with
// registers GCC chooses, constants loaded through one register variable,
// and a few fixed sequences (docs/matching_techniques.md, "GTE code").

#define GTE_CTC2(v, r) __asm__ volatile("ctc2 %0, $" #r : : "r"(v))
#define GTE_MTC2(v, r) __asm__ volatile("mtc2 %0, $" #r : : "r"(v))
#define GTE_CFC2(v, r) __asm__ volatile("cfc2 %0, $" #r : "=r"(v))
#define GTE_MFC2(v, r) __asm__ volatile("mfc2 %0, $" #r : "=r"(v))

// The rotation matrix, from its first 5 words (the 3x3 shorts)
#define GTE_SET_ROT(m)                                                         \
  __asm__ volatile("lw $5, 0(%0)\n\tlw $6, 4(%0)\n\t"                          \
                   "ctc2 $5, $0\n\tctc2 $6, $1\n\t"                            \
                   "lw $5, 8(%0)\n\tlw $6, 12(%0)\n\tctc2 $5, $2\n\t"          \
                   "lw $5, 16(%0)\n\tctc2 $6, $3\n\tctc2 $5, $4"               \
                   :                                                           \
                   : "r"(m)                                                    \
                   : "$5", "$6")
// The same through $v1 and $a0 (chunk_07's particles)
#define GTE_SET_ROT_VA(m)                                                      \
  __asm__ volatile("lw $3, 0(%0)\n\tlw $4, 4(%0)\n\t"                          \
                   "ctc2 $3, $0\n\tctc2 $4, $1\n\t"                            \
                   "lw $3, 8(%0)\n\tlw $4, 12(%0)\n\tctc2 $3, $2\n\t"          \
                   "lw $3, 16(%0)\n\tctc2 $4, $3\n\tctc2 $3, $4"               \
                   :                                                           \
                   : "r"(m)                                                    \
                   : "$3", "$4")
// The same through $a2 and $a3 (chunk_03's CobjetScreenPosition)
#define GTE_SET_ROT_A23(m)                                                     \
  __asm__ volatile("lw $6, 0(%0)\n\tlw $7, 4(%0)\n\t"                          \
                   "ctc2 $6, $0\n\tctc2 $7, $1\n\t"                            \
                   "lw $6, 8(%0)\n\tlw $7, 12(%0)\n\tctc2 $6, $2\n\t"          \
                   "lw $6, 16(%0)\n\tctc2 $7, $3\n\tctc2 $6, $4"               \
                   :                                                           \
                   : "r"(m)                                                    \
                   : "$6", "$7")
// The rotation and translation, from a matrix's 8 words (through $v0
// and $v1)
#define GTE_SET_RT_V(m)                                                        \
  __asm__ volatile("lw $2, 0(%0)\n\tlw $3, 4(%0)\n\t"                          \
                   "ctc2 $2, $0\n\tctc2 $3, $1\n\t"                            \
                   "lw $2, 8(%0)\n\tlw $3, 12(%0)\n\tctc2 $2, $2\n\t"          \
                   "lw $2, 16(%0)\n\tctc2 $3, $3\n\tctc2 $2, $4\n\t"           \
                   "lw $3, 20(%0)\n\tlw $2, 24(%0)\n\tctc2 $3, $5\n\t"         \
                   "lw $3, 28(%0)\n\tctc2 $2, $6\n\tctc2 $3, $7"               \
                   :                                                           \
                   : "r"(m)                                                    \
                   : "$2", "$3")

// The translation
#define GTE_SET_TRANS(x, y, z)                                                 \
  __asm__ volatile("ctc2 %0, $5\n\tctc2 %1, $6\n\tctc2 %2, $7"                 \
                   :                                                           \
                   : "r"(x), "r"(y), "r"(z))
// The translation cleared: one operand for the three moves, so reload loads
// the 0 into one register (three operands of 0 take three: chunk_07's
// Particles::DrawLines)
#define GTE_SET_TRANS_0()                                                      \
  __asm__ volatile("ctc2 %0, $5\n\tctc2 %0, $6\n\tctc2 %0, $7" : : "r"(0))
// V0, from its words
#define GTE_SET_V0(xy, z)                                                      \
  __asm__ volatile("mtc2 %0, $0\n\tmtc2 %1, $1" : : "r"(xy), "r"(z))
// The background colour (the mvmva addend with cv 1)
#define GTE_SET_BK(r, g, b)                                                    \
  __asm__ volatile("ctc2 %0, $13\n\tctc2 %1, $14\n\tctc2 %2, $15"              \
                   :                                                           \
                   : "r"(r), "r"(g), "r"(b))
// The light matrix, from its 5 words
#define GTE_SET_LIGHT(a, b, c, d, e)                                           \
  __asm__ volatile("ctc2 %0, $8\n\tctc2 %1, $9\n\tctc2 %2, $10\n\tctc2 %3, "   \
                   "$11\n\tctc2 %4, $12"                                       \
                   :                                                           \
                   : "r"(a), "r"(b), "r"(c), "r"(d), "r"(e))
// The light matrix's 5 words, then the background colour, in one statement
#define GTE_SET_LIGHT_BK(a, b, c, d, e, r, g, bl)                              \
  __asm__ volatile("ctc2 %0, $8\n\tctc2 %1, $9\n\tctc2 %2, $10\n\tctc2 %3, "   \
                   "$11\n\tctc2 %4, $12\n\t"                                   \
                   "ctc2 %5, $13\n\tctc2 %6, $14\n\tctc2 %7, $15"              \
                   :                                                           \
                   : "r"(a), "r"(b), "r"(c), "r"(d), "r"(e), "r"(r), "r"(g),   \
                     "r"(bl))
// MAC1 and MAC3
#define GTE_GET_MAC13(x, z)                                                    \
  __asm__ volatile("mfc2 %0, $25\n\tmfc2 %1, $27" : "=r"(x), "=r"(z))
// The Z averages' scale factors
#define GTE_SET_ZSF(a, b)                                                      \
  __asm__ volatile("ctc2 %0, $29\n\tctc2 %1, $30" : : "r"(a), "r"(b))
// The same, read: ZSF3 into a, ZSF4 into b. The outputs are listed b first,
// which gives the original's saved registers (chunk_53's ModelDrawFT4Faces).
#define GTE_GET_ZSF(a, b)                                                      \
  __asm__ volatile("cfc2 %1, $29\n\tcfc2 %0, $30" : "=r"(b), "=r"(a))

#define GTE_RTPS() __asm__("nop\n\tnop\n\t.word 0x4A180001")
#define GTE_RTPT() __asm__("nop\n\tnop\n\t.word 0x4A280030")
// rtpt without the two nops before it (libgte's gte_rtpt_b): chunk_52b's loops
// fill the load delay with their own instructions
#define GTE_RTPT_B() __asm__(".word 0x4A280030")
// The average of three or four Z values (SZ1-SZ3, SZ0-SZ3) into OTZ (register
// 7)
#define GTE_AVSZ3() __asm__(".word 0x4B58002D")
#define GTE_AVSZ4() __asm__(".word 0x4B68002E")
#define GTE_NCLIP() __asm__(".word 0x4B400006")
// The light matrix, from a matrix's first 5 words (through $v0 and $v1;
// the original declares only $v1 clobbered: FrustumCullBegin)
#define GTE_SET_LIGHT_M(m)                                                     \
  __asm__ volatile("lw $2, 0(%0)\n\tlw $3, 4(%0)\n\t"                          \
                   "ctc2 $2, $8\n\tctc2 $3, $9\n\t"                            \
                   "lw $2, 8(%0)\n\tlw $3, 12(%0)\n\tctc2 $2, $10\n\t"         \
                   "lw $2, 16(%0)\n\tctc2 $3, $11\n\tctc2 $2, $12"             \
                   :                                                           \
                   : "r"(m)                                                    \
                   : "$3")
// The light matrix times IR, nothing added (mvmva 1, 1, 3, 3, 0)
#define GTE_MVMVA_LIR() __asm__("nop\n\tnop\n\t.word 0x4A4BE012")
// The light matrix times IR, plus the background colour (mvmva 1, 1, 3, 1, 0)
#define GTE_MVMVA_LIRBK() __asm__("nop\n\tnop\n\t.word 0x4A4BA012")
// IR1-IR3
#define GTE_SET_IR(x, y, z)                                                    \
  __asm__ volatile("mtc2 %0, $9\n\tmtc2 %1, $10\n\tmtc2 %2, $11"               \
                   :                                                           \
                   : "r"(x), "r"(y), "r"(z))
// MAC1-MAC3
#define GTE_GET_MAC(x, y, z)                                                   \
  __asm__ volatile("mfc2 %0, $25\n\tmfc2 %1, $26\n\tmfc2 %2, $27"              \
                   : "=r"(x), "=r"(y), "=r"(z))
// The light matrix times V0, plus the translation (mvmva 1, 1, 0, 1, 0)
#define GTE_MVMVA_LV0TR() __asm__("nop\n\tnop\n\t.word 0x4A4A2012")
// IR1-IR3 squared into MAC1-MAC3 (sqr 0)
// A GTE data register loaded from or stored to memory (off(p))
#define GTE_LWC2(r, off, p)                                                    \
  __asm__ volatile("lwc2 $" #r ", " #off "(%0)" : : "r"(p))
#define GTE_SWC2(r, off, p)                                                    \
  __asm__ volatile("swc2 $" #r ", " #off "(%0)" : : "r"(p) : "memory")
// Depth cueing of the colour in RGB with the one in RFC/GFC/BFC (here
// register 28's), by IR0
#define GTE_DPCL() __asm__("nop\n\tnop\n\t.word 0x4A680029")
#define GTE_SQR0() __asm__("nop\n\tnop\n\t.word 0x4AA00428")
// The leading zeros (or ones) of a value: LZCS in, two instructions, LZCR out
#define GTE_LZC(r, v)                                                          \
  __asm__ volatile("mtc2 %1, $30\n\tnop\n\tnop\n\tmfc2 %0, $31"                \
                   : "=r"(r)                                                   \
                   : "r"(v))

#endif
