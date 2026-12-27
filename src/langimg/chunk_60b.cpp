#include "common.h"
#include "match.h"
#include "langimg/camera.h"
#include "langimg/frame.h"
#include "langimg/screen.h"
#include "langimg/display.h"
#include "psyq.h"
#include "gte.h"
#include "langimg/mr3.h"
#include "langimg/vecmath.h"

/* The views: chunk_60's tail (from PiecePoolInit), the old chunk_60b and chunk_60c. The first
 * object of a file that chunk_61 and chunk_61b (to its static initializer, WorldViewStaticInit) end,
 * which need flags of their own (docs/source_files.md); its data, the colours first, starts the
 * file's (docs/matching/issue-61-langimg-chunk60.md). */

extern "C" {
struct Node60;
struct Ent60 {
    Ent60 *m_prev;
    Ent60 *m_next;
    u8 m_08[4];
    struct Node60 *m_0C[2]; // per parity: nodes given back to the list at 0x3C
    struct Node60 *m_14[2];
    struct Node60 *m_1C[2]; // and to the list at 0x4C
    struct Node60 *m_24[2];
    u16 m_frame; // 0x2C
    s8 m_done[2];
    u8 m_30[5];
    s8 m_35;
    u8 m_36;
    u8 m_37; // bits 0 and 1: kept for each parity
    int m_38;
    int *m_3C;
    short m_40; // its id
};

// A list of nodes
struct Node60 {
    int m_00;
    Node60 *m_next;
};
// A model: whether its frames are 12 bytes (1) or 8, and the frames
struct Model60 {
    u8 m_00[0x16];
    u8 m_16;
    u8 m_17;
    u8 *m_18;
};
// A pooled item (0x68 bytes, NodePoolAlloc's), linked in its pool's list
struct Node68 {
    Node68 *m_00; // the newer
    Node68 *m_04; // the older
    WorldViewBlock *m_08;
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

void __builtin_delete(void *p);
void *__builtin_vec_new(unsigned int n);
void __builtin_vec_delete(void *p);
void *func_800B5990(int n, int size);
void *memset(void *p, int c, size_t n);
extern int gPacketNext_far; // gPacketNext by its second name, not one of the small globals
SECOND_NAME("gPacketNext_far", "gPacketNext");

// This file's own, on its entries and faces
void NodeListAddChain(PiecePool *l, Node60 *n);
void WorldViewMakePackets(WorldView *o, Ent60 *e, struct Face60 *f, int b);
}
// Four colours nothing reads, and the author's name
int D_800C8D0C[4] = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};
char *D_800C8D28 = "C.LOISEL";

int D_800C8D2C = 858;
s8 D_800C8D30 = 3;
s8 D_800C8D31 = 3;
PiecePool *PiecePoolInit(PiecePool *p) {
    memset(p, 0, 0x10);
    return p;
}

void PiecePoolDelete(PiecePool *p, int flags) {
    PiecePoolFree(p);
    if (flags & 1) {
        __builtin_delete(p);
    }
}

/* n items of size bytes (n up to 0x7FFF). */
void PiecePoolAlloc(PiecePool *o, int n, int size) {
    if (n > 0x7FFF) {
        n = 0x7FFF;
    }
    if (n < 0) {
        n = 0;
    }
    o->m_size = size;
    o->m_n = n;
    o->m_items = (u8 *)func_800B5990(n, size);
    o->m_free = (u8 **)func_800B5990(n, 4);
    PiecePoolReset(o);
}

void PiecePoolFree(PiecePool *p) {
    PiecePool *o = p;

    if (o->m_items) {
        free(o->m_items);
        o->m_items = 0;
    }
    if (o->m_free) {
        free(o->m_free);
        o->m_free = 0;
    }
    memset(o, 0, 0x10);
}

/* Every item free. */
void PiecePoolReset(PiecePool *o) {
    u8 *e = o->m_items;
    int i;

    o->m_nfree = o->m_n;
    for (i = 0; i < o->m_n; i++) {
        o->m_free[i] = e;
        e += o->m_size;
    }
}

IdTable *IdTableInit(IdTable *p) {
    memset(p, 0, 0x20);
    return p;
}

void IdTableDelete(IdTable *p, int flags) {
    IdTableFree(p);
    if (flags & 1) {
        __builtin_delete(p);
    }
}

