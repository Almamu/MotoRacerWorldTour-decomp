#include "common.h"

/* CModuleMr3, the race module: its constructor, destructor and its displays' handlers. The
 * first part of its file (docs/source_files.md), which chunk_27b and chunk_28 continue. */

#include "langimg/chunk27.h"
#include "langimg/memcard.h"
#include "langimg/sdf.h"
#include "langimg/gamestate.h"
#include "langimg/vtable.h"

// memcard.h's gCardSlots as a plain pointer: chunk_27 allocates and frees
// it, and its code differs with the header's array

extern "C" {
// A class with its vtable at 0x34 (chunk_49's), and Cobjet's (at 0x50)
struct Cob27 {
    u8 m_00[0x50];
    VtEntry27 *m_vtable;
    int m_54;
    int m_58;
};
// A record with an 11-byte name at 0x17C
extern int D_800C5A80, D_800C5AC8, D_800C5B10, D_800C5B58; // declared small: one la each
extern int gGameSetups;      // the player's setups (48), declared small: one la
extern int gGameTrackSetups; // the setups by track (11 by 16), declared small
extern int gGameRecords;     // declared small
Cob27 *
CobjetInterfaceInit27(void *p) asm("__15CobjetInterface"); // cobjet.h's, on this chunk's type
void *__builtin_vec_new(unsigned int n);
}

extern "C" {
extern char D_800C5E30[];
extern int D_800C71BC;
void func_800815B0(void *p);
void HudSpriteInit(Mr3Part *p);
void *ReplayInputInit(void *p);
void func_8005F358(void *p);
void *memset(void *p, int c, unsigned int n);
void *__builtin_vec_new(unsigned int n);
}

/* The constructor: chunk_23's, the vtable, its members', then its fields. */
CModuleMr3 *CModuleMr3Init(CModuleMr3 *o) {
    int i;
    int k;

    CModuleKeepInit((CModuleKeep *)o);
    o->m_vtable = gCModuleMr3Vtable;
    RumbleInit(&o->m_rumble);
    {
        Mr3Pair *p = o->m_360;
        int n = 1;

        do {
            p->m_00 = p->m_01 = -1;
            p++;
        } while (--n != -1);
    }
    {
        Frustum *e = o->m_49C;

        i = 1;
        do {
            FrustumInit(e);
            e++;
        } while (--i != -1);
    }
    {
        Frustum *e = o->m_7A4;

        i = 2;
        do {
            FrustumInit(e);
            e++;
        } while (--i != -1);
    }
    func_800815B0(o->m_C30);
    {
        Mr3Part *e = o->m_C74;

        i = 1;
        do {
            HudSpriteInit(e);
            e++;
        } while (--i != -1);
    }
    o->m_kind = 0x10;
    o->m_B8 = 0;
    o->m_35C = 0;
    for (k = 0; k < 2; k++) {
        o->m_400[k] = 0;
        o->m_408[k] = 0;
        o->m_410[k] = 0;
        o->m_3F8[k] = 0x7000;
        o->m_418[k] = 0x15;
        o->m_420[k] = -0x5B;
        o->m_428[k] = -0xFB;
        o->m_430[k] = 4;
        o->m_438[k] = 1;
        o->m_474[k] = 0;
        o->m_43C[k] = 0;
        o->m_444[k] = 0;
        o->m_310[k] = 0;
    }
    o->m_354 = 1;
    o->m_34C = 0;
    o->m_60 = (int)&D_800C71BC;
    o->m_C5C = 0;
    o->m_C60 = 0;
    memset(o->m_F0, 0, 0x200);
    o->m_45C = 0;
    o->m_458 = 0;
    o->m_460 = 0;
    o->m_464 = 0;
    CModuleSetName(o, D_800C5E30);
    o->m_358 = 0;
    o->m_308 = 0;
    o->m_308 = ReplayInputInit(__builtin_new(0x458));
    o->m_3E4 = 0;
    o->m_3E0 = 0;
    o->m_3E8 = 0;
    o->m_3F4 = 0;
    o->m_3EC = 0;
    o->m_37C = 0;
    o->m_AC = 0;
    o->m_394 = 0;
    o->m_2F4 = 0;
    o->m_304 = 0;
    o->m_C68 = 1;
    o->m_450 = 0x1000;
    o->m_454 = 0x1000;
    o->m_390 = 0;
    o->m_384 = 0;
    o->m_388 = 0;
    o->m_38C = 0;
    o->m_398 = 0;
    o->m_3F0 = 0;
    o->m_47C = 0;
    o->m_480 = 0;
    {
        u8 *v = (u8 *)__builtin_vec_new(0x660);
        u8 *q = v;

        i = 1;
        do {
            func_8005F358(q);
            q += 0x330;
        } while (--i != -1);
        o->m_2F0 = v;
    }
    o->m_494 = 0;
    o->m_484 = 0;
    o->m_B0 = 0;
    o->m_B4 = 0;
    o->m_2FC = 0;
    return o;
}

