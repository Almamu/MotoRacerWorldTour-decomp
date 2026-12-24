#include "common.h"
#include "langimg/spadstack.h"
#include "mulshift.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-33-langimg-chunk32.md). */

extern "C" {
struct Tag32 {
    u8 m_00[8];
};
struct Vec32 {
    int x, y, z;
};
// A point of a bike's path, 32 bytes
struct Pt32 {
    Vec32 m_00;
    Tag32 m_0C;
    u16 m_14[4];
    int m_1C;
};
// A bike's path: its points
struct Path32 {
    int m_00;
    Pt32 *m_04;
};
struct Ctl32 {
    u8 m_00[4];
    s8 m_04;
};
struct Body32 {
    u8 m_00[0x30];
    struct Body32 *m_30;
    u8 m_34[0x20];
    struct Bike32 *m_54;
    u8 m_58[0xC];
    Vec32 m_64;
    u8 m_70[0x9C];
    int m_10C;
    u8 m_110[0x11C];
    Ctl32 **m_22C;
    u8 m_230[0x2F9];
    s8 m_529;
    s8 m_52A;
    u8 m_52B;
    int m_52C;
    int m_530;
};
// A bike, 0x568 bytes (chunk_38's Bike38)
struct Bike32 {
    union {
        u32 m_00;    // flags: bits 1-5, its kind
        u8 m_00b[4]; // 1: its state
        struct {
            u32 m_b0 : 1;
            int m_kind : 5;
        } m_f;
    };
    u8 m_04[0x2C];
    Body32 *m_30;
    u8 m_34[0xD];
    s8 m_41;
    s8 m_42;
    s8 m_43;
    s8 m_44;
    u8 m_45[0x144];
    s8 m_189;
    u8 m_18A[0x12E];
    Vec32 m_2B8;
    u8 m_2C4[0x58];
    int m_31C;
    s8 m_320;
    u8 m_321[4];
    s8 m_325;
    u8 m_326[0x38];
    short m_35E;
    u8 m_360[0x68];
    int m_3C8[2];
    u8 m_3D0[0x170];
    int m_540;
    int m_544;
    Vec32 m_548;
    union {
        Tag32 m_554;
        short m_554s[4];
    };
    Path32 *m_55C;
    int m_560;
    int m_564;
};
// A step of the race's sequence, 20 bytes
struct Step32 {
    int m_00; // its kind, 0 to 10
    int m_04;
    int m_08;
    Bike32 *m_0C;
    Body32 *m_10;
};
// The race's sequence of steps (the race's 0x494)
struct Seq32 {
    Step32 *m_00;
    int m_04; // the current step
    int m_08; // the count
};
// The run (chunk_38's Run38)
struct Run32 {
    u32 m_00;
    u8 m_04[4];
    int m_08;
    u8 m_0C[4];
    Body32 *m_10;
    u8 m_14[0x40];
    struct {
        int m_00;
        u8 m_04[0x1C];
    } m_54[8];
    u8 m_154[0x194];
    Bike32 m_2E8[5];
    int m_1DF0;
    int m_1DF4;
    u8 m_1DF8[0x10];
    int m_1E08;
    u8 m_1E0C[8];
    int m_1E14[2];
    int m_1E1C[2];
    s8 m_1E24;
    u8 m_1E25[0x133];
    Body32 *m_1F58;
};
struct Ent32 {
    u8 m_00[0x15C];
    int m_15C;
};
// An element of a list, linked at 0x0C
struct Node32 {
    u8 m_00[0xC];
    struct Node32 *m_0C;
    u8 m_10[8];
    u32 m_18; // bits 0-1, bits 6-11: its kind
};
struct List32 {
    u8 m_00[4];
    Node32 *m_04;
};
struct Two32 {
    u8 m_00[0x24];
    Node32 *m_24;
};
struct Sub32 {
    u8 m_00[0xAC];
    int m_AC;
};
// A sprite (what func_80053198 returns)
struct Spr32 {
    u8 m_00[8];
    short m_08;
    u8 m_0A[2];
    short m_0C;
};
// One of a sprite's parts (what func_800841BC returns)
struct Part32 {
    u8 m_00[0xC];
    struct {
        u32 a : 30;
        u32 b : 2;
    } m_0C;
    u8 m_10[4];
    struct {
        u32 a : 12;
        u32 b : 10;
    } m_14;
    struct {
        u32 a : 10;
    } m_18;
    struct {
        u32 a : 6;
        u32 b : 16;
        u32 c : 5;
    } m_1C;
};
// One of the race's three cameras, 0x5C bytes
struct Cam32 {
    u8 m_00[0x10];
    short m_10;
    short m_12;
    u8 m_14[0x46];
    short m_5A;
};
struct Hud32 {
    u8 m_00[0x98];
    struct {
        s8 m_00;
        u8 m_01[0xF];
    } m_98[3];
    s8 m_C8;
};
struct Time32 {
    int m_t : 30;
    u32 m_f : 2;
};
// A vtable's entry
struct VtEntry32 {
    short m_delta;
    short m_index;
    void *m_func;
};
struct Sys32 {
    u8 m_00[0x68];
    VtEntry32 *m_68;
};
// What the vtable's call returns
struct Box32 {
    u8 m_00[0x1C];
    int m_1C;
    int m_20;
};
struct Scr32 {
    u8 m_00[0x18];
    int m_18;
    u8 m_1C[4];
    int m_20;
    int m_24;
    int m_28;
    int m_2C;
};
struct Flags32 {
    u32 b0 : 1;
    u32 b1 : 1;
    u32 b2 : 1;
    u32 b3 : 1;
    u32 b4 : 1;
    u32 b5 : 1;
    u32 b6 : 1;
    u32 b7 : 1;
    u32 b8 : 1;
    u32 b9 : 1;
    u32 rest : 22;
};
// A player's view (the race's 0x43C)
struct Pl32 {
    u8 m_00[0xF8];
    Vec32 m_F8;
};
struct Trk32 {
    u8 m_00[0x184];
};
struct Cfg32 {
    u8 m_00[0x38];
    int m_38;
};
// What the vtable's call returns (func_80052868)
struct Ob32 {
    u8 m_00[0x9C];
    void *m_9C;
};
// The race (chunk_38's Own38)
struct Own32 {
    union {
        u32 m_00;
        struct {
            int b0 : 1;
        } m_00f;
    };
    int m_04;
    u8 m_08[0x64];
    List32 *m_6C;
    u8 m_70[4];
    void *m_74;
    u8 m_78[0xC];
    int *m_84;
    u8 m_88[0x30];
    Sub32 *m_B8;
    int m_BC[2];
    int m_C4[4];
    int m_D4[4];
    u8 m_E4[0x220];
    int m_304;
    u8 m_308[8];
    void *m_310[2];
    u8 m_318[0x44];
    int m_35C;
    u8 m_360[0x18];
    Run32 *m_378;
    u8 m_37C[6];
    short m_382;
    u8 m_384[0x10];
    int m_394;
    u8 m_398[0x20];
    Cam32 *m_3B8;
    u8 m_3BC[0x24];
    void *m_3E0;
    u8 m_3E4[0x4C];
    int m_430[2];
    u8 m_438[4];
    union {
        Ent32 *m_43C;
        int m_43Ca[2];
        Pl32 *m_43Cp[2];
    };
    u8 m_444[0x2C];
    s8 m_470[0x14];
    void *m_484;
    Flags32 m_488[2];
    int m_490;
    Seq32 *m_494;
    Two32 *m_498;
    Trk32 m_49C[2];
    u8 m_7A4[0x4CC];
    Cfg32 *m_C70;
};

extern Own32 *D_800C5E14;
extern int D_800C676C;
extern u8 D_800C885C;
extern u8 D_800C885D;
extern int D_800C8860;
extern Sys32 *D_800C886C;
extern int D_800C89D0;
extern u8 D_800C89D4;
extern u8 D_800C89D5;
extern int D_800C89D8;
extern int D_800C89DC;
extern Hud32 *D_800C89F4;
extern int D_800C89FC;
extern Scr32 *D_800C8D90;
extern int D_800CB368;
extern int D_800CB374;
extern int D_800CB3BC;
extern int D_800CB410;
extern void *D_800CB478;
extern int D_800CBD50;
extern int D_800CBD64;
extern int D_800CC07C;
extern int D_800CC07C_a[] __asm__("D_800CC07C");
extern int D_800CC084;
extern int D_800CC084_a[] __asm__("D_800CC084"); // split, loaded where it is read
extern char D_800D4798;
extern int D_800D49A4;
extern u32 D_800D49F0;
extern int D_800D5F30;
extern int D_800D5F38;
extern int D_800D5F40;
extern int D_800D5FD4;
extern int D_800D5FD8;
extern Time32 D_800D6124;
extern int D_800D6128;

extern Own32 *D_800CAE80;
extern void *D_800C8A00;
extern void *D_800C5E10;
extern int D_800CC698[];
void func_80044DB8(Own32 *o);
void *func_800891E8(void *a, int b);
void func_800831BC(int t, int i, int k, void *w, int flags);
void func_8008388C(void *h, int i, int k, void *w, int flags, int c);
void func_80052868(Own32 *o, Sys32 *s);
extern int D_800CA948;
int func_8001DF10(Trk32 *t, Vec32 *v, int lo, int hi, int *depth);
void func_8003442C(int a, Bike32 *b, void *m);
void func_800618BC(Own32 *o, int i, Bike32 *b, void *m, void *prev, int l, int z);
void func_800A7034(void *f, ...);
void func_800544A8(Own32 *o);
void func_8004F828(int a, int b);
void func_8001F7E4(int *p);
void func_80020AB0(void *p);
void func_80053F54(Own32 *o, int i);
void func_80053D4C(Own32 *o);
void func_800177E8(void *l, int start, int n);
void func_80085258(void);
void func_80084E1C(Run32 *r, int a, Bike32 *b, int s);
void func_800547FC(Own32 *o, Sys32 *s, int i, int a);
void func_800539DC(Own32 *o, int i);
void func_80092684(void *l, void *e);
void func_8006AE54(void *c, int id);
void func_80086A78(void *m);
void func_8006B134(void *g);
void func_80084D58(void);
void func_80052720_o(Own32 *o) __asm__("func_80052720");
int func_80019D0C(List32 *l, Node32 *n, int a, int b, int c);
void func_800333F8(Body32 *a, Vec32 *b, Tag32 *c);
void func_800334E8(Body32 *a, Body32 *b, Own32 *o);
void func_800536F4(Own32 *o, int i, Spr32 *s);
void func_80053738(Own32 *o, int i);
void func_800537FC(Own32 *o, int i, Bike32 *b);
void func_8005C0E4(Own32 *o);
void func_80067650(Body32 *a, Body32 *b, Own32 *o);
int func_8006AC5C(void *c, int id);
void func_8006CA84(int a, int b);
void func_8006F7D4(void);
void func_80077BE4(int img, int a, int x, int y);
void func_80080040(int font, char *s, int x, int y, short *h);
void func_80080F8C(void);
int func_8008280C(int a, int b, int c, int d);
int func_80082B64(Hud32 *h, Bike32 *b);
void func_80082F1C(Hud32 *a, int b, int c, int d);
void func_80082FA8(Hud32 *h, Run32 *r);
void func_80083078(Hud32 *h, int i, Own32 *o);
void func_80083618(int a, int i);
Part32 *func_800841BC(Spr32 *s, int b, int c);
void func_800842E8(Spr32 *s, int a, int b, int c);
int func_800846AC(Run32 *r, Bike32 *b, int k, Scr32 *s, int i, int f);
void func_800846FC(void);
void func_80084720(Own32 *o, Sys32 *s);
void func_80085C28(int *a);
void func_800865B4(Cam32 *c);
u32 func_800993C8(Vec32 *v);
Vec32 *func_800998D0(Vec32 *d, Vec32 *a, Vec32 *b);
int func_80099B88(Vec32 *a, Vec32 *b);
void func_800A6788(int a, int b);

int func_800514F4(Bike32 *b, Own32 *o);
int func_80051578(Bike32 *b);
void func_800515A8(Bike32 *b, int n, Own32 *o);
int func_80051618(Bike32 *b, Own32 *o);
void func_80051884(Bike32 *b);
void func_80051940(Bike32 *b, int x);
void func_80051A84(Seq32 *s, Own32 *o);
void func_80051AB0(Seq32 *s, int i, int kind, int a, Bike32 *b, Body32 *c);
int func_80051AE0(Seq32 *s, Own32 *o, int i);
int func_80051DC4(Seq32 *s, Own32 *o);
int func_80051EA4(Seq32 *s, Own32 *o);
Step32 *func_80052120(Seq32 *s);
int func_8005215C(Own32 *o);
void func_80052720(void);
void func_80052EB0(Own32 *o);
void func_80053048(Own32 *o);
Spr32 *func_80053198(Own32 *o, int i);
void func_80053250(Own32 *o, int i);
}

