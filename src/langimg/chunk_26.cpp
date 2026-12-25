#include "common.h"
#include "stdarg.h"
#include "langimg/display.h"

/* A class on chunk_23's named objects holding a list of others, written as
 * plain functions on a struct (docs/matching/issue-27-langimg-chunk26.md). */

extern "C" {
// A GCC 2 vtable entry
struct VtEntry26 {
    short m_delta;
    short m_index;
    int (*m_func)(void *self);
};

struct Stage26;
struct Lists26;

// A named object (chunk_23's): its kind at 0x10
// The flags word's bits, as func_80045A7C reads them (signed 1-bit fields)
struct Bits26 {
    int m_b0 : 1;
    int m_b1 : 1;
    int m_b2 : 1;
    int m_b3 : 1;
    int m_b4 : 1;
    int m_b5 : 1;
    int m_b6 : 1;
    int m_b7 : 1;
};

struct Named26 {
    union {
        int m_00; // flags
        Bits26 m_f;
    };
    int m_04;
    int m_08; // when it was made
    int m_0C; // how long it lasts, or -1
    int m_10; // its kind
    int m_14;
    int m_18;
    int m_1C;
    int m_20;
    u8 m_24[0x38];
    int m_5C; // its number
    void *m_60;
    int m_64;
    VtEntry26 *m_vtable; // 0x68
    u8 m_6C[0x34];
    int m_A0;
    Stage26 *m_A4;
    u8 m_A8[4];
    int m_AC, m_B0, m_B4, m_B8, m_BC;
};

// A stage (chunk_23's), what m_A4 points at
struct Stage26 {
    u8 m_00[0x90];
    int m_90;
    int m_94[9];
    int m_B8, m_BC;
    int *m_C0;
    u8 m_C4[4];
    int m_C8, m_CC, m_D0, m_D4;
    u8 m_D8[0x70];
    int *m_148;
    int m_14C;
    int m_150;
    u8 m_154[0x948];
    struct Hud26 *m_A9C;
};

// The race's settings (chunk_23's)
struct Config26 {
    u8 m_00[0xBC];
    int m_BC, m_C0, m_C4, m_C8;
    int m_CC[6];
    u8 m_E4[4];
    int m_E8[9];
};

// A node of the list at 0x2B4
struct Node26 {
    Node26 *m_next;
    Node26 *m_prev;
    Named26 *m_obj;
};

// The object holding the list
struct Owner26 {
    u8 m_00[0x280];
    struct Lists26 *m_280; // the values' lists
    int *m_284;
    int *m_288;
    int *m_28C;
    int *m_290;
    int *m_294;
    int m_298; // how many values
    int m_29C; // frames run
    u8 m_2A0[0xC];
    int m_2AC; // the time
    u8 m_2B0[4];
    Node26 *m_list;
};

// A value that starts at 0
struct Zero26 {
    int m_00;

    Zero26() {
        m_00 = 0;
    }
};

// What m_280 points at
struct Lists26 {
    int m_00;
    int *m_04;
    int *m_08;
    int m_0C;
    VtEntry26 *m_vtable; // 0x10
};

// Six arrays
struct Arrs26 {
    int m_00;
    void *m_04, *m_08, *m_0C, *m_10, *m_14;
    int m_18;
};

#define VCALL(o, i) ((o)->m_vtable[i].m_func((char *)(o) + (o)->m_vtable[i].m_delta))
// The display's (its vtable is m_vt)
#define VCALLD(o, i) (((int (*)(void *))(o)->m_vt[i].m_func)((char *)(o) + (o)->m_vt[i].m_delta))
#define VCALLV(o, i) \
    (((void (*)(void *))(o)->m_vtable[i].m_func)((char *)(o) + (o)->m_vtable[i].m_delta))
#define VCALLV1(o, i, a) \
    (((void (*)(void *, int))(o)->m_vtable[i].m_func)((char *)(o) + (o)->m_vtable[i].m_delta, a))
#define VCALL1(o, i, a) \
    (((int (*)(void *, int))(o)->m_vtable[i].m_func)((char *)(o) + (o)->m_vtable[i].m_delta, a))

extern int D_800CAE88; // how many hold the sound
extern int D_800CABC0;
extern u8 D_800C5BF0[], D_800C5CD8[]; // vtables
extern char D_800C5804[];             // the default name
void __builtin_delete(void *p);
void __builtin_vec_delete(void *p);
int func_8003FDD4(Named26 *o);
void func_8003FE2C(Named26 *o, const char *name);
void func_8003FCF8(Named26 *o, int f);
void func_80044CC4(Named26 *o);
void func_8004506C(int *a, int b);
void func_80044FE8(int *a);
void func_80046564(Owner26 *o, Lists26 *first, int n, int *rest);

Named26 *func_800460E4(Owner26 *o, int kind, int sub);
Named26 *func_80046158(Owner26 *o);
Node26 *func_80046158_n(Owner26 *o) __asm__("func_80046158");
int func_80046194(Owner26 *o, Named26 *x);
int func_800462A4(Owner26 *o, int kind);
int func_8004636C(Owner26 *o, Named26 *x, int s, int a);
Arrs26 *func_80046408(Arrs26 *a);
void func_8004642C(Arrs26 *a, int f);
void func_800464F4(Owner26 *o, Lists26 *first, ...);
void func_8004673C(void);
void func_80046778(void);
Named26 *func_800467B8(Named26 *o);
void func_80046848(Named26 *o, int f);
void func_80046A74(Named26 *o);
void func_80046870(Named26 *o, int f);
extern int D_800C8D8C;
extern int D_800C89E8;
extern char D_800C5810[], D_800C5830[], D_800C5850[], D_800C585C[];
int func_80096290(char *name);
void func_8003B47C(void *a);
int func_800955C4(int a, const char *name);
void func_8007F2AC(int a, int b, int c);
int func_8008106C(void *p);
void func_80081154(int a, int b);
void func_800811C4(int a, int b, int c);
void func_80046B78(Named26 *o);
void func_80046C40(Named26 *o);
int func_80045F78(Owner26 *o, Named26 *x, int sub, int s, int a);
extern Named26 *D_800CAE80; // the object being added
void *__builtin_new(unsigned int n);
void *__builtin_vec_new(unsigned int n);
void *memset(void *p, int c, unsigned int n);
extern Config26 D_800CC030;
int func_800452BC(Owner26 *o);
extern int D_800D489C;
extern s8 D_800C9D3D;
extern int D_800D5FD0, D_800D48A8, D_800D5F3C, D_800D5EF8, D_800D5F0C, D_800D5EC0;
}

