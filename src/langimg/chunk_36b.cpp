#include "common.h"

/* chunk_36 from func_80059CD4 on, built with -fno-gcse (GCC 2.91.66, -G8, split addresses;
 * docs/matching/issue-37-langimg-chunk36.md). */

extern "C" {
// A GCC 2 vtable entry
struct VtEntry36 {
    short m_delta;
    short m_index;
    void *m_func;
};
struct Vec36 {
    int x, y, z;
};
struct Pose36 {
    u8 m_00[4];
    short m_04;
    u8 m_06[4];
    short m_0A;
    u8 m_0C[4];
    short m_10;
    u8 m_12[2];
    Vec36 m_14; // the translation
};
struct Body36 {
    u8 m_00[0x34];
    Pose36 *m_34;
};
// A bike, 0x568 bytes (chunk_38's Bike38)
struct Bike36 {
    union {
        u32 m_00;    // flags: bit 6, in the race; bits 1-5, its kind
        u8 m_00b[4]; // 1: its state
        struct {
            unsigned m_b0 : 1;
            int m_kind : 5;
            unsigned m_in : 1;
            unsigned m_back : 1; // going the wrong way
        } m_f;
    };
    int m_04; // its time
    u8 m_08[4];
    short m_0C; // its points
    short m_0E;
    int m_10;
    u8 m_14[8];
    int m_1C;
    short m_20; // its section
    short m_22; // its point
    short m_24; // last frame's
    short m_26;
    u8 m_28[8];
    Body36 *m_30;
    u8 m_34[8];
    short m_3C; // its distance from the start line
    short m_3E;
    u8 m_40;
    s8 m_41; // its place
    u8 m_42;
    s8 m_43;
    u8 m_44;
    s8 m_45;
    u8 m_46[0x143];
    s8 m_189;
    u8 m_18A[0x19D];
    u8 m_327;
    u8 m_328[0x38];
    int m_360;
    u8 m_364[0x204];
};
// The run (chunk_38's Run38)
struct Run36 {
    u32 m_00;
    u8 m_04[0xC];
    struct Hold36 *m_10;
    u8 m_14[0x180];
    int m_194[5];
    u8 m_1A8[0x140];
    Bike36 m_2E8[5];
    int m_1DF0; // the race's time limit
    int m_1DF4;
    u8 m_1DF8[0x10];
    int m_1E08;
    u8 m_1E0C[0x18];
    s8 m_1E24[2]; // the racers' bikes
    u8 m_1E26[0x12];
    s8 m_1E38;
    s8 m_1E39;
    u8 m_1E3A[2];
    struct List36 *m_1E3C;
    u8 m_1E40[0xE4]; // the track (chunk_48's)
    short m_1F24;    // the start line's point
    short m_1F26;    // and section
    u8 m_1F28[0x22];
    s8 m_1F4A;
};
// A section of the track (chunk_48's Ent48)
struct Sec36 {
    short m_00;
    s8 m_02; // -1: the end of the track
    u8 m_03;
    u32 m_04; // bit 1: counted
    int m_08; // how many points
    u8 m_0C[0x44];
    struct Sec36 *m_50; // the next section
};
// An entry of the run's list at 0x1E3C (12 bytes)
struct Ent36 {
    int m_00;
    int m_04;
    short m_08;
};
struct List36 {
    int m_00;
    Ent36 m_04[5];
    Ent36 m_40;
};
// An entry of D_800C9EE0's table (20 bytes)
struct Rec36 {
    u8 m_00[8];
    int m_08;
    u8 m_0C[8];
};
struct Step36 {
    int m_00;
    int m_04;
};
struct State36 {
    u8 m_00[0x52C];
    int m_52C;
};
struct Hold36 {
    u8 m_00[0x4E4];
    int m_4E4;
    u8 m_4E8[0x44];
    int m_52C;
    u8 m_530[0x34];
    int m_564[4]; // the time limits, in seconds
};
struct Game36 {
    u8 m_00[0x378];
    Run36 *m_378;
};
// A slot of the race's (0x4C bytes), an object with a vtable at 0xC
struct Slot36 {
    u8 m_00[4];
    int m_04;
    u8 m_08[4];
    VtEntry36 *m_0C;
    int m_10;
    int m_14;
    u8 m_18[0x20];
    int m_38;
    int m_3C;
    u8 m_40[8];
    int m_48;
};
struct Named36;
struct Own36;
struct Sub36 {
    u8 m_00[0xA0];
    void *m_A0;
    u8 m_A4[4];
    u8 m_A8[0x88]; // its messages
    int m_130;
    u8 m_134[4];
    struct Own36 *m_138;
    int m_13C;
    u8 m_140[0x14];
    int m_154;
};
// The race (chunk_38's Own38)
struct Own36 {
    u8 m_00[0x18];
    int m_18;
    u8 m_1C[0x4C];
    VtEntry36 *m_vtable;
    struct Seqs36 *m_6C;
    u8 m_70[0x3C];
    struct Marks36 *m_AC;
    u8 m_B0[8];
    Sub36 *m_B8;
    u8 m_BC[8];
    int m_C4[8];
    u8 m_E4[0x20C];
    struct Ctl36 *m_2F0; // two, 0x330 bytes each
    u8 m_2F4[4];
    int m_2F8; // how many times the race was started
    struct Pl36 *m_2FC;
    u8 m_300[4];
    int m_304;
    void *m_308;
    u8 m_30C[4];
    void *m_310[2];
    u8 m_318[0x40];
    int m_358;
    u8 m_35C[0x1C];
    Run36 *m_378;
    u8 m_37C[4];
    short m_380;
    short m_382;
    u8 m_384[0x2C];
    int m_3B0;
    int m_3B4;
    u8 m_3B8[0x34];
    void *m_3EC;
    u8 m_3F0[4];
    void *m_3F4;
    u8 m_3F8[0x90];
    u32 m_488[2];
    u8 m_490[4];
    void *m_494;
    struct Flags36 *m_498;
    struct Racer36 {
        u8 m_00[0x168];
        int m_168;
        u8 m_16C[8];
        int m_174;
        u8 m_178[0xC];
    } m_49C[2];
    u8 m_7A4[0x4D0];
    Slot36 m_C74[2];
};

extern Game36 *D_800C5E14;
extern int D_800C8A70[];
extern void *D_800CB478;
extern int D_800D5F6C;
extern Rec36 *D_800C9EE0;
extern int D_800C8A74[]; // not small: its address split, as the original loads it
void *func_80070D98(void *l, int i);
void func_80070D54(void *a, Vec36 *out);
int func_80063A5C(Body36 *b);
extern int D_800D5F40;
extern int D_800D5FC0;
extern int D_800D5FC4;
extern char D_800C690C[];
extern char D_800C691C[];
extern char D_800C6920[];
extern char D_800C692C[];
extern char D_800C6938[];
extern char D_800C6948[];
extern char D_800C695C[];
extern char D_800C696C[];
extern char D_800C6980[];
extern char D_800C6988[];
extern char D_800C6990[];
extern char D_800C6998[];
extern int D_800D5FC8;
extern int D_800D49E8;
extern int D_800D5F2C;
extern int *D_800C9EEC;
int func_8005102C(Run36 *r, int a);
int func_800A14CC(void);
int func_800A1504(void);
int func_800A1528(int a, int b);
int func_800A158C(int a);
void func_800A5F90(char *buf, int n);
void func_800A5DBC(char *buf, int t, int f);
int func_8005A148(Own36 *o);

int sprintf(char *buf, const char *fmt, ...);
int func_8006A994(void *c, int a, Slot36 *s, short b);
void func_800557C4(Own36 *o);
void *func_8003CB24(void *s, const char *name);
void *func_80040178(Sub36 *o, void *h, const char *name, ...);
void func_80048CFC(Own36 *o);
void func_80042FC0(Sub36 *o, const char *name, int idx, int x);
void func_8004FFE4(Run36 *r, int a);
void func_80041E10(Sub36 *o, Run36 *r);
Step36 *func_80052120(void *s);
int func_80051EA4(void *s, Own36 *o);
void func_8006ABD4(void *c, int id);

Sec36 *func_8007142C(void *track, int i);
int func_80071994(void *track, int deep, Sec36 **pe, int *pi, Vec36 *x, int *pr, int *pflag);
int func_80070E20(Sec36 *a, Sec36 *b);
int func_800593CC(Own36 *o, int x, Bike36 *b);
void func_80059960(Own36 *o, int x, Bike36 *b, void *l);
void func_80059B54(Own36 *o, int i, int s, int a);
int func_80059BE8(Own36 *o);
int func_80059CD4(Own36 *o);
int func_80059ECC(Own36 *o);
int func_80059FAC(Own36 *o);
int func_8005A594(void);
}