int func_800514F4(Bike32 *b, Own32 *o) {
    int n = func_80051618(b, o);
    int r = 0;

    if (n) {
        b->m_540 += n;
        n = b->m_540;
        if (b->m_544 < n) {
            b->m_544 = n;
            func_800515A8(b, n, o);
        }
        if (func_80051578(b)) {
            r = 1;
        }
    }
    return r;
}

int func_80051578(Bike32 *b) {
    if (!b->m_55C) {
        return 0;
    }
    return b->m_540 >= b->m_55C->m_00 - 1;
}

void func_800515A8(Bike32 *b, int n, Own32 *o) {
    Run32 *r = o->m_378;

    if (!(r->m_00 & 0xA8) && b->m_55C) {
        r->m_1DF0 = b->m_55C->m_04[n].m_14[D_800D5F30];
        func_8006CA84(0x45, 0x7F);
    }
}

static inline void func_80051618_set(Vec32 *d, Vec32 *s) {
    d->x = s->x;
    d->y = s->y;
    d->z = s->z;
}

int func_80051618(Bike32 *b, Own32 *o) {
    int r;
    Path32 *p = b->m_55C;
    Vec32 pos;

    if (!p) {
        return 0;
    }
    r = 0;
    pos = b->m_30->m_64;
    if (b->m_540 + 1 < p->m_00) {
        Pt32 *pt = &p->m_04[b->m_540];
        Vec32 next = pt[1].m_00;
        Vec32 cur = pt->m_00;
        Vec32 d1, d2;
        int ok;

        func_800998D0(&d1, &next, &cur);
        d1.y = 0;
        func_800998D0(&d2, &pos, &next);
        d2.y = 0;
        ok = func_80099B88(&d2, &d1) > 0;
        if (ok) {
            if (func_800993C8(&d2) > 0x10000000) {
                ok = 0;
            }
            if (ok) {
                if ((*b->m_30->m_22C)->m_04 == 6 && b->m_540 < b->m_55C->m_00 - 2) {
                    ok = 0;
                }
                if (ok) {
                    func_80051618_set(&b->m_548, &next);
                    r = 1;
                    if (b->m_540 < b->m_55C->m_00 - 1) {
                        b->m_554 = pt[1].m_0C;
                    }
                    if (D_800D5F38 == 11 && b->m_540 == 3 && b->m_44 == 1 && D_800C5E14 &&
                        (D_800C5E14->m_378->m_00 & 0xA8)) {
                        b->m_554s[1] = 0;
                    }
                }
            }
        }
    }
    return r;
}

