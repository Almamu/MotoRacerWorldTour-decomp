#include "common.h"

/* chunk_36's func_80059CD4, built with -fno-gcse (GCC 2.91.66, -G8, split addresses;
 * docs/matching/issue-37-langimg-chunk36.md); chunk_36c goes on from func_80059ECC. */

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