/* The run's list searched for each player's entry (the first entry tested, then the other four
 * counted down: a rotated `while` with an exit) and its value kept, then the step checked. The
 * chunk's -fno-gcse is for this search: with GCSE the list's address is kept across its join,
 * where the original reads it again. */
int func_80059CD4(Own36 *o) {
    int busy = 1;
    int r = 0;
    Run36 *run;

    if (o->m_B8->m_13C == 3 || o->m_B8->m_130 != -1) {
        if (!(o->m_378->m_00 & 0x3D)) {
            func_8004FFE4(o->m_378, o->m_304);
        }
        func_80041E10(o->m_B8, o->m_378);
        run = o->m_378;
    } else {
        run = o->m_378;
        busy = 0;
        if (run->m_1E39 == 1) {
            int k;

            for (k = 1; k >= 0; k--) {
                Ent36 *found = 0;
                Ent36 *e = run->m_1E3C->m_04;
                int n = 5;

                while (e->m_08 != k) {
                    if (!--n) {
                        goto none;
                    }
                    e++;
                }
                found = e;
            none:
                if (!found) {
                    e = &run->m_1E3C->m_40;
                    if (e->m_08 == k) {
                        found = e;
                    }
                }

                if (found) {
                    D_800C9EE0[k].m_08 = found->m_04;
                    run = o->m_378;
                }
            }
        }
    }
    if (run->m_1E08 == 7 || run->m_1E08 == 5) {
        Step36 *st = func_80052120(o->m_494);

        if (!busy && st) {
            if ((u32)(st->m_00 - 2) < 3) {
                st->m_04 = -1;
            } else if (st->m_00 == 10) {
                func_8006ABD4(D_800CB478, 3);
                func_8006ABD4(D_800CB478, 4);
            }
        }
        r = func_80051EA4(o->m_494, o);
    }
    return r || busy;
}

