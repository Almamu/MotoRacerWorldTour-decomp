#include "common.h"
#include "langimg/font.h"
#include "langimg/cobjet.h"
#include "mulshift.h"
#include "langimg/timer.h"
#include "langimg/sfx.h"
#include "langimg/bike.h"
#include "langimg/replay.h"
#include "langimg/controls.h"
#include "langimg/scenesound.h"
#include "langimg/bikesound.h"
#include "cdaudio.h"
#include "langimg/vecmath.h"
#include "psyq.h"
#include "gte.h"
#include "match.h"

/* (docs/matching/issue-46-langimg-chunk45.md) */

extern "C" {

// A word of flags
struct Flags45 {
    u32 m_b0 : 1;
    u32 m_b1 : 1;
};
extern Flags45 D_800D5FD8_45 __asm__("D_800D5FD8");

extern int D_800D13D8;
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
    int r = BitStreamAlloc(&o->m_stream, a, (u32 *)b, c, (BitStreamBlock *)d, e);

    BitStreamRewind(&o->m_stream);
    return r;
}

/* The table emptied. */
void ReplayInputClear(ReplayInput *t) {
    gReplayDesyncs = 0;
    D_800D5FD8_45.m_b1 = 0;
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
    D_800D5FD8_45.m_b1 = 0;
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

int ReplayInputSetFrameTime(ReplayInput *t, short s) {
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
    BikeControlsClear((BikeControls *)d);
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
char gSfxBackName[] = "back";
char gSfxCancelName[] = "cancel";
char gSfxClackName[] = "clack";
char gSfxContinueName[] = "continue";
char gSfxDeplettName[] = "deplett";
char gSfxFocusName[] = "focus";
char gSfxSelectName[] = "select";
char gSfxTicticName[] = "tictic";
char gSfxLand1Name[] = "land1";
char gSfxLand2Name[] = "land2";
char gSfxChoc1Name[] = "choc1";
char gSfxChoc2Name[] = "choc2";
char gSfxChocGraveName[] = "choc_grave";
char gSfxRoulemanName[] = "rouleman";
char gSfxDerapName[] = "derap";
char gSfxCrashName[] = "crash";
char gSfxWheelName[] = "wheel";
char gSfxWheel2Name[] = "wheel2";
char gSfxWheel3Name[] = "wheel3";
char gSfxBrake1Name[] = "brake1";
char gSfxBrake2Name[] = "brake2";
char gSfxHerbeName[] = "herbe";
char gSfxVibreName[] = "vibre";
char gSfxTerreName[] = "terre";
char gSfxPontBoisName[] = "pont_bois";
char gSfxCrissName[] = "criss";
char gSfxHornName[] = "horn";
char gSfxLfoName[] = "lfo";
char gSfxCri1Name[] = "cri1";
char gSfxCri2Name[] = "cri2";
char gSfxCri3Name[] = "cri3";
char gSfxCri4Name[] = "cri4";
char gSfxChutePiloteName[] = "chute_pilote";
char gSfxGlisseName[] = "glisse";
char gSfxStartName[] = "start";
char gSfxStart2Name[] = "start2";
char gSfxAlarmName[] = "alarm";
char gSfxCheckpointName[] = "checkpoint";
char gSfxFinishName[] = "finish";
char gSfxIdleName[] = "idle";
char gSfxIdle2Name[] = "idle2";
char gSfxB18Name[] = "b18";
char gSfxB19Name[] = "b19";
char gSfxB20Name[] = "b20";
char gSfxB21Name[] = "b21";
char gSfxB22Name[] = "b22";
char gSfxB23Name[] = "b23";
char gSfxB24Name[] = "b24";
char gSfxB25Name[] = "b25";
char gSfxB26Name[] = "b26";
char gSfxB27Name[] = "b27";
char gSfxB28Name[] = "b28";
char gSfxB29Name[] = "b29";
char gSfxB30Name[] = "b30";
char gSfxB31Name[] = "b31";
char gSfxB32Name[] = "b32";
char gSfxB33Name[] = "b33";
char gSfxB34Name[] = "b34";
char gSfxB35Name[] = "b35";
char gSfxB36Name[] = "b36";
char gSfxB37Name[] = "b37";
char gSfxB38Name[] = "b38";
char gSfxB39Name[] = "b39";
char gSfxB40Name[] = "b40";
char gSfxB41Name[] = "b41";
char gSfxThreeName[] = "three";
char gSfxTwoName[] = "two";
char gSfxOneName[] = "one";
char gSfxGoName[] = "go";
char gSfxTimeoutName[] = "timeout";
char gSfxTryagainName[] = "tryagain";
char gSfxWrongwayName[] = "wrongway";
char gSfxRacecompletedName[] = "racecompleted";
char gSfxRaceoverName[] = "raceover";
char gSfxBestlapName[] = "bestlap";
char gSfxFinallapName[] = "finallap";
char gSfxGameoverName[] = "gameover";
char gSfxNewrecordName[] = "newrecord";
char gSfxYouwinName[] = "youwin";
char gSfxYouloseName[] = "youlose";
char gSfxWinnerName[] = "winner";
char gSfxTopspeedName[] = "topspeed";
char gSfxA6Name[] = "a6";
char gSfxA47Name[] = "a47";
char gSfxA17Name[] = "a17";
char gSfxA45Name[] = "a45";
char gSfxA46Name[] = "a46";
char gSfxA54Name[] = "a54";
char gSfxA60Name[] = "a60";
char gSfxA58Name[] = "a58";
char gSfxA57Name[] = "a57";
char gSfxA56Name[] = "a56";
char gSfxA55Name[] = "a55";
char gSfxA59Name[] = "a59";
// clang-format off
SfxName gSfxRaceNames[94] = {
    {gSfxBackName, 0},
    {gSfxCancelName, 1},
    {gSfxClackName, 2},
    {gSfxContinueName, 3},
    {gSfxDeplettName, 4},
    {gSfxFocusName, 5},
    {gSfxSelectName, 7},
    {gSfxTicticName, 10},
    {gSfxLand1Name, 96},
    {gSfxLand2Name, 97},
    {gSfxChoc1Name, 92},
    {gSfxChoc2Name, 93},
    {gSfxChocGraveName, 94},
    {gSfxRoulemanName, 95},
    {gSfxDerapName, 84},
    {gSfxCrashName, 87},
    {gSfxWheelName, 88},
    {gSfxWheel2Name, 89},
    {gSfxWheel3Name, 90},
    {gSfxBrake1Name, 85},
    {gSfxBrake2Name, 86},
    {gSfxHerbeName, 98},
    {gSfxVibreName, 100},
    {gSfxTerreName, 101},
    {gSfxPontBoisName, 102},
    {gSfxCrissName, 99},
    {gSfxHornName, 103},
    {gSfxLfoName, 104},
    {gSfxCri1Name, 105},
    {gSfxCri2Name, 106},
    {gSfxCri3Name, 107},
    {gSfxCri4Name, 108},
    {gSfxChutePiloteName, 109},
    {gSfxGlisseName, 110},
    {gSfxStartName, 66},
    {gSfxStart2Name, 67},
    {gSfxAlarmName, 68},
    {gSfxCheckpointName, 69},
    {gSfxFinishName, 65606},
    {gSfxIdleName, 72},
    {gSfxIdle2Name, 73},
    {gSfxB18Name, 13},
    {gSfxB19Name, 14},
    {gSfxB20Name, 15},
    {gSfxB21Name, 16},
    {gSfxB22Name, 17},
    {gSfxB23Name, 18},
    {gSfxB24Name, 19},
    {gSfxB25Name, 20},
    {gSfxB26Name, 21},
    {gSfxB27Name, 22},
    {gSfxB28Name, 23},
    {gSfxB29Name, 24},
    {gSfxB30Name, 25},
    {gSfxB31Name, 26},
    {gSfxB32Name, 27},
    {gSfxB33Name, 28},
    {gSfxB34Name, 29},
    {gSfxB35Name, 30},
    {gSfxB36Name, 31},
    {gSfxB37Name, 32},
    {gSfxB38Name, 33},
    {gSfxB39Name, 34},
    {gSfxB40Name, 35},
    {gSfxB41Name, 36},
    {gSfxThreeName, 37},
    {gSfxTwoName, 38},
    {gSfxOneName, 39},
    {gSfxGoName, 40},
    {gSfxTimeoutName, 41},
    {gSfxTryagainName, 42},
    {gSfxWrongwayName, 43},
    {gSfxRacecompletedName, 47},
    {gSfxRaceoverName, 48},
    {gSfxBestlapName, 52},
    {gSfxFinallapName, 56},
    {gSfxGameoverName, 57},
    {gSfxNewrecordName, 58},
    {gSfxYouwinName, 53},
    {gSfxYouloseName, 54},
    {gSfxWinnerName, 45},
    {gSfxTopspeedName, 44},
    {gSfxA6Name, 55},
    {gSfxA47Name, 51},
    {gSfxA17Name, 46},
    {gSfxA45Name, 49},
    {gSfxA46Name, 50},
    {gSfxA54Name, 63},
    {gSfxA60Name, 59},
    {gSfxA58Name, 60},
    {gSfxA57Name, 61},
    {gSfxA56Name, 62},
    {gSfxA55Name, 64},
    {gSfxA59Name, 65},
};
char gSfxAccelName[] = "accel";
char gSfxDecelName[] = "decel";
char gSfxAccel2Name[] = "accel2";
char gSfxDecel2Name[] = "decel2";
char gSfxFreeWheelName[] = "freeWheel";
SfxName gSfxDirtBikeNames[5] = {
    {gSfxAccelName, 74},
    {gSfxDecelName, 78},
    {gSfxAccel2Name, 75},
    {gSfxDecel2Name, 79},
    {gSfxFreeWheelName, 83},
};
char gSfxAcc2Name[] = "acc2";
char gSfxAcc3Name[] = "acc3";
char gSfxAcc4Name[] = "acc4";
char gSfxDec2Name[] = "dec2";
char gSfxDec3Name[] = "dec3";
char gSfxDec4Name[] = "dec4";
SfxName gSfxRoadBikeNames[8] = {
    {gSfxAccelName, 74},
    {gSfxAcc2Name, 75},
    {gSfxAcc3Name, 76},
    {gSfxAcc4Name, 77},
    {gSfxDecelName, 78},
    {gSfxDec2Name, 79},
    {gSfxDec3Name, 80},
    {gSfxDec4Name, 81},
};
char gSfxGlassbrkName[] = "glassbrk";
char gSfxSelect2Name[] = "select2";
char gSfxTitleName[] = "title";
char gSfxVent1Name[] = "vent1";
char gSfxMrwtName[] = "mrwt";
SfxName gSfxMenuNames[13] = {
    {gSfxBackName, 0},
    {gSfxCancelName, 1},
    {gSfxClackName, 2},
    {gSfxContinueName, 3},
    {gSfxDeplettName, 4},
    {gSfxFocusName, 5},
    {gSfxGlassbrkName, 6},
    {gSfxSelectName, 7},
    {gSfxSelect2Name, 11},
    {gSfxTitleName, 8},
    {gSfxVent1Name, 9},
    {gSfxTicticName, 10},
    {gSfxMrwtName, 12},
};
char gSfxBankTrafficName[] = "traffic";
char gSfxBankCross1Name[] = "cross1";
char gSfxBankCross2Name[] = "cross2";
char gSfxBankScross1Name[] = "scross1";
char gSfxBankScross2Name[] = "scross2";
char gSfxBankFstyleName[] = "fstyle";
char gSfxBankTrialName[] = "trial";
char gSfxBankSpeed1Name[] = "speed1";
char gSfxBankSpeed2Name[] = "speed2";
char gSfxBankDragsterName[] = "dragster";
SfxBank gSfxBanks[11] = {
    {(int)gSfxBankTrafficName, 5, 0, 14, 8, gSfxRoadBikeNames},
    {(int)gSfxBankTrafficName, 5, 0, 15, 8, gSfxRoadBikeNames},
    {(int)gSfxBankCross1Name, 1, 0, -1, 5, gSfxDirtBikeNames},
    {(int)gSfxBankCross2Name, 1, 1, -1, 5, gSfxDirtBikeNames},
    {(int)gSfxBankScross1Name, 2, 0, -1, 5, gSfxDirtBikeNames},
    {(int)gSfxBankScross2Name, 2, 1, -1, 5, gSfxDirtBikeNames},
    {(int)gSfxBankFstyleName, 4, 0, -1, 5, gSfxDirtBikeNames},
    {(int)gSfxBankTrialName, 3, 0, -1, 5, gSfxDirtBikeNames},
    {(int)gSfxBankSpeed1Name, 5, 0, -1, 8, gSfxRoadBikeNames},
    {(int)gSfxBankSpeed2Name, 5, 1, -1, 8, gSfxRoadBikeNames},
    {(int)gSfxBankDragsterName, 6, 0, -1, 8, gSfxRoadBikeNames},
};
// clang-format on

// Declared a short (chunk_46 indexes it from there)
short gSfxVolumes_def[8] asm("gSfxVolumes") = {0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0};
SceneSounds *gSceneSounds = 0;
s8 gSfxHorn = 0;
s8 gSfxTwoPlayers = 0;
s8 D_800C7F2E = 0;

void SfxInit(void) {
    SndWorldInitSpu(&gSndWorld);
    CdDaSetFadeSteps(5);
}

void SfxQuit(void) {
    SndWorldQuit(&gSndWorld);
}

void SfxUpdate(void) {
    SndWorldFrame(&gSndWorld, gTimerFrameRate);
}

// gSfxMenuNames declared small: its address is one la
extern int gSfxMenuNamesSmall __asm__("gSfxMenuNames");

void SfxLoadMenu(void) {
    if (SndWorldLoadBank(&gSndWorld, "data\\sounds\\menu.snd")) {
        SndWorldAddNotes(&gSndWorld, 13, (SfxName *)&gSfxMenuNamesSmall);
        SndSetReverb(4, 40);
        gSndWorld.m_03 = 1;
    }
}

void SfxUnloadMenu(void) {
    SndWorldFreeBank(&gSndWorld);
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
        sprintf(buf, "data\\sounds\\%s.snd", (char *)d->m_name);
        if (SndWorldLoadBank(&gSndWorld, buf)) {
            SndWorldAddNotes(&gSndWorld, d->m_count, d->m_names);
            SndWorldAddNotes(&gSndWorld, 0x5E, (SfxName *)&gSfxRaceNamesSmall);
        }
    }
    SfxAddVolume(0, 0);
    D_800D13D8_a[0] = 2;
    D_800C7F2E = 0;
    for (i = 0; i < 10; i++) {
        if (c == REVERBS45[i].m_track || a == REVERBS45[i].m_kind) {
            D_800C7F2E = REVERBS45[i].m_00;
            SndSetReverb(REVERBS45[i].m_type, REVERBS45[i].m_depth);
            break;
        }
    }
    gSfxBike = b;
    gSfxRaceKind = a;
    gSfxTrack = c;
    gSfxHorn = (u32)(c - 14) < 2;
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
    SndWorldFreeBank(&gSndWorld);
}

void SfxSetTwoPlayers(u8 c) {
    gSfxTwoPlayers = c;
}

/* A sound started: on the banks if they have it, else on the channels. */
int SfxPlay(int id, int a) {
    int r = -1;

    if (id != -1) {
        if (gSceneSounds && gSceneSounds->m_byId[id] != -1) {
            SceneSoundsTrigger(gSceneSounds, id);
        } else {
            r = SndWorldPlay(&gSndWorld, id, 0);
            SndWorldSetVolume(&gSndWorld, r, a);
            SndWorldRestart(&gSndWorld, r);
        }
    }
    return r;
}

void SfxStop(int id) {
    if (id != -1) {
        SndWorldStop(&gSndWorld, id);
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
    h = SndWorldPlay(&gSndWorld, ids[rand() % n], 0);
    SndWorldSetVolume(&gSndWorld, h, vol);
    SndWorldRestart(&gSndWorld, h);
    return h;
}

/* Each group's ids to handles. */
void SceneSoundDataResolve(SceneSoundData *s, SfxWorld *a) {
    int i;
    int j;

    for (i = 0; i < s->m_groupCount; i++) {
        SceneSoundGroup *g = &s->m_groups[i];

        for (j = 0; j < g->m_count; j++) {
            g->m_handles[j] = SndWorldFindNote(a, g->m_names[j]);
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

void SceneSoundListUpdate(SceneSoundList *h, Camera *cam) {
    SceneSoundVoice *p = h->m_first;
    Cobjet *c = h->m_obj;

    for (; p; p = p->m_next) {
        Vector3 *d = 0;
        int f = 1;

        if (c) {
            f = c->m_flags & 2;
            d = &c->m_pos;
        }
        SceneSoundVoiceUpdate(p, f, d, cam);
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

void SceneSoundSetUpdate(SceneSoundSet *b, Camera *cam) {
    u32 i;

    for (i = 0; i < 16; i++) {
        if (SceneSoundListUsed(&b->m_lists[i])) {
            SceneSoundListUpdate(&b->m_lists[i], cam);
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

static inline void VecZero46(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

// A voice stopped, if there is one
static inline void StopVoice46(int *v) {
    if (*v != -1) {
        SndWorldStop(&gSndWorld, *v);
        *v = -1;
    }
}

#define VCALL46(p, i) (((void (*)(void *))(p)->m_0C[i].m_func)((char *)(p) + (p)->m_0C[i].m_delta))

void SceneSoundsFree(SceneSounds *m, Cobjet *a) {
    u32 i;

    for (i = 0; i < 2; i++) {
        SceneSoundsFreeIn(m->m_sets, a, i);
    }
}

void SceneSoundsUpdate(SceneSounds *m, int i, Camera *cam) {
    gSceneSoundPlayer = i;
    SceneSoundSetUpdate(&m->m_sets[i], cam);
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
            p += rand() % d->m_sampleCount;
        }
        v->m_sample = *p;
        {
            int x = d->m_30;

            if (d->m_32) {
                x += rand() % d->m_32;
            }
            v->m_20 = x;
        }
        {
            int x = d->m_10;

            if (d->m_14) {
                x += rand() % d->m_14;
            }
            v->m_18 = x;
        }
        {
            int x = d->m_18;

            if (d->m_1C) {
                x += rand() % d->m_1C;
            }
            v->m_1C = x;
        }
        {
            int x = d->m_pan;

            if (d->m_panSpread) {
                x += rand() % d->m_panSpread;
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
        SndWorldSetParams(&gSndWorld, v->m_handle, &a);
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
        v->m_handle = SndWorldPlay(&gSndWorld, v->m_sample, (Not46(f & 4) << 11) | 0x56);
    } else {
        v->m_handle = SndWorldPlay(&gSndWorld, v->m_sample, 0);
    }
    SceneSoundVoiceApply(v);
    SndWorldRestart(&gSndWorld, v->m_handle);
    v->m_2A = 0;
}

void SceneSoundVoiceStop(SceneSoundVoice *v) {
    if (!v->m_2A) {
        if (v->m_handle != -1) {
            SndWorldStop(&gSndWorld, v->m_handle);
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
}

// Sounds heard from p, facing nowhere
static inline void Listen46(SfxWorld *w, Vector3 *p) {
    w->m_earPos = p;
    w->m_facing = 0;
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
void SceneSoundVoiceUpdate(SceneSoundVoice *v, int on, Vector3 *pos, Camera *cam) {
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

            VecSubTo(&t, pos, &cam->m_pos);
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
                            gSinCosTable[(ph + MulDiv64(el, 0x1000, per)) & 0xFFF][0]) >>
                           12;
                }
            }
            // The empty case far out (dropped, its code the default's) keeps GCC from a jump
            // table: the original tests the states with a tree
            switch (v->m_state) {
            case 0xFF:
                break;
            case 0:
                if ((u32)v->m_18 < el) {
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
                    v->m_26 = rand() % 128 - 0x40;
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
                        if (!SndWorldIsPlaying(&gSndWorld, v->m_handle)) {
                            v->m_state = 7;
                            v->m_start = now;
                        }
                    } else if ((u32)v->m_1C < el) {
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
                    v->m_22 = v->m_20 + d->m_32 * gSinCosTable[((el << 12) / d->m_18) & 0xFFF][0];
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
                if (el < (u32)v->m_18) {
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

void SceneSoundUpdate(int i, Camera *cam) {
    SceneSoundsUpdate(gSceneSounds, i, cam);
}

void SceneSoundStart(Cobjet *a) {
    SceneSoundsStart(gSceneSounds, a);
}

void SceneSoundStop(Cobjet *a) {
    SceneSoundsFree(gSceneSounds, a);
}

/* The file's last data (0x800C7F90): the scene's sounds' player. The next file's colours follow. */
int gSceneSoundPlayer = -1;