#ifdef NON_MATCHING
// 3 off, registers only: the module's object's vtable call (after the made
// count is checked) has the object in $a1 and the delta in $a0, the other way
// round (the delta added first gives the original's addu). The pass counter
// and the made count were in each other's saved registers ($s5/$s6): global
// alloc's priorities (tools/regprio.py) put the pass first; three of the made
// count's uses in do { } while (0)s weigh its references as a loop's and give
// it the higher priority, with the counters declared and reset made first.
// A message: what to do to an object, when and in which pass (0x50 bytes)
struct Msg26 {
    int m_00;      // done
    int m_04;      // when it was sent, or -1
    int m_08;      // its delay
    int m_0C;      // what
    int m_10;      // the pass it runs in
    Named26 *m_14; // the object
    int m_18;      // the kind to make
    int m_1C;
    int *m_20;
    int m_24;
    Lists26 *m_28;
    int m_2C;
    int m_30[8];
};

struct Time26 {
    int m_t : 30;
    u32 m_f : 2;
};
extern "C" {
extern Time26 D_800D6124;
int func_8003FD5C(Named26 *o, int s);
Named26 *func_80048A2C(void *p);
Named26 *func_800404D0(void *p);
}

/* The messages run, pass by pass, until none is left in a pass; then the
 * values' lists told. */
