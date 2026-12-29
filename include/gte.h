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
// GTE_SET_ROT_VA with each of its ten instructions an asm of its own, and
// GTE_SET_TRANS_0 as three GTE_CTC2s: the same code, but more insns in the
// RTL, which lengthens the lives of the loop counters set before them
// (Particles::DrawStreaks's i, Particles::DrawLines's count,
// SkidMarks::DrawSeen) and moves them below the camera's position and the
// &m_prev.vz giv in global alloc's order, as in the original (group 1ak,
// found by comparing the two twins)
#define GTE_SET_ROT_VA_SPLIT(m)                                                \
  __asm__ volatile("lw $3, 0(%0)" : : "r"(m) : "$3");                          \
  __asm__ volatile("lw $4, 4(%0)" : : "r"(m) : "$4");                          \
  __asm__("ctc2 $3, $0");                                                      \
  __asm__("ctc2 $4, $1");                                                      \
  __asm__ volatile("lw $3, 8(%0)" : : "r"(m) : "$3");                          \
  __asm__ volatile("lw $4, 12(%0)" : : "r"(m) : "$4");                         \
  __asm__("ctc2 $3, $2");                                                      \
  __asm__ volatile("lw $3, 16(%0)" : : "r"(m) : "$3");                         \
  __asm__("ctc2 $4, $3");                                                      \
  __asm__("ctc2 $3, $4")
#define GTE_SET_TRANS_0_SPLIT()                                                \
  GTE_CTC2(0, 5);                                                              \
  GTE_CTC2(0, 6);                                                              \
  GTE_CTC2(0, 7)
// The light matrix set from five words, read through "m" operands as
// GTE_SET_ROT_MEM below: the pointer then is a pseudo of its own, the
// original's $v0, not b's dying $s1 (MapMarkersSort, group D36b)
#define GTE_SET_LIGHT_MEM(m)                                                   \
  __asm__ volatile("lw $3, %0\n\tlw $4, %1\n\t"                                \
                   "ctc2 $3, $8\n\tctc2 $4, $9\n\t"                            \
                   "lw $3, %2\n\tlw $4, %3\n\tctc2 $3, $10\n\t"                \
                   "lw $3, %4\n\tctc2 $4, $11\n\tctc2 $3, $12"                 \
                   :                                                           \
                   : "m"(((int *)(m))[0]), "m"(((int *)(m))[1]),               \
                     "m"(((int *)(m))[2]), "m"(((int *)(m))[3]),               \
                     "m"(((int *)(m))[4])                                      \
                   : "$3", "$4")
// The rotation set from a matrix's five words, read through "m" operands: each
// is a reference to the matrix's pointer, which the original's priorities need
// (group D36)
#define GTE_SET_ROT_MEM(m)                                                     \
  __asm__ volatile("lw $2, %0\n\tlw $3, %1\n\t"                                \
                   "ctc2 $2, $0\n\tctc2 $3, $1\n\t"                            \
                   "lw $2, %2\n\tlw $3, %3\n\tctc2 $2, $2\n\t"                 \
                   "lw $2, %4\n\tctc2 $3, $3\n\tctc2 $2, $4"                   \
                   :                                                           \
                   : "m"(((int *)(m))[0]), "m"(((int *)(m))[1]),               \
                     "m"(((int *)(m))[2]), "m"(((int *)(m))[3]),               \
                     "m"(((int *)(m))[4])                                      \
                   : "$2", "$3")
// The same through $a2 and $a3 (chunk_03's CobjetScreenPosition)
#define GTE_SET_ROT_A23(m)                                                     \
  __asm__ volatile("lw $6, 0(%0)\n\tlw $7, 4(%0)\n\t"                          \
                   "ctc2 $6, $0\n\tctc2 $7, $1\n\t"                            \
                   "lw $6, 8(%0)\n\tlw $7, 12(%0)\n\tctc2 $6, $2\n\t"          \
                   "lw $6, 16(%0)\n\tctc2 $7, $3\n\tctc2 $6, $4"               \
                   :                                                           \
                   : "r"(m)                                                    \
                   : "$6", "$7")
// The same through $v1 and $a2 (Matrix::Mul)
#define GTE_SET_ROT_VA2(m)                                                     \
  __asm__ volatile("lw $3, 0(%0)\n\tlw $6, 4(%0)\n\t"                          \
                   "ctc2 $3, $0\n\tctc2 $6, $1\n\t"                            \
                   "lw $3, 8(%0)\n\tlw $6, 12(%0)\n\tctc2 $3, $2\n\t"          \
                   "lw $3, 16(%0)\n\tctc2 $6, $3\n\tctc2 $3, $4"               \
                   :                                                           \
                   : "r"(m)                                                    \
                   : "$3", "$6")