int func_80059ECC(Own36 *o) {
    int i;
    Bike36 *b = o->m_378->m_2E8;

    for (i = 0; i < 5; b++, i++) {
        if (((b->m_00 >> 6) & 1) && b->m_00b[1] == 1 && (int)(b->m_00 << 26) >> 27 == 1 &&
            D_800C5E14->m_378->m_10->m_52C != 6 && D_800C5E14->m_378->m_10->m_52C != 5 &&
            o->m_378->m_1DF4 < -4000 && !b->m_360) {
            b->m_327 = 25;
        }
    }
    return 1;
}

int func_80059FAC(Own36 *o) {
    int r = 0;

    if (!func_80059CD4(o)) {
        if (!D_800D5F6C) {
            VtEntry36 *v;

            if (o->m_378->m_00 & 0xA8) {
                char buf[32];
                void *h = func_8003CB24(o->m_B8->m_A0, D_800C690C);

                sprintf(buf, D_800C691C, D_800D5FC0);
                func_80040178(o->m_B8, h, D_800C6920, buf);
                sprintf(buf, D_800C691C, D_800D5FC4);
                func_80040178(o->m_B8, h, D_800C692C, buf);
                func_80042FC0(o->m_B8, D_800C690C, 6, 0);
            } else if (D_800D5F40 != 2) {
                if (D_800D5F40 == 4) {
                    func_80042FC0(o->m_B8, D_800C6938, 0, 0);
                }
            } else {
                func_80042FC0(o->m_B8, D_800C6948, 6, 0);
            }
            v = &o->m_vtable[22];
            ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 0);
            r = 1;
            o->m_380 = 0;
            v = &o->m_vtable[24];
            ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 0);
        } else {
            func_80048CFC(o);
        }
    }
    return r;
}

// The run's bike k, or 0
static inline Bike36 *Bike36At(Run36 *r, int k) {
    Bike36 *b = 0;

    if (k >= 0) {
        b = &r->m_2E8[k];
    }
    return b;
}