void func_80048CF4(int a, int b, int *p, int v) {
    *p = v;
}

static inline int func_80048CFC_is8(void) {
    return gGameMode == 8;
}

void func_80048CFC(CModuleMr3 *o) {
    if (D_800D5F6C == 0) {
        if (o->m_race->m_1E3C) {
            func_800A0248((RecordTable *)o->m_race->m_1E3C);
        }
        if (func_80048CFC_is8() && D_800D5FC8 == -1) {
            func_80050850(o->m_race, 0);
            GameStateRank((GameState *)&gGameStateSmall);
        }
        if (GameStateRaceDone((GameState *)&gGameStateSmall)) {
            func_8004B900(o, o->m_B8);
        } else {
            func_8004B844(o, o->m_B8);
        }
    } else {
        func_8004B844(o, o->m_B8);
    }
    o->m_348 = 1;
}

/* The destructor: its members' destructors, last first, then chunk_23's. */
/* The destructor: its members' destructors, last first, then chunk_23's. */
void CModuleMr3Delete(CModuleMr3 *o, int f) {
    Frustum *e;

    o->m_vtable = gCModuleMr3Vtable;
    if (o->m_2F0) {
        __builtin_vec_delete(o->m_2F0);
        o->m_2F0 = 0;
    }
    if (o->m_308) {
        ReplayInputDelete(o->m_308, 3);
        o->m_308 = 0;
    }
    func_800816B4(o->m_C30, 2);
    if (o->m_7A4) {
        e = o->m_7A4 + 3;
        while (o->m_7A4 != e) {
            FrustumDelete(--e, 2);
        }
    }
    if (o->m_49C) {
        e = o->m_49C + 2;
        while (o->m_49C != e) {
            FrustumDelete(--e, 2);
        }
    }
    CModuleDelete(o, f);
}

/* Each frustum given its screen's lens: the players', the race's, then the others'. */
int CModuleMr3DisplayOn(CModuleMr3 *o) {
    Display *p = DisplayTableGetDisplay(&gDisplayTable, o->m_display);
    int r = VCALL1(o, 20, 1);

    if (r) {
        int n = 1;
        int i;
        Screen *t;

        if (o->m_race->m_00 & 0xA8) {
            n = 2;
        }
        i = n - 1;
        do {
            t = (Screen *)VCALLD1(p, 14, o->m_BC[i]);
            FrustumSetLens(&o->m_49C[i], &t->m_lens);
            t->m_F0 = o->m_450;
            t->m_F4 = o->m_454;
            t->m_camera = (Camera *)o->m_43C[i];
            i--;
        } while (i >= 0);
        FrustumSetLens(&gFrustum, &ScreenListGet(&p->m_screens, o->m_BC[0])->m_lens);
        for (i = 2; i >= 0; i--) {
            if (i < n || i == 2) {
                if (i == 2) {
                    t = (Screen *)VCALLD1(p, 14, 2);
                } else {
                    t = (Screen *)VCALLD1(p, 14, o->m_C4[i]);
                }
                FrustumSetLens(&o->m_7A4[i], &t->m_lens);
                t->m_camera = (Camera *)o->m_444[i];
            }
        }
    }
    return r;
}

int CModuleMr3DisplayOff(CModuleMr3 *o) {
    int v = VCALL(o, 21);
    int r = 0;

    if (v) {
        r = CModuleDisplayOff(o) != 0;
    }
    return r;
}
