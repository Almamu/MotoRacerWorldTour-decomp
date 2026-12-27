#include "common.h"
#include "langimg/font.h"
#include "langimg/cobjet.h"
#include "mulshift.h"
#include "langimg/timer.h"
#include "langimg/sfx.h"
#include "langimg/bike.h"
#include "langimg/replay.h"
#include "langimg/scenesound.h"
#include "langimg/bikesound.h"
#include "cdaudio.h"
#include "langimg/vecmath.h"
#include "psyq.h"
#include "gte.h"
#include "match.h"

/* (docs/matching/issue-46-langimg-chunk45.md) */

extern "C" {

void __builtin_delete(void *p);

// A word of flags
struct Flags45 {
    u32 m_b0 : 1;
    u32 m_b1 : 1;
};
extern Flags45 D_800D5FD8;
void *memset(void *p, int c, size_t n);

int func_800B6318(void);

extern int D_800D13D8;
extern u8 D_800C7F2E;
extern u8 D_800C7F2C;
int sprintf(char *s, const char *f, ...);
void func_8005F380(ReplayControls *d);

extern int D_800CC030[];

extern u8 D_800C7F2D;

int func_8006C064(ReplayInput *t, short s);
void func_8006CA78(u8 c);
}

int gReplayDesyncs = 0;

/* Three values packed into a word: 13 bits, 5 and 14 (-1 is 0x3FFF). */
int ReplayEventSet(ReplayEvent *out, u32 a, u32 b, u32 c) {
    int r = 0;

    if (a < 8000) {
        if (c == (u32)-1) {
            c = 0x3FFF;
        }
        if (a < 0x2000 && b < 0x20 && c < 0x4000) {
            out->m_a = a;
            out->m_b = b;
            out->m_c = c;
            r = 1;
        }
    }
    return r;
}

ReplayInput *ReplayInputInit(ReplayInput *o) {
    BitStreamClear(&o->m_stream);
    ReplayInputClear(o);
    return o;
}

/* The destructor. */
void ReplayInputDelete(ReplayInput *o, int flags) {
    if (BitStreamHasBuffer(&o->m_stream)) {
        BitStreamFree(&o->m_stream);
    }
    BitStreamFree(&o->m_stream);
    if (flags & 1) {
        __builtin_delete(o);
    }
}

int ReplayInputAlloc(ReplayInput *o, int a, int b, int c, int d, int e) {
    int r = BitStreamAlloc(&o->m_stream, a, b, c, d, e);

    BitStreamRewind(&o->m_stream);
    return r;
}

/* The table emptied. */
void ReplayInputClear(ReplayInput *t) {
    gReplayDesyncs = 0;
    D_800D5FD8.m_b1 = 0;
    t->m_recorded = 0;
    t->m_count = 0;
    t->m_played = 0;
    t->m_cursor = 0;
    t->m_size = 0;
    memset(&t->m_cur, 0, 12);
    memset(&t->m_prev, 0, 12);
    t->m_08 = 0;
    BitStreamOpen(&t->m_stream, 2);
}

/* The table reset. */
void ReplayInputRewind(ReplayInput *t) {
    gReplayDesyncs = 0;
    D_800D5FD8.m_b1 = 0;
    t->m_played = 0;
    t->m_cursor = 0;
    t->m_08 = 0;
    memset(&t->m_cur, 0, 12);
    memset(&t->m_prev, 0, 12);
    BitStreamOpen(&t->m_stream, 1);
}

/* The entry at the cursor, or 0 past the end. */
ReplayEvent *ReplayInputEvent(ReplayInput *t) {
    ReplayEvent *r = 0;

    if (t->m_cursor < t->m_count) {
        r = &t->m_items[t->m_cursor];
    }
    return r;
}

/* An entry added; its index, or -1. */
int ReplayInputAddEvent(ReplayInput *t, u32 b, u32 c) {
    int r = -1;

    if (t->m_count < 0x100 && ReplayEventSet(&t->m_items[t->m_count], t->m_recorded, b, c)) {
        r = t->m_count++;
    }
    return r;
}

int func_8006C064(ReplayInput *t, short s) {
    if (t->m_recorded >= 8000) {
        return 0;
    }
    t->m_cur.m_02 = s;
    t->m_08 = 0;
    return 1;
}

int ReplayInputSetControls(ReplayInput *t, int a, ReplayControls *d) {
    if (t->m_recorded >= 8000) {
        return 0;
    }
    t->m_cur.m_08 = d->m_08;
    t->m_cur.m_09 = d->m_09;
    t->m_cur.m_00 = a;
    t->m_cur.m_04 = d->m_04;
    t->m_cur.m_05 = d->m_05;
    t->m_cur.m_03 = d->m_0D;
    t->m_cur.m_06 = d->m_07;
    t->m_cur.m_0A = d->m_0A;
    t->m_08 = 1;
    return 1;
}

int ReplayInputRecord(ReplayInput *t) {
    int r = ReplayInputWrite(t);

    t->m_recorded++;
    return r;
}

/* The settings written to the stream, each field after a bit that keeps the
 * last one (as ReplayInputRead reads them). */