void IdTableAlloc(IdTable *o, int n, int m, int a, int x) {
    o->m_blocks = (WorldBlock *)a;
    o->m_n = n;
    o->m_blockCount = m;
    o->m_points = (u8 *)x;
    o->m_refs = (IdRef *)__builtin_vec_new(m * sizeof(IdRef));
    o->m_free = (short *)__builtin_vec_new(n * sizeof(short));
    o->m_items = new WorldViewBlock[n];
    IdTableReset(o);
}

void IdTableFree(IdTable *p) {
    IdTable *o = p;

    if (o->m_refs) {
        __builtin_vec_delete(o->m_refs);
        o->m_refs = 0;
    }
    if (o->m_free) {
        __builtin_vec_delete(o->m_free);
        o->m_free = 0;
    }
    if (o->m_items) {
        __builtin_vec_delete(o->m_items);
        o->m_items = 0;
    }
    memset(o, 0, 0x20);
}

void IdTableReset(IdTable *o) {
    int i;

    o->m_last = 0;
    for (i = 0; i < o->m_n; i++) {
        o->m_free[i] = i;
    }
    for (i = 0; i < o->m_blockCount; i++) {
        *(int *)&o->m_refs[i] = 0;
    }
    o->m_nfree = o->m_n;
}

/* A reference to an id: its item, made the first time. The reference's
 * address is summed as an int, the index first (as a pointer sum the
 * array's address came first), and the item's address is summed again
 * for the return, after the stores. */
WorldViewBlock *IdTableRef(IdTable *o, int i) {
    IdRef *r = (IdRef *)(i * 4 + (int)o->m_refs);
    WorldViewBlock *t;
    int k;

    if (r->m_n > 0) {
        r->m_n++;
        return &o->m_items[o->m_refs[i].m_item];
    }
    if (o->m_nfree) {
        k = o->m_free[--o->m_nfree];
        r->m_n = 1;
        o->m_refs[i].m_item = k;
        t = &o->m_items[k];
        t->m_points = o->m_points + o->m_blocks[i].m_idx * 8;
        t->m_pos.vx = o->m_blocks[i].m_x << 12;
        t->m_pos.vy = 0;
        t->m_pos.vz = o->m_blocks[i].m_z << 12;
        t->m_next = 0;
        t->m_prev = o->m_last;
        o->m_last->m_next = t;
        o->m_last = t;
        return &o->m_items[k];
    }
    return 0;
}

/* An id released: its item unlinked and its index free again. */
void IdTableRelease(IdTable *o, int i) {
    o->m_refs[i].m_n--;
    if (!o->m_refs[i].m_n) {
        WorldViewBlock *t = &o->m_items[o->m_refs[i].m_item];

        if (t->m_prev) {
            t->m_prev->m_next = t->m_next;
        }
        if (t->m_next) {
            t->m_next->m_prev = t->m_prev;
        } else {
            o->m_last = t->m_prev;
        }
        o->m_free[o->m_nfree++] = o->m_refs[i].m_item;
    }
}

NodePool *NodePoolInit(NodePool *p) {
    memset(p, 0, 0x10);
    return p;
}

void NodePoolDelete(NodePool *p, int flags) {
    NodePoolFree(p);
    if (flags & 1) {
        __builtin_delete(p);
    }
}

void NodePoolAlloc(NodePool *p, int n) {
    p->m_0E = n;
    p->m_items = (u8 *)func_800B5990(n, 0x68);
    p->m_free = (u8 **)func_800B5990(n, 4);
    NodePoolReset(p);
}

void NodePoolFree(NodePool *q) {
    NodePool *p = q;

    if (p->m_items) {
        free(p->m_items);
        p->m_items = 0;
    }
    if (p->m_free) {
        free(p->m_free);
        p->m_free = 0;
    }
    memset(p, 0, 0x10);
}

/* Every item free. */
void NodePoolReset(NodePool *p) {
    u8 *e = p->m_items;
    int i;

    p->m_00 = 0;
    p->m_0C = p->m_0E;
    for (i = 0; i < p->m_0E; i++) {
        p->m_free[i] = e;
        e += 0x68;
    }
}