void func_80051884(Bike32 *b) {
    Body32 *s = b->m_30;

    if (s && s->m_529 && s->m_52A && !func_80051578(b)) {
        if (s->m_530 >= 0x899 || (s->m_530 >= 0x1F5 && !s->m_10C)) {
            func_800333F8(s, &b->m_548, &b->m_554);
            if (!b->m_540) {
                s->m_52A = 0;
            }
            b->m_564 = 1;
        }
    }
}

void func_80051940(Bike32 *b, int x) {
    if (D_800C5E14->m_378->m_10->m_52C == 5) {
        int on = b->m_564;
        int was = on;

        if (x >= 0xF01) {
            on = 0;
        } else if (x < 0x100) {
            on = 1;
        }
        if (on && !was) {
            b->m_560++;
            D_800C5E14->m_378->m_54[b->m_44].m_00 += 5000;
            if (b->m_43 != -1) {
                Spr32 *p;

                func_80082F1C(D_800C89F4, b->m_43, b->m_560, 0);
                p = func_80053198(D_800C5E14, b->m_43);
                if (p) {
                    Part32 *q = func_800841BC(p, 2, 1);

                    if (q) {
                        q->m_1C.a = 1;
                        q->m_1C.b = 1000;
                        q->m_1C.c = 0;
                    }
                }
            }
        }
        b->m_564 = on;
    }
}