int ReplayInputWrite(ReplayInput *t) {
    int r = 0;

    if (!BitStreamAtEnd(&t->m_stream)) {
        BitStreamWrite(&t->m_stream, 1, t->m_cur.m_parity);
        BitStreamWrite(&t->m_stream, 1, t->m_cur.m_08);
        BitStreamWrite(&t->m_stream, 1, t->m_cur.m_09);
        BitStreamWrite(&t->m_stream, 1, t->m_cur.m_0A);
        if (t->m_cur.m_02 == t->m_prev.m_02) {
            BitStreamWrite(&t->m_stream, 1, 0);
        } else {
            BitStreamWrite(&t->m_stream, 1, 1);
            BitStreamWrite(&t->m_stream, 8, t->m_cur.m_02);
        }
        if (t->m_cur.m_00 == t->m_prev.m_00) {
            BitStreamWrite(&t->m_stream, 1, 1);
        } else {
            BitStreamWrite(&t->m_stream, 1, 0);
            BitStreamWrite(&t->m_stream, 16, t->m_cur.m_00);
        }
        if (t->m_cur.m_03 == t->m_prev.m_03) {
            BitStreamWrite(&t->m_stream, 1, 1);
        } else {
            BitStreamWrite(&t->m_stream, 1, 0);
            BitStreamWrite(&t->m_stream, 8, t->m_cur.m_03);
        }
        if ((*(u32 *)&t->m_cur.m_04 & 0xFFFFFF) == (*(u32 *)&t->m_prev.m_04 & 0xFFFFFF)) {
            BitStreamWrite(&t->m_stream, 1, 1);
        } else {
            BitStreamWrite(&t->m_stream, 1, 0);
            BitStreamWrite(&t->m_stream, 8, t->m_cur.m_04);
            BitStreamWrite(&t->m_stream, 8, t->m_cur.m_05);
            BitStreamWrite(&t->m_stream, 8, t->m_cur.m_06);
        }
        *(ReplayInputWords *)&t->m_prev = *(ReplayInputWords *)&t->m_cur;
        t->m_size = BitStreamTell(&t->m_stream);
        if (!BitStreamAtEnd(&t->m_stream)) {
            r = 1;
        }
    }
    return r;
}

/* The next settings read from the stream: each field after a bit that keeps the
 * last one; nonzero if the stream goes on. */
int ReplayInputRead(ReplayInput *t) {
    t->m_cur.m_parity = BitStreamRead(&t->m_stream, 1);
    t->m_cur.m_08 = BitStreamRead(&t->m_stream, 1);
    t->m_cur.m_09 = BitStreamRead(&t->m_stream, 1);
    t->m_cur.m_0A = BitStreamRead(&t->m_stream, 1);
    if (BitStreamRead(&t->m_stream, 1)) {
        t->m_cur.m_02 = BitStreamRead(&t->m_stream, 8);
    }
    if (BitStreamRead(&t->m_stream, 1)) {
        t->m_cur.m_00 = t->m_prev.m_00;
    } else {
        t->m_cur.m_00 = BitStreamRead(&t->m_stream, 16);
    }
    if (BitStreamRead(&t->m_stream, 1)) {
        t->m_cur.m_03 = t->m_prev.m_03;
    } else {
        t->m_cur.m_03 = BitStreamRead(&t->m_stream, 8);
    }
    if (BitStreamRead(&t->m_stream, 1)) {
        t->m_cur.m_04 = t->m_prev.m_04;
        t->m_cur.m_05 = t->m_prev.m_05;
        t->m_cur.m_06 = t->m_prev.m_06;
    } else {
        t->m_cur.m_04 = BitStreamRead(&t->m_stream, 8);
        t->m_cur.m_05 = BitStreamRead(&t->m_stream, 8);
        t->m_cur.m_06 = BitStreamRead(&t->m_stream, 8);
    }
    *(ReplayInputWords *)&t->m_prev = *(ReplayInputWords *)&t->m_cur;
    return !BitStreamAtEnd(&t->m_stream);
}

/* The next entry's settings read back; the cursor past the entries of the
 * same time. */
int ReplayInputPlay(ReplayInput *t, ReplayControls *d, u16 *out) {
    if (t->m_played >= t->m_recorded) {
        return 0;
    }
    if (!ReplayInputRead(t)) {
        return 0;
    }
    *out = t->m_cur.m_02;
    func_8005F380(d);
    d->m_00 = t->m_cur.m_00;
    d->m_04 = t->m_cur.m_04;
    d->m_08 = t->m_cur.m_08 != 0;
    d->m_05 = t->m_cur.m_05;
    d->m_09 = t->m_cur.m_09 != 0;
    d->m_07 = t->m_cur.m_06;
    d->m_0A = t->m_cur.m_0A != 0;
    d->m_0D = t->m_cur.m_03;
    while (t->m_cursor < t->m_count - 1 && (&t->m_items[t->m_cursor])[1].m_a == t->m_played) {
        t->m_cursor++;
    }
    t->m_played++;
    return 1;
}

/* The parity of a vector's bits. */
int VecBitParity(Vector3 v) {
    int n = 0;
    int i;

    for (i = 0; i < 32; i++) {
        if ((v.vx >> i) & 1) {
            n++;
        }
        if ((v.vy >> i) & 1) {
            n++;
        }
        if ((v.vz >> i) & 1) {
            n++;
        }
    }
    return n & 1;
}

void ReplayInputSetParity(ReplayInput *t, CobjetMotoHumain *s) {
    t->m_cur.m_parity = VecBitParity(s->m_pos);
}

int ReplayInputCheckParity(ReplayInput *t, CobjetMotoHumain *s) {
    int r = 0;
    int p;

    if (t->m_played >= t->m_recorded) {
        return 0;
    }
    p = VecBitParity(s->m_pos);
    if ((t->m_cur.m_parity && !p) || (!t->m_cur.m_parity && p)) {
        r = 1;
    }
    if (r) {
        gReplayDesyncs++;
    }
    return r;
}

/* The sound effects' names by bank: the names every race adds, the bikes'
   two sets, the menu's, and the banks. The strings are named, each defined
   before its table: some are in several tables (gSfxMenuNames has most of
   gSfxRaceNames' first names, the bike sets share "accel" and "decel") or
   twice in one (gSfxBanks' "traffic"), and the file's literals aren't merged
   (-fwritable-strings). */