// The same through two registers GCC picks, the second listed first ($v0 and
// $v1 in Matrix::Rotate)
#define GTE_SET_ROT_R(m)                                                       \
  do {                                                                         \
    int r0_, r1_;                                                              \
    __asm__ volatile("lw %1, 0(%2)\n\tlw %0, 4(%2)\n\t"                        \
                     "ctc2 %1, $0\n\tctc2 %0, $1\n\t"                          \
                     "lw %1, 8(%2)\n\tlw %0, 12(%2)\n\tctc2 %1, $2\n\t"        \
                     "lw %1, 16(%2)\n\tctc2 %0, $3\n\tctc2 %1, $4"             \
                     : "=&r"(r1_), "=&r"(r0_)                                  \
                     : "r"(m));                                                \
  } while (0)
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
// The far colour (RFC, GFC, BFC) cleared, the same way (WorldView::Draw)
#define GTE_SET_FC_0()                                                         \
  __asm__ volatile("ctc2 %0, $21\n\tctc2 %0, $22\n\tctc2 %0, $23" : : "r"(0))
// The depth cueing's DQA and DQB cleared, the same way (WorldView::Draw)
#define GTE_SET_DQ_0()                                                         \
  __asm__ volatile("ctc2 %0, $27\n\tctc2 %0, $28" : : "r"(0))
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

// GTE commands, by gte_macros.inc's names (the assembler macros every C
// object includes, asm_macros.h). A plain macro puts two nops before the
// command, as libgte's inline_c.h does; _B leaves them out, for code that
// fills the load delay with its own instructions (libgte's _b forms).
#define GTE_CMD(c) __asm__("nop\n\tnop\n\t" c)
#define GTE_CMD_B(c) __asm__(c)
// One nop only: where the original has a nop before the command that
// nothing needs (maspsx puts none before an asm statement), D64
#define GTE_CMD_1(c) __asm__("nop\n\t" c)
// MVMVA: the matrix mx (0 rotation, 1 light, 2 colour) times the vector v
// (0-2 V0-V2, 3 IR), plus the vector cv (0 translation, 1 background colour,
// 2 far colour, 3 none); sf 1 shifts the result right by 12, lm 1 clamps IR
// at 0
#define GTE_MVMVA_STR(sf, mx, v, cv, lm)                                       \
  "mvmva " #sf ", " #mx ", " #v ", " #cv ", " #lm
#define GTE_MVMVA(sf, mx, v, cv, lm) GTE_CMD(GTE_MVMVA_STR(sf, mx, v, cv, lm))
#define GTE_MVMVA_B(sf, mx, v, cv, lm)                                         \
  GTE_CMD_B(GTE_MVMVA_STR(sf, mx, v, cv, lm))
#define GTE_MVMVA_1(sf, mx, v, cv, lm)                                         \
  GTE_CMD_1(GTE_MVMVA_STR(sf, mx, v, cv, lm))
// The commands with an sf field: SQR (IR squared), OP (outer product), GPF
// and GPL (IR0 times IR, GPL plus MAC)
#define GTE_SQR(sf) GTE_CMD("sqr " #sf)
#define GTE_SQR_B(sf) GTE_CMD_B("sqr " #sf)
#define GTE_OP(sf) GTE_CMD("op " #sf)
#define GTE_OP_B(sf) GTE_CMD_B("op " #sf)
#define GTE_GPF(sf) GTE_CMD("gpf " #sf)
#define GTE_GPF_B(sf) GTE_CMD_B("gpf " #sf)
#define GTE_GPL(sf) GTE_CMD("gpl " #sf)
#define GTE_GPL_B(sf) GTE_CMD_B("gpl " #sf)