void func_80051A84(Seq32 *s, Own32 *o) {
    func_80051DC4(s, o);
    s->m_04 = -1;
}

void func_80051AB0(Seq32 *s, int i, int kind, int a, Bike32 *b, Body32 *c) {
    Step32 *p = &s->m_00[i];

    p->m_00 = kind;
    p->m_08 = a;
    p->m_0C = b;
    p->m_10 = c;
}

int func_80051AE0(Seq32 *s, Own32 *o, int i) {
    int r = 0;
    int n = s->m_08;

    if (i >= 0) {
        goto test;
    next:
        i++;
    test:
        if (i < n) {
            Step32 *p = &s->m_00[i];
            int kind = p->m_00;

            p->m_04 = p->m_08;
            switch (kind) {
            case 1:
            case 8:
            case 9:
            case 10:
                r = 1;
                // falls through (with a break, GCC lays the cases out differently)
            case 0:
                if (p->m_04 >= 0) {
                    r = 1;
                }
                break;
            case 2:
            case 4:
                if (!o->m_304 && !(o->m_378->m_00 & 0x102)) {
                    Run32 *rr = o->m_378;
                    Bike32 *b = 0;

                    if (rr->m_1E24 >= 0) {
                        b = &rr->m_2E8[rr->m_1E24];
                    }
                    if (b->m_00b[1] == 3 && (!b->m_41 || kind == 4) && rr->m_1F58) {
                        Body32 *nb, *old;

                        if (kind == 2) {
                            func_800A6788(14, 0);
                        }
                        old = b->m_30;
                        nb = o->m_378->m_1F58;
                        p->m_0C = b;
                        p->m_10 = b->m_30;
                        b->m_30 = nb;
                        b->m_00 = (b->m_00 & ~0x3E) | 4;
                        nb->m_54 = b;
                        func_80067650(nb, old, o);
                        p->m_04 = p->m_08;
                        r = 1;
                    }
                }
                break;
            case 3: {
                Step32 *q = &s->m_00[s->m_04];

                if (q->m_00 == 2) {
                    p->m_0C = q->m_0C;
                    p->m_10 = q->m_10;
                    p->m_04 = p->m_08;
                    r = 1;
                }
                break;
            }
            case 5: {
                Run32 *rr = o->m_378;

                if (!(rr->m_00 & 0xA8)) {
                    Bike32 *b = 0;

                    if (rr->m_1E24 >= 0) {
                        b = &rr->m_2E8[rr->m_1E24];
                    }
                    if (b->m_00b[1] == 3) {
                        r = 1;
                        o->m_43C->m_15C = 6;
                        o->m_382 = 0;
                        func_8006F7D4();
                    }
                }
                break;
            }
            case 7:
                r = func_80019D0C(o->m_6C, o->m_498->m_24, 1, 0, -1) != 0;
                break;
            case 6:
                break;
            }
            if (!r) {
                goto next;
            }
        }
    }
    s->m_04 = i;
    return r;
}

int func_80051DC4(Seq32 *s, Own32 *o) {
    int r = 0;

    if (s->m_04 >= 0 && s->m_04 < s->m_08) {
        Step32 *p = &s->m_00[s->m_04];

        r = 1;
        switch (p->m_00) {
        case 0:
        case 1:
        case 2:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
            break;
        case 3:
        case 4: {
            Bike32 *b = p->m_0C;
            Body32 *n, *old;

            b->m_00 = (b->m_00 & ~0x3E) | 2;
            n = p->m_10;
            old = b->m_30;
            b->m_30 = n;
            n->m_54 = b;
            func_800334E8(n, old, o);
            break;
        }
        case 5:
            o->m_382 = 1;
            break;
        }
    }
    if (r) {
        D_800CB3BC = 1;
    }
    return r;
}

