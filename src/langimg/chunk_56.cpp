#include "common.h"
#include "langimg/font.h"
#include "langimg/frame.h"
#include "langimg/display.h"
#include "langimg/screen.h"
#include "gte.h"
#include "langimg/vecmath.h"
#include "langimg/strutil.h"
#include "langimg/frustum.h"
#include "langimg/mr3.h"
#include "langimg/motobase.h"
#include "match.h"
#include "langimg/racepanel.h"
#include "langimg/loading.h"

/* Tables, a character grid, a list's lookups (docs/matching/issue-57-langimg-chunk56.md) */

extern "C" {
// A list of pointers and its count
struct List56 {
    int *m_00;
    int m_04;
    int m_08;
};
struct Map56;
struct Obj56 {
    short m_00;
    u8 m_02[2];
    short m_04;
    u8 m_06;
    u8 m_07;
    Vector3 m_08;
    int m_14;
    int m_18;
    void *m_1C;
    int m_20;
    void *m_24;
    Map56 *m_28; // the map's parts
    u8 m_2C[0x14];
    short m_40;
    u8 m_42[2];
    short m_44;
    u8 m_46[0x12];
    void *m_58;
    void *m_5C;
};
struct Tab56 {
    u8 m_00[0x40];
    int m_40[8];
};
struct Lap56 {
    u8 m_00[0x40];
    int m_40;
};

extern int D_800CBD58, D_800CBD5C, D_800CBD60, D_800CBD64;
extern int *D_800C89F8;

/* The start of the file's .data (0x800C89F4), before its strings: the race
 * panel's words (this file reads the first two with $gp), chunk_57's
 * colours, two words chunk_36 reads and chunk_58's dashboard: 56/57/58
 * interleave (chunk_57's data is at 0x800C8B44 too, chunk_58's at
 * 0x800C8B58), one file? */
RacePanel *gRacePanel = 0;
int *D_800C89F8 = 0;
void *D_800C89FC = 0;
void *D_800C8A00 = 0;
// clang-format off
int D_800C8A04[23] = {
    0x0000FF, 0x00FF00, 0xFF0000, 0xFFFF00, 0xFF00FF, 0x00FFFF, 0x000080, 0x008000,
    0x800000, 0x808000, 0x800080, 0x008080, 0x0000C0, 0x00C000, 0xC00000, 0xC0C000,
    0xC000C0, 0x00C0C0, 0xFFFFFF, 0xC0C0C0, 0x808080, 0x505050, 0x000000,
};
// clang-format on
int D_800C8A60[4] = {0x808080, 0x00FFFF, 0x008080, 0xC0C000};
int D_800C8A70[1] = {-1};
int D_800C8A74[2] = {22, 23};
int gDashboardDef_def[13] __asm__("gDashboardDef") = {
    0x0001000C, 0x0A4F0009, 0x000F0000, 0x00020004, 0x00140008, 0x00000030, 0,
    0,          0,          0x00FFFFFF, 0x00A0A0A0, 0x000000FF, 0x000000A0,
};

void *memset(void *d, int c, int n);
void __builtin_delete(void *p);
void __builtin_vec_delete(void *p);

void *func_8008142C(void *p);
Obj56 *func_800815B0(Obj56 *o);
void func_800815D8(Obj56 *o);
void func_800816B4(Obj56 *o, int flags);
void func_80081EC8(Obj56 *o);
void func_8008264C(void);
int func_800827DC(void *o, int x, int b, int c);
int func_8008280C(List56 *l, int x, int b, int c);
// A colour stored where it isn't aligned
struct Packed56 {
    int v;
} __attribute__((packed));
struct Str4 {
    char c[4];
};
// A matrix and its translation, then a part of the camera's
// collision.h's CollPos, as this file reads it
struct Sub56 {
    int m_00;
    int m_04;
    Vector3 m_08;
    u8 m_14[0xC];
};
// A vertex: x, y, z and a pad
struct SVec56 {
    short x;
    short y;
    short z;
    short pad;
};
// A textured quad's corners (0x1C bytes)
struct Quad56 {
    int m_00[3];
    u8 m_0C, m_0D; // its first corner's u, v
    u16 m_0E;      // its palette
    u8 m_10, m_11;
    u16 m_12; // its page
    u8 m_14, m_15;
    u8 m_16, m_17;
    u8 m_18[4];
    Quad56() {
    }
};
// A vertex as new[] makes them
struct Vtx56 {
    short x, y, z, pad;
    Vtx56() {
    }
};
struct Cam56 {
    MATRIX m_00;
    Sub56 m_20;
    short m_40; // how many quads
    u8 m_42[2];
    short m_44; // how many vertices
    u8 m_46[0x12];
    SVec56 *m_58;
    Quad56 *m_5C;
    u8 m_60[0xC];
    int m_6C[2]; // what each racer stands on
};
// A texture's place: its corners and its palette and page
struct Tex56 {
    u8 m_00, m_01;
    u16 m_02; // its palette
    u8 m_04[2];
    u16 m_06; // its page
    u8 m_08[2];
    u8 m_0A, m_0B;
};
// An array alias: the original loads it split, its high half in another register
Quad56 func_8008D05C(int a, u8 *col, int x, int y, int w, int h);
int func_80081A78(Cam56 *c, Vector3 *p, int n);
// The rotation matrix, as GTE_SET_ROT but through $v0 and $v1
#define GTE_SET_ROT_V(m) \
    __asm__ volatile("lw $2, 0(%0)\n\tlw $3, 4(%0)\n\t" \
                     "ctc2 $2, $0\n\tctc2 $3, $1\n\t" \
                     "lw $2, 8(%0)\n\tlw $3, 12(%0)\n\tctc2 $2, $2\n\t" \
                     "lw $2, 16(%0)\n\tctc2 $3, $3\n\tctc2 $2, $4" \
                     : \
                     : "r"(m) \
                     : "$2", "$3")
// The translation, from 20.12 fixed point words to integers
#define GTE_SET_TRANS_V(m) \
    __asm__ volatile("lw $2, 20(%0)\n\tnop\n\tsra $2, $2, 4\n\tctc2 $2, $5\n\t" \
                     "lw $3, 24(%0)\n\tnop\n\tsra $3, $3, 4\n\tctc2 $3, $6\n\t" \
                     "lw $2, 28(%0)\n\tnop\n\tsra $2, $2, 4\n\tctc2 $2, $7" \
                     : \
                     : "r"(m) \
                     : "$2", "$3")
// A vertex into V0 (lwc2)
#define GTE_LOAD_V0(p) __asm__ volatile("lwc2 $0, 0(%0)\n\tlwc2 $1, 4(%0)" : : "r"(p))
// The rotation times V0, plus the translation (mvmva 1, 0, 0, 0, 0)
#define GTE_MVMVA_RV0TR() __asm__ volatile("nop\n\tnop\n\t.word 0x4A480012")
void func_80082468(Cam56 *c);
extern int gGameTrack;
extern int gGameMode;
void func_800816F8(Obj56 *o, int a, int b);
void func_80081628(Obj56 *o);
void func_80081F28(Cam56 *c, Vector3 *p);
struct Draw56 {
    u8 m_00[0x40];
    u8 m_40[0x2C];
    int m_6C[2];
};
struct Item56 {
    u8 m_00;
    u8 m_01; // its kind
};
extern int D_800C88FC;
void ModelDrawFT4Faces(void *a, Draw56 *d, int b);
void func_8008259C(Draw56 *d, int i);
// The row's rider
struct Row56 {
    int m_00;
    RaceEntry *m_04;
    int m_08;
};
struct Map56 {
    void *m_00;
    void *m_04;
    u16 m_08; // how many m_04
    u8 m_0A;
    u8 m_0B; // how many m_10
    void *m_0C;
    void *m_10;
    u8 m_14[4];
    void *m_18;
    void *m_1C;
    void *m_20;
    void *m_24;
    void *m_28;
    void *m_2C;
};
extern Row56 D_800CBD30;
extern u32 D_800D49F0;
extern int D_800D49A4;
extern short D_800CBD48[4];
void func_800826BC(u8 *o, CModuleMr3 *r);
void func_8008145C(Map56 *m, int flags);
// Twelve bytes, no constructor
struct Pod12 {
    int m_00[3];
};
// Twelve and sixteen bytes, each with an empty constructor
struct Ctor12 {
    int m_00[3];
    Ctor12() {
    }
};
struct Ctor16 {
    int m_00[4];
    Ctor16() {
    }
};
}

