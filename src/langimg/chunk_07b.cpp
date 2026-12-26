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
#include "match.h"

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
 * Group D53: the packet advanced before the count's test (the original's add is in its delay
 * slot; the test's local then leaves $a3 to the node's pointer, and the packet takes $a2
 * unpinned), n's test in a do { } while (0), the constants in variables (pinned or left without
 * a register, see below) and size and xy0 pinned: 32 aligned, 282 instructions.
 * Group D57: the two constants' sets unraised (OPAQUE), size = 1 before the moves, and the
 * stores' and node sums' order from a search: 24 aligned.
 * Group D62: each arm's stores in the original's order (the gouraud arm's two colours, its two
 * codes, then the tag and the sprite's words; the flat arm's in packet order): 18 aligned.
 * Group D64: the node steps in variables set twice (the loads in the original's order), x's low
 * half and x1 kept live past their ors, and rtpt with one nop before it: 4 aligned.
 * Group D69 (matched): x's low half one global pseudo for both nodes, and dy kept live past its
 * andi (once at the first node, twice in the loop), so dy outranks it in global alloc, takes $v0,
 * and the low half takes $v1, as the original. */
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
// rtpt with one nop before it, as chunk_54's GTE_RTPS_1: the original has a nop between next's
// lh and the rtpt that nothing needs, and maspsx puts none before a .word (D64)
#define GTE_RTPT_1() __asm__ volatile("nop\n\t.word 0x4A280030")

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
    u_long *pk; // $a2, as the original, once advanced before the count's test (D53)
    int n;
    int i;
    SkidSprite *spr;
    // A workaround (D53): the first test's -32000 in a variable that gets no register, so
    // reload loads it into the spill register $s6 at the test, as the original (likely a
    // constant there that loop.c hoisted and global alloc left without a register)
    int none0 = SKID_NONE;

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

            if (*(s8 *)seen != 0 && (next = s->m_first) != none0) {
                // pinned (D53): size, the node loop's -32000 and the gouraud quad's colour in the
                // original's $t0, $s5 and $s7 (free, size takes $t5 after next, x, y and z, and
                // the two constants rank below the z field's pointer, which then keeps $s5 where
                // the original's is spilled from $s6)
                register int size asm("$8") = 0;
                register int none asm("$21") = SKID_NONE;
                register u32 gt asm("$23") = 0x3E000000;
                // A workaround (D53): the two codes in variables that get no register, so they
                // are loaded into the spill register $s6 at their stores, as the original
                u32 c0 = 0xC000000;
                u32 c1 = 0x9000000;
                int x = s->m_10.x;
                int y = s->m_10.y;
                int z = s->m_10.z;
                SkidNode *nd;
                register u32 xy0 asm("$15"); // pinned (D53): the original's $t7 (free, $t8)
                u32 xy1;
                // The node's x and y steps, set at the first node and in the loop (D64): set twice,
                // sched1 doesn't raise their loads, so the three loads keep the source's order
                // (m_06, the pinned z1's m_16, m_0E), as the original
                int dx;
                int dy;
                // x's low half, set at the first node and in the loop (D69): one global pseudo, which
                // global alloc puts in $v1 once dy (kept live past it below) has taken $v0
                u32 lo;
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
                dx = nd->m_06;
                x += dx;
                z1 = nd->m_16; // loaded into z1, as the original's $t1
                dy = nd->m_0E;
                y += dy;
                z += z1;
                {
                    // A workaround (D64): x's low half kept live past the or (an empty asm, no
                    // code), so it doesn't take the pinned xy0's $t7 (dying in the or that sets
                    // it); the same for x1 and its andi. And (D69) dy kept live past the andi, so
                    // the two conflict and lo takes $v1 while dy keeps $v0, as the original (its
                    // add comes after the andi there); the reads also weigh dy above lo in global
                    // alloc (once here, twice in the loop: 4 aligned with one, 12 with none)
                    lo = x & 0xFFFF;
                    KEEP_LIVE(dy);
                    xy0 = lo | (y << 16);
                    KEEP_LIVE(lo);
                }
                {
                    int x1 = (s8)nd->m_1E;
                    x1 += x;
                    z1 = (s8)nd->m_1F + z;
                    xy1 = (x1 & 0xFFFF) | (y << 16);
                    KEEP_LIVE(x1);
                }
                // A workaround (D57): each constant's register set a second time (an empty asm),
                // so sched1 doesn't raise its set (a hard register set once in the function is
                // a birth) to the end of the block; unraised, the two sets go first after size = 0,
                // as the original
                OPAQUE(none);
                OPAQUE(gt);
                do {
                    GTE_MTC2(xy0, 0);
                    GTE_MTC2(z, 1);
                    GTE_MTC2(xy1, 2);
                    GTE_MTC2(z1, 3);
                    GTE_MTC2(xy1, 4);
                    GTE_MTC2(z1, 5);
                    next = nd->m_next;
                    GTE_RTPT_1();
                    nd += next;
                    if (next != none) {
                        // The first node's sums again (D64)
                        dx = nd->m_06;
                        x += dx;
                        z1 = nd->m_16;
                        dy = nd->m_0E;
                        y += dy;
                        z += z1;
                        {
                            lo = x & 0xFFFF;
                            KEEP_LIVE(dy);
                            KEEP_LIVE(dy);
                            xy0 = lo | (y << 16);
                            KEEP_LIVE(lo);
                        }
                        {
                            int x1 = (s8)nd->m_1E;
                            x1 += x;
                            z1 = (s8)nd->m_1F + z;
                            xy1 = (x1 & 0xFFFF) | (y << 16);
                            KEEP_LIVE(x1);
                        }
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
                        // Each arm's stores in the original's order (D62; D57's search had found
                        // the node sums' order above): the spill register's reloads follow it
                        if (next == none) {
                            pk[1] = gt;
                            pk[4] = gt;
                            pk[7] = code;
                            pk[10] = code;
                            pk[0] = c0;
                            pk[3] = uv0;
                            pk[6] = tp;
                            pk[9] = uv2;
                            pk[12] = uv3;
                            GTE_SWC2(12, 8, pk);
                            GTE_SWC2(13, 20, pk);
                            size = 0x34;
                            pk[8] = sx0;
                            pk[11] = sx1;
                        } else {
                            pk[0] = c1;
                            pk[1] = code;
                            pk[3] = uv0;
                            pk[5] = tp;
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
                        ADD_PRIM(ot + oz, pk);
                        // Advanced before the test (D53): the original's add is in the test's
                        // delay slot, so gPacketNext is past the last quad
                        pk = (u_long *)((u8 *)pk + size);
                        // In a do { } while (0) (D53): n's references weigh more, so it ranks
                        // above s and i and takes $s0, as the original
                        do {
                            if (++n > 200) {
                                goto done;
                            }
                        } while (0);
                    }
                    // Before the moves (D57): reorg then takes it into the size test's delay slot
                    size = 1;
                    GTE_MFC2(sx0, 12);
                    GTE_MFC2(sx1, 13);
                } while (next != none);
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