#ifdef NON_MATCHING
// The modes' branches and calls are the original's; left: in the 0xA8 branch's last call GCC computes the name's address before loading o->m_B8, so that branch doesn't join the other two at the shared 2 argument (52 off with -fno-gcse, 49 without).
int func_8005A148(Own36 *o) {
    int r = 0;
    Bike36 *b = Bike36At(o->m_378, o->m_378->m_1E24[0]);

    if (!func_80059CD4(o)) {
        if (!D_800D5F6C) {
            VtEntry36 *v;
            int place = func_8005102C(o->m_378, 0);

            switch (D_800D5F40) {
            case 8: {
                int a = func_800A14CC();
                int c = func_800A1504();
                int k = D_800D5FC8;
                int m = D_800D49E8;

                if (k != -1) {
                    func_80042FC0(o->m_B8, D_800C695C, 1, 0);
                } else if (func_800A1528(a, c)) {
                    if (place < 3) {
                        if (m != k) {
                            func_80042FC0(o->m_B8, D_800C695C, 1, 0);
                        } else if (func_800A158C(c)) {
                            func_80042FC0(o->m_B8, D_800C695C, 1, 0);
                        } else {
                            func_80042FC0(o->m_B8, D_800C696C, 1, 0);
                        }
                    } else {
                        func_80042FC0(o->m_B8, D_800C695C, 1, 0);
                    }
                } else {
                    func_80042FC0(o->m_B8, D_800C696C, 1, 0);
                }
                break;
            }
            case 4:
                if (!b->m_41) {
                    if (D_800D5F2C >= *D_800C9EEC - 1) {
                        func_80042FC0(o->m_B8, D_800C6980, 0, 0);
                    } else {
                        func_80042FC0(o->m_B8, D_800C696C, 0, 0);
                    }
                } else {
                    func_80042FC0(o->m_B8, D_800C6938, 0, 0);
                }
                break;
            default:
                if (o->m_378->m_00 & 0xA8) {
                    char buf[32];
                    void *h = func_8003CB24(o->m_B8->m_A0, D_800C690C);
                    Run36 *run;
                    Bike36 *p, *q;

                    sprintf(buf, D_800C691C, D_800D5FC0);
                    func_80040178(o->m_B8, h, D_800C6920, buf);
                    sprintf(buf, D_800C691C, D_800D5FC4);
                    func_80040178(o->m_B8, h, D_800C692C, buf);
                    run = o->m_378;
                    p = Bike36At(run, run->m_1E24[0]);
                    q = Bike36At(run, run->m_1E24[1]);
                    if (run->m_00 == 0x20) {
                        func_800A5F90(buf, p->m_0C);
                        func_80040178(o->m_B8, h, D_800C6988, buf);
                        func_800A5F90(buf, q->m_0C);
                    } else {
                        func_800A5DBC(buf, p->m_04, 0);
                        func_80040178(o->m_B8, h, D_800C6988, buf);
                        func_800A5DBC(buf, q->m_04, 0);
                    }
                    func_80040178(o->m_B8, h, D_800C6990, buf);
                    func_80042FC0(o->m_B8, D_800C690C, 2, 0);
                } else if (o->m_378->m_00 & 0x54) {
                    func_80042FC0(o->m_B8, D_800C6948, 2, 0);
                } else {
                    func_80042FC0(o->m_B8, D_800C6998, 2, 0);
                }
                break;
            }
            v = &o->m_vtable[22];
            r = 1;
            ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 0);
            do {
                o->m_380 = 0;
            } while (0);
            v = &o->m_vtable[24];
            ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 0);
        } else {
            func_80048CFC(o);
        }
    }
    return r;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_36b", func_8005A148);
#endif

int func_8005A594(void) {
    return 1;
}

