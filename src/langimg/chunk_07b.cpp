#include "common.h"
#include "langimg/frustum.h"
#include "langimg/race.h"
#include "langimg/cobjet.h"
#include "langimg/ui.h"
#include "langimg/particle.h"
#include "langimg/skidmark.h"
#include "gte.h"
#include "mulshift.h"
#include "langimg/vecmath.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses: SkidMarksDrawSeen alone,
 * cut from chunk_07 for its flags (docs/matching/issue-8-langimg-chunk07.md). */

/* (chunk_07's copy) GTE_SET_ROT_VA with each of its ten instructions an asm of its own,
 * and GTE_SET_TRANS_0 as three GTE_CTC2s: the same code, but more insns
 * in the RTL, which lengthens the lives of the loop counters set before
 * them (ParticlesDrawStreaks's i, ParticlesDrawLines's count) and moves them below the
 * camera's position and the &m_prev.vz giv in global alloc's order, as in
 * the original (group 1ak, found by comparing the two twins) */
#define GTE_SET_ROT_VA_SPLIT(m) \
    __asm__ volatile("lw $3, 0(%0)" : : "r"(m) : "$3"); \
    __asm__ volatile("lw $4, 4(%0)" : : "r"(m) : "$4"); \
    __asm__ volatile("ctc2 $3, $0"); \
    __asm__ volatile("ctc2 $4, $1"); \
    __asm__ volatile("lw $3, 8(%0)" : : "r"(m) : "$3"); \
    __asm__ volatile("lw $4, 12(%0)" : : "r"(m) : "$4"); \
    __asm__ volatile("ctc2 $3, $2"); \
    __asm__ volatile("lw $3, 16(%0)" : : "r"(m) : "$3"); \
    __asm__ volatile("ctc2 $4, $3"); \
    __asm__ volatile("ctc2 $3, $4")
#define GTE_SET_TRANS_0_SPLIT() \
    GTE_CTC2(0, 5); \
    GTE_CTC2(0, 6); \
    GTE_CTC2(0, 7)

#ifdef NON_MATCHING
/* Compiled, not hand-written (group D22): this draft gives the original's frame, its eleven
 * spill slots in the same places (0 to 0x28: the camera's position, len, the OT, the sprite's
 * three words, the two restart pointers, the z field's pointer) and its first 95 instructions
 * exactly, the $s6 spill register included, once built with split addresses: the original
 * splits D_800CC0E8's %hi and %lo into two registers, while SkidMarksCull before it needs
 * chunk_07's unsplit addresses, hence this chunk of its own (group D22b). 190 aligned as D22
 * left it; next read before its test (next's own register, $t2, as the original) 187; a greedy
 * sweep's do { } while (0)s, a split and swaps 110 (they move loop weights, not the original's
 * shape). Group D50: the mark's coordinates shifted in place, the node's address after them,
 * its m_16 read into z1, and pins for the packet ($a2), z1 and the two corners: 62 aligned
 * (tp now in $fp and the z field's pointer spilled, as the original). 281 instructions to 282.
 * Left: the node's pointer takes $t0 for the original's $a3 (the n > 200 test's local holds $a3)
 * and xy0 $s0 for $t7, so n is in $s5 and -32000 in $s7 (the original's $s0 and $s5); 0x3E000000
 * gets no register (the original's $s7), and the two constants are set late in the mark's block
 * (loop's hoisting) where the original sets them first. */
// The skid marks' sprite: uv0 and clut, uv1 and tpage, uv2, uv3
struct SkidSprite {
    u32 m_00;
    u32 m_04;
    u16 m_08;
    u16 m_0A;
};
extern "C" SkidSprite *D_800CC0E8[];
// The pool and the count of quads SkidMarksDrawSeen leaves after it
struct SkidMarksDrawn {
    SkidMarks m;
    int m_drawn; // 0x12CC
};

/* The marks seen drawn, newest first, each node a quad from the previous
 * node's two ends to its own (a gouraud one fading to black for the last),
 * 200 quads at most. */