int func_800452BC(Owner26 *o) {
    int made = 0;
    int gone = 0;
    int pass = 0;
    int i = 0;

    do {
        int all;

        do {
            for (i = 0; i < 8; i++) {
                Msg26 *m = &((Msg26 *)o)[i];

                if (m->m_00 || m->m_10 != pass) {
                    continue;
                }
                if (m->m_04 != -1 && m->m_08 + m->m_04 < D_800D6124.m_t) {
                    continue;
                }
                switch (m->m_0C) {
                case 0:
                    break;
                case 8:
                    func_80046564(o, m->m_28, m->m_2C, m->m_30);
                    break;
                case 1: {
                    int k = -1;

                    if (o->m_280) {
                        Arrs26 *a = (Arrs26 *)&o->m_280;
                        Named26 *x = m->m_14;
                        int j;

                        for (j = 0; j < a->m_18; j++) {
                            if (x == ((Named26 **)a->m_08)[j]) {
                                k = j;
                                break;
                            }
                        }
                        if (k != -1) {
                            VCALLV(x, 6);
                            m->m_0C = 7;
                            m->m_14 = 0;
                        }
                    }
                    if (m->m_14) {
                        func_8003FDD4(m->m_14);
                        VCALLV(m->m_14, 6);
                        func_80046194(o, m->m_14);
                    }
                    break;
                }
                case 2: {
                    Named26 *x;
                    int k;

                    switch (m->m_18) {
                    case 0x10:
                        x = func_80048A2C(__builtin_new(0xD0C));
                        break;
                    case 0x11:
                        x = func_800467B8((Named26 *)__builtin_new(0xD4));
                        break;
                    case 0x12:
                        x = func_800404D0(__builtin_new(0x174));
                        break;
                    }
                    k = -1;
                    if (o->m_280) {
                        Arrs26 *a = (Arrs26 *)&o->m_280;
                        int c = m->m_18;
                        int j;

                        for (j = 0; j < a->m_18; j++) {
                            if (c == ((int *)a->m_04)[j]) {
                                k = j;
                                break;
                            }
                        }
                        if (k >= 0) {
                            if (VCALL1(x, 2, (int)m->m_20)) {
                                o->m_288[k] = (int)x;
                                x = 0;
                                o->m_28C[k] = (int)m->m_20;
                                o->m_290[k] = m->m_10;
                                o->m_294[k] = m->m_24;
                                m->m_0C = 6;
                            } else {
                                o->m_298--;
                                if (!x) {
                                    break;
                                }
                                VCALLV1(x, 1, 3);
                                x = 0;
                            }
                        }
                    }
                    if (x) {
                        if (VCALL1(x, 2, (int)m->m_20)) {
                            if (func_80045F78((Owner26 *)&D_800CABC0, x, m->m_1C, -1,
                                              (int)m->m_20)) {
                                if (func_8003FD5C(x, *m->m_20)) {
                                    x->m_00 = m->m_24 | 0x80;
                                } else {
                                    func_80046194(o, x);
                                    x = 0;
                                }
                            } else {
                                VCALLV1(x, 1, 3);
                                x = 0;
                            }
                        } else {
                            VCALLV(x, 7);
                        }
                    }
                    break;
                }
                case 6:
                    do {
                        made++;
                    } while (0);
                    m->m_0C = 0;
                    break;
                case 7:
                    gone++;
                    m->m_0C = 0;
                    break;
                case 3:
                    func_8003FD5C(m->m_14, (int)m->m_20);
                    break;
                case 4:
                    m->m_14->m_14 = (int)m->m_20;
                    break;
                case 5:
                    m->m_14->m_0C = (int)m->m_20;
                    break;
                }
                if ((u32)(m->m_0C - 6) >= 2) {
                    m->m_00 = 1;
                }
            }
            {
                Lists26 *l = o->m_280;
                int ok = 1;

                if (l) {
                    if (made == o->m_298) {
                        if (VCALL(l, 1)) {
                            made = 0;
                            pass = 0;
                            for (; pass < 5; pass++) {
                                for (i = 0; i < o->m_298; i++) {
                                    if (o->m_290[i] == pass) {
                                        Named26 *x = (Named26 *)o->m_288[i];

                                        if (ok && func_80045F78((Owner26 *)&D_800CABC0, x,
                                                                o->m_290[i], -1, o->m_28C[i])) {
                                            made++;
                                            if (func_8003FD5C(x, *(int *)o->m_28C[i])) {
                                                x->m_00 = o->m_294[i] | 0x80;
                                            } else {
                                                func_80046194(o, x);
                                            }
                                        } else if (x) {
                                            VCALLV1(x, 1, 3);
                                        }
                                    }
                                }
                            }
                            do {
                                if (made == o->m_298) {
                                    Lists26 *q = o->m_280;

                                    q->m_vtable[2].m_func(
                                        (char *)(q->m_vtable[2].m_delta + (int)q));
                                }
                            } while (0);
                            do {
                                made = 0;
                            } while (0);
                        }
                    } else if (gone == o->m_298) {
                        if (VCALL(l, 3)) {
                            for (i = 0; i < o->m_298; i++) {
                                func_8003FDD4((Named26 *)o->m_288[i]);
                                VCALLV((Named26 *)o->m_288[i], 6);
                                func_80046194(o, (Named26 *)o->m_288[i]);
                            }
                            gone = 0;
                            VCALL(o->m_280, 4);
                            func_800464F4(o, 0);
                        }
                    }
                }
            }
            for (all = 1, i = 0; all; i++) {
                Msg26 *m;

                if (i >= 8) {
                    break;
                }
                m = &((Msg26 *)o)[i];
                all &= m->m_00 || m->m_10 != pass;
            }
            i = 0;
        } while (!all);
        pass++;
    } while (pass < 5);
    return 1;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_26", func_800452BC);
#endif

extern "C" {
extern Node26 *D_800CAE74; // every named object
extern u8 D_800CAE84;
extern int D_800CAE60;
int func_800452BC(Owner26 *o);
void func_800450C0(Owner26 *o, int a);
void func_80074650(void);
int func_800AFD38(void *a, Named26 *o);
int func_800B0064(void);
void func_800AFC0C(void *a, Named26 *o);
void func_8006C7A0(void);
void func_800A54F0(int a);
int func_80045A7C(Owner26 *o);
}

/* A frame of the named objects: those of the list whose time is up taken out; for every object
 * (D_800CAE74) its value at 0x64 from func_800AFD38 while bit 2 is set; bit 3 moved to the
 * highest-numbered (0x5C) with bit 4; each other object with bit 3 tested against each one
 * (func_800B0064), bit 2 then copied from bit 5 and every bit 4 cleared, the object's bit 2
 * handled (func_800AFC0C) and cleared; the virtual call at 5 of those with bit 0 (bit 7
 * cleared); then the display (gDisplayTable's holder 0's) given the objects from the list's last. The
 * flags' tests are signed 1-bit fields compared with 0 (sll, bgez); written as truth values,
 * GCC tests them with andi. */
int func_80045A7C(Owner26 *o) {
    int i;
    Node26 *n;
    Node26 *all;
    Named26 *x;
    Named26 *best;
    int more;

    D_800CAE80 = 0;
    D_800CAE84 = 0;
    for (i = 0; i < 1; i++) {
        if (gDisplayTable.m_items[i]) {
            gDisplayTable.m_items[i]->m_14 = 0;
        }
    }
    func_800452BC(o);
    func_800450C0(o, 0);
    func_80074650();
    if (o->m_list) {
        // A node variable of its own: through n, used by the later loops too, the node and the
        // -1 took each other's saved registers.
        Node26 *l = o->m_list;

        do {
            x = l->m_obj;
            if (x->m_0C != -1 && o->m_2AC - x->m_08 >= x->m_0C) {
                func_8003FDD4(x);
                func_80046194(o, x);
            }
        } while ((l = l->m_next));
    }
    all = D_800CAE74;
    if (all) {
        n = all;
        do {
            x = n ? n->m_obj : 0;
            if (x) {
                D_800CAE80 = x;
                if (x->m_f.m_b2 < 0 && x->m_60) {
                    x->m_64 = func_800AFD38(x->m_60, x);
                } else {
                    x->m_64 = 0;
                }
                D_800CAE80 = 0;
            }
        } while ((n = n->m_next));
        best = 0;
        n = all;
        do {
            x = n ? n->m_obj : 0;
            if (x) {
                if (x->m_f.m_b4 < 0 && (!best || best->m_5C < x->m_5C)) {
                    best = x;
                }
                x->m_f.m_b3 = 0;
            }
        } while ((n = n->m_next));
        if (best) {
            best->m_f.m_b3 = 1;
        }
        more = 1; // never cleared, but tested at the end of each pass as the original does
        n = all;
        do {
            x = n ? n->m_obj : 0;
            if (x) {
                Node26 *m;

                D_800CAE80 = x;
                m = all;
                do {
                    Named26 *y = m ? m->m_obj : 0;

                    if (y != x && y->m_f.m_b3 < 0) {
                        if (func_800B0064()) {
                            Node26 *k;

                            y->m_f.m_b2 = y->m_f.m_b5;
                            k = all;
                            do {
                                (k ? k->m_obj : 0)->m_f.m_b4 = 0;
                            } while ((k = k->m_next));
                            D_800CAE60 = 0;
                        }
                        if (x->m_f.m_b2 < 0) {
                            func_800AFC0C(x->m_60, x);
                            x->m_f.m_b2 = 0;
                        }
                    }
                } while ((m = m->m_next));
                D_800CAE80 = 0;
            }
            if (!more) {
                break;
            }
        } while ((n = n->m_next));
        n = all;
        do {
            x = n ? n->m_obj : 0;
            if (x) {
                int b;

                D_800CAE80 = x;
                b = x->m_f.m_b0; // read into a local: andi, negu, beqz
                if (b) {
                    VCALL(x, 5);
                    x->m_f.m_b7 = 0;
                }
                D_800CAE80 = 0;
            }
        } while ((n = n->m_next));
    }
    i = 0;
    func_8006C7A0();
    {
        Node26 *last = func_80046158_n(o);
        DisplayHolder *sc = gDisplayTable.m_items[i];

        if (sc) {
            Display *v = sc->m_display;

            gDisplay = v;
            if (v && v->m_1C) {
                Node26 *k = last;
                int r = 0;

                VCALLD(v, 5);
                for (; k; k = k->m_prev) {
                    x = k->m_obj;
                    D_800CAE80 = x;
                    if (x->m_18 == i && !v->m_04 && x->m_f.m_b1 < 0) {
                        r = VCALL(x, 4);
                    }
                }
                VCALLD(v, 6);
                if (r) {
                    VCALLD(v, 7);
                }
                v->m_20 = 0;
                VCALLD(v, 8);
            }
            func_800A54F0(0);
        }
    }
    o->m_29C++;
    return 1;
}

/* An object added to the list, before the first of its sub-kind or
 * higher. */
int func_80045F78(Owner26 *o, Named26 *x, int sub, int s, int a) {
    int r;

    D_800CAE80 = x;
    r = func_8004636C(o, x, s, a);
    if (r) {
        int found = 0;
        int head;
        Node26 *n;
        Node26 *m;
        Node26 *first;
        Node26 *prev;

        if (sub == 5) {
            sub = 4;
        }
        x->m_14 = sub;
        n = o->m_list;
        head = 0;
        first = n;
        if (n) {
            while (!found && n) {
                if (n->m_obj->m_14 >= sub) {
                    found = 1;
                    if (n == first) {
                        head = 1;
                    }
                } else {
                    prev = n;
                    n = n->m_next;
                }
            }
            if (found) {
                m = (Node26 *)__builtin_new(sizeof(Node26));
                if (m) {
                    Node26 *p;

                    m->m_obj = x;
                    p = n->m_prev;
                    m->m_next = n;
                    m->m_prev = p;
                    if (p) {
                        p->m_next = m;
                    }
                    n->m_prev = m;
                    if (head) {
                        o->m_list = m;
                    }
                }
            } else {
                m = (Node26 *)__builtin_new(sizeof(Node26));
                if (m) {
                    m->m_obj = x;
                    m->m_prev = prev;
                    m->m_next = 0;
                    prev->m_next = m;
                } else {
                    r = 0;
                }
            }
        } else {
            m = (Node26 *)__builtin_new(sizeof(Node26));
            if (m) {
                o->m_list = m;
                m->m_obj = x;
                m->m_prev = 0;
                m->m_next = 0;
            } else {
                r = 0;
            }
        }
    }
    D_800CAE80 = 0;
    return r;
}

/* The first in the list of a kind (0x13: any) and a sub-kind (5: any). */
Named26 *func_800460E4(Owner26 *o, int kind, int sub) {
    Named26 *r = 0;
    Node26 *n = o->m_list;

    while (n && !r) {
        Named26 *x = n->m_obj;

        if ((kind == 0x13 || x->m_10 == kind) && (sub == 5 || x->m_14 == sub)) {
            r = x;
        } else {
            n = n->m_next;
        }
    }
    return r;
}

/* The last in the list. */
Named26 *func_80046158(Owner26 *o) {
    Node26 *n = o->m_list;

    if (n) {
        while (n->m_next) {
            n = n->m_next;
        }
    }
    return (Named26 *)n;
}

/* An object taken out of the list and deleted. */
int func_80046194(Owner26 *o, Named26 *x) {
    Node26 *n = o->m_list;

    if (x && n) {
        if (x == n->m_obj) {
            Node26 *next = n->m_next;

            o->m_list = next;
            if (next) {
                next->m_prev = 0;
            }
        } else {
            int found = 0;

            n = n->m_next;
            while (!found && n) {
                Node26 *next = n->m_next;

                if (x == n->m_obj) {
                    Node26 *prev = n->m_prev;

                    found = 1;
                    if (prev) {
                        prev->m_next = next;
                    }
                    if (next) {
                        next->m_prev = prev;
                    }
                } else {
                    n = next;
                }
            }
        }
        n->m_obj = 0;
        VCALLV(x, 7);
        if (n) {
            __builtin_delete(n);
        }
        if (x) {
            VCALLV1(x, 1, 3);
        }
    }
    return 1;
}

/* The list's objects of a kind (0x13: all) stopped and deleted. */
int func_800462A4(Owner26 *o, int kind) {
    Node26 *n = o->m_list;

    while (n) {
        Node26 *next = n->m_next;

        if (kind == 0x13 || n->m_obj->m_10 == kind) {
            func_8003FDD4(n->m_obj);
            VCALLV(n->m_obj, 6);
            func_80046194(o, n->m_obj);
        }
        n = next;
    }
    o->m_list = 0;
    return 1;
}

int func_8004636C(Owner26 *o, Named26 *x, int s, int a) {
    int r = 0;

    if (x) {
        r = VCALL1(x, 3, a);
        if (!r) {
            VCALLV(x, 6);
            x = 0;
        }
        if (s != -1) {
            x->m_0C = s;
        }
    }
    return r;
}

Arrs26 *func_80046408(Arrs26 *a) {
    a->m_00 = 0;
    a->m_04 = 0;
    a->m_08 = 0;
    a->m_0C = 0;
    a->m_10 = 0;
    a->m_14 = 0;
    a->m_18 = 0;
    return a;
}

void func_8004642C(Arrs26 *a, int f) {
    if (a->m_04) {
        __builtin_vec_delete(a->m_04);
        a->m_04 = 0;
    }
    if (a->m_08) {
        __builtin_vec_delete(a->m_08);
        a->m_08 = 0;
    }
    if (a->m_0C) {
        __builtin_vec_delete(a->m_0C);
        a->m_0C = 0;
    }
    if (a->m_10) {
        __builtin_vec_delete(a->m_10);
        a->m_10 = 0;
    }
    if (a->m_14) {
        __builtin_vec_delete(a->m_14);
        a->m_14 = 0;
    }
    a->m_18 = 0;
    if (f & 1) {
        __builtin_delete(a);
    }
}

/* The arguments up to a 0 (and it) passed on as an array. */
void func_800464F4(Owner26 *o, Lists26 *first, ...) {
    int rest[8];
    int n;
    int v;
    int *p;
    va_list ap;

    if (!first) {
        func_80046564(o, 0, 0, 0);
        return;
    }
    va_start(ap, first);
    n = 0;
    p = rest;
    do {
        v = va_arg(ap, int);
        n++;
        *p++ = v;
    } while (v);
    func_80046564(o, first, n, rest);
}

/* The values' arrays freed (no lists) or made for n values. */
void func_80046564(Owner26 *o, Lists26 *first, int n, int *rest) {
    o->m_280 = first;
    if (!first) {
        if (o->m_284) {
            __builtin_vec_delete(o->m_284);
            o->m_284 = 0;
        }
        if (o->m_288) {
            __builtin_vec_delete(o->m_288);
            o->m_288 = 0;
        }
        if (o->m_28C) {
            __builtin_vec_delete(o->m_28C);
            o->m_28C = 0;
        }
        if (o->m_290) {
            __builtin_vec_delete(o->m_290);
            o->m_290 = 0;
        }
        if (o->m_294) {
            __builtin_vec_delete(o->m_294);
            o->m_294 = 0;
        }
        o->m_298 = 0;
    } else {
        int sz = n * 4;
        int i;
        int *q;

        o->m_284 = (int *)__builtin_vec_new(sz);
        o->m_288 = (int *)__builtin_vec_new(sz);
        memset(o->m_288, 0, sz);
        o->m_28C = (int *)__builtin_vec_new(sz);
        memset(o->m_28C, 0, sz);
        o->m_290 = (int *)__builtin_vec_new(sz);
        memset(o->m_290, 0, sz);
        q = (int *)new Zero26[n];
        o->m_294 = q;
        memset(q, 0, sz);
        o->m_280->m_0C = n;
        o->m_280->m_08 = o->m_28C;
        o->m_280->m_04 = o->m_288;
        o->m_298 = n;
        for (i = 0; i < n; i++) {
            o->m_284[i] = rest[i];
        }
    }
}

void func_8004673C(void) {
    if (--D_800CAE88 == 0) {
        func_8004506C(&D_800CABC0, 2);
    }
}

void func_80046778(void) {
    if (++D_800CAE88 == 1) {
        func_80044FE8(&D_800CABC0);
    }
}

Named26 *func_800467B8(Named26 *o) {
    func_80044CC4(o);
    o->m_vtable = (VtEntry26 *)D_800C5BF0;
    o->m_0C = -1;
    o->m_18 = -1;
    o->m_10 = 0x11;
    o->m_60 = D_800C5CD8;
    o->m_A4 = 0;
    o->m_A0 = 0;
    o->m_AC = 0;
    o->m_B0 = 0;
    o->m_B4 = 1;
    o->m_B8 = 0;
    o->m_BC = 0;
    o->m_00 |= 0x80;
    func_8003FE2C(o, D_800C5804);
    return o;
}

void func_80046848(Named26 *o, int f) {
    o->m_vtable = (VtEntry26 *)D_800C5BF0;
    func_8003FCF8(o, f);
}

void func_80046870(Named26 *o, int f) {
    if (f & 1) {
        if (o->m_B4) {
            func_80096290(D_800C5810);
        } else {
            func_80096290(D_800C5830);
        }
    }
    if (f & 2) {
        int v;
        Stage26 *st;

        func_80046A74(o);
        func_8007F2AC(D_800CC030.m_C0, (u16)func_800955C4(D_800C8D8C, D_800C5850), 0x15E);
        v = (u16)func_800955C4(D_800C8D8C, D_800C585C);
        func_8007F2AC(D_800CC030.m_BC, v, 1000);
        func_8007F2AC(D_800CC030.m_C4, v, 1000);
        D_800C89E8 = func_8008106C(__builtin_new(0xC));
        func_80081154(D_800C89E8, 4);
        func_800811C4(D_800C89E8, D_800CC030.m_C0, 0);
        func_800811C4(D_800C89E8, D_800CC030.m_BC, 0);
        func_800811C4(D_800C89E8, D_800CC030.m_C4, 0);
        func_800811C4(D_800C89E8, D_800CC030.m_C8, 0);
        o->m_A4->m_14C = 6;
        st = o->m_A4;
        st->m_148 = (int *)__builtin_vec_new(st->m_14C * 4);
        o->m_A4->m_148[0] = D_800CC030.m_CC[0];
        o->m_A4->m_148[1] = D_800CC030.m_CC[1];
        o->m_A4->m_148[2] = D_800CC030.m_CC[2];
        o->m_A4->m_148[3] = D_800CC030.m_CC[3];
        o->m_A4->m_148[4] = D_800CC030.m_CC[4];
        o->m_A4->m_148[5] = D_800CC030.m_CC[5];
        o->m_A4->m_150 = 0x84;
        func_8003B47C(o->m_A4);
    }
}

/* The stage given the race's settings. */
void func_80046A74(Named26 *o) {
    o->m_A4->m_90 = 0;
    o->m_A4->m_94[0] = D_800CC030.m_E8[0];
    o->m_A4->m_94[1] = D_800CC030.m_E8[1];
    o->m_A4->m_94[2] = D_800CC030.m_E8[2];
    o->m_A4->m_94[3] = D_800CC030.m_E8[3];
    o->m_A4->m_94[4] = D_800CC030.m_E8[4];
    o->m_A4->m_94[5] = D_800CC030.m_E8[5];
    o->m_A4->m_94[6] = D_800CC030.m_E8[6];
    o->m_A4->m_94[7] = D_800CC030.m_E8[7];
    o->m_A4->m_94[8] = D_800CC030.m_E8[8];
    o->m_A4->m_B8 = D_800CC030.m_C4;
    o->m_A4->m_BC = D_800CC030.m_C8;
    o->m_A4->m_C0 = &D_800D489C;
    o->m_A4->m_C8 = 50;
    o->m_A4->m_CC = 240;
    o->m_A4->m_D0 = 400;
    o->m_A4->m_D4 = 230;
}

void func_80046B78(Named26 *o) {
    if (D_800C9D3D ||
        (D_800D5FD0 && (D_800D48A8 == 8 || D_800D48A8 == 4) && !D_800D5F3C && D_800D5EF8 == 1 &&
         (!(D_800D5F0C == -1 || D_800D5F0C == 0 || D_800D5F0C == 3) || (D_800D5EC0 & 0xD)))) {
        o->m_B4 = 0;
    } else {
        o->m_B4 = 1;
    }
    D_800D5FD0 = 0;
}

extern "C" {
// The race's display settings, at 8 in its owner
struct Sel26 {
    u8 m_00[4];
    int m_04, m_08, m_0C, m_10, m_14;
    u8 m_18[0xC];
    int m_24;
};
struct Hud26 {
    u8 m_00[8];
    Sel26 m_08;
};
// Tables of names, copied to the stack
struct Names26 {
    char *m[11];
};
struct Names3 {
    char *m[3];
};
extern Names26 D_800C58D8;
extern Names3 D_800C5924, D_800C5954, D_800C5988;
extern char D_800C5930[];
// D_800D5F0C again, as a struct's field: GCC 2 assumes a store through a struct pointer
// can't change a plain scalar global, so it kept D_800D5F0C's value across the stores
// through e; the original reads it again, as it does a field of a global struct
struct Word26 {
    int m_00;
};
extern Word26 D_800D5F0C_s asm("D_800D5F0C");
extern int D_800D5F08, D_800D5F10, D_800D5F1C, D_800D5F20, D_800D4914;
void func_800A6788(int a, int b);
int func_8003CBA0(Stage26 *s, char *name, int a); // declared int: $v1 for the 1 after it
}

/* The race's display set from the settings, then the name shown. */
void func_80046C40(Named26 *o) {
    if (!D_800C9D3D) {
        Sel26 *e = &o->m_A4->m_A9C->m_08;
        Names26 a = D_800C58D8;
        Names3 b = D_800C5924;
        Names3 c = D_800C5954; // copied, never read
        Names3 d = D_800C5988;

        if (!o->m_B4) {
            int k;

            e->m_24 = 0;
            k = -1;
            if (D_800D5F20 && D_800D5F08 < 3) {
                k = D_800D4914;
            }
            e->m_04 = D_800D5F10;
            e->m_08 = D_800D5F0C;
            e->m_0C = D_800D5F08;
            e->m_10 = k;
            if (D_800D5F0C_s.m_00 != -1 && D_800D5F0C_s.m_00 != 1 && D_800D5F0C_s.m_00 != 4) {
                e->m_14 = 1;
            } else {
                e->m_14 = 0;
            }
            if (k == 2 && D_800D5F20 && D_800D5F08 < 3) {
                o->m_B8 = 1;
            }
            if (((u32)D_800D5EC0 >> 2) & 1) {
                func_800A6788(16, 0);
                func_8003CBA0(o->m_A4, D_800C5930, 0);
                o->m_B8 = 1;
            } else if (D_800D5F1C && D_800D5F08 < 3 && D_800D5F08 >= 0) {
                func_800A6788(16, 0);
                func_8003CBA0(o->m_A4, b.m[D_800D5F08], 0);
            } else if (D_800D5F20 && D_800D5F08 < 3) {
                func_800A6788(16, 0);
                func_8003CBA0(o->m_A4, d.m[k], 0);
            } else if (D_800D5F0C != -1) {
                func_8003CBA0(o->m_A4, a.m[D_800D5F0C], 0);
            }
        }
    }
}