// The search is a goto loop: written as a for or a while, GCC copies its first test before it.
int func_80051EA4(Seq32 *s, Own32 *o) {
    int r = 0;

    if (s->m_04 >= 0 && s->m_04 < s->m_08) {
        Step32 *p = &s->m_00[s->m_04];
        int done = 0;

        r = 1;
        switch (p->m_00) {
        case 8:
            p->m_04 -= D_800D6128;
            done = p->m_04 < 0 && (u32)(o->m_378->m_1E08 - 5) < 4;
            break;
        case 10:
            done = !func_8006AC5C(D_800CB478, 3) && !func_8006AC5C(D_800CB478, 4);
            break;
        case 9: {
            Node32 *n = o->m_6C->m_04;
            int found = 0;

            goto test;
        next:
            n = n->m_0C;
        test:
            if (n) {
                // A workaround: the do { } while (0) weighs the node's uses as a loop's, which
                // puts it in $a0 as in the original (the permuter's find).
                do {
                    if ((u32)(((n->m_18 >> 6) & 0x3F) - 5) >= 3 || !(n->m_18 << 30)) {
                        goto next;
                    }
                    found = 1;
                } while (0);
            }
            done = !found;
            break;
        }
        case 1:
            func_8005C0E4(o);
            done = 1;
            break;
        case 3:
        case 4:
            p->m_04 -= D_800D6128;
            if (p->m_04 < 0) {
                done = 1;
                o->m_382 = -1;
                func_8006F7D4();
            }
            break;
        case 0:
        case 2:
            p->m_04 -= D_800D6128;
            if (D_800CB410 || p->m_04 < 0) {
                done = 1;
            }
            break;
        case 5:
            if (!o->m_43C->m_15C) {
                done = 1;
            }
            break;
        case 7:
            if (!o->m_498->m_24 || !(o->m_498->m_24->m_18 << 30)) {
                done = 1;
            }
            break;
        case 6:
            break;
        }
        if (done) {
            func_80051DC4(s, o);
            r = func_80051AE0(s, o, s->m_04 + 1);
        }
        if (!r) {
            o->m_B8->m_AC = -1;
        }
    }
    return r;
}

Step32 *func_80052120(Seq32 *s) {
    Step32 *p = 0;

    if (s->m_04 >= 0 && s->m_04 < s->m_08) {
        p = &s->m_00[s->m_04];
    }
    return p;
}

#ifdef NON_MATCHING
/* The race's draw: the HUD's two sets of lines, then each view's scene (func_80053F54), its
 * sprites, the map, the bikes' names, then the text. 14 off (17 with func_80044DB8 called as void): the flag passed to
 * func_8008388C (set only in two-player with D_800D49A4 == 1) is a store-flag (xori, sltiu)
 * where the original branches, and it and the hoisted 0x200 swap $s3 and $s4; the original's
 * jump pass didn't find the flag's 0 (setting it from a register CSE later finds is 0 gives
 * the branch). The index is the original's store-flag (sltu in the delay slot) when written
 * i = m != 0 (20 to 17); with the flag in an if under it, or as m && ..., the jump pass makes
 * both store-flags (295 off). $v1/$v0 for D_800CAE80, $a1/$v1 for the first block's &m_C4. Needs
 * -fmove-all-movables (the loop's constants hoisted and spilled into $t0) and the loop's
 * index apart from the blocks' (int j). */