#ifdef NON_MATCHING
extern "C" {
// The race's first word of flags (at its m_498)
struct Flags36 {
    unsigned m_a : 21;
    unsigned m_b : 2;
    unsigned m_c : 2;
    unsigned m_d : 2;
    unsigned m_top : 5;
};
struct Seq36 {
    u8 m_00[0xC];
    struct Seq36 *m_0C; // the next
};
struct Seqs36 {
    u8 m_00[4];
    Seq36 *m_04;
};
struct Marks36 {
    u8 m_00[4];
    u8 (*m_04)[8];
};
struct Ctl36 {
    u8 m_00[0x330];
};
struct Pl36 {
    u8 m_00[0xF0];
    int m_F0;
    int m_F4;
};
// A track's entry (0x1C bytes)
struct Trk36 {
    u8 m_00[0x18];
    int m_18; // its kind
};
struct Lvl36 {
    u8 m_00[4];
    Trk36 *m_04;
};
struct Tab36_3 {
    int m_00[3];
};
struct Tab36_5 {
    int m_00[5];
};
struct Txt36 {
    u8 m_00[4];
    int m_04;
    u8 m_08[0x34];
    int m_3C;
    u8 m_40[4];
    int m_44;
    u8 m_48[2];
    short m_4A;
};
struct Mark36 {
    u8 m_00[2];
    s8 m_02;
    u8 m_03[5];
};
struct Ref36 {
    u8 m_00[0x58];
    int m_58;
};

extern int D_800C8DBC;
extern u8 D_800CABC0[];
extern int D_800CB3BC;
extern int D_800CB3C4;
extern int D_800CB410;
extern int D_800CAE90;
extern char D_800C69A4[];
extern char D_800C69B0[];
extern char D_800C69C0[];
extern char D_800C6828[];
extern char D_800C6848[];
extern char D_800C69CC[];
extern char D_800C69D8[];
extern char D_800C69E8[];
extern char D_800C69F8[];
extern char D_800C6A0C[];
extern char D_800C6818[];
extern char D_800C6A18[];
extern char D_800C6A28[];
extern char D_800C6A34[];
extern char D_800C6A44[];
extern char D_800C6A50[];
extern char D_800C6AA8[];
extern int D_800D5F00;
extern int D_800D5F14;
extern int D_800D5F28;
extern int D_800D5F08;
extern int D_800D5F0C;
extern int D_800D5F18;
extern int D_800D5F1C;
extern int D_800D5F20;
extern int D_800D5F24;
extern int D_800D5EFC;
extern int D_800D5F04;
extern int D_800D5F30;
extern int D_800D5F38;
extern int D_800D6124;
extern int D_800CB3A0;
extern Lvl36 *D_800C6710;
extern Tab36_3 D_800C6A5C;
extern Tab36_3 D_800C6A68;
extern Tab36_3 D_800C6A74;
extern Tab36_5 D_800C6A80;
extern Tab36_5 D_800C6A94;
extern int D_800CBC94;
extern int D_800D60E8;
extern int D_800D5F70[];
extern Mark36 D_800D5E68[];
extern int D_800CA7D8;
extern int D_800CA940;
extern int D_800CA94C;
extern void *D_800C89F4;
extern void *D_800C89FC;
extern void *D_800C8A00;
extern int D_800C6770[2];
extern int D_800C679C;
extern int D_800C67A0;
extern int D_800C67A4;
extern int D_800C67A8;
extern short D_800CBD48[4];
extern int D_800D5EC4;
extern int D_800CC698[];
extern void *D_800C5E10;

int func_80098CE4(void);
void func_80098D04(int a, int b);
Sub36 *func_800460E4(void *a, int b, int c);
void func_8006FE5C(int *a);
void func_8005BDE4(Own36 *o);
void func_8004FE88(Run36 *r);
void func_800A0248(List36 *l);
void func_80048CF4(Own36 *o, char *name, int *v, int a);
void func_800449A8(void *l);
void func_80044A14(void *l, int key, void *a, int f, int b, int c, int x, int y, int z);
int func_800B6318(void);
void func_800A6788(int a, int b);
void func_8006B914(void *a);
void func_8006AD60(void *a, int b);
Txt36 *func_8006AA30(void *c, int a, char *s, int d, int e, int f, int g);
void func_80019B2C(Seq36 *s, int id);
void func_800A5908(int *a);
void func_8006BF4C(void *a);
void func_8006BECC(void *a);
void func_8005F380(Ctl36 *c);
Ref36 *func_80078FC4(void *a, int b);
void func_8004C1BC(Own36 *o, int a, int b);
void func_8004C38C(Own36 *o);
void func_8005BEC4(Own36 *o);
void func_8001B778(void *a, Own36 *o);
void func_8005B8D0(Own36 *o, Bike36 *b, int n, int k);
void func_8005148C(Bike36 *b, void *e);
void func_8001D23C(void *r, int a, int b, int c, int d);
void func_80082904(void *g, Own36 *o);
void func_8008386C(void *t, int i);
void func_80083A44(void *t, int i);
void *memset(void *d, int c, unsigned n);
void func_8005C3FC(Own36 *o, int i);
void func_80085258(Own36 *o);
void func_80050850(Run36 *r, int a);
void func_800507B0(Run36 *r);
void func_8001F10C(int *a);
void func_80020200(void *a);
void func_80072DA0(void *a, Run36 *r);
void func_80057CF4(Own36 *o);
void func_8005A59C(Own36 *o);
}

