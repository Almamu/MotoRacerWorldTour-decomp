#include "common.h"

/* chunk_60's func_8008A70C, built with -fno-rerun-cse-after-loop
 * (docs/matching/issue-61-langimg-chunk60.md). */

extern "C" {
// A pool of 0x68-byte items
struct Pool60 {
    int m_00;
    u8 *m_items;
    u8 **m_free;
    short m_0C, m_0E;
};
// An item of 36 bytes in a list
struct T36 {
    T36 *m_next;
    T36 *m_prev;
    void *m_08;
    int m_0C, m_10, m_14;
    u8 m_18[0xC];
    T36() {
    }
};
// What a holder is set up for
struct Cfg60 {
    u8 m_00[0x18];
    int m_18;
    u8 m_1C[0xC];
    struct Model60 *m_28;
};
// A model: whether its frames are 12 bytes (1) or 8, and the frames
struct Model60 {
    u8 m_00[0x16];
    u8 m_16;
    u8 m_17;
    u8 *m_18;
};
// A pooled item (0x68 bytes, func_80089F5C's), linked in its pool's list
struct Node68 {
    Node68 *m_00; // the newer
    Node68 *m_04; // the older
    T36 *m_08;
    int m_0C[8];
    u8 m_2C[2];
    u8 m_2E, m_2F;
    short *m_30;
    u8 m_34, m_35;
    u8 m_36, m_37;
    u8 *m_38;
    Node68 **m_3C;
    short m_40;
};
// An entry of the game's table at 0xC70's 0x50 (16 bytes)
struct Spr60 {
    short m_00; // its frame
    short m_02; // its id
    u8 m_04, m_05;
    short m_06;
    Node68 *m_08[2]; // per holder
};
struct Tbl60 {
    u8 m_00[0x50];
    Spr60 *m_50;
    u8 m_54[4];
    short *m_58;
};
struct Game60 {
    u8 m_00[0xC70];
    Tbl60 *m_C70;
};
extern Game60 *D_800C5E14;
// What func_8008A70C is given: the entry's index at 0xA
struct Want60 {
    u8 m_00[0xA];
    short m_0A;
};
struct Hold60 {
    int m_00;
    Cfg60 *m_04;
    u16 m_08;
    u8 m_0A[2];
    u8 m_0C[0x20];
    u8 m_2C[0x10];
    u8 m_3C[0x10];
    u8 m_4C[0x10];
};

struct Ids60;
T36 *func_80089CF4(Ids60 *o, int i);
void func_8008A70C(Hold60 *h, Want60 *w);
}

// An item taken from the pool and put at the head of its list, or 0
static inline Node68 *Take60(Pool60 *p) {
    Node68 *n;

    if (!p->m_0C) {
        return 0;
    }
    n = (Node68 *)p->m_free[--p->m_0C];
    n->m_00 = 0;
    n->m_04 = (Node68 *)p->m_00;
    if (p->m_00) {
        ((Node68 *)p->m_00)->m_00 = n;
    }
    p->m_00 = (int)n;
    return n;
}

#ifdef NON_MATCHING
// A sprite's node taken from the holder's pool (Take60) and filled from the game's table. With the chunk's -fno-rerun-cse-after-loop, 14 off when aligned: global CSE's PRE copies the test's load of h->m_00 into the register the slot's last read reuses (one instruction more than the original, lw $v0 then addu $a0, $v0, $zero, where the original loads $a0), and the index is read before wide's test ($v1 for $v0).
// Workaround (a permuter find): the last read of the index through a copy
// of h, g, which global CSE doesn't take for the test's h->m_00, so there's
// no PRE copy (12 to 5 off aligned). It reloads the index on both paths,
// though, one instruction short (131 of 132): the original reuses the test's
// load on the path where the node was there.
void func_8008A70C(Hold60 *h, Want60 *w) {
    Hold60 *g;

    if (D_800C5E14 && w) {
        Model60 *m = h->m_04->m_28;
        Tbl60 *b = D_800C5E14->m_C70;
        Spr60 *tbl = b->m_50;
        short *ids = b->m_58;
        int wide = m->m_16 == 1;
        u16 t = h->m_08;
        u8 *frames = m->m_18;
        Spr60 *e;
        Node68 *n;

        if (w->m_0A == -1) {
            return;
        }
        g = h;
        e = &tbl[w->m_0A];
        if (!e->m_08[h->m_00]) {
            n = Take60((Pool60 *)h->m_2C);
            if (!n) {
                return;
            }
            e->m_08[h->m_00] = n;
            n->m_37 = 0;
            n->m_2E = 0;
            n->m_2F = 0;
            *(short *)n->m_2C = t - 2;
            n->m_34 = e->m_05;
            n->m_35 = e->m_04;
            n->m_0C[0] = 0;
            n->m_0C[2] = 0;
            n->m_0C[4] = 0;
            n->m_0C[6] = 0;
            n->m_0C[1] = 0;
            n->m_0C[3] = 0;
            n->m_0C[5] = 0;
            n->m_0C[7] = 0;
            n->m_30 = &ids[e->m_06];
            if (wide) {
                n->m_38 = frames + e->m_00 * 12;
            } else {
                n->m_38 = frames + e->m_00 * 8;
            }
            n->m_08 = func_80089CF4((Ids60 *)h->m_0C, e->m_02);
            n->m_40 = e->m_02;
            n->m_3C = &e->m_08[h->m_00];
        }
        *(short *)e->m_08[g->m_00]->m_2C = t;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_60b", func_8008A70C);
#endif