char D_800C7768[] = "back";
char D_800C7770[] = "cancel";
char D_800C7778[] = "clack";
char D_800C7780[] = "continue";
char D_800C778C[] = "deplett";
char D_800C7794[] = "focus";
char D_800C779C[] = "select";
char D_800C77A4[] = "tictic";
char D_800C77AC[] = "land1";
char D_800C77B4[] = "land2";
char D_800C77BC[] = "choc1";
char D_800C77C4[] = "choc2";
char D_800C77CC[] = "choc_grave";
char D_800C77D8[] = "rouleman";
char D_800C77E4[] = "derap";
char D_800C77EC[] = "crash";
char D_800C77F4[] = "wheel";
char D_800C77FC[] = "wheel2";
char D_800C7804[] = "wheel3";
char D_800C780C[] = "brake1";
char D_800C7814[] = "brake2";
char D_800C781C[] = "herbe";
char D_800C7824[] = "vibre";
char D_800C782C[] = "terre";
char D_800C7834[] = "pont_bois";
char D_800C7840[] = "criss";
char D_800C7848[] = "horn";
char D_800C7850[] = "lfo";
char D_800C7854[] = "cri1";
char D_800C785C[] = "cri2";
char D_800C7864[] = "cri3";
char D_800C786C[] = "cri4";
char D_800C7874[] = "chute_pilote";
char D_800C7884[] = "glisse";
char D_800C788C[] = "start";
char D_800C7894[] = "start2";
char D_800C789C[] = "alarm";
char D_800C78A4[] = "checkpoint";
char D_800C78B0[] = "finish";
char D_800C78B8[] = "idle";
char D_800C78C0[] = "idle2";
char D_800C78C8[] = "b18";
char D_800C78CC[] = "b19";
char D_800C78D0[] = "b20";
char D_800C78D4[] = "b21";
char D_800C78D8[] = "b22";
char D_800C78DC[] = "b23";
char D_800C78E0[] = "b24";
char D_800C78E4[] = "b25";
char D_800C78E8[] = "b26";
char D_800C78EC[] = "b27";
char D_800C78F0[] = "b28";
char D_800C78F4[] = "b29";
char D_800C78F8[] = "b30";
char D_800C78FC[] = "b31";
char D_800C7900[] = "b32";
char D_800C7904[] = "b33";
char D_800C7908[] = "b34";
char D_800C790C[] = "b35";
char D_800C7910[] = "b36";
char D_800C7914[] = "b37";
char D_800C7918[] = "b38";
char D_800C791C[] = "b39";
char D_800C7920[] = "b40";
char D_800C7924[] = "b41";
char D_800C7928[] = "three";
char D_800C7930[] = "two";
char D_800C7934[] = "one";
char D_800C7938[] = "go";
char D_800C793C[] = "timeout";
char D_800C7944[] = "tryagain";
char D_800C7950[] = "wrongway";
char D_800C795C[] = "racecompleted";
char D_800C796C[] = "raceover";
char D_800C7978[] = "bestlap";
char D_800C7980[] = "finallap";
char D_800C798C[] = "gameover";
char D_800C7998[] = "newrecord";
char D_800C79A4[] = "youwin";
char D_800C79AC[] = "youlose";
char D_800C79B4[] = "winner";
char D_800C79BC[] = "topspeed";
char D_800C79C8[] = "a6";
char D_800C79CC[] = "a47";
char D_800C79D0[] = "a17";
char D_800C79D4[] = "a45";
char D_800C79D8[] = "a46";
char D_800C79DC[] = "a54";
char D_800C79E0[] = "a60";
char D_800C79E4[] = "a58";
char D_800C79E8[] = "a57";
char D_800C79EC[] = "a56";
char D_800C79F0[] = "a55";
char D_800C79F4[] = "a59";
// clang-format off
SfxName gSfxRaceNames[94] = {
    {D_800C7768, 0},
    {D_800C7770, 1},
    {D_800C7778, 2},
    {D_800C7780, 3},
    {D_800C778C, 4},
    {D_800C7794, 5},
    {D_800C779C, 7},
    {D_800C77A4, 10},
    {D_800C77AC, 96},
    {D_800C77B4, 97},
    {D_800C77BC, 92},
    {D_800C77C4, 93},
    {D_800C77CC, 94},
    {D_800C77D8, 95},
    {D_800C77E4, 84},
    {D_800C77EC, 87},
    {D_800C77F4, 88},
    {D_800C77FC, 89},
    {D_800C7804, 90},
    {D_800C780C, 85},
    {D_800C7814, 86},
    {D_800C781C, 98},
    {D_800C7824, 100},
    {D_800C782C, 101},
    {D_800C7834, 102},
    {D_800C7840, 99},
    {D_800C7848, 103},
    {D_800C7850, 104},
    {D_800C7854, 105},
    {D_800C785C, 106},
    {D_800C7864, 107},
    {D_800C786C, 108},
    {D_800C7874, 109},
    {D_800C7884, 110},
    {D_800C788C, 66},
    {D_800C7894, 67},
    {D_800C789C, 68},
    {D_800C78A4, 69},
    {D_800C78B0, 65606},
    {D_800C78B8, 72},
    {D_800C78C0, 73},
    {D_800C78C8, 13},
    {D_800C78CC, 14},
    {D_800C78D0, 15},
    {D_800C78D4, 16},
    {D_800C78D8, 17},
    {D_800C78DC, 18},
    {D_800C78E0, 19},
    {D_800C78E4, 20},
    {D_800C78E8, 21},
    {D_800C78EC, 22},
    {D_800C78F0, 23},
    {D_800C78F4, 24},
    {D_800C78F8, 25},
    {D_800C78FC, 26},
    {D_800C7900, 27},
    {D_800C7904, 28},
    {D_800C7908, 29},
    {D_800C790C, 30},
    {D_800C7910, 31},
    {D_800C7914, 32},
    {D_800C7918, 33},
    {D_800C791C, 34},
    {D_800C7920, 35},
    {D_800C7924, 36},
    {D_800C7928, 37},
    {D_800C7930, 38},
    {D_800C7934, 39},
    {D_800C7938, 40},
    {D_800C793C, 41},
    {D_800C7944, 42},
    {D_800C7950, 43},
    {D_800C795C, 47},
    {D_800C796C, 48},
    {D_800C7978, 52},
    {D_800C7980, 56},
    {D_800C798C, 57},
    {D_800C7998, 58},
    {D_800C79A4, 53},
    {D_800C79AC, 54},
    {D_800C79B4, 45},
    {D_800C79BC, 44},
    {D_800C79C8, 55},
    {D_800C79CC, 51},
    {D_800C79D0, 46},
    {D_800C79D4, 49},
    {D_800C79D8, 50},
    {D_800C79DC, 63},
    {D_800C79E0, 59},
    {D_800C79E4, 60},
    {D_800C79E8, 61},
    {D_800C79EC, 62},
    {D_800C79F0, 64},
    {D_800C79F4, 65},
};
char D_800C7CE8[] = "accel";
char D_800C7CF0[] = "decel";
char D_800C7CF8[] = "accel2";
char D_800C7D00[] = "decel2";
char D_800C7D08[] = "freeWheel";
SfxName D_800C7D14[5] = {
    {D_800C7CE8, 74},
    {D_800C7CF0, 78},
    {D_800C7CF8, 75},
    {D_800C7D00, 79},
    {D_800C7D08, 83},
};
char D_800C7D3C[] = "acc2";
char D_800C7D44[] = "acc3";
char D_800C7D4C[] = "acc4";
char D_800C7D54[] = "dec2";
char D_800C7D5C[] = "dec3";
char D_800C7D64[] = "dec4";
SfxName D_800C7D6C[8] = {
    {D_800C7CE8, 74},
    {D_800C7D3C, 75},
    {D_800C7D44, 76},
    {D_800C7D4C, 77},
    {D_800C7CF0, 78},
    {D_800C7D54, 79},
    {D_800C7D5C, 80},
    {D_800C7D64, 81},
};
char D_800C7DAC[] = "glassbrk";
char D_800C7DB8[] = "select2";
char D_800C7DC0[] = "title";
char D_800C7DC8[] = "vent1";
char D_800C7DD0[] = "mrwt";
SfxName gSfxMenuNames[13] = {
    {D_800C7768, 0},
    {D_800C7770, 1},
    {D_800C7778, 2},
    {D_800C7780, 3},
    {D_800C778C, 4},
    {D_800C7794, 5},
    {D_800C7DAC, 6},
    {D_800C779C, 7},
    {D_800C7DB8, 11},
    {D_800C7DC0, 8},
    {D_800C7DC8, 9},
    {D_800C77A4, 10},
    {D_800C7DD0, 12},
};
char D_800C7E40[] = "traffic";
char D_800C7E48[] = "cross1";
char D_800C7E50[] = "cross2";
char D_800C7E58[] = "scross1";
char D_800C7E60[] = "scross2";
char D_800C7E68[] = "fstyle";
char D_800C7E70[] = "trial";
char D_800C7E78[] = "speed1";
char D_800C7E80[] = "speed2";
char D_800C7E88[] = "dragster";
SfxBank gSfxBanks[11] = {
    {(int)D_800C7E40, 5, 0, 14, 8, D_800C7D6C},
    {(int)D_800C7E40, 5, 0, 15, 8, D_800C7D6C},
    {(int)D_800C7E48, 1, 0, -1, 5, D_800C7D14},
    {(int)D_800C7E50, 1, 1, -1, 5, D_800C7D14},
    {(int)D_800C7E58, 2, 0, -1, 5, D_800C7D14},
    {(int)D_800C7E60, 2, 1, -1, 5, D_800C7D14},
    {(int)D_800C7E68, 4, 0, -1, 5, D_800C7D14},
    {(int)D_800C7E70, 3, 0, -1, 5, D_800C7D14},
    {(int)D_800C7E78, 5, 0, -1, 8, D_800C7D6C},
    {(int)D_800C7E80, 5, 1, -1, 8, D_800C7D6C},
    {(int)D_800C7E88, 6, 0, -1, 8, D_800C7D6C},
};
// clang-format on