#define GTE_RTPS() GTE_CMD("rtps")
#define GTE_RTPS_B() GTE_CMD_B("rtps")
#define GTE_RTPS_1() GTE_CMD_1("rtps")
#define GTE_RTPT() GTE_CMD("rtpt")
#define GTE_RTPT_B() GTE_CMD_B("rtpt")
#define GTE_RTPT_1() GTE_CMD_1("rtpt")
// Depth cueing of the colour in RGB with the one in RFC/GFC/BFC (here
// register 28's), by IR0 (DPCL); of RGB itself (DPCS)
#define GTE_DPCL() GTE_CMD("dpcl")
#define GTE_DPCL_B() GTE_CMD_B("dpcl")
#define GTE_DPCS() GTE_CMD("dpcs")
#define GTE_DPCS_B() GTE_CMD_B("dpcs")
// The colour matrix times IR plus the background colour, times RGB (CC)
#define GTE_CC() GTE_CMD("cc")
#define GTE_CC_B() GTE_CMD_B("cc")
#define GTE_CC_1() GTE_CMD_1("cc")
// The average of three or four Z values (SZ1-SZ3, SZ0-SZ3) into OTZ (register
// 7), and the normal clipping of SXY0-SXY2 into MAC0; the game issues these
// without the nops
#define GTE_AVSZ3() GTE_CMD_B("avsz3")
#define GTE_AVSZ4() GTE_CMD_B("avsz4")
#define GTE_NCLIP() GTE_CMD_B("nclip")
// IR1-IR3 squared into MAC1-MAC3 (sqr 0)
#define GTE_SQR0() GTE_SQR(0)
// The light matrix times IR, nothing added (mvmva 1, 1, 3, 3, 0)
#define GTE_MVMVA_LIR() GTE_MVMVA(1, 1, 3, 3, 0)
// The light matrix times IR, plus the background colour (mvmva 1, 1, 3, 1, 0)
#define GTE_MVMVA_LIRBK() GTE_MVMVA(1, 1, 3, 1, 0)
// The light matrix times V0, plus the background colour (mvmva 1, 1, 0, 1, 0)
#define GTE_MVMVA_LV0BK() GTE_MVMVA(1, 1, 0, 1, 0)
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
// IR1-IR3
#define GTE_SET_IR(x, y, z)                                                    \
  __asm__ volatile("mtc2 %0, $9\n\tmtc2 %1, $10\n\tmtc2 %2, $11"               \
                   :                                                           \
                   : "r"(x), "r"(y), "r"(z))
// MAC1-MAC3
#define GTE_GET_MAC(x, y, z)                                                   \
  __asm__ volatile("mfc2 %0, $25\n\tmfc2 %1, $26\n\tmfc2 %2, $27"              \
                   : "=r"(x), "=r"(y), "=r"(z))