void SkidMarksDrawSeen(SkidMarks *p, u8 *seen_) {
    register u8 *seen asm("$5") = seen_; // pinned: kept in $a1, as the original
    Camera *cam = gCamera;
    CameraLens *lens;
    int k;
    int cx;
    int cy;
    int cz;
    int len;
    u_long *ot;
    u32 uv0;
    u32 uv2;
    u32 uv3;
    SkidMark *end;
    u8 *seenEnd;
    SkidMark *s;
    u32 tp;
    register u32 code asm("$25"); // pinned: $t9, as the original
    // pinned: $a2, as the original (D50; free, the node block's locals and the comparison's
    // pick other registers, and nd, next and the corners then the original's t registers)
    register u_long *pk asm("$6");
    int n;
    int i;
    SkidSprite *spr;

    cx = cam->m_pos.vx;
    cy = cam->m_pos.vy;
    cz = cam->m_pos.vz;
    cx >>= 5;
    cy >>= 5;
    cz >>= 5;
    GTE_SET_ROT_VA_SPLIT(&cam->m_view);
    GTE_SET_TRANS_0_SPLIT();
    do {
        lens = cam->m_lens;
    } while (0);
    k = lens->m_1C << 16;
    {
        int h = lens->m_14 << 11;
        GTE_SET_ZSF(k / ((lens->m_14 << 12) + h), k / (lens->m_14 << 13));
    }
    code = 0x2E202020;
    spr = D_800CC0E8[0];
    s = &p->m_marks[200];
    ot = gOt;
    seen += 200;
    seenEnd = seen;
    end = s;
    ot -= 50;
    len = gOtBuffer->m_len;
    uv0 = spr->m_00;
    n = 0;
    uv2 = spr->m_08;
    i = 200;
    uv3 = spr->m_0A;
    pk = (u_long *)gPacketNext;
    tp = spr->m_04 | 0x400000;
    for (;;) {
        for (; i != 0; i--) {
            seen--;
            s--;
            int next;

            if (*(s8 *)seen != 0 && (next = s->m_first) != SKID_NONE) {
                int size = 0;
                u32 gt = 0x3E000000;
                int x = s->m_10.x;
                int y = s->m_10.y;
                int z = s->m_10.z;
                SkidNode *nd;
                u32 xy0;
                u32 xy1;
                // pinned (D50): the original's $t1 (z1, also the m_16 loads' register), $s3 and
                // $s4 (the corners, ahead of the constants and the z field's pointer for the s
                // registers, so tp takes $fp and the z field's pointer is spilled, as the original)
                register int z1 asm("$9");
                register u32 sx0 asm("$19");
                register u32 sx1 asm("$20");

                // Shifted in place, then the node's address (D50: the original's order)
                x <<= 7;
                x -= cx;
                y <<= 7;
                y -= cy;
                z <<= 7;
                z -= cz;
                nd = &p->m_nodes[next];
                z1 = nd->m_16; // loaded into z1, as the original's $t1
                x += nd->m_06;
                y += nd->m_0E;
                z += z1;
                do {
                    xy0 = (x & 0xFFFF) | (y << 16);
                } while (0);
                {
                    int x1 = (s8)nd->m_1E;
                    x1 += x;

                    z1 = (s8)nd->m_1F + z;
                    xy1 = (x1 & 0xFFFF) | (y << 16);
                }
                do {
                    GTE_MTC2(xy0, 0);
                    GTE_MTC2(z, 1);
                    GTE_MTC2(xy1, 2);
                    GTE_MTC2(z1, 3);
                    GTE_MTC2(xy1, 4);
                    GTE_MTC2(z1, 5);
                    next = nd->m_next;
                    GTE_RTPT_B();
                    nd += next;
                    if (next != SKID_NONE) {
                        z1 = nd->m_16;
                        y += nd->m_0E;
                        x += nd->m_06;
                        z += z1;
                        do {
                            xy0 = (x & 0xFFFF) | (y << 16);
                        } while (0);
                        z1 = (s8)nd->m_1F + z;
                        xy1 = (((s8)nd->m_1E + x) & 0xFFFF) | (y << 16);
                    }
                    {
                        int flag;

                        GTE_CFC2(flag, 31);
                        if (flag) {
                            size = 0;
                            continue;
                        }
                    }
                    if (size) {
                        int lim;
                        int oz;

                        GTE_AVSZ3();
                        lim = len - 5;
                        if (next == SKID_NONE) {
                            pk[3] = uv0;
                            pk[0] = 0xC000000;
                            pk[1] = gt;
                            pk[4] = gt;
                            pk[6] = tp;
                            pk[7] = code;
                            pk[9] = uv2;
                            pk[10] = code;
                            pk[12] = uv3;
                            GTE_SWC2(12, 8, pk);
                            GTE_SWC2(13, 20, pk);
                            size = 0x34;
                            pk[8] = sx0;
                            pk[11] = sx1;
                        } else {
                            pk[0] = 0x9000000;
                            pk[1] = code;
                            do {
                                pk[5] = tp;
                            } while (0);
                            pk[3] = uv0;
                            pk[7] = uv2;
                            pk[9] = uv3;
                            GTE_SWC2(12, 8, pk);
                            GTE_SWC2(13, 16, pk);
                            size = 0x28;
                            pk[6] = sx0;
                            pk[8] = sx1;
                        }
                        GTE_MFC2(oz, 7);
                        if (oz >= lim) {
                            oz = len - 6;
                        }
                        do {
                            ADD_PRIM(ot + oz, pk);
                        } while (0);
                        if (++n > 200) {
                            goto done;
                        }
                        pk = (u_long *)((u8 *)pk + size);
                    }
                    GTE_MFC2(sx0, 12);
                    size = 1;
                    GTE_MFC2(sx1, 13);
                } while (next != SKID_NONE);
            }
        }
        if (s == p->m_marks && p->m_nextMark != 0) {
            i = 200 - p->m_nextMark;
            s = end;
            seen = seenEnd;
            continue;
        }
        break;
    }
done:
    ((SkidMarksDrawn *)p)->m_drawn = n;
    gPacketNext = (u8 *)pk;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_07b", SkidMarksDrawSeen);
#endif