// Declared a short (chunk_46 indexes it from there)
short gSfxVolumes_def[8] asm("gSfxVolumes") = {0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0};
SceneSounds *gSceneSounds = 0;
u8 D_800C7F2C = 0;
u8 D_800C7F2D = 0;
u8 D_800C7F2E = 0;

void SfxInit(void) {
    func_800146EC(&gSndWorld);
    func_80015438(5);
}

void SfxQuit(void) {
    func_8001480C(&gSndWorld);
}

void SfxUpdate(void) {
    func_80013F38(&gSndWorld, gTimerFrameRate);
}

// gSfxMenuNames declared small: its address is one la
extern int gSfxMenuNamesSmall __asm__("gSfxMenuNames");

void SfxLoadMenu(void) {
    if (func_80014724(&gSndWorld, "data\\sounds\\menu.snd")) {
        func_80013DE0(&gSndWorld, 13, (SfxName *)&gSfxMenuNamesSmall);
        func_80011DA8(4, 40);
        gSndWorld.m_03 = 1;
    }
}

void SfxUnloadMenu(void) {
    func_80014774(&gSndWorld);
    gSndWorld.m_03 = 0;
}

// The sound table declared small: each address built from it is one la
extern int gSfxBanksSmall __asm__("gSfxBanks");
#define BANKS45 ((SfxBank *)&gSfxBanksSmall)

SfxBank *SfxFindBank(int a, int b, int c) {
    SfxBank *r = 0;
    u32 i;

    for (i = 0; i < 11; i++) {
        if (BANKS45[i].m_kind == a && BANKS45[i].m_bike == b &&
            (BANKS45[i].m_track == -1 || BANKS45[i].m_track == c)) {
            r = &BANKS45[i];
            break;
        }
    }
    return r;
}
#undef BANKS45