int func_80044DB8__ret(Own32 *o) __asm__("func_80044DB8");
int func_8005215C(Own32 *o) {
    int i;

    D_800C5E14 = D_800CAE80;
    func_80044DB8__ret(o);
    if (D_800C89FC && !((s8 *)D_800C89FC)[2]) {
        int f;

        if (o->m_378->m_00 & 0xA8) {
            f = -1;
            i = 1;
        } else {
            f = 0x20;
            i = 0;
        }
        do {
            func_800831BC(D_800C89FC, i, f, func_800891E8((char *)D_800C886C + 0x30, o->m_C4[i]),
                          0x100);
        } while (--i >= 0);
    }
    if (D_800C8A00 && !((s8 *)D_800C8A00)[0]) {
        int c;
        int *ids = o->m_C4;

        {
            int m = o->m_378->m_00 & 0xA8;

            i = m != 0;
            c = m ? D_800D49A4 == 1 : 0;
        }
        do {
            func_8008388C(D_800C8A00, i, 0x1E, func_800891E8((char *)D_800C886C + 0x30, ids[i]),
                          0x200, c);
        } while (--i >= 0);
    }
    func_80052868(o, D_800C886C);
    func_800A7034((void *)func_800544A8, o);
    func_80083078(D_800C89F4, -1, o);
    {
        int j;
        s8 *sel = o->m_470;
        void **grp = o->m_310;
        int *d4 = o->m_D4;

        for (j = 0; j < 2; j++, grp++, d4++) {
            Flags32 fl = o->m_488[j];

            if (fl.b0) {
                VtEntry32 *e = &D_800C886C->m_68[14];
                Ent32 *g = ((Ent32 * (*)(void *, int)) e->m_func)((char *)D_800C886C + e->m_delta,
                                                                  o->m_BC[j]);
                void *s = *(void **)((char *)g + 0x9C);

                if (s) {
                    func_8004F828((int)o, (int)s);
                    if (fl.b7) {
                        func_8001F7E4(D_800CC698);
                        SPAD_STACK(0x1F800400);
                        func_80020AB0(D_800C5E10);
                        SPAD_STACK_END();
                    }
                    func_80053F54(o, j);
                    func_80053D4C(o);
                    if (fl.b4 && *o->m_84 > 0) {
                        func_800177E8(o->m_74, 0, *o->m_84);
                    }
                    if (fl.b9 && o->m_378->m_1E08 == 3) {
                        int a;
                        Sys32 *sys;

                        if (D_800D49F0 & 7) {
                            Run32 *r;
                            Bike32 *b;
                            int n;

                            func_80085258();
                            b = 0;
                            n = sel[j];
                            r = o->m_378;
                            if (n >= 0) {
                                b = &r->m_2E8[n];
                            }
                            func_80084E1C(r, o->m_43Ca[j], b, r->m_08);
                        }
                        sys = D_800C886C;
                        a = 0;
                        if (D_800D49A4 == 1 && (o->m_378->m_00 == 0x20 || o->m_378->m_00 == 8)) {
                            a = 1;
                        }
                        func_800547FC(o, sys, j, a);
                        {
                            int kind = o->m_378->m_10->m_52C;

                            if (kind != 1 && kind != 2 && kind != 4 && kind != 5 && kind != 6) {
                                func_800539DC(o, j);
                            }
                        }
                    }
                    if (fl.b2) {
                        func_80092684(o->m_3E0, s);
                    }
                    if (fl.b8) {
                        func_8006AE54(D_800CB478, o->m_BC[j]);
                    }
                    if (!o->m_304 && fl.b9) {
                        func_80053250(o, j);
                        if (o->m_378->m_1E08 < 4 && !(o->m_378->m_00 & 0xA8) && o->m_484) {
                            func_80086A78(o->m_484);
                        }
                    }
                    if (fl.b8) {
                        func_8006AE54(D_800CB478, o->m_C4[j]);
                        func_8006AE54(D_800CB478, *d4);
                        func_8006B134(*grp);
                    }
                }
            }
        }
    }
    i = *(int *)((char *)D_800C886C + 0x34) - 1;
    do {
        func_8006AE54(D_800CB478, i);
    } while (--i >= 0);
    func_80052EB0(o);
    if (o->m_35C) {
        func_80084D58();
    }
    o->m_490 = 0;
    func_80052720_o(o);
    D_800C5E14 = 0;
    return 1;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_32", func_8005215C);
#endif

/* Bit 0 of D_800D5FD8 blinks (cleared every 64 frames, set 32 frames later), and its bits 3 to 0
 * are written into D_800D4798 as a string of '0's and '1's and drawn. The digit's address is
 * taken before its test, from the text's own name (d, a copy of it, clears the first byte), and
 * the next byte's index is a variable of its own; the call's coordinates are read into locals
 * first. */
void func_80052720(void) {
    if (D_800D5FD4 & 0x400) {
        int c = ++D_800C676C;
        int m;
        int i;
        VtEntry32 *e;

        if (!(c & 0x3F)) {
            D_800D5FD8 &= ~1;
        } else if (!(c & 0x1F)) {
            D_800D5FD8 |= 1;
        }
        m = 8;
        i = 0;
        {
            char *d = &D_800D4798;

            *d = 0;
            while (i < 4) {
                char *p = &(&D_800D4798)[i];
                char c = '0';

                if (D_800D5FD8 & m) {
                    c = '1';
                }
                m >>= 1;
                *p = c;
                {
                    int j = i + 1;
                    (&D_800D4798)[j] = 0;
                    i = j;
                }
            }
        }
        e = &D_800C886C->m_68[14];
        ((int (*)(void *, int))e->m_func)((char *)D_800C886C + e->m_delta, 0);
        if (D_800C89D8 != 0xFFFF) {
            D_800C89D8 = 0xFFFF;
            func_80080F8C();
        }
        {
            int x = D_800C8D90->m_18 + 0x1E;
            int y = D_800C8D90->m_24;

            func_80080040(D_800CC07C_a[0], &D_800D4798, x, y, 0);
        }
    }
}

#ifdef NON_MATCHING
/* Each bike's detail level for each player's view (by its distance, 4 when unseen), then
 * the bikes drawn for each view at the level the two views agree on. Compiled, not
 * hand-written (docs/matching/issue-33-langimg-chunk32.md, wave 14): the `sub` is
 * MULSHIFT's, the $t1 saved around each call GCC's caller-save. 180 aligned (190 without
 * the three do-whiles, a greedy sweep's): the registers. The pointers stepped to the
 * views' slots and keys take enough of the race's references that it's caller-saved in
 * $t1, as the original's; but the count j still gets $s4 where the original spills it
 * (0x7C), so i, the 1 and the two hoisted constants (0x55555556, 0x1DFFF) are a
 * register off, and the view's pointer has its own slot. */
void func_80052868(Own32 *o, Sys32 *s) {
    int lv[2][5];
    Vec32 w;
    Vec32 t;
    Vec32 d;
    int depth;
    int j;
    int n = o->m_488[0].b0 + o->m_488[1].b0;

    Pl32 **pv = o->m_43Cp;

    for (j = 0; j < 2; j++, pv++) {
        if (o->m_488[j].b0 && *pv) {
            int i;
            Bike32 *b = o->m_378->m_2E8;

            for (i = 0; i < 5; i++, b++) {
                if ((b->m_00 >> 6) & 1) {
                    int l = 4;
                    int old;

                    if (i != 1 || o->m_378->m_00 != 2 || b->m_00b[1] != 3) {
                        int hit = func_8001DF10(&o->m_49C[j], &b->m_30->m_64, 0x3000,
                                                o->m_C70->m_38, &depth);

                        if (hit || b->m_189) {
                            int ax, ay, az, mx, m2, dist;

                            if (hit) {
                                w = b->m_30->m_64;
                            } else {
                                t = b->m_2B8;
                                w = t;
                            }
                            func_800998D0(&d, &w, &(*pv)->m_F8);
                            ax = d.x;
                            ay = d.y;
                            az = d.z;
                            if (ax < 0) {
                                ax = -ax;
                            }
                            if (ay < 0) {
                                ay = -ay;
                            }
                            if (az < 0) {
                                az = -az;
                            }
                            mx = ax;
                            if (mx < ay) {
                                mx = ay;
                            }
                            m2 = mx * 2;
                            if (mx < az) {
                                m2 = az * 2;
                            }
                            do {
                                dist = MULSHIFT((m2 + ax + ay + az) / 3, D_800CA948 * 16, 12);
                            } while (0);
                            if (dist < 0xC000) {
                                l = 2;
                                if (n == 1) {
                                    l = 3;
                                }
                            } else if (dist < 0xF000) {
                                l = 2;
                            } else {
                                l = dist < 0x1E000;
                            }
                            if ((o->m_378->m_1E08 == 4 && b->m_f.m_kind == 1) || b->m_189 ||
                                (n == 1 && !D_800D5F40)) {
                                l = 3;
                            }
                        }
                    }
                    old = b->m_3C8[j];
                    if (l >= old) {
                        b->m_3C8[j] = l;
                        lv[j][i] = l;
                    } else {
                        b->m_3C8[j] = l;
                        lv[j][i] = old;
                    }
                }
            }
        }
    }
    {
        int key = -1;
        Ob32 *obj = 0;
        int i;
        Bike32 *b;

        do {
            o->m_394 = 0;
        } while (0);
        b = o->m_378->m_2E8;
        for (i = 0; i < 5; i++, b++) {
            if ((b->m_00 >> 6) & 1) {
                void *prev = 0;

                int *pk = o->m_BC;

                for (j = 0; j < 2; j++, pk++) {
                    if (o->m_488[j].b0) {
                        void *mdl;

                        if (key != *pk) {
                            VtEntry32 *e;

                            key = *pk;
                            e = &s->m_68[14];
                            obj =
                                ((Ob32 * (*)(void *, int)) e->m_func)((char *)s + e->m_delta, key);
                        }
                        mdl = obj->m_9C;
                        if (mdl) {
                            int z;

                            do {
                                func_8004F828((int)o, o->m_43Ca[j]);
                            } while (0);
                            if (j != 0 && (u32)(lv[j - 1][i] - 2) >= 2) {
                                prev = 0;
                            }
                            z = b->m_325 == 0;
                            if (b->m_43 == j) {
                                if ((u32)(o->m_430[j] - 8) < 2) {
                                    goto next;
                                }
                                if (b->m_320) {
                                    func_8003442C(b->m_31C, b, mdl);
                                    func_800618BC(o, i, b, mdl, prev, 3, 0);
                                    goto next;
                                }
                            }
                            if (lv[j][i] != 4) {
                                func_800618BC(o, i, b, mdl, prev, lv[j][i], z);
                            }
                        next:
                            prev = mdl;
                            o->m_394 += b->m_35E;
                        }
                    }
                }
            }
        }
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_32", func_80052868);
#endif

// The text's mode and colours. The font is read into a local between the colour's
// stores, through an unsized alias: GCC then loads it after the second store, as the original.
void func_80052EB0(Own32 *o) {
    int t;
    VtEntry32 *e = &D_800C886C->m_68[14];
    Box32 *g = ((Box32 * (*)(void *, int)) e->m_func)((char *)D_800C886C + e->m_delta, 10);

    if (D_800C89D4 != 8 || D_800C89D5 != 0) {
        D_800C89D4 = 8;
        D_800C89D5 = 0;
        func_80080F8C();
    }
    if (D_800D5F40 == 4 || D_800D5F40 == 0 || o->m_378->m_00 == 4) {
        func_80053048(o);
    }
    if (o->m_304) {
        int f;

        D_800C885C = 4;
        D_800C8860 = 0xFFFFFF;
        f = D_800CC084_a[0];
        D_800C885D = 0x80;
        func_80077BE4(f, 0x20, g->m_1C, g->m_20);
    }
    t = -(o->m_00 & 1);
    if (t && (u32)(o->m_378->m_1DF4 + 5499) < 7000 && D_800CB374) {
        func_80085C28(&D_800CB368);
    }
    if ((D_800D49F0 >> 4) & 1) {
        func_80084720(o, D_800C886C);
    }
}

void func_80053048(Own32 *o) {
    Run32 *r = o->m_378;

    if (r->m_1E08 == 3) {
        int f = -1;

        if (r->m_1DF0 < 2000) {
            f = 2;
        } else if (r->m_1DF0 < 5000) {
            f = 4;
        } else if (r->m_1DF0 < 10000) {
            f = 8;
        }
        if (o->m_04 & f) {
            int x, y, w;

            if (D_800C89D4 != 8 || D_800C89D5 != 0x80) {
                D_800C89D4 = 8;
                D_800C89D5 = 0x80;
                func_80080F8C();
                r = o->m_378;
            }
            y = 0x10;
            x = D_800C8D90->m_20;
            if (D_800D5F40 == 4) {
                x += 0x1C;
            }
            if ((r->m_00 & 0xA8) && !D_800D49A4) {
                x = D_800C8D90->m_2C;
                y = 0x110;
            }
            D_800C89D0 = y;
            w = D_800C8D90->m_28;
            {
                // The font read through a pointer: as the plain global GCC loads it before
                // D_800C89F4, the original after (the permuter's find).
                int *font = &D_800CBD64;

                func_80080040(*font, (char *)D_800C89F4 + 0xB8, w, x, 0);
            }
        }
    }
}

Spr32 *func_80053198(Own32 *o, int i) {
    Run32 *r = o->m_378;
    int k = o->m_470[i];
    Bike32 *b = 0;

    if (k >= 0) {
        b = &r->m_2E8[k];
    }
    if (r->m_00 & 0xA8) {
        int v;

        if (b->m_00b[1] == 3) {
            v = 8;
        } else if (b->m_00b[1] == 4) {
            v = 6;
        } else {
            v = r->m_1E08;
        }
        return (Spr32 *)func_8008280C(D_800CBD50, r->m_00, v, i);
    }
    return (Spr32 *)func_8008280C(D_800CBD50, r->m_00, r->m_1E08, i);
}

void func_80053250(Own32 *o, int i) {
    VtEntry32 *e;
    Run32 *r;
    int n, m;
    Bike32 *b;
    Spr32 *sp;
    int k;

    if (D_800C89D4 != 8 || D_800C89D5 != 0) {
        D_800C89D4 = 8;
        D_800C89D5 = 0;
        func_80080F8C();
    }
    e = &D_800C886C->m_68[14];
    ((int (*)(void *, int))e->m_func)((char *)D_800C886C + e->m_delta, o->m_C4[i]);
    for (k = 2; k >= 0; k--) {
        if (o->m_3B8[k].m_5A == o->m_C4[i] && o->m_3B8[k].m_10 > 0 && o->m_3B8[k].m_12 > 0) {
            func_800865B4(&o->m_3B8[k]);
        }
    }
    r = o->m_378;
    n = o->m_470[i];
    b = 0;
    if (n >= 0) {
        b = &r->m_2E8[n];
    }
    if (!func_800846AC(r, b, n, D_800C8D90, i, o->m_04)) {
        return;
    }
    sp = func_80053198(o, i);
    if (sp) {
        int t, t0, t1;
        int f;

        sp->m_0C = sp->m_08;
        t = D_800D6124.m_t;
        t0 = o->m_378->m_1E14[i];
        t1 = o->m_378->m_1E1C[i];
        if (t0 != -1 && t1 == -1 && t - t0 > 500 && func_80082B64(D_800C89F4, b)) {
            Part32 *q = func_800841BC(sp, 11, 1);

            if (q) {
                q->m_1C.a = 2;
                q->m_1C.b = 500;
                q->m_1C.c = 0;
            }
            o->m_378->m_1E1C[i] = t;
            o->m_490 = 1;
        }
        func_80083078(D_800C89F4, i, o);
        f = sp->m_0C;
        if (!D_800C89F4->m_C8) {
            f &= ~1;
            f &= ~2;
        } else {
            f |= 3;
        }
        if (o->m_378->m_10->m_52C != 7 || !D_800C89F4->m_98[i].m_00) {
            f &= ~0x200;
            f &= ~0x400;
            f &= ~0x800;
        } else {
            f |= 0xE00;
        }
        sp->m_0C = f;
        func_800842E8(sp, 0, 16, !o->m_490);
        if ((D_800C89DC & 0xFFFFFF) != D_800C89D8) {
            D_800C89D8 = D_800C89DC & 0xFFFFFF;
            func_80080F8C();
        }
        func_800536F4(o, i, sp);
    }
    if (D_800C89FC) {
        func_80083618(D_800C89FC, i);
    }
    if (D_800D5F40 == 0 && (o->m_378->m_1E08 == 3 || o->m_378->m_1E08 == 4)) {
        func_80082FA8(D_800C89F4, o->m_378);
        func_800537FC(o, i, b);
    } else if (D_800D5F40 == 2 && o->m_378->m_1E08 == 3) {
        func_80053738(o, i);
    }
    if (o->m_378->m_00 == 8 && (m = D_800D49A4) == 1) {
        Part32 *q = func_800841BC(sp, 8, 0);

        if (q) {
            if (i == m) {
                q->m_14.b = 0;
                q->m_18.a = 0;
            } else {
                q->m_14.b = 0x20;
                q->m_18.a = 0x20;
            }
            q->m_0C.b = 1;
        }
    }
    func_800846FC();
}