// A GTE data register loaded from or stored to memory (off(p))
#define GTE_LWC2(r, off, p)                                                    \
  __asm__ volatile("lwc2 $" #r ", " #off "(%0)" : : "r"(p))
#define GTE_SWC2(r, off, p)                                                    \
  __asm__ volatile("swc2 $" #r ", " #off "(%0)" : : "r"(p) : "memory")
// The leading zeros (or ones) of a value: LZCS in, two instructions, LZCR out
#define GTE_LZC(r, v)                                                          \
  __asm__ volatile("mtc2 %1, $30\n\tnop\n\tnop\n\tmfc2 %0, $31"                \
                   : "=r"(r)                                                   \
                   : "r"(v))

// The rotation, from a matrix's first 5 words, through $v0 and $v1
#define GTE_SET_ROT_V(m)                                                       \
  __asm__ volatile("lw $2, 0(%0)\n\tlw $3, 4(%0)\n\t"                          \
                   "ctc2 $2, $0\n\tctc2 $3, $1\n\t"                            \
                   "lw $2, 8(%0)\n\tlw $3, 12(%0)\n\tctc2 $2, $2\n\t"          \
                   "lw $2, 16(%0)\n\tctc2 $3, $3\n\tctc2 $2, $4"               \
                   :                                                           \
                   : "r"(m)                                                    \
                   : "$2", "$3")
// The same in a do { } while (0) (a macro's usual wrapper), which moves
// ModelDrawSprite's registers to the original's
#define GTE_SET_ROT_V_DO(m)                                                    \
  do {                                                                         \
    GTE_SET_ROT_V(m);                                                          \
  } while (0)
// The flags and MAC1 read in one statement: two registers live together
// (written as two moves, GCC gave them one register and the result $v0 first)
#define GTE_GET_FLAG_MAC1(f, m)                                                \
  __asm__ volatile("cfc2 %0, $31\n\tmfc2 %1, $25" : "=r"(f), "=r"(m))
// The rotation and translation made the light matrix and background colour,
// the rotation set to the identity and the translation cleared
#define GTE_LIGHT_FROM_RT()                                                    \
  __asm__ volatile("cfc2 $5, $0\n\tcfc2 $4, $1\n\tcfc2 $7, $2\n\tcfc2 $2, "    \
                   "$3\n\tcfc2 $3, $4\n\t"                                     \
                   "ctc2 $5, $8\n\tctc2 $4, $9\n\tctc2 $7, $10\n\tctc2 $2, "   \
                   "$11\n\tctc2 $3, $12\n\t"                                   \
                   "cfc2 $5, $5\n\tcfc2 $4, $6\n\tcfc2 $7, $7\n\t"             \
                   "ctc2 $5, $13\n\tctc2 $4, $14\n\tctc2 $7, $15\n\t"          \
                   "addiu $5, $0, 0x1000\n\taddu $4, $0, $0\n\t"               \
                   "ctc2 $5, $0\n\tctc2 $4, $1\n\tctc2 $5, $2\n\tctc2 $4, "    \
                   "$3\n\tctc2 $5, $4\n\t"                                     \
                   "ctc2 $4, $5\n\tctc2 $4, $6\n\tctc2 $4, $7"                 \
                   :                                                           \
                   :                                                           \
                   : "$2", "$3", "$4", "$5", "$7")
// V0-V2 from three SVECTORs, one word per asm: each pointer is then used twice,
// which weighs it for the register allocator as the original's (one asm for
// the six gave the vertex pointers rotated registers)
#define GTE_LDV3(a, b, c)                                                      \
  ({                                                                           \
    GTE_LWC2(0, 0, a);                                                         \
    GTE_LWC2(1, 4, a);                                                         \
    GTE_LWC2(2, 0, b);                                                         \
    GTE_LWC2(3, 4, b);                                                         \
    GTE_LWC2(4, 0, c);                                                         \
    GTE_LWC2(5, 4, c);                                                         \
  })
// SXY0-SXY2 stored the same way, one swc2 per asm (ModelDrawFT4's
// store pointer only gets the original's register so)
#define GTE_STSXY3(p, a, b, c)                                                 \
  ({                                                                           \
    GTE_SWC2(12, a, p);                                                        \
    GTE_SWC2(13, b, p);                                                        \
    GTE_SWC2(14, c, p);                                                        \
  })
// A vertex into V0 (lwc2)
#define GTE_LOAD_V0(p)                                                         \
  __asm__ volatile("lwc2 $0, 0(%0)\n\tlwc2 $1, 4(%0)" : : "r"(p))
// The translation, from 20.12 fixed point words to integers
#define GTE_SET_TRANS_V(m)                                                     \
  __asm__ volatile("lw $2, 20(%0)\n\tnop\n\tsra $2, $2, 4\n\tctc2 $2, $5\n\t"  \
                   "lw $3, 24(%0)\n\tnop\n\tsra $3, $3, 4\n\tctc2 $3, $6\n\t"  \
                   "lw $2, 28(%0)\n\tnop\n\tsra $2, $2, 4\n\tctc2 $2, $7"      \
                   :                                                           \
                   : "r"(m)                                                    \
                   : "$2", "$3")
// The light colour matrix, from a matrix's first 5 words (through $v0 and $v1)
#define GTE_SET_LCM_V(m)                                                       \
  __asm__ volatile("lw $2, 0(%0)\n\tlw $3, 4(%0)\n\t"                          \
                   "ctc2 $2, $16\n\tctc2 $3, $17\n\t"                          \
                   "lw $2, 8(%0)\n\tlw $3, 12(%0)\n\tctc2 $2, $18\n\t"         \
                   "lw $2, 16(%0)\n\tctc2 $3, $19\n\tctc2 $2, $20"             \
                   :                                                           \
                   : "r"(m)                                                    \
                   : "$2", "$3")
// The rotation matrix from m's first 5 words, through two registers GCC picks
// (the second listed first: $v0 and $v1 in Matrix::Rotate)
#define GTE_SET_ROT_R(m)                                                       \
  do {                                                                         \
    int r0_, r1_;                                                              \
    __asm__ volatile("lw %1, 0(%2)\n\tlw %0, 4(%2)\n\t"                        \
                     "ctc2 %1, $0\n\tctc2 %0, $1\n\t"                          \
                     "lw %1, 8(%2)\n\tlw %0, 12(%2)\n\tctc2 %1, $2\n\t"        \
                     "lw %1, 16(%2)\n\tctc2 %0, $3\n\tctc2 %1, $4"             \
                     : "=&r"(r1_), "=&r"(r0_)                                  \
                     : "r"(m));                                                \
  } while (0)
// The rotation matrix from m's first 5 words, through $v1 and $a2
#define GTE_SET_ROT_VA2(m)                                                     \
  __asm__ volatile("lw $3, 0(%0)\n\tlw $6, 4(%0)\n\t"                          \
                   "ctc2 $3, $0\n\tctc2 $6, $1\n\t"                            \
                   "lw $3, 8(%0)\n\tlw $6, 12(%0)\n\tctc2 $3, $2\n\t"          \
                   "lw $3, 16(%0)\n\tctc2 $6, $3\n\tctc2 $3, $4"               \
                   :                                                           \
                   : "r"(m)                                                    \
                   : "$3", "$6")
// Vectors 1 and 2 (as GTE_SET_V0)
#define GTE_SET_V1(xy, z)                                                      \
  __asm__ volatile("mtc2 %0, $2\n\tmtc2 %1, $3" : : "r"(xy), "r"(z))
#define GTE_SET_V2(xy, z)                                                      \
  __asm__ volatile("mtc2 %0, $4\n\tmtc2 %1, $5" : : "r"(xy), "r"(z))

#endif