WorldView *WorldViewInit(WorldView *h) {
    IdTableInit(&h->m_blocks);
    NodePoolInit(&h->m_sectors);
    PiecePoolInit(&h->m_flat);
    PiecePoolInit(&h->m_shaded);
    memset(h, 0, 0x74);
    return h;
}

void WorldViewDelete(WorldView *h, int flags) {
    WorldViewFree(h);
    PiecePoolDelete(&h->m_shaded, 2);
    PiecePoolDelete(&h->m_flat, 2);
    NodePoolDelete(&h->m_sectors, 2);
    IdTableDelete(&h->m_blocks, 2);
    if (flags & 1) {
        __builtin_delete(h);
    }
}

void WorldViewSetup(WorldView *h, int a, int b, int c, int e, int f, WorldMesh *g, int k, int l) {
    h->m_index = l;
    h->m_mesh = g;
    IdTableAlloc(&h->m_blocks, b < a ? b : a, a, k, (int)g->m_points);
    NodePoolAlloc(&h->m_sectors, b);
    PiecePoolAlloc(&h->m_flat, c, 0x38);
    PiecePoolAlloc(&h->m_shaded, e, 0x44);
}

void WorldViewFree(WorldView *h) {
    IdTableFree(&h->m_blocks);
    NodePoolFree(&h->m_sectors);
    PiecePoolFree(&h->m_flat);
    PiecePoolFree(&h->m_shaded);
    memset(h, 0, 0x74);
}

void WorldViewBeginFrame(WorldView *c) {
    c->m_load = 0;
    c->m_flatHalf = 0;
    c->m_shadedHalf = 0;
    c->m_62[0] = 0;
    c->m_62[1] = 0;
    c->m_62[2] = 0;
    c->m_62[3] = 0;
    c->m_62[4] = 0;
    c->m_frame++;
}

/* A view drawn: the GTE's far colour and depth cueing cleared around its
 * parts (chunk_61's WorldViewDrawSectors last), then its pools' use brought up to date
 * (half of each in use, the most) and its load, the most of their shares and the frame's
 * two times' (281: all). The last maximum is taken in the quotient's variable (u)
 * against a copy of the first (k = s), and the copy kept with a dead
 * k = 0 at the end: k then lives past the end of the CSE block, longer
 * than s, so its register is the one the test and the move use (without
 * it the copy is propagated away, 20 off; the maximum in k: 4 off, the
 * quotient in $a1). The zeros for the GTE are constant operands: the
 * reload register, set after the argument's copy as the original's (with
 * a register variable set to 0 it came first). */
void WorldViewDraw(WorldView *o) {
    int d;
    int a, b, c;
    int k, s, t;
    u16 w, h;
    int e, f;

    __asm__ volatile("ctc2 %0, $21\n\tctc2 %0, $22\n\tctc2 %0, $23" : : "r"(0));
    WorldViewReleaseOld(o);
    WorldViewBuildPending(o);
    WorldViewPlacePoints(o);
    WorldViewDrawSectors(o);
    __asm__ volatile("ctc2 %0, $27\n\tctc2 %0, $28" : : "r"(0));
    o->m_flatHalf = (o->m_flat.m_n - o->m_flat.m_nfree) / 2;
    d = o->m_flat.m_n - o->m_flat.m_nfree;
    o->m_shadedHalf = (o->m_shaded.m_n - o->m_shaded.m_nfree) / 2;
    if (o->m_flatMost < d) {
        o->m_flatMost = d;
    }
    d = o->m_shaded.m_n - o->m_shaded.m_nfree;
    if (o->m_shadedMost < d) {
        o->m_shadedMost = d;
    }
    d = o->m_sectors.m_0E - o->m_sectors.m_0C;
    w = o->m_sectors.m_0E;
    if (o->m_sectorsMost < d) {
        o->m_sectorsMost = d;
    }
    h = o->m_shaded.m_n;
    a = o->m_flat.m_n ? o->m_flatHalf * 562 / o->m_flat.m_n : 0;
    e = (short)h;
    b = e ? o->m_shadedHalf * 562 / e : 0;
    f = (short)w;
    c = f ? d * 281 / f : 0;
    if (b < a) {
        b = a;
    }
    t = c;
    if (t < b) {
        t = b;
    }
    if (gRace->m_race->m_00 == 0x80) {
        f = D_800C8D31;
    } else {
        f = D_800C8D30;
    }
    D_800C8D2C = f * 312 - 78;
    s = gDisplay->m_vsync * 281 / D_800C8D2C;
    if (s < t) {
        s = t;
    }
    {
        int u = gDisplay->m_drawTime * 281 / D_800C8D2C;

        k = s;
        if (u < k) {
            u = k;
        }
        o->m_load = u;
        k = 0;
    }
}