extern int D_800D13D8_a[] __asm__("D_800D13D8");
// gSfxRaceNames and gSfxReverbs declared small: their addresses are one la
extern int gSfxRaceNamesSmall __asm__("gSfxRaceNames");
extern int gSfxReverbsSmall __asm__("gSfxReverbs");
#define REVERBS45 ((SfxReverb *)&gSfxReverbsSmall)

void SfxLoadRace(int a, int b, int c) {
    char buf[256];
    SfxBank *d = SfxFindBank(a, b, c);
    u32 i;

    if (d) {
        sprintf(buf, "data\\sounds\\%s.snd", d->m_name);
        if (func_80014724(&gSndWorld, buf)) {
            func_80013DE0(&gSndWorld, d->m_count, d->m_names);
            func_80013DE0(&gSndWorld, 0x5E, (SfxName *)&gSfxRaceNamesSmall);
        }
    }
    SfxAddVolume(0, 0);
    D_800D13D8_a[0] = 2;
    D_800C7F2E = 0;
    for (i = 0; i < 10; i++) {
        if (c == REVERBS45[i].m_track || a == REVERBS45[i].m_kind) {
            D_800C7F2E = REVERBS45[i].m_00;
            func_80011DA8(REVERBS45[i].m_type, REVERBS45[i].m_depth);
            break;
        }
    }
    gSfxBike = b;
    gSfxRaceKind = a;
    gSfxTrack = c;
    D_800C7F2C = (u32)(c - 14) < 2;
}
#undef REVERBS45

// The reverb by race kind or track (SfxLoadRace)
// clang-format off
SfxReverb gSfxReverbs[10] = {
    {1, 0, 0, 3, 20}, {1, 0, 2, 3, 40}, {1, 0, 3, 3, 40}, {1, 0, 4, 2, 10}, {0, 0, 5, 0, 10},
    {1, 0, 11, 3, 20}, {1, 0, 12, 3, 40}, {1, 0, 13, 3, 15}, {0, 5, -1, 4, 60}, {0, 6, -1, 4, 60},
};
// clang-format on

void SfxUnloadRace(void) {
    gSceneSounds = 0;
    func_80014774(&gSndWorld);
}

void func_8006CA78(u8 c) {
    D_800C7F2D = c;
}

/* A sound started: on the banks if they have it, else on the channels. */
int SfxPlay(int id, int a) {
    int r = -1;

    if (id != -1) {
        if (gSceneSounds && gSceneSounds->m_byId[id] != -1) {
            SceneSoundsTrigger(gSceneSounds, id);
        } else {
            r = func_80014A98(&gSndWorld, id, 0);
            func_80014368(&gSndWorld, r, a);
            func_80014B18(&gSndWorld, r);
        }
    }
    return r;
}

void SfxStop(int id) {
    if (id != -1) {
        func_80014B74(&gSndWorld, id);
    }
}

/* One of up to five sounds (the list ends at -1), picked at random. */
int SfxPlayRandom(int vol, int a, int b, int c, int d, int e) {
    short ids[5];
    int n = 0;
    int h;

    ids[0] = a;
    ids[1] = b;
    ids[2] = c;
    ids[3] = d;
    ids[4] = e;
    while (ids[n] != -1) {
        n++;
    }
    vol = (vol * 127) >> 8;
    h = func_80014A98(&gSndWorld, ids[func_800B6318() % n], 0);
    func_80014368(&gSndWorld, h, vol);
    func_80014B18(&gSndWorld, h);
    return h;
}

/* Each group's ids to handles. */
void SceneSoundDataResolve(SceneSoundData *s, SfxWorld *a) {
    int i;
    int j;

    for (i = 0; i < s->m_groupCount; i++) {
        SceneSoundGroup *g = &s->m_groups[i];

        for (j = 0; j < g->m_count; j++) {
            g->m_handles[j] = func_80013E64(a, g->m_names[j]);
        }
    }
}

void SceneSoundSetStartUnowned(SceneSoundData *s, SceneSoundSet *b) {
    int i;
    int n = s->m_defCount;

    for (i = 0; i < n; i++) {
        SceneSoundDef *e = &s->m_defs[i];

        if (e->m_flags & 1) {
            SceneSoundSetStart(b, 0, e);
        }
    }
}

void SceneSoundListClear(SceneSoundList *h) {
    h->m_obj = 0;
    h->m_def = 0;
    h->m_first = 0;
}

void SceneSoundListFree(SceneSoundList *h) {
    SceneSoundVoice *p = h->m_first;
    SceneSoundVoice *n;

    while (p) {
        n = p->m_next;
        SceneSoundVoiceStop(p);
        p->m_bank = 0;
        p->m_next = 0;
        p = n;
    }
    SceneSoundListClear(h);
}

void SceneSoundListSet(SceneSoundList *h, Cobjet *c, SceneSoundDef *e, SceneSoundVoice *n) {
    h->m_obj = c;
    h->m_def = e;
    h->m_first = n;
}

int SceneSoundListUsed(SceneSoundList *h) {
    return h->m_first != 0;
}

void SceneSoundListSetup(SceneSoundList *h) {
    SceneSoundVoice *p;

    for (p = h->m_first; p; p = p->m_next) {
        SceneSoundVoiceSetup(p);
    }
}

void SceneSoundListStop(SceneSoundList *h) {
    SceneSoundVoice *p;

    for (p = h->m_first; p; p = p->m_next) {
        SceneSoundVoiceStop(p);
    }
}

void SceneSoundListTrigger(SceneSoundList *h) {
    SceneSoundVoice *p;

    for (p = h->m_first; p; p = p->m_next) {
        p->m_state = 2;
    }
}

void SceneSoundListUpdate(SceneSoundList *h, int a) {
    SceneSoundVoice *p = h->m_first;
    Cobjet *c = h->m_obj;

    for (; p; p = p->m_next) {
        Vector3 *d = 0;
        int f = 1;

        if (c) {
            f = c->m_flags & 2;
            d = &c->m_pos;
        }
        SceneSoundVoiceUpdate(p, f, d, (u8 *)a);
    }
}