// How many bikes are in the race. The original walks a pointer (its loop compares the bike's
// pointer before its decrement with the first bike's, from a copy of r in $a1); written so, the
// loop matches but the copy is missing and the registers after it all differ (802 off). With a
// counter the loop keeps its bgez, but the rest lines up (412 off).
static inline int InRace36(Run36 *r) {
    int n = 0;
    int i;

    for (i = 4; i >= 0; i--) {
        if ((r->m_2E8[i].m_00 >> 6) & 1) {
            n++;
        }
    }
    return n;
}

// How many bikes of a kind are in the race
static inline int OfKind36(Run36 *r, int kind) {
    int n = 0;
    Bike36 *b;

    b = &r->m_2E8[4];
    do {
        if (((b->m_00 >> 6) & 1) && (int)(b->m_00 << 26) >> 27 == kind) {
            n++;
        }
    } while (b-- != r->m_2E8);
    return n;
}

// The kinds of tracks with the second set of tunes
#define KIND36(k) ((k) == 1 || (k) == 2 || (k) == 4 || (k) == 5 || (k) == 6)

// The original's frame, one instruction more (1148); 412 differ, mostly registers. Left: the
// HUD's bike count (InRace36) is a pointer loop on a copy of the run's pointer ($a3 to $a1); the tune's tables a, c
// and e are indexed through their addresses kept in $s0, $s3 and $s2 (b and d straight off $sp);
// the struct copies take $t2-$t5 (here $t1-$t4); and the marks' loop's registers.
/* The race (re)started: its settings registered on the first start, the HUD's messages set up,
 * the tune chosen, the bikes, cameras and racers reset; or, when the replay can't start, the
 * race's two handlers called instead. */