// The GTE's count of leading zeros (or ones)
#define GTE_LZC(r, x) \
    __asm__ volatile("mtc2 %1, $30\n\t" \
                     "nop\n\t" \
                     "nop\n\t" \
                     "mfc2 %0, $31" \
                     : "=r"(r) \
                     : "r"(x))

static inline void VecZero56(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

static inline void VecCopyL56(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void VecCopy56(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

/* key's index in the list, or -1. */
int KeyTableFind(KeyTable *l, int key) {
    int r = -1;
    int i;

    if (l->m_keys) {
        i = 0;
        while (r == -1) {
            if (i >= l->m_count) {
                break;
            }
            if (l->m_keys[i] == key) {
                r = i;
            }
            i++;
        }
    }
    return r;
}

/* The list's first empty place, or -1. */
int KeyTableFirstFree(KeyTable *l) {
    int r = -1;
    int i;

    if (l->m_keys) {
        i = 0;
        while (r == -1) {
            if (i >= l->m_count) {
                break;
            }
            if (!l->m_keys[i]) {
                r = i;
            }
            i++;
        }
    }
    return r;
}

int KeyTableKey(KeyTable *l, int i) {
    return l->m_keys[i];
}

/* The value at (x, y): a binary search of x's spans for y. */
int KernTableGet(KernTable *m, short x, short y) {
    KernSpan *s;
    int r = 0;
    int lo;
    int hi;
    int mid;
    int v;

    if (x >= 32 && y >= 32) {
        s = m->m_spans[x - 32];
        if (s) {
            if (x > 224) {
                return 3;
            }
            if (y > 224) {
                return 3;
            }
            lo = 0;
            hi = m->m_counts[x - 32] - 1;
            if (y >= s[0].m_char && s[hi].m_char >= y) {
                do {
                    mid = (lo + hi) >> 1;
                    v = s[mid].m_char;
                    if (y < v) {
                        hi = mid - 1;
                    } else if (v < y) {
                        lo = mid + 1;
                    } else {
                        r = s[mid].m_kern * 125 >> 5;
                        break;
                    }
                } while (lo <= hi);
            }
        }
    }
    return r;
}

void *func_8008142C(void *p) {
    memset(p, 0, 0x30);
    return p;
}

void func_8008145C(Map56 *m, int flags) {
    if (m->m_0C) {
        delete[] (u8 *)m->m_0C;
        m->m_0C = 0;
    }
    if (m->m_28) {
        delete[] (u8 *)m->m_28;
        m->m_28 = 0;
    }
    if (m->m_24) {
        delete[] (u8 *)m->m_24;
        m->m_24 = 0;
    }
    if (m->m_2C) {
        delete[] (u8 *)m->m_2C;
        m->m_2C = 0;
    }
    if (m->m_10) {
        delete[] (u8 *)m->m_10;
        m->m_10 = 0;
    }
    if (m->m_00) {
        delete[] (u8 *)m->m_00;
        m->m_00 = 0;
    }
    if (m->m_04) {
        delete[] (u8 *)m->m_04;
        m->m_04 = 0;
    }
    if (m->m_20) {
        delete[] (u8 *)m->m_20;
        m->m_20 = 0;
    }
    if (m->m_18) {
        delete[] (u8 *)m->m_18;
        m->m_18 = 0;
    }
    if (m->m_1C) {
        delete[] (u8 *)m->m_1C;
        m->m_1C = 0;
    }
    if (flags & 1) {
        delete m;
    }
}

Obj56 *func_800815B0(Obj56 *o) {
    func_800815D8(o);
    return o;
}

void func_800815D8(Obj56 *o) {
    Vector3 z;

    o->m_06 = 1;
    o->m_1C = 0;
    o->m_24 = 0;
    o->m_18 = 0;
    o->m_00 = 0;
    o->m_04 = 0;
    VecZero56(&z);
    VecCopy56(&o->m_08, &z);
    o->m_14 = 0;
    o->m_20 = 0;
    o->m_28 = 0;
}

void func_80081628(Obj56 *o) {
    if (o->m_06 & 1) {
        if (o->m_1C) {
            __builtin_vec_delete(o->m_1C);
            o->m_1C = 0;
        }
        o->m_06 &= ~1;
    }
    func_800816F8(o, 0, 0);
    if (o->m_24) {
        __builtin_vec_delete(o->m_24);
        o->m_24 = 0;
    }
    o->m_04 = 0;
}

void func_800816B4(Obj56 *o, int flags) {
    func_80081628(o);
    if (flags & 1) {
        __builtin_delete(o);
    }
}

/* One of the map's parts allocated, or freed. */
void func_800816F8(Obj56 *h, int kind, int alloc) {
    if (alloc) {
        Map56 *m;

        if (!h->m_28) {
            h->m_28 = (Map56 *)func_8008142C(operator new(0x30));
        }
        switch (kind) {
        case 1:
            m = h->m_28;
            if (!m->m_24 && h->m_00) {
                m->m_24 = new Pod12[h->m_00];
            }
            break;
        case 2:
            m = h->m_28;
            if (!m->m_28 && h->m_00) {
                m->m_28 = new int[h->m_00];
            }
            break;
        case 3:
            m = h->m_28;
            if (!m->m_2C && h->m_00) {
                m->m_2C = new Pod12[h->m_00];
            }
            break;
        case 5:
            m = h->m_28;
            if (!m->m_04 && m->m_08) {
                m->m_04 = new Ctor12[m->m_08];
            }
            break;
        case 4:
            m = h->m_28;
            if (!m->m_10 && m->m_0B) {
                m->m_10 = new Ctor16[m->m_0B];
            }
            break;
        case 6:
            m = h->m_28;
            if (!m->m_20 && h->m_04) {
                m->m_20 = new int[h->m_04];
            }
            break;
        case 7:
            break;
        case 8:
            break;
        }
    } else {
        Map56 *m = h->m_28;

        if (m) {
            switch (kind) {
            case 0:
                if (h->m_28) {
                    func_8008145C(h->m_28, 3);
                    h->m_28 = 0;
                }
                break;
            case 1:
                if (m->m_24) {
                    delete[] (u8 *)m->m_24;
                    h->m_28->m_24 = 0;
                }
                break;
            case 2:
                if (m->m_28) {
                    delete[] (u8 *)m->m_28;
                    h->m_28->m_28 = 0;
                }
                break;
            case 3:
                if (m->m_2C) {
                    delete[] (u8 *)m->m_2C;
                    h->m_28->m_2C = 0;
                }
                break;
            case 5:
                if (m->m_04) {
                    delete[] (u8 *)m->m_04;
                    h->m_28->m_04 = 0;
                }
                break;
            case 4:
                if (m->m_10) {
                    delete[] (u8 *)m->m_10;
                    h->m_28->m_10 = 0;
                }
                break;
            case 6:
                if (m->m_20) {
                    delete[] (u8 *)m->m_20;
                    h->m_28->m_20 = 0;
                }
                break;
            case 7:
                if (m->m_18) {
                    delete[] (u8 *)m->m_18;
                    h->m_28->m_18 = 0;
                }
                break;
            case 8:
                if (m->m_1C) {
                    delete[] (u8 *)m->m_1C;
                    h->m_28->m_1C = 0;
                }
                break;
            }
        }
    }
}

// A colour: grey g and code a
static inline void SetCol56(u8 *c, u8 g, int a) {
    c[3] = a;
    c[0] = g;
    c[1] = g;
    c[2] = g;
}

// The camera at p, unturned (func_80081F28's body)
static inline void CamAt56(Cam56 *c, Vector3 *p) {
    c->m_00.m[0][0] = 0x1000;
    c->m_00.t[0] = 0;
    c->m_00.m[0][2] = 0;
    c->m_00.m[0][1] = 0;
    c->m_00.m[1][1] = 0x1000;
    c->m_00.t[1] = 0;
    c->m_00.m[1][2] = 0;
    c->m_00.m[1][0] = 0;
    c->m_00.m[2][2] = 0x1000;
    c->m_00.t[2] = 0;
    c->m_00.m[2][1] = 0;
    c->m_00.m[2][0] = 0;
    {
        int x = p->vx;
        int y = p->vy;
        int z = p->vz;

        c->m_00.t[0] = x;
        c->m_00.t[1] = y;
        c->m_00.t[2] = z;
    }
    {
        Sub56 *u = &c->m_20;

        memset(u, 0, sizeof(*u));
        u->m_04 = -1;
        VecCopyL56(&c->m_20.m_08, p);
    }
}

/* A camera at p with a quad of four textured squares in grey n: nine
 * vertices, the texture's corners split in two each way. */
// A colour word, four bytes. Four-aligned it is SImode, a pseudo (ADDRESSOF) until its address
// escapes, and its stack slot comes after the rest of the frame: 0x40, above the calls' returned
// temporary at 0x20, as in the original. As a u8[4] (BLKmode) it gets its slot at its
// declaration, 0x20, and every copy's offsets move (51 aligned; group D19).
struct Col56 {
    u8 r, g, b, a;
} __attribute__((aligned(4)));
int func_80081A78(Cam56 *c, Vector3 *p, int n) {
    Col56 col;
    Tex56 *t;
    int w, h, wp, hp;
    int i, j, k, x, y;

    CamAt56(c, p);
    c->m_44 = 9;
    c->m_40 = 4;
    c->m_5C = new Quad56[4];
    c->m_58 = (SVec56 *)new Vtx56[c->m_44];
    if (!c->m_5C || !c->m_58) {
        func_80081EC8((Obj56 *)c);
        return 0;
    }
    SetCol56((u8 *)&col, n, 0x2E);
    {
        // A workaround: the last argument pinned to $v1, the original's (it reuses the register
        // of the 1 stored before it; as a pseudo the 3 takes $v0, free after the colour's bytes).
        register int h asm("$3") = 3;

        c->m_5C[0] = func_8008D05C(0x51, (u8 *)&col, 0, 1, 4, h);
    }
    c->m_5C[1] = func_8008D05C(0x51, (u8 *)&col, 1, 2, 5, 4);
    c->m_5C[2] = func_8008D05C(0x51, (u8 *)&col, 3, 4, 7, 6);
    c->m_5C[3] = func_8008D05C(0x51, (u8 *)&col, 4, 5, 8, 7);
    t = (Tex56 *)gVrmTable[37];
    k = 0;
    w = ((t->m_0A - t->m_00 + 1) << 8) / 2;
    h = ((t->m_0B - t->m_01 + 1) << 8) / 2;
    wp = w >> 8;
    hp = h >> 8;
    for (j = 0; j < 2; j++) {
        for (i = 0; i < 2; k++, i++) {
            x = t->m_00 + ((i * w) >> 8);
            y = t->m_01 + ((j * h) >> 8);
            c->m_5C[k].m_12 = t->m_06 + 0x40;
            c->m_5C[k].m_0E = t->m_02;
            c->m_5C[k].m_0C = x;
            c->m_5C[k].m_0D = y;
            c->m_5C[k].m_10 = x + wp - 1;
            c->m_5C[k].m_11 = y;
            c->m_5C[k].m_14 = x + wp - 1;
            {
                // A workaround: the quads' pointer, loaded again for this store, pinned to $v0 as
                // the original's (as a pseudo, $a0 and the next two loads rotate).
                register Quad56 *q asm("$2") = c->m_5C;

                q[k].m_15 = y + hp - 1;
            }
            c->m_5C[k].m_16 = x;
            c->m_5C[k].m_17 = y + hp - 1;
        }
    }
    return 1;
}

void func_80081EC8(Obj56 *o) {
    if (o->m_5C) {
        __builtin_vec_delete(o->m_5C);
        o->m_5C = 0;
    }
    if (o->m_58) {
        __builtin_vec_delete(o->m_58);
        o->m_58 = 0;
    }
    o->m_44 = 0;
    o->m_40 = 0;
}

/* The camera at p, unturned. */
void func_80081F28(Cam56 *c, Vector3 *p) {
    c->m_00.m[0][0] = 0x1000;
    c->m_00.t[0] = 0;
    c->m_00.m[0][2] = 0;
    c->m_00.m[0][1] = 0;
    c->m_00.m[1][1] = 0x1000;
    c->m_00.t[1] = 0;
    c->m_00.m[1][2] = 0;
    c->m_00.m[1][0] = 0;
    c->m_00.m[2][2] = 0x1000;
    c->m_00.t[2] = 0;
    c->m_00.m[2][1] = 0;
    c->m_00.m[2][0] = 0;
    {
        int x = p->vx;
        int y = p->vy;
        int z = p->vz;

        c->m_00.t[0] = x;
        c->m_00.t[1] = y;
        c->m_00.t[2] = z;
    }
    {
        Sub56 *u = &c->m_20;

        memset(u, 0, sizeof(*u));
        u->m_04 = -1;
        VecCopyL56(&c->m_20.m_08, p);
    }
}

extern "C" {
void func_80081FE0(Cam56 *c, MATRIX *m, Vector3 *lo, Vector3 *hi);
}
// A matrix's translation copied out
static inline void TransOf56(Vector3 *d, MATRIX *m) {
    int x = m->t[0];
    int y = m->t[1];
    int z = m->t[2];

    d->vx = x;
    d->vy = y;
    d->vz = z;
}
// r times m, with m's translation through it added to r's
static inline void Mul56(MATRIX *r, MATRIX *m) {
    MATRIX q;

    MatMul(r, m, &q);
    VecRotateGte((Vector3 *)m->t, (Vector3 *)q.t);
    VecAdd((Vector3 *)q.t, (Vector3 *)r->t);
    *r = q;
}
// The rotation times IR (mvmva 1, 0, 3, 3, 0)
#define GTE_RTIR56() __asm__ volatile("nop\n\tnop\n\t.word 0x4A49E012")

/* The camera turned to m's heading and placed at its point, when a racer
 * stands on it: its grid set to the box lo..hi seen through it. */
void func_80081FE0(Cam56 *c, MATRIX *m, Vector3 *lo, Vector3 *hi) {
    int seen = 0;
    int hit = 0;
    int n = 1;
    int i;
    Vector3 pos;
    MATRIX r;
    int depth;

    if (gRace->m_race->m_00 & 0xA8) {
        n = 2;
    }
    TransOf56(&pos, m);
    for (i = 0; i < n; i++) {
        seen |= c->m_6C[i];
        {
            int *pd = &depth;

            c->m_6C[i] = FrustumContains(&gRace->m_49C[i], &pos, 0x3000, gRace->m_world->m_38, pd);
        }
        if (c->m_6C[i]) {
            hit = 1;
        }
    }
    if (hit) {
        int cs, sn;
        int l;

        sn = m->m[0][2];
        cs = m->m[2][2];
        l = MathSqrt(sn * sn + cs * cs);
        int x0, x1, x2, z0, z1, z2, mx, mz, sx, sz, v;

        if (l) {
            l = 0x1000000 / l;
        }
        c->m_00.m[1][0] = 0;
        c->m_00.m[0][1] = 0;
        c->m_00.m[1][1] = 0x1000;
        c->m_00.m[2][1] = 0;
        c->m_00.m[1][2] = 0;
        sn = (sn * l) >> 12;
        c->m_00.m[2][0] = -sn;
        c->m_00.m[0][2] = sn;
        cs = (cs * l) >> 12;
        c->m_00.m[0][0] = cs;
        c->m_00.m[2][2] = cs;
        c->m_00.t[0] = m->t[0];
        c->m_00.t[1] = m->t[1] & 0xFFFF0000;
        c->m_00.t[2] = m->t[2];
        // Workarounds, four register pins (group D19): &r in $s0, the original's (set after the
        // camera's stores; as a pseudo it takes $s2 and the box's vectors rotate with it), the
        // GTE's first input in $v0, the z difference in $a3 and the first vertex pointer's load
        // in $a0. Each is needed: dropping any one is 6 to 47 off.
        register MATRIX *pr asm("$16") = &r;

        MatTranspose(pr, &c->m_00);
        Mul56(pr, m);
        {
            Vector3 a, b;

            VecAddTo(&a, hi, lo);
            VecShrTo(&pos, &a, 5);
            VecSubTo(&b, hi, lo);
            VecShrTo(&a, &b, 5);
            GTE_SET_ROT_V(pr);
            {
                register long *pp asm("$2") = &pos.vx;

                GTE_LWC2(9, 0, pp);
            }
            GTE_LWC2(10, 0, &pos.vy);
            GTE_LWC2(11, 0, &pos.vz);
            GTE_RTIR56();
            GTE_GET_MAC13(mx, mz);
            GTE_LWC2(9, 0, &a.vx);
            GTE_MTC2(0, 10);
            GTE_MTC2(0, 11);
            GTE_RTIR56();
            GTE_GET_MAC13(x0, z0);
            GTE_MTC2(0, 9);
            GTE_LWC2(10, 0, &a.vy);
            GTE_MTC2(0, 11);
            GTE_RTIR56();
            GTE_GET_MAC13(x1, z1);
            GTE_MTC2(0, 9);
            GTE_MTC2(0, 10);
            GTE_LWC2(11, 0, &a.vz);
            GTE_RTIR56();
            GTE_GET_MAC13(x2, z2);
        }
        if (x0 < 0) {
            x0 = -x0;
        }
        if (x1 < 0) {
            x1 = -x1;
        }
        if (x2 < 0) {
            x2 = -x2;
        }
        if (z0 < 0) {
            z0 = -z0;
        }
        if (z1 < 0) {
            z1 = -z1;
        }
        if (z2 < 0) {
            z2 = -z2;
        }
        sx = x0 + x1 + x2;
        v = mx - sx;
        c->m_58[0].x = v;
        c->m_58[3].x = v;
        c->m_58[6].x = v;
        c->m_58[1].x = mx;
        c->m_58[4].x = mx;
        c->m_58[7].x = mx;
        sx += mx;
        {
            register SVec56 *q asm("$4") = c->m_58;

            q[2].x = sx;
        }
        c->m_58[5].x = sx;
        c->m_58[8].x = sx;
        sz = z0 + z1 + z2;
        register int vz asm("$7") = mz - sz;
        sz += mz;
        c->m_58[0].z = sz;
        c->m_58[1].z = sz;
        c->m_58[2].z = sz;
        c->m_58[3].z = mz;
        c->m_58[4].z = mz;
        c->m_58[5].z = mz;
        c->m_58[6].z = vz;
        c->m_58[7].z = vz;
        c->m_58[8].z = vz;
        if (!seen) {
            c->m_20.m_00 = 0;
        }
        func_80082468(c);
    }
}

/* The vertices moved by the camera, each set on the ground beneath it. */
void func_80082468(Cam56 *c) {
    Sub56 *g = &c->m_20;
    int n = c->m_44;
    SVec56 *p = c->m_58;
    int x;
    int y;
    int z;
    int v[3];

    GTE_SET_ROT_V(&c->m_00);
    GTE_SET_TRANS_V(&c->m_00);
    for (; n != 0; n--) {
        GTE_LOAD_V0(p);
        GTE_MVMVA_RV0TR();
        GTE_GET_MAC(x, y, z);
        x <<= 4;
        y <<= 4;
        z <<= 4;
        v[0] = x;
        v[1] = y;
        v[2] = z;
        CollPosMove((CollPos *)g, (Vector3 *)v);
        if (g->m_00) {
            p->y = (CollFaceHeight((CollFace *)g->m_00, (Vector3 *)v, 0) - c->m_00.t[1]) >> 4;
        } else {
            p->y = 0;
        }
        p++;
    }
}

void func_8008259C(Draw56 *d, int i) {
    if (d->m_6C[i]) {
        D_800C88FC = 0;
        // 0x30 entries (0xC0 bytes) before this frame's table
        gOt = gOtBuffer->m_vt[5].m_func((char *)gOtBuffer + gOtBuffer->m_vt[5].m_delta) - 0x30;
        ModelDrawFT4Faces(d->m_40, d, 0x100000);
        gOt = gOtBuffer->m_vt[5].m_func((char *)gOtBuffer + gOtBuffer->m_vt[5].m_delta);
    }
}

void func_8008264C(void) {
    D_800CBD58 = (int)gVrmTable[19];
    D_800CBD5C = (int)gVrmTable[18];
    D_800CBD60 = (int)gVrmTable[17];
    D_800CBD64 = (int)gVrmTable[20];
}

void RacePanelSetUnits(int i) {
    gSpeedUnits = i;
    gRacePanel->m_units[0] = *(int *)((u8 *)D_800C89F8 + (i << 2) + 8);
    gRacePanel->m_units[1] = *(int *)((u8 *)D_800C89F8 + (i << 2) + 8);
}

// A rectangle's four values set, as setRECT does
static inline void SetRect56(short *r, int x, int y, int w, int h) {
    r[0] = x;
    r[1] = y;
    r[2] = w;
    r[3] = h;
}

/* The race's viewport rectangle (D_800CBD48) from the screens' layout, when its flag is set. */
// The second's width and the third's x read into locals first give the loads' order.
void func_800826BC(u8 *o, CModuleMr3 *r) {
    short *d;
    int v;
    Screen *e;
    Screen *f;

    if ((D_800D49F0 >> 4) & 1) {
        d = D_800CBD48;
        if (!(r->m_race->m_00 & 0xA8)) {
            e = ScreenListGet((ScreenList *)(o + 0x30), r->m_CC[0]);
            {
                // A workaround: the bottom, the right and the height pinned to the original's
                // registers (as pseudos the height is tied to the bottom's load and the right
                // takes $a0), and the left's load kept first by a barrier (a pinned value gets no
                // boost from sched1, so the left, a pseudo, sank under the other two). The stores
                // written out: SetRect56 copies its parameters into pseudos.
                int l = e->m_left;

                DELAY_SLOT_BARRIER();
                register int b asm("$2") = e->m_bottom;
                register int rr asm("$5") = e->m_right;
                register int h asm("$4") = b - 1;

                d[0] = l;
                d[1] = rr;
                d[2] = h;
                d[3] = h;
            }
        } else {
            e = ScreenListGet((ScreenList *)(o + 0x30), r->m_C4[0]);
            f = ScreenListGet((ScreenList *)(o + 0x30), r->m_BC[0]);
            if (D_800D49A4 == 1) {
                int w = e->m_top;

                v = f->x + f->w;
                SetRect56(d, v, v, w, f->m_bottom);
            } else {
                int x = f->m_left;

                v = f->y + f->h;
                SetRect56(d, x, f->m_right, v, v);
            }
        }
    }
}

/* A table's index from x's size in bits (by the GTE's leading zeros). */
int func_800827DC(void *o, int x, int b, int c) {
    int z;

    GTE_LZC(z, x);
    return (b + (32 - z) * 9) * 2 + c;
}

int func_8008280C(List56 *l, int x, int b, int c) {
    return l->m_00[func_800827DC(l, x, b, c)];
}

/* The panel's strings emptied. */
void RacePanelClear(RacePanel *g) {
    u8 *b = (u8 *)g;
    int i;

    for (i = 0; i < 2; i++) {
        b[i * 32] = 0;
        b[0x10 + i * 32] = 0;
        b[0x20 + i * 32] = 0;
        g->m_place[i][0] = 0;
        g->m_lap[i][0] = 0;
        g->m_topSpeed[i].m_s[0] = 0;
        g->m_speed[i][0] = 0;
    }
    b[0xC8] = 0;
    b[0xB8] = 0;
    b[0xD8] = 0;
    b[0xE8] = 0;
    memset(b + 0xF8, 0, 8);
    memset(b + 0x100, 0, 8);
    memset(b + 0x108, 0, 8);
}

/* The panel set up: its cells, the riders' count and the laps. */
void RacePanelSetup(RacePanel *g, CModuleMr3 *r) {
    int i;
    int j;

    RacePanelClear(g);
    if (gGameMode == 2) {
        for (i = 0; i < 2; i++) {
            g->m_lap[i][0] = 2;
            g->m_lap[i][1] = 0x1C;
            g->m_lap[i][2] = 0x20;
            g->m_lap[i][3] = '0';
            g->m_lap[i][4] = 0;
        }
    } else if (gGameMode == 0) {
        for (j = 0; j < 2; j++) {
            g->m_lap[j][0] = 0;
        }
    }
    ((char *)g)[0xE8] = '/';
    ((char *)g)[0xE9] = r->m_race->m_laps + '0';
    if ((u32)r->m_race->m_laps >= 2) {
        memcpy((char *)g + 0xEA, " Laps", 6);
    } else {
        memcpy((char *)g + 0xEA, " Lap", 5);
    }
    RacePanelSetRacers(g, r);
    if (r->m_race->m_1E3C) {
        RacePanelSetBest(g, r);
    }
    RacePanelSetUnits(gSpeedUnits);
}

/* How many bikes are in (a flag's bit 6), and the mode's marker. */
void RacePanelSetRacers(RacePanel *g, CModuleMr3 *r) {
    char *b = (char *)g;
    RaceEntry *p;
    RaceEntry *end;
    int n;

    b[0xD8] = '/';
    n = 0;
    end = &r->m_race->m_entries[0];
    p = &r->m_race->m_entries[4];
    do {
        if (((u32)p->m_flags >> 6) & 1) {
            n++;
        }
    } while (p-- != end);
    b[0xD9] = n + '0';
    if (r->m_race->m_00 & 0xA8) {
        b[0xDA] = 0;
    } else {
        memcpy(&g->m_mark, " \x82", 3);
    }
}

void RacePanelSetBest(RacePanel *p, CModuleMr3 *r) {
    int t = ((Lap56 *)r->m_race->m_1E3C)->m_40;

    if (t != -1) {
        TimeToStr(p->m_best, t, 0);
    } else {
        p->m_best[0] = 0;
    }
}

// Each track's speed limit, for RacePanelSetTopSpeed
int D_800C8AC4[18] = {
    0x19000, 0x53555, 0x19000, 0x1638E, 0x21555, 0x21555, 0x53555, 0x53555, 0x53555,
    0x53555, 0x53555, 0x8555,  0x8555,  0x1BC71, 0x378E3, 0x378E3, 0x8AE38, 0x8AE38,
};
// The same table declared as one int: small data to GCC (-G8), so its address is
// an unsplit la (lui and addiu together), as the original's
extern int D_800C8AC4_la __asm__("D_800C8AC4");

/* A rider's speed, when past the mode's limit. */
int RacePanelSetTopSpeed(RacePanel *g, RaceEntry *w) {
    int r = 0;
    int sp = w->m_34;
    int k = w->m_43;

    if (*(int *)((u8 *)&D_800C8AC4_la + (gGameTrack << 2)) < sp) {
        r = 1;
        *IntToStr(g->m_topSpeed[k].m_s, SpeedInUnits(sp)) = 0;
    }
    return r;
}

// The chunk's -fmove-all-movables hoists the times'
// base, f * 32 and -1 (the original's $s5-$s7); one variable for the colour stored in each arm
// isn't a movable (two sets) and keeps the original's two stores.
/* A row's three times around the k-th, the k-th highlighted. */
void RacePanelSetLapTimes(RacePanel *g, int row, Race *run, int k, int f) {
    int t[3];
    int sel;
    int i;
    int v;

    sel = 2;
    if (gGameMode == sel) {
        char *c = (char *)g + row * 16;

        if (run->m_lapTimes[f][0] != -1) {
            TimeToStr(c, run->m_lapTimes[f][0], 0);
        }
    } else {
        if (run->m_10->m_4D8 && k == -1) {
            k = 0;
        }
        if (k >= 0) {
            t[0] = k - 2;
            t[1] = k - 1;
            t[2] = k;
            while (t[0] < 0) {
                t[0] = t[1];
                t[1] = t[2];
                t[2] = -1;
                sel--;
            }
        } else {
            t[0] = t[1] = t[2] = -1;
        }
        for (i = 2; i >= 0; i--) {
            char *c = (char *)g + row * 16 + i * 32;

            v = -1;
            if (t[i] >= 0) {
                v = run->m_lapTimes[f][t[i]];
            }
            if (v != -1) {
                if (v != 0) {
                    TimeToStr(c + 4, v, 0);
                    {
                        // A workaround: the colour word pinned to $t1, the original's (a
                        // reload register there, as for a constant whose pseudo got none);
                        // as a pseudo it takes $v0.
                        register int w asm("$9");

                        if (sel == i) {
                            w = 0xFFFF01;
                            ((Packed56 *)c)->v = w;
                        } else {
                            w = 0xFFFFFF01;
                            ((Packed56 *)c)->v = w;
                        }
                    }
                } else {
                    c[0] = 0;
                }
            } else {
                c[0] = 0;
            }
        }
    }
}

/* A grid cell: col's value as a digit (from '1'), or '-'. */
void RacePanelSetPlace(RacePanel *g, int row, Race *t, int flag, int col) {
    char *q = g->m_place[row];
    int v = ((Tab56 *)t)->m_40[col];

    q[1] = 0;
    if (v >= 0 && flag >= 0) {
        q[0] = v + '1';
    } else {
        q[0] = '-';
    }
}

void RacePanelSetSpeed(RacePanel *g, int row, RaceEntry *w, int mode) {
    char *q = g->m_speed[row];
    int v = 0;

    if ((u32)(mode - 1) < 2) {
        int t = SpeedInUnits(func_80063A5C((MotoBase *)w->m_bike));

        v = (t ^ (t >> 31)) - (t >> 31);
    }
    if (v < 1000) {
        IntToStr(q, v);
    } else {
        *(Str4 *)q = *(Str4 *)"999";
    }
}

void RacePanelSetIcon(RacePanel *g, int k, RaceEntry *it, CModuleMr3 *r, int f) {
    void *v = 0;
    Race *run = r->m_race;

    if (r->m_04 & 4) {
        switch (((Item56 *)it)->m_01) {
        case 1:
            v = "NOT STARTED";
            break;
        case 3:
            if (run->m_1E08 == 3) {
                v = "FINISHED";
            }
            break;
        case 4:
            v = "GAME OVER";
            break;
        default:
            if (f == -1) {
                v = "RUN TO START";
            }
            break;
        }
    }
    g->m_icons[k] = v;
}

void RacePanelSetLap(RacePanel *g, int row, int v, int max) {
    char *q = g->m_lap[row];

    if (gGameMode == 0) {
        IntToStr(q, v);
    } else if (gGameMode == 2) {
        IntToStrPad(q + 2, v, 2, ' ');
    } else {
        q[1] = 0;
        if (v >= 0) {
            if (max < v) {
                v = max;
            }
            q[0] = v + '1';
        } else {
            q[0] = '-';
        }
    }
}

// The do { } while (0) gives the time and the pointer the original's registers.
/* The lap's time, coloured by how fast; dashes past 9999998. */
void RacePanelSetLapTime(RacePanel *g, Race *run) {
    char *b = (char *)g;
    int t = run->m_1DF0;
    char *q = b + 0xBB;
    int c;

    b[0xB8] = 2;
    b[0xB9] = 0x1F;
    b[0xBA] = 0x20;
    if (t <= 9999998) {
        if (t >= 0) {
            TimeToStrMinSec(b + 0xBF, t, 2);
            if (t < 5000) {
                c = 0xFF;
            } else if (t < 15000) {
                c = 0x80FF;
            } else {
                c = 0xFFFF;
            }
            ((Packed56 *)q)->v = (c << 8) | 1;
        } else {
            b[0xBB] = 0;
        }
    } else {
        {
            // A workaround: the dashes' colour word pinned to $a3, the original's (a pseudo
            // takes $v1), and stored through q, the pointer's register before it moves on:
            // OPAQUE keeps GCC from folding q into b + 0xBB at the store.
            register int w asm("$7") = 0xC0C0C001;

            OPAQUE(q);
            ((Packed56 *)q)->v = w;
        }
        q = b + 0xBF;
        do {
            q[4] = '-';
        } while (0);
        q[5] = '-';
        q[6] = '-';
        q[7] = 0;
    }
}

/* A row of the panel, for the rider shown. */
void RacePanelUpdateRow(RacePanel *g, int row, CModuleMr3 *r) {
    RaceEntry *w;
    int f;
    int k;
    int mode;
    int col;
    int n;
    int max;

    if (row == -1) {
        return;
    }
    w = D_800CBD30.m_04;
    f = D_800CBD30.m_08;
    k = w->m_lap;
    mode = (w->m_flags << 26) >> 27;
    n = r->m_race->m_laps;
    max = n - 1;
    if (k >= n) {
        k = max;
    }
    col = w->m_10;
    if (gGameMode != 2) {
        RacePanelSetLap(g, row, k, max);
    }
    RacePanelSetLapTimes(g, row, r->m_race, k, f);
    if (gGameMode != 2) {
        RacePanelSetPlace(g, row, r->m_race, col, f);
    }
    RacePanelSetSpeed(g, row, (RaceEntry *)(void *)w, mode);
    RacePanelSetIcon(g, row, (RaceEntry *)(void *)w, r, k);
    RacePanelSetLapTime(g, r->m_race);
}