void SceneSoundSetSetup(SceneSoundSet *b) {
    u32 i;

    for (i = 0; i < 16; i++) {
        SceneSoundListSetup(&b->m_lists[i]);
    }
}

void SceneSoundSetStop(SceneSoundSet *b) {
    u32 i;

    for (i = 0; i < 16; i++) {
        SceneSoundListStop(&b->m_lists[i]);
    }
}

/* An entry's nodes taken from the free ones into the first empty list; the
 * list's index, or -1. */
int SceneSoundSetStart(SceneSoundSet *b, Cobjet *c, SceneSoundDef *e) {
    int r = -1;
    u32 i;
    u32 j;

    for (i = 0; i < 16; i++) {
        if (!SceneSoundListUsed(&b->m_lists[i])) {
            SceneSoundVoice *nd = b->m_voices;
            SceneSoundVoice *prev = 0;
            u8 *d = e->m_banks;
            int k = e->m_count;

            for (j = 0; j < 16; j++, nd++) {
                if (!nd->m_bank) {
                    nd->m_bank = (SceneSoundBank *)d;
                    d += 8;
                    nd->m_next = prev;
                    nd->m_nextDef = 0;
                    prev = nd;
                    if (--k == 0) {
                        break;
                    }
                }
            }
            SceneSoundListSet(&b->m_lists[i], c, e, prev);
            SceneSoundListSetup(&b->m_lists[i]);
            r = i;
            break;
        }
    }
    return r;
}

/* The lists of a context emptied. */
void SceneSoundSetFreeFor(SceneSoundSet *b, Cobjet *c) {
    u32 i;

    for (i = 0; i < 16; i++) {
        if (b->m_lists[i].m_obj == c) {
            SceneSoundListFree(&b->m_lists[i]);
        }
    }
}

void SceneSoundSetUpdate(SceneSoundSet *b, int a) {
    u32 i;

    for (i = 0; i < 16; i++) {
        if (SceneSoundListUsed(&b->m_lists[i])) {
            SceneSoundListUpdate(&b->m_lists[i], a);
        }
    }
}

void SceneSoundsResolve(SceneSounds *o, SfxWorld *a) {
    u32 i;

    SceneSoundDataResolve(o->m_data, a);
    for (i = 0; i < 2; i++) {
        SceneSoundSetStartUnowned(o->m_data, &o->m_sets[i]);
    }
}

void SceneSoundsSetup(SceneSoundSet *b) {
    u32 i;

    for (i = 0; i < 2; i++) {
        SceneSoundSetSetup(&b[i]);
    }
}

void SceneSoundsStop(SceneSoundSet *b) {
    u32 i;

    for (i = 0; i < 2; i++) {
        SceneSoundSetStop(&b[i]);
    }
}

int SceneSoundsStartIn(SceneSounds *o, Cobjet *s, int i) {
    int r = 0;
    int k = s->m_sound;

    if (k != -1) {
        SceneSoundDef *e = &o->m_data->m_defs[k];
        r = SceneSoundSetStart(&o->m_sets[i], s, e) != -1;
    }
    return r;
}

void SceneSoundsFreeIn(SceneSoundSet *b, Cobjet *a, int i) {
    SceneSoundSetFreeFor(&b[i], a);
}

/* A sound in both banks. */
int SceneSoundsStart(SceneSounds *o, Cobjet *s) {
    int r = 1;
    u32 i;

    for (i = 0; i < 2; i++) {
        if (!SceneSoundsStartIn(o, s, i)) {
            r = 0;
            break;
        }
    }
    return r;
}

/* Was chunk_46's head: the scene's sounds (docs/matching/issue-47-langimg-chunk46.md) */

extern "C" {

struct SinCos47 {
    short m_00;
    short m_02;
};
// A bike's model, as its sounds read it
struct Mdl47 {
    u8 m_00[0x59];
    s8 m_59; // the player's
    u8 m_5A[2];
    u8 m_5C; // a bump's strength; bit 7: a hard one
    u8 m_5D;
    u8 m_5E;
    u8 m_5F[5];
    Vector3 m_64;
    u8 m_70[0x14];
    Vector3 m_84;
    u8 m_90[0x54];
    int m_E4;
    u8 m_E8[0x28];
    int m_110; // the speed
    u8 m_114[8];
    Vector3 m_11C;
    int m_128;
    s8 m_12C; // the gear
    s8 m_12D; // last time's
    short m_12E;
    u8 m_130[2];
    short m_132; // the engine's speed
    u8 m_134[0x14];
    s8 m_148;
    s8 m_149;
    s8 m_14A;
    u8 m_14B[0xD];
    s8 m_158;
};
struct Mode47 {
    u8 m_00[0x3EC];
    int m_3EC; // the game mode
};
// A bike, as its sounds read it
struct Bk47 {
    u8 m_00[0x2C];
    Mode47 *m_2C;
    Mdl47 *m_30;
    u8 m_34[0x10];
    s8 m_44;
    u8 m_45[0x143];
    s8 m_188;
    s8 m_189;
    u8 m_18A[0xD2];
    int m_25C;
    u8 m_260[4];
    Vector3 m_264;
    u8 m_270[4];
    int m_274;
    Vector3 m_278;
    u8 m_284[0x7C];
    u8 m_300;
    u8 m_301;
    u8 m_302;
    u8 m_303;
    u8 m_304[0x1C];
    u32 m_320;
    s8 m_324;
};
extern SinCos47 gSinCosTable[]; // sines and cosines by angle (4.12)
extern short D_800C8330[], D_800C8340[], D_800C8350[];
int func_80063A30(Mdl47 *r);
void BikeSoundUpdate(BikeSound *s, Bk47 *b);
int func_800B6318(void); // rand
}