/* A chain of nodes added, unlinked. */
void NodeListAddChain(PiecePool *l, Node60 *n) {
    int i = l->m_nfree;

    do {
        Node60 *next;

        l->m_free[i] = (u8 *)n;
        next = n->m_next;
        n->m_next = 0;
        n = next;
        i++;
    } while (n);
    l->m_nfree = i;
}

/* The entries past their frame released: their nodes given back for this
 * parity, and those two frames old freed. */
void WorldViewReleaseOld(WorldView *o) {
    int frame = o->m_frame;
    Ent60 *e = (Ent60 *)o->m_sectors.m_00;
    int par = frame & 1;

    if (e) {
        int old = frame - 2;

        do {
            int rm = 0;
            int f = (s8)e->m_37;
            Ent60 *next;

            if (par) {
                f >>= 1;
            }
            next = e->m_next;
            f &= 1;
            if (e->m_frame != frame || f) {
                if (e->m_0C[par]) {
                    NodeListAddChain(&o->m_flat, e->m_0C[par]);
                    e->m_0C[par] = 0;
                }
                if (e->m_14[par]) {
                    NodeListAddChain(&o->m_flat, e->m_14[par]);
                    e->m_14[par] = 0;
                }
                if (e->m_1C[par]) {
                    NodeListAddChain(&o->m_shaded, e->m_1C[par]);
                    e->m_1C[par] = 0;
                }
                if (e->m_24[par]) {
                    NodeListAddChain(&o->m_shaded, e->m_24[par]);
                    e->m_24[par] = 0;
                }
                e->m_done[par] = 0;
                if (frame - e->m_frame >= 2) {
                    e->m_frame = old;
                    rm = 1;
                }
            }
            if (rm == 1) {
                NodePool *p;

                *e->m_3C = 0;
                IdTableRelease(&o->m_blocks, e->m_40);
                p = &o->m_sectors;
                if (e->m_next) {
                    e->m_next->m_prev = e->m_prev;
                }
                if (e->m_prev) {
                    e->m_prev->m_next = e->m_next;
                } else {
                    o->m_sectors.m_00 = (int)e->m_next;
                }
                p->m_free[p->m_0C++] = (u8 *)e;
            }
            e = next;
        } while (e);
    }
}

/* chunk_60's WorldViewAddSector (docs/matching/issue-61-langimg-chunk60.md). */