void func_8005A59C(Own36 *o) {
    int ok = 1;
    int i;

    o->m_358 = 1;
    if (!o->m_304) {
        D_800C8DBC = func_80098CE4();
    }
    func_80098D04(1, D_800C8DBC);
    if (!o->m_B8) {
        o->m_B8 = func_800460E4(D_800CABC0, 0x12, 5);
        o->m_B8->m_138 = o;
    }
    if (D_800D5F6C) {
        ok = o->m_2FC->m_F4 && o->m_2FC->m_F0 > 0;
    }
    if (ok) {
        void *l;
        int music;

        D_800CB3BC = 0;
        D_800CB3C4 = -1;
        D_800CB410 = 0;
        if (o->m_378->m_00 == 2) {
            func_8006FE5C(&D_800CAE90);
        }
        func_8005BDE4(o);
        func_8004FE88(o->m_378);
        o->m_382 = 1;
        if (o->m_378->m_1E3C) {
            func_800A0248(o->m_378->m_1E3C);
        }
        if (!o->m_2F8) {
            func_80048CF4(o, D_800C69A4, &D_800D5F00, D_800D5F40);
            func_80048CF4(o, D_800C69B0, &D_800D5F14, D_800D5FC8);
            func_80048CF4(o, D_800C69C0, &D_800D5F28, (o->m_378->m_00 & 0xA8) ? 2 : 1);
            func_80048CF4(o, D_800C6828, &D_800D5F08, -1);
            func_80048CF4(o, D_800C6848, &D_800D5F0C, -1);
            D_800D49E8 = -1;
            func_80048CF4(o, D_800C69CC, &D_800D5F18, -1);
            func_80048CF4(o, D_800C69D8, &D_800D5F1C, 0);
            func_80048CF4(o, D_800C69E8, &D_800D5F20, 0);
            if (D_800D5F40 == 8) {
                int *p = (int *)func_800A1504();
                int q = func_800A14CC();

                func_80048CF4(o, D_800C69CC, &D_800D5F18, *p);
                func_80048CF4(o, D_800C69D8, &D_800D5F1C, func_800A1528(q, (int)p));
                func_80048CF4(o, D_800C69E8, &D_800D5F20, func_800A158C((int)p));
            }
            func_80048CF4(o, D_800C69F8, &D_800D5F24, 0);
            if (D_800D5F40 == 4 && D_800D5F2C >= *D_800C9EEC - 1) {
                func_80048CF4(o, D_800C69F8, &D_800D5F24, 1);
            }
        }
        func_80048CF4(o, D_800C6A0C, &D_800D5EFC, o->m_304);
        if (!o->m_304) {
            func_80048CF4(o, D_800C6818, &D_800D5F04, -1);
        }
        l = o->m_B8->m_A8;
        func_800449A8(l);
        if (!(o->m_378->m_00 & 0xA8) && !o->m_304) {
            Run36 *r;

            func_80044A14(l, 2, func_8003CB24(o->m_B8->m_A0, D_800C6A18), 0, 20000, 14, 0, 1, 1);
            func_80044A14(l, 1, func_8003CB24(o->m_B8->m_A0, D_800C6A28), 0, 5000, -1, 1, 0, 1);
            r = o->m_378;
            if (InRace36(r) >= 2 || (r->m_00 & 0x102)) {
                func_80044A14(l, 3, func_8003CB24(o->m_B8->m_A0, D_800C6A34), 0, 20000, 15, 0, 1,
                              1);
            }
            func_80044A14(l, 5, func_8003CB24(o->m_B8->m_A0, D_800C6A44), 0, -1, -1, 0, 0, 1);
            if (D_800D5F40 == 8) {
                func_80044A14(l, 4, func_8003CB24(o->m_B8->m_A0, D_800C6A50), 0, 20000, -1, 0, 0,
                              1);
            }
        }
        if (o->m_304) {
            int t = (D_800D6124 << 2) >> 11;
            int k3 = t % 3;

            if (!D_800D5F04) {
                Tab36_3 a = D_800C6A5C;

                D_800CB3A0 = a.m_00[k3];
            } else {
                int a[2];
                int k = o->m_378->m_10->m_52C;

                if (KIND36(k)) {
                    a[0] = 2;
                    a[1] = 5;
                } else {
                    a[0] = 8;
                    a[1] = 9;
                }
                D_800CB3A0 = a[t & 1];
            }
            music = D_800CB3A0;
        } else {
            int kind = D_800C6710->m_04[D_800D5F38].m_18;
            Tab36_3 a = D_800C6A68;
            Tab36_3 b = D_800C6A74;
            Tab36_5 c = D_800C6A80;
            Tab36_5 d = D_800C6A94;
            Tab36_3 e = D_800C6A5C;

            if (D_800D5F6C) {
                if (func_800B6318() * 2 / 32767 == 1) {
                    music = e.m_00[func_800B6318() * 2 / 32767];
                } else {
                    int k = func_800B6318() * 4 / 32767;

                    if (KIND36(kind)) {
                        music = d.m_00[k];
                    } else {
                        music = c.m_00[k];
                    }
                }
            } else {
                int k = func_800B6318() * 2 / 32767;

                if (KIND36(kind)) {
                    music = b.m_00[k];
                } else {
                    music = a.m_00[k];
                }
            }
        }
        func_800A6788(music, 1);
        o->m_498->m_b = 0;
        o->m_498->m_d = 0;
        o->m_498->m_c = 0;
        if (o->m_310[0]) {
            func_8006B914(o->m_310[0]);
        }
        if (o->m_310[1]) {
            func_8006B914(o->m_310[1]);
        }
        func_8006AD60(D_800CB478, 1);
        if (D_800D5F6C) {
            Txt36 *t = func_8006AA30(D_800CB478, 0, D_800C6AA8, 0, 0, 0xFFFF, 0);

            if (t) {
                t->m_4A = 0x12;
                t->m_04 = 0;
                t->m_3C = 0;
                t->m_44 = 0x10;
            }
        }
        {
            Seq36 *s;

            for (s = o->m_6C->m_04; s; s = s->m_0C) {
                func_80019B2C(s, -1);
            }
        }
        o->m_B8->m_154 = -1;
        func_800A5908(&D_800D60E8);
        o->m_378->m_1DF0 = o->m_378->m_10->m_564[D_800D5F30] * 1000;
        if (o->m_378->m_00 & 0x54) {
            if (o->m_304) {
                func_8006BF4C(o->m_308);
            } else {
                func_8006BECC(o->m_308);
            }
        }
        for (i = 1; i >= 0; i--) {
            func_8005F380(&o->m_2F0[i]);
        }
        for (i = 1; i >= 0; i--) {
            Slot36 *s = &o->m_C74[i];
            VtEntry36 *v = &s->m_0C[5];

            ((void (*)(void *))v->m_func)((char *)s + v->m_delta);
        }
        switch (func_80078FC4(&D_800CBC94, o->m_18)->m_58) {
        case -1:
        case 1:
            break;
        case 0:
            func_8004C1BC(o, 1, -1);
            func_8004C1BC(o, 0, 0);
            break;
        case 2:
        case 3:
            func_8004C1BC(o, 0, 0);
            func_8004C1BC(o, 1, 1);
            break;
        }
        if (o->m_304) {
            o->m_378->m_1E08 = 1;
            o->m_498->m_top = 1;
        } else if (o->m_378->m_1E08 != 1) {
            o->m_378->m_1E08 = 1;
            if (!o->m_2F8) {
                o->m_498->m_top = 0;
            } else {
                o->m_498->m_top = 7;
            }
        }
        o->m_378->m_1DF4 = -6000;
        func_8004C38C(o);
        func_8005BEC4(o);
        func_8001B778(o->m_3EC, o);
        {
            Run36 *r = o->m_378;
            int n;
            int a[5];

            n = OfKind36(r, 1) + OfKind36(r, 2);
            for (i = 4; i != 0; i--) {
                a[i] = -1;
            }
            r = o->m_378;
            for (; i < n; i++) {
                int k = D_800D5F70[i];
                Bike36 *b = &r->m_2E8[k];

                if (((b->m_00 >> 6) & 1) && (u32)(((int)(b->m_00 << 26) >> 27) - 1) < 2) {
                    a[i] = i;
                    func_8005B8D0(o, b, k, i);
                    r = o->m_378;
                }
            }
            n = OfKind36(r, 3);
            for (i = 0; i < n; i++) {
                int k = o->m_378->m_1E24[i + 7];

                func_8005B8D0(o, Bike36At(o->m_378, k), k, a[o->m_378->m_1E24[i]]);
            }
        }
        if (!o->m_304) {
            Run36 *r = o->m_378;

            for (i = 4; i >= 0; i--) {
                D_800D5E68[i].m_02 = (r->m_2E8[i].m_00 >> 6) & 1;
            }
            if (!o->m_304) {
                for (i = 4; i >= 0; i--) {
                    o->m_378->m_194[i] = -1;
                }
            }
        }
        if (o->m_AC) {
            int n = 0;
            Bike36 *b = o->m_378->m_2E8;

            for (i = 0; i < 5; i++, b++) {
                if ((b->m_00 & 0x7E) == 0x42) {
                    func_8005148C(b, o->m_AC->m_04[n++]);
                }
            }
        }
        func_8001D23C(&D_800CA7D8, D_800CA940, D_800CA94C, 0x800, 0);
        for (i = 1; i >= 0; i--) {
            func_8001D23C(&o->m_49C[i], o->m_49C[i].m_168, o->m_49C[i].m_174, 0x800, 0);
        }
        func_80082904(D_800C89F4, o);
        for (i = 1; i >= 0; i--) {
            D_800C6770[i] = -1;
            if (D_800C89FC) {
                func_8008386C(D_800C89FC, i);
            }
            if (D_800C8A00) {
                func_80083A44(D_800C8A00, i);
            }
        }
        D_800C67A8 = 0;
        D_800C67A4 = 0;
        D_800C67A0 = 0;
        D_800C679C = 0;
        memset(D_800CBD48, 0, 8);
        o->m_498->m_a = 0x1FFFFF;
        for (i = 2; i >= 0; i--) {
            func_8005C3FC(o, i);
        }
        func_80085258(o);
        if (!o->m_304) {
            func_80050850(o->m_378, 1);
        }
        func_800507B0(o->m_378);
        if (!o->m_304) {
            D_800D5EC4 = 0;
        } else if (D_800D5F6C) {
            D_800D5EC4 = 1;
        }
        func_8001F10C(D_800CC698);
        func_80020200(D_800C5E10);
        o->m_2F8++;
        if (Bike36At(o->m_378, o->m_378->m_1E24[0])) {
            func_80072DA0(o->m_3F4, o->m_378);
        }
        func_80057CF4(o);
        if (o->m_378->m_00 & 0x30) {
            Run36 *r = o->m_378;

            for (i = 0; i < 5; i++) {
                if ((r->m_2E8[i].m_00 >> 6) & 1) {
                    r->m_2E8[i].m_0C = 0;
                    r->m_2E8[i].m_0E = 0;
                }
            }
        }
    } else {
        VtEntry36 *v;

        v = &o->m_vtable[24];
        ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 0);
        v = &o->m_vtable[23];
        ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 0);
        func_80048CFC(o);
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_36b", func_8005A59C);
#endif