static inline void VecZero46(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

// A voice stopped, if there is one
static inline void StopVoice46(int *v) {
    if (*v != -1) {
        func_80014B74(&gSndWorld, *v);
        *v = -1;
    }
}

#define VCALL46(p, i) ((p)->m_0C[i].m_func((char *)(p) + (p)->m_0C[i].m_delta))

void SceneSoundsFree(SceneSounds *m, Cobjet *a) {
    u32 i;

    for (i = 0; i < 2; i++) {
        SceneSoundsFreeIn(m->m_sets, a, i);
    }
}

void SceneSoundsUpdate(SceneSounds *m, int i, int b) {
    gSceneSoundPlayer = i;
    SceneSoundSetUpdate(&m->m_sets[i], b);
    gSceneSoundPlayer = -1;
}

void SceneSoundsTrigger(SceneSounds *m, int k) {
    SceneSoundSet *c;
    u32 i;

    if (m->m_byId[k] != -1) {
        for (i = 0, c = m->m_sets; i < 2; i++, c++) {
            SceneSoundListTrigger(&c->m_lists[m->m_byId[k]]);
        }
    }
}

/* A voice set up from its bank's next definition, its values spread at
 * random. */
void SceneSoundVoiceSetup(SceneSoundVoice *v) {
    SceneSoundVoiceDef *d = v->m_def;
    int t;

    v->m_handle = -1;
    v->m_2A = 1;
    t = gTimerNow.m_t;
    v->m_state = 0;
    v->m_20 = 0x1000;
    v->m_start = t;
    if (d) {
        u16 *p;

        d = v->m_bank->m_defs[v->m_nextDef++];
        if (v->m_nextDef == v->m_bank->m_count) {
            v->m_nextDef = 0;
        }
        if (d->m_flags & 0x2000) {
            v->m_state = 2;
        }
        if (d->m_flags & 0x4000) {
            v->m_state = 1;
        }
        p = d->m_samples;
        if (d->m_sampleCount) {
            p += func_800B6318() % d->m_sampleCount;
        }
        v->m_sample = *p;
        {
            int x = d->m_30;

            if (d->m_32) {
                x += func_800B6318() % d->m_32;
            }
            v->m_20 = x;
        }
        {
            int x = d->m_10;

            if (d->m_14) {
                x += func_800B6318() % d->m_14;
            }
            v->m_18 = x;
        }
        {
            int x = d->m_18;

            if (d->m_1C) {
                x += func_800B6318() % d->m_1C;
            }
            v->m_1C = x;
        }
        {
            int x = d->m_pan;

            if (d->m_panSpread) {
                x += func_800B6318() % d->m_panSpread;
            }
            v->m_29 = x;
        }
    }
    v->m_24 = d->m_volume;
    v->m_22 = v->m_20;
    v->m_26 = 0x40;
    v->m_def = d;
    v->m_2C = 0;
    v->m_30 = 0;
    VecZero46(&v->m_34);
}

/* The voice's volume, pitch and envelope set from its definition. */
void SceneSoundVoiceApply(SceneSoundVoice *v) {
    SfxParams a;

    if (v->m_handle != -1) {
        SceneSoundVoiceDef *b = v->m_def;
        // The original stores the mask three times as it builds it (1, 9, 0x89): through a
        // volatile pointer, or GCC keeps the last store only. With the definition read where it's
        // used, its load came after the mask's
        volatile u16 *mask = &a.m_mask;

        *mask = 1;
        *mask = 1 | 8;
        *mask = 1 | 8 | 0x80;
        a.m_02 = v->m_24;
        a.m_0C = v->m_20;
        a.m_14 = b->m_3C << 12;
        a.m_18 = b->m_3E << 12;
        func_800144B8(&gSndWorld, v->m_handle, &a);
    }
}

// Whether x is 0, as a value: written in place, GCC branched to pick the mode's two constants
// where the original computes it with sltiu
static inline int Not46(int x) {
    return x == 0;
}

/* The voice started. */
void SceneSoundVoiceStart(SceneSoundVoice *v) {
    u16 f;

    v->m_handle = -1;
    v->m_2A = 1;
    f = v->m_def->m_flags;
    if (f & 6) {
        v->m_handle = func_80014A98(&gSndWorld, v->m_sample, (Not46(f & 4) << 11) | 0x56);
    } else {
        v->m_handle = func_80014A98(&gSndWorld, v->m_sample, 0);
    }
    SceneSoundVoiceApply(v);
    func_80014B18(&gSndWorld, v->m_handle);
    v->m_2A = 0;
}

void SceneSoundVoiceStop(SceneSoundVoice *v) {
    if (!v->m_2A) {
        if (v->m_handle != -1) {
            func_80014B74(&gSndWorld, v->m_handle);
            v->m_handle = -1;
        }
        v->m_2A = 1;
    }
}

extern "C" {
struct Racer46 {
    u8 m_00[0x318];
    u8 *m_318; // its model (its position at 0x64)
    u8 m_31C[0x24C];
};
struct Game46 {
    u8 m_00[0x378];
    Racer46 *m_378;
};
extern Game46 *gRace46 asm("gRace"); // mr3.h's, as this part reads it
int func_800A6FA0(int a, int b, int c);
}

// Sounds heard from p, facing nowhere
static inline void Listen46(SfxWorld *w, Vector3 *p) {
    w->m_1CD4 = p;
    w->m_1CD8 = 0;
}

static inline void VecCopyL46(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* A voice's update: stopped when too far, its tremolo and envelope stepped by its state. */
void SceneSoundVoiceUpdate(SceneSoundVoice *v, int on, Vector3 *pos, u8 *who) {
    SceneSoundVoiceDef *d = v->m_def;

    if (d) {
        int dist = 0;
        int near = 0;
        int now;
        u32 el;
        int vol;
        Vector3 u;
        int start;

        v->m_26 = d->m_38;
        start = v->m_start;
        Listen46(&gSndWorld, pos);
        now = gTimerNow.m_t;
        el = now - start;
        if (d->m_flags & 6) {
            Vector3 t;

            VecSubTo(&t, pos, (Vector3 *)(who + 0xF8));
            VecCopyL46(&u, &t);
            dist = VecLength(&u);
            if ((d->m_3E << 12) < dist) {
                on = 0;
            }
        }
        if (on && !v->m_wasOn) {
            SceneSoundVoiceSetup(v);
        }
        if (d->m_flags & 0x800) {
            VecSubTo(&u, (Vector3 *)(gRace46->m_378[gSceneSoundPlayer].m_318 + 0x64), pos);
            near = VecLength(&u);
        }
        if (!on) {
            SceneSoundVoiceStop(v);
        } else {
            if ((d->m_flags & 1) && v->m_state == 5 && v->m_2A) {
                SceneSoundVoiceStart(v);
            }
            vol = d->m_volume;
            if (d->m_flags & 0x100) {
                int per = d->m_tremPeriod;
                int ph = 0;

                if (per) {
                    if (per < 0) {
                        per = -per;
                        ph = 0x800;
                    }
                    vol += (d->m_tremDepth *
                            gSinCosTable[(ph + func_800A6FA0(el, 0x1000, per)) & 0xFFF].m_00) >>
                           12;
                }
            }
            // The empty case far out (dropped, its code the default's) keeps GCC from a jump
            // table: the original tests the states with a tree
            switch (v->m_state) {
            case 0xFF:
                break;
            case 0:
                if (v->m_18 < el) {
                    v->m_state = 2;
                }
                break;
            case 2:
                if (d->m_flags & 0x800) {
                    int lim = d->m_3A << 12;

                    if (lim < v->m_30 && lim >= near) {
                        v->m_state = 3;
                    }
                } else {
                    v->m_state = 3;
                }
                break;
            case 3:
                v->m_start = now;
                if (d->m_flags & 0x10) {
                    vol = 0;
                    v->m_state = 4;
                } else {
                    v->m_state = 5;
                }
                if (d->m_flags & 8) {
                    v->m_26 = func_800B6318() % 128 - 0x40;
                }
                if (on) {
                    SceneSoundVoiceStart(v);
                }
                break;
            case 4: {
                int t = el * vol / d->m_attack;

                if (vol < t) {
                    t = vol;
                }
                vol = t;
                if (d->m_flags & 0x40) {
                    v->m_22 = v->m_20 + el * d->m_32 / d->m_attack;
                }
                if ((u32)d->m_attack < el) {
                    v->m_start = now;
                    v->m_state = 5;
                }
                break;
            }
            case 5:
                if (!(d->m_flags & 0x80)) {
                    if (d->m_flags & 0x400) {
                        if (!func_8001456C(&gSndWorld, v->m_handle)) {
                            v->m_state = 7;
                            v->m_start = now;
                        }
                    } else if (v->m_1C < el) {
                        v->m_state = (d->m_flags & 0x20) ? 6 : 7;
                        v->m_start = now;
                    }
                }
                if (d->m_flags & 0x1000) {
                    int dd, pm, vv;

                    VecSubTo(&u, &v->m_34, pos);
                    dd = VecLength(&u);
                    if (dd > 0) {
                        if (dd < 0x2800) {
                            pm = dd * 0xE66 / 0x2800 + 0x666;
                        } else {
                            pm = 0x14CC;
                        }
                    } else {
                        pm = 0x666;
                    }
                    vv = 0;
                    if (dd >= 0x19A) {
                        if (dd < 0x999) {
                            vv = (dd - 0x199) * 127 / 2048;
                        } else {
                            vv = 0x7F;
                        }
                    }
                    vol = vv;
                    v->m_22 = (v->m_20 * pm) >> 12;
                }
                if (d->m_flags & 0x200) {
                    v->m_22 = v->m_20 + d->m_32 * gSinCosTable[((el << 12) / d->m_18) & 0xFFF].m_00;
                }
                break;
            case 6: {
                int a = 0;

                if ((u32)d->m_release < el) {
                    v->m_start = now;
                    v->m_state = 7;
                } else {
                    if (d->m_flags & 0x40) {
                        v->m_22 = v->m_20 + (d->m_release - el) * d->m_32 / d->m_release;
                    }
                    a = (d->m_release - (int)el) * vol / d->m_release;
                }
                vol = a;
                break;
            }
            case 7:
                v->m_start = now;
                v->m_state = (d->m_flags & 0x2000) ? 8 : 9;
                SceneSoundVoiceStop(v);
                break;
            case 8:
                if (el < v->m_18) {
                    v->m_state = 9;
                }
                break;
            case 9:
                if (--v->m_29 > 0) {
                    v->m_state = 3;
                } else {
                    SceneSoundVoiceSetup(v);
                }
                break;
            }
            v->m_24 = vol;
            SceneSoundVoiceApply(v);
        }
        v->m_2C = dist;
        v->m_30 = near;
        v->m_wasOn = on;
        if (pos) {
            VecCopyL46(&v->m_34, pos);
        }
    }
}

void SceneSoundResolve(void) {
    SceneSoundsResolve(gSceneSounds, &gSndWorld);
}

void SceneSoundSetupAll(void) {
    SceneSoundsSetup(gSceneSounds->m_sets);
}

void SceneSoundStopAll(void) {
    SceneSoundsStop(gSceneSounds->m_sets);
}

void SceneSoundUpdate(int a, int b) {
    SceneSoundsUpdate(gSceneSounds, a, b);
}

void SceneSoundStart(Cobjet *a) {
    SceneSoundsStart(gSceneSounds, a);
}

void SceneSoundStop(Cobjet *a) {
    SceneSoundsFree(gSceneSounds, a);
}

/* The file's last data (0x800C7F90): the scene's sounds' player. The next file's colours follow. */
int gSceneSoundPlayer = -1;