// An item taken from the pool and put at the head of its list, or 0
static inline Node68 *Take60(NodePool *p) {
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

// A sprite's node taken from the holder's pool (Take60) and filled from the
// game's table, then its frame set. Global CSE's PRE copies the test's load
// of h->m_00 for the last read; the second CSE pass (after loop) takes that
// copy out again.
void WorldViewAddSector(WorldView *h, WorldCell *w, int f) {
    if (gRace && w) {
        Model60 *m = (Model60 *)h->m_mesh->m_28;
        World *b = gRace->m_world;
        Spr60 *tbl = (Spr60 *)b->m_sectors;
        short *ids = b->m_indices;
        int wide = m->m_16 == 1;
        u16 t = h->m_frame;
        u8 *frames = m->m_18;
        Spr60 *e;
        Node68 *n;

        if (w->m_sector == -1) {
            return;
        }
        e = &tbl[w->m_sector];
        if (!e->m_08[h->m_index]) {
            n = Take60(&h->m_sectors);
            if (!n) {
                return;
            }
            e->m_08[h->m_index] = n;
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
            n->m_08 = IdTableRef(&h->m_blocks, e->m_02);
            n->m_40 = e->m_02;
            n->m_3C = &e->m_08[h->m_index];
        }
        *(short *)e->m_08[h->m_index]->m_2C = t;
    }
}

/* chunk_60 from WorldViewMakePackets on, cut after WorldViewAddSector (chunk_60b)
 * (docs/matching/issue-61-langimg-chunk60.md). */

extern "C" {

struct Face60;
}

// A face's textures: two words, two u16s and its colour
struct Uv60 {
    u32 m_00;
    u32 m_04;
    u16 m_08;
    u16 m_0A;
    u32 m_0C;
};
// What the model's faces index
struct Tex60 {
    u8 m_00[0x16];
    u8 m_16; // 1: the faces carry their colours (12 bytes each, not 8)
    u8 m_17[5];
    u8 *m_1C; // the faces' textures
};
struct Mdl60 {
    u8 m_00[0x28];
    Tex60 *m_28;
};
// A face: its flags, its texture's offset, its depth and colour (or colours)
struct Face60 {
    u16 m_00;
    u16 m_02;
    u32 m_04;
    u32 m_08;
};
// A face's node: its texture, the next, its flags, depth and the packet
struct Prim60 {
    Uv60 *m_00;
    Prim60 *m_04;
    int m_08;
    u32 m_0C;
    u32 m_10[13];
};

static inline Prim60 *Take60(PiecePool *l) {
    if (l->m_nfree == 0) {
        return 0;
    }
    return (Prim60 *)l->m_free[--l->m_nfree];
}

/* An entry's n faces made into packets, one list of each kind (flat or
 * shaded, three or four points), each node from its kind's pool; the lists
 * kept for this frame's parity, with whether a pool ran out.
 * The lists' heads and tails are eight scalars, initialized where they're
 * declared (spilled: the original's reloads through $t9 are theirs, not an
 * array's); each case's values are declared in its own block, the packet's
 * address taken before the pool's test, the fail flag set in each case
 * before the jump out, and the mask computed right after the first colour
 * (or the colours' pointer), as the original orders it. In every case the
 * code is or-ed into the first colour as a statement of its own (c0 |=
 * code << 24), in the shaded ones right after c[0]'s read (Group 5ad). */
void WorldViewMakePackets(WorldView *o, Ent60 *e, Face60 *f, int n) {
    Prim60 *h0 = 0, *h1 = 0, *h2 = 0, *h3 = 0;
    Prim60 *t0 = 0, *t1 = 0, *t2 = 0, *t3 = 0;
    int full;
    int step;
    int fail = 0;
    int par;

    full = ((Mdl60 *)o->m_mesh)->m_28->m_16 == 1;
    step = 8;
    if (full) {
        step = 12;
    }
    do {
        u32 fl = f->m_00;
        u32 q = fl & 0xC;
        int k = q == 0xC;
        Uv60 *uv;

        if (fl & 0x10) {
            k |= 2;
        }
        uv = (Uv60 *)(((Mdl60 *)o->m_mesh)->m_28->m_1C + f->m_02);
        switch (k) {
        case 0: {
            Prim60 *p;
            u32 *pk;
            int code;
            int m;
            u32 w;
            u32 c0;
            u32 u0, u1;
            u16 u2;

            p = Take60(&o->m_flat);
            pk = p->m_10;
            if (!p) {
                fail = 1;
                goto done;
            }
            code = (fl & 0x40) ? 0x26 : 0x24;
            w = f->m_04;
            if (full) {
                c0 = f->m_08;
            } else {
                c0 = uv->m_0C;
            }
            c0 |= code << 24;
            m = (int)((fl << 30) & 0xC0000000) >> 9;
            u0 = uv->m_00;
            u1 = uv->m_04;
            u2 = uv->m_08;
            pk[1] = c0;
            ((u8 *)pk)[3] = 7;
            pk[3] = u0;
            pk[5] = u1;
            ((u16 *)pk)[14] = u2;
            if (fl & 0x100) {
                m |= 0x10;
            }
            if (fl & 0x80) {
                m |= 0x20;
            }
            p->m_08 = m;
            p->m_0C = w;
            p->m_00 = uv;
            if (!h0) {
                h0 = p;
            } else {
                t0->m_04 = p;
            }
            t0 = p;
            break;
        }
        case 1: {
            Prim60 *p;
            u32 *pk;
            int code;
            int m;
            u32 w;
            u32 c0;
            u32 u0, u1;
            u16 u2, u3;

            p = Take60(&o->m_flat);
            pk = p->m_10;
            if (!p) {
                fail = 1;
                goto done;
            }
            code = (fl & 0x40) ? 0x2E : 0x2C;
            w = f->m_04;
            if (full) {
                c0 = f->m_08;
            } else {
                c0 = uv->m_0C;
            }
            c0 |= code << 24;
            m = (int)((fl << 30) & 0xC0000000) >> 9;
            u0 = uv->m_00;
            u1 = uv->m_04;
            u2 = uv->m_08;
            u3 = uv->m_0A;
            pk[1] = c0;
            ((u8 *)pk)[3] = 9;
            pk[3] = u0;
            pk[5] = u1;
            ((u16 *)pk)[18] = u2;
            ((u16 *)pk)[14] = u3;
            if (fl & 0x100) {
                m |= 0x10;
            }
            if (fl & 0x80) {
                m |= 0x20;
            }
            p->m_08 = m;
            p->m_0C = w;
            p->m_00 = uv;
            if (!h1) {
                h1 = p;
            } else {
                t1->m_04 = p;
            }
            t1 = p;
            break;
        }
        case 2: {
            Prim60 *p;
            u32 *pk;
            int code;
            int m;
            u32 w;
            u32 *c;
            u32 c0, c1, c2;
            u32 u0, u1;
            u16 u2;

            p = Take60(&o->m_shaded);
            pk = p->m_10;
            if (!p) {
                fail = 1;
                goto done;
            }
            code = (fl & 0x40) ? 0x36 : 0x34;
            w = f->m_04;
            c = &uv->m_0C;
            if (full) {
                c = (u32 *)f->m_08;
            }
            m = (int)((fl << 30) & 0xC0000000) >> 9;
            c0 = c[0];
            c0 |= code << 24;
            c1 = c[1];
            c2 = c[2];
            u0 = uv->m_00;
            u1 = uv->m_04;
            u2 = uv->m_08;
            ((u8 *)pk)[3] = 9;
            pk[3] = u0;
            pk[6] = u1;
            ((u16 *)pk)[18] = u2;
            pk[1] = c0;
            pk[4] = c1;
            pk[7] = c2;
            if (fl & 0x100) {
                m |= 0x10;
            }
            if (fl & 0x80) {
                m |= 0x20;
            }
            p->m_08 = m;
            p->m_0C = w;
            p->m_00 = uv;
            if (!h2) {
                h2 = p;
            } else {
                t2->m_04 = p;
            }
            t2 = p;
            break;
        }
        case 3: {
            Prim60 *p;
            u32 *pk;
            int code;
            int m;
            u32 w;
            u32 *c;
            u32 c0, c1, c2, c3;
            u32 u0, u1;
            u16 u2, u3;

            p = Take60(&o->m_shaded);
            pk = p->m_10;
            if (!p) {
                fail = 1;
                goto done;
            }
            code = (fl & 0x40) ? 0x3E : 0x3C;
            w = f->m_04;
            c = &uv->m_0C;
            if (full) {
                c = (u32 *)f->m_08;
            }
            c0 = c[0];
            c0 |= code << 24;
            m = (int)((fl << 30) & 0xC0000000) >> 9;
            c1 = c[1];
            c2 = c[2];
            c3 = c[3];
            u0 = uv->m_00;
            u1 = uv->m_04;
            u2 = uv->m_08;
            u3 = uv->m_0A;
            ((u8 *)pk)[3] = 12;
            pk[3] = u0;
            pk[6] = u1;
            ((u16 *)pk)[24] = u2;
            ((u16 *)pk)[18] = u3;
            pk[1] = c0;
            pk[4] = c1;
            pk[10] = c2;
            pk[7] = c3;
            if (fl & 0x100) {
                m |= 0x10;
            }
            if (fl & 0x80) {
                m |= 0x20;
            }
            p->m_08 = m;
            p->m_0C = w;
            p->m_00 = uv;
            if (!h3) {
                h3 = p;
            } else {
                t3->m_04 = p;
            }
            t3 = p;
            break;
        }
        }
        f = (Face60 *)((u8 *)f + step);
    } while (--n);
done:
    par = o->m_frame & 1;
    e->m_37 = (e->m_37 & ~(1 << par)) | (fail << par);
    e->m_0C[par] = (Node60 *)h0;
    e->m_14[par] = (Node60 *)h1;
    e->m_1C[par] = (Node60 *)h2;
    e->m_24[par] = (Node60 *)h3;
    if (h0) {
        t0->m_04 = 0;
    }
    if (h1) {
        t1->m_04 = 0;
    }
    if (h2) {
        t2->m_04 = 0;
    }
    if (h3) {
        t3->m_04 = 0;
    }
}

/* The entries of this frame not done yet for its parity, done. */
void WorldViewBuildPending(WorldView *o) {
    int par = o->m_frame & 1;
    Ent60 *p = (Ent60 *)o->m_sectors.m_00;

    while (p) {
        if (p->m_frame == o->m_frame && !p->m_done[par]) {
            WorldViewMakePackets(o, p, (Face60 *)p->m_38, p->m_35);
            p->m_done[par] = 1;
        }
        p = p->m_next;
    }
}

// The rotation times IR, unscaled, and times V0, scaled by 12 bits
#define GTE_RTIR_SF0() __asm__ volatile("nop\n\tnop\n\t.word 0x4A41E012")
#define GTE_RTV0_N() __asm__ volatile(".word 0x4A486012")

// A value split in 15-bit halves, its sign on both
#define SPLIT60(x, hi) \
    do { \
        if (x < 0) { \
            x = -x; \
            hi = -(x >> 15); \
            x = -(x & 0x7FFF); \
        } else { \
            hi = x >> 15; \
            x &= 0x7FFF; \
        } \
    } while (0)

static inline void CopyVec60(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// v rotated by the GTE's rotation into d, in two halves of 15 bits (the high
// one unscaled and shifted back by 3) for the precision
static inline void Rot60(Vector3 *v, Vector3 *d) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;
    int xh, yh, zh;

    SPLIT60(x, xh);
    SPLIT60(y, yh);
    SPLIT60(z, zh);
    GTE_MTC2(xh, 9);
    GTE_MTC2(yh, 10);
    GTE_MTC2(zh, 11);
    GTE_RTIR_SF0();
    GTE_MTC2((x & 0xFFFF) | (y << 16), 0);
    GTE_MTC2(z, 1);
    GTE_MFC2(xh, 25);
    GTE_MFC2(yh, 26);
    GTE_MFC2(zh, 27);
    GTE_RTV0_N();
    xh <<= 3;
    yh <<= 3;
    zh <<= 3;
    GTE_MFC2(x, 25);
    GTE_MFC2(y, 26);
    GTE_MFC2(z, 27);
    x += xh;
    y += yh;
    z += zh;
    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* Each point of the group placed in the camera's view: its offset from the
 * camera, in 1/32, rotated by the GTE's rotation. */
void WorldViewPlacePoints(WorldView *o) {
    WorldViewBlock *s;
    Vector3 u;
    Vector3 t;

    for (s = o->m_blocks.m_last; s != 0; s = s->m_prev) {
        VecSubTo(&t, &s->m_pos, &gCamera->m_pos);
        CopyVec60(&u, &t);
        VecShr(&u, 5);
        Rot60(&u, &s->m_view);
    }
}

#define GTE_RTPS_B60() __asm__ volatile(".word 0x4A180001")

/* A strip's points projected into the scratchpad: for each index, the point's
 * screen position and depth, 8 bytes apart from 0x1F800000. The loop is entered
 * at its projection (the goto): each pass stores the last point's results and
 * loads the next one while the GTE works, as the original does. */
void WorldViewProject(int *pts, short *idx, int n) {
    int *q;
    int *p;
    int i, x, y;

    n -= 2;
    i = *idx++;
    p = &pts[i * 2];
    GTE_LWC2(0, 0, p);
    GTE_LWC2(1, 4, p);
    i = *idx++;
    q = (int *)0x1F7FFFF8;
    goto start;
    do {
        GTE_SWC2(14, 0, q);
        GTE_SWC2(19, 0, q + 1);
        GTE_MTC2(x, 0);
        GTE_MTC2(y, 1);
    start:
        p = &pts[i * 2];
        GTE_RTPS_B60();
        i = *idx++;
        n--;
        x = p[0];
        y = *(u16 *)&p[1];
        q += 2;
    } while (n != -1);
    GTE_MTC2(x, 0);
    GTE_MTC2(y, 1);
    GTE_SWC2(14, 0, q);
    GTE_SWC2(19, 0, q + 1);
    q += 2;
    GTE_RTPS_B60();
    GTE_SWC2(14, 0, q);
    GTE_SWC2(19, 0, q + 1);
}
