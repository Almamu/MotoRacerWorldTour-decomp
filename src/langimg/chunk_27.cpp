#include "common.h"

/* A class on chunk_23's named objects, its destructor and its handlers,
 * written as plain functions on a struct
 * (docs/matching/issue-28-langimg-chunk27.md). */

#include "langimg/chunk27.h"
#include "langimg/memcard.h"
#include "langimg/sdf.h"
#include "langimg/gamestate.h"

// memcard.h's gCardSlots as a plain pointer: chunk_27 allocates and frees
// it, and its code differs with the header's array
extern "C" void *gCardSlotsPtr asm("gCardSlots");

extern "C" {
// A class with its vtable at 0x34 (chunk_49's), and Cobjet's (at 0x50)
struct Anim27 {
    u8 m_00[0x34];
    VtEntry27 *m_vtable;
    u8 m_38[0x5C];
    u8 m_94;
};
struct Cob27 {
    u8 m_00[0x50];
    VtEntry27 *m_vtable;
    int m_54;
    int m_58;
};
struct Syms27 {
    SdfClass m_e[10];
};
// A record with an 11-byte name at 0x17C
struct Name27 {
    char m_c[11];
};
struct Rec27 {
    u8 m_00[0x17C];
    Name27 m_name;
    u8 m_187[0x11];
};
struct Tex27 {
    u8 m_00;
    u8 m_01;
    u8 m_02[4];
    u16 m_06;
};
struct Sig27 {
    int m_00; // 0x12345670
    int m_04;
};
struct Ent27 {
    u8 m_00[0x18];
    int m_18;
};
struct Tab27 {
    int m_00;
    Ent27 *m_04;
};
struct Pair27b {
    int m_00;
    void *m_04;
};
struct Sub27 {
    u8 m_00[0xC];
    int m_0C;
};
struct Mod27 {
    u8 m_00[8];
    Sub27 m_08;
};
struct Words27 {
    int m_00, m_04, m_08;
};
struct Big27 {
    int m_00[0xAB0 / 4];
};
extern void *D_800CC030[];
extern int D_800C5A80, D_800C5AC8, D_800C5B10, D_800C5B58; // declared small: one la each
extern Pair27b gMenuData[];
extern void *D_800C9C08, *D_800C9C0C, *D_800C9BF8, *D_800C9C18, *D_800C8DCC, *D_800C92C4;
extern void *D_800C9F30;
extern int D_800C8C0C;
extern int gGameSettings;
extern int gGameSound;
extern int gGameTrack;
extern Tab27 *D_800C6710;
extern Sig27 *D_800BC888;
extern int D_800C9D40;
extern Words27 D_800C5BA0, D_800C5BAC;
extern int gGameSetups;      // the player's setups (48), declared small: one la
extern int gGameTrackSetups; // the setups by track (11 by 16), declared small
extern Big27 *D_800C9EDC;
extern int gGameRecords; // declared small
extern char D_800C5994[], D_800C59A4[];
extern int D_800C56B0, D_800C56CC;
extern char D_800C59BC[], D_800C59C8[], D_800C59D4[], D_800C59E4[], D_800C59F0[];
extern char D_800C59F8[], D_800C5A0C[], D_800C5A20[], D_800C5A30[], D_800C5A40[];
extern char D_800C5A50[], D_800C5A68[];
extern VtEntry27 D_800C5CB8[];
void func_80046B78(CModuleMenu *o);
void CModuleMenuLoad(CModuleMenu *o, int f);
void func_80046C40(CModuleMenu *o);
Cob27 *CobjetCtor27(void *o) asm("__6Cobjet");
Cob27 *
CobjetInterfaceInit27(void *p) asm("__15CobjetInterface"); // cobjet.h's, on this chunk's type
void *memset(void *p, int c, unsigned int n);
void Clear27(void *p, int c, unsigned int n) asm("memset");
void *memcpy(void *d, const void *s, unsigned int n);
int sprintf(char *b, const char *fmt, ...);
void SfxLoadMenu(void);
void *func_80078244(void *p);
void func_800A1B54(void);
void func_80086E68(void *b);
void func_80086F20(void *b, int n);
void func_80099F88(void *p);
void func_800AFB98(int n);
void func_800A6788(int a, int b);
void *__builtin_vec_new(unsigned int n);
int CModuleMenuStart(CModuleMenu *o, int *a);
}

// An object deleted through its virtual destructor
#define DEL27(p) \
    if (p) { \
        ((void (*)(void *, int))(p)->m_vtable[1].m_func)((char *)(p) + (p)->m_vtable[1].m_delta, \
                                                         3); \
    }

// An SDF class initialised: its name from the data, the rest cleared
#define SYM27(e, n, len, v) \
    memset(&(e), 0, sizeof(SdfClass)); \
    memcpy((e).m_name, n, len); \
    Clear27((e).m_name + (len), 0, 0x20 - (len)); \
    (e).m_vtable = (int)(v)

// The classes' constructors, inlined
static inline Anim27 *Move27(Anim27 *p) {
    CanimBaseInit((CanimBase *)p);
    p->m_vtable = (VtEntry27 *)&gCanimMoveVtable;
    p->m_94 = 0;
    return p;
}

static inline Cob27 *Fonts27(Cob27 *p) {
    CobjetCtor27(p);
    p->m_vtable = (VtEntry27 *)D_800C5CC8;
    p->m_54 = 0;
    p->m_58 = 0;
    return p;
}

static inline Cob27 *EnvMap27(Cob27 *p) {
    CobjetCtor27(p);
    p->m_vtable = D_800C5CB8;
    return p;
}

// The SDF file's name for the language: a sprintf in each arm, which cross-jumping merges from
// the format's address on (the name's address set first in each arm, as the original's; through
// an inline returning the number, the name's address is set after the fallback's load)
#define LangPrint27(name, fmt) \
    { \
        Sig27 *s = D_800BC888; \
\
        if (s && s->m_00 == 0x12345670) { \
            sprintf(name, fmt, s->m_04); \
        } else { \
            sprintf(name, fmt, D_800C9D40); \
        } \
    }

#ifdef NON_MATCHING
/* The menus set up: the classes' vtables given to the menus' module, the
 * module loaded, the sounds' tables, the stage's tables. */
// 7 off, 2 aligned since group D20 (4 before): Lang27's pointer and the track loop's counter
// pinned to the original's registers (the two loads around func_800A1B54 were too, no longer
// needed since group X4), the track loop's offset stepped by hand, the SDF's name and load written in each arm. Left: the stack array's address
// set before c5's store to its stack slot (the original stores c5 first; sched2 picks our spill
// store, a memory-unit insn, as soon as it is ready, by its potential hazard: group D20b's notes).
// The original wrote the table as an initializer (SdfClass syms[10] = {{"CanimVertex", ...}}),
// whose clobber of the temporary puts that store first; it matches with literals, which would
// have to be this chunk's own data (group D105).
int CModuleMenuStart(CModuleMenu *o, int *a) {
    Syms27 syms;
    int dbg;
    Anim27 *an0, *an1, *an2, *an3;
    Cob27 *c0, *c1, *c2, *c3, *c4, *c5;

    gDisplay = DisplayTableGetDisplay(&gDisplayTable, *a);
    CModuleKeepStart(o, (int)a);
    func_80046B78(o);
    dbg = D_800D49EC != 0;
    if (o->m_B4) {
        o->m_BC[1] = 1;
        o->m_C4[0] = (int)&D_800C56B0;
        o->m_C4[1] = (int)&D_800C56CC;
        o->m_CC[0] = (int)&D_800C56CC;
        o->m_CC[1] = (int)&D_800C56CC;
        CardSetup((CardIcon *)&o->m_BC[1], D_800C5994, D_800C59A4);
    }
    an0 = (Anim27 *)CanimVertexInit((CanimVertex *)__builtin_new(0x4C));
    an1 = Move27((Anim27 *)__builtin_new(0x9C));
    an2 = (Anim27 *)CanimMoveCameraInit((CanimMoveCamera *)__builtin_new(0xA0));
    an3 = (Anim27 *)CanimSideInit((CanimSide *)__builtin_new(0x48));
    c0 = CobjetCtor27(__builtin_new(0x54));
    c1 = (Cob27 *)CobjetCameraMotionInit((CobjetCameraMotion *)__builtin_new(0x60));
    c2 = (Cob27 *)CobjetLightMotionInit((CobjetLightMotion *)__builtin_new(0x58));
    c3 = CobjetInterfaceInit27(__builtin_new(0x74));
    c4 = Fonts27((Cob27 *)__builtin_new(0x5C));
    c5 = EnvMap27((Cob27 *)__builtin_new(0x58));
    {
        Syms27 t;

        SYM27(t.m_e[0], D_800C59BC, 12, an0->m_vtable);
        SYM27(t.m_e[1], D_800C59C8, 10, an1->m_vtable);
        SYM27(t.m_e[2], D_800C59D4, 16, an2->m_vtable);
        SYM27(t.m_e[3], D_800C59E4, 10, an3->m_vtable);
        SYM27(t.m_e[4], D_800C59F0, 7, c0->m_vtable);
        SYM27(t.m_e[5], D_800C59F8, 19, c1->m_vtable);
        SYM27(t.m_e[6], D_800C5A0C, 18, c2->m_vtable);
        SYM27(t.m_e[7], D_800C5A20, 16, c3->m_vtable);
        SYM27(t.m_e[8], D_800C5A30, 13, c4->m_vtable);
        SYM27(t.m_e[9], D_800C5A40, 13, c5->m_vtable);
        syms = t;
    }
    DEL27(an0);
    DEL27(an1);
    DEL27(an2);
    DEL27(an3);
    DEL27(c0);
    DEL27(c1);
    DEL27(c3);
    DEL27(c4);
    DEL27(c2);
    DEL27(c5);
    CModuleMenuLoad(o, 1);
    SfxLoadMenu();
    o->m_A0 = func_80078244(__builtin_new(0x194));
    void *out[15] = {&o->m_A4,    &o->m_78,    &o->m_70,    &o->m_7C,    &o->m_80,
                     &o->m_B0,    &o->m_AC,    &D_800C9C08, &D_800C9C0C, &D_800C9BF8,
                     &D_800C9C18, &D_800C8DCC, &D_800C92C4, &o->m_9C,    &D_800C9F30};
    {
        char name[0x20];

        // The load in each arm too: through one after the if, jump threading sends the first
        // arm's jumps past it, and cross-jumping merges only the last call
        if (o->m_B4) {
            LangPrint27(name, D_800C5A50);
            o->m_A8 = (void *)SdfLoad(name, out, 15, syms.m_e, 10, 0, 0);
        } else {
            LangPrint27(name, D_800C5A68);
            o->m_A8 = (void *)SdfLoad(name, out, 15, syms.m_e, 10, 0, 0);
        }
    }
    D_800C8C0C = *(int *)o->m_9C;
    func_800A1B54();
    int b4 = o->m_B4;
    if (b4) {
        u32 i;
        Snd27 *b = (Snd27 *)__builtin_new(0x144);

        func_80086E68(b->m_120);
        b->m_13C = -1;
        D_800C9CEC = b;
        for (i = 0; i < 18; i++) {
            D_800C9CEC->m_00[i] = D_800CC030[(&D_800C5A80)[i]];
            D_800C9CEC->m_48[i] = D_800CC030[(&D_800C5AC8)[i]];
            if ((&D_800C5B10)[i] == -1) {
                D_800C9CEC->m_90[i] = 0;
            } else {
                D_800C9CEC->m_90[i] = D_800CC030[(&D_800C5B10)[i]];
            }
            if ((&D_800C5B58)[i] == -1) {
                D_800C9CEC->m_D8[i] = 0;
            } else {
                D_800C9CEC->m_D8[i] = D_800CC030[(&D_800C5B58)[i]];
            }
        }
        {
            Tex27 *t = (Tex27 *)D_800CC030[0x82];

            D_800C9CEC->m_12C = ((t->m_06 << 6) & 0x3FF) + t->m_00;
            D_800C9CEC->m_130 = ((t->m_06 << 4) & 0x100) + t->m_01;
            t = (Tex27 *)D_800CC030[0x83];
            D_800C9CEC->m_134 = ((t->m_06 << 6) & 0x3FF) + t->m_00;
            D_800C9CEC->m_138 = ((t->m_06 << 4) & 0x100) + t->m_01;
            func_80086F20(D_800C9CEC->m_120, 0x2400);
        }
        func_80099F88(D_800C8DCC);
        gMenuData[0].m_04 = D_800C9C08;
        gMenuData[1].m_04 = D_800C9C0C;
        gMenuData[2].m_04 = D_800C9CEC;
        gMenuData[3].m_04 = D_800C9BF8;
        gMenuData[4].m_04 = D_800C9C18;
        gMenuData[5].m_04 = D_800C8DCC;
        gMenuData[6].m_04 = D_800C92C4;
        gMenuData[7].m_04 = D_800C92C4;
        gMenuData[8].m_04 = D_800C92C4;
        gMenuData[9].m_04 = D_800C9BF8;
        gMenuData[10].m_04 = D_800C9CEC;
        gMenuData[11].m_04 = D_800C9CEC;
        gMenuData[12].m_04 = D_800C9CEC;
        gMenuData[13].m_04 = D_800C9CEC;
        gMenuData[14].m_04 = D_800C9CEC;
    }
    MenuBindingsInit();
    SceneInit(o->m_A4, o->m_60, gMenuBindings, &gGameSettings, 0x154, 1);
    Sub27 *q = &((Mod27 *)o->m_A4->m_varBuf)->m_08;
    Words27 t = D_800C5BA0;
    {
        int *pt = (int *)&t;
        int k;

        k = D_800C6710->m_04[gGameTrack].m_18 - 1;
        q->m_0C = -1;
        if ((u32)k < 3) {
            q->m_0C = *(int *)((char *)pt + (k << 2));
        }
    }
    SceneBindScript(o->m_A4);
    gCobjetAnims = o->m_70;
    D_800C4938 = o->m_74;
    gModels = o->m_78;
    D_800CBE90 = o->m_7C;
    D_800CBE94 = o->m_80;
    CModuleMenuLoad(o, 2);
    D_800C8C0C = *(int *)o->m_9C;
    func_80046C40(o);
    o->m_A4->m_sounds = new int[21];
    o->m_A4->m_sounds[1] = 1;
    o->m_A4->m_sounds[2] = 0;
    o->m_A4->m_sounds[3] = 2;
    o->m_A4->m_sounds[4] = 3;
    o->m_A4->m_sounds[5] = 4;
    o->m_A4->m_sounds[6] = 5;
    o->m_A4->m_sounds[7] = 6;
    o->m_A4->m_sounds[8] = 7;
    o->m_A4->m_sounds[9] = 8;
    o->m_A4->m_sounds[10] = 9;
    o->m_A4->m_sounds[11] = 11;
    o->m_A4->m_sounds[12] = -1;
    o->m_A4->m_sounds[13] = -1;
    o->m_A4->m_sounds[14] = -1;
    o->m_A4->m_sounds[15] = -1;
    o->m_A4->m_sounds[16] = -1;
    o->m_A4->m_sounds[17] = -1;
    o->m_A4->m_sounds[18] = -1;
    o->m_A4->m_sounds[19] = -1;
    o->m_A4->m_sounds[20] = -1;
    o->m_A4->m_eventSounds = new int[9];
    o->m_A4->m_eventSounds[0] = 7;
    o->m_A4->m_eventSounds[1] = 4;
    o->m_A4->m_eventSounds[2] = 3;
    o->m_A4->m_eventSounds[3] = 1;
    o->m_A4->m_eventSounds[4] = -1;
    o->m_A4->m_eventSounds[5] = -1;
    o->m_A4->m_eventSounds[6] = -1;
    o->m_A4->m_eventSounds[7] = -1;
    o->m_A4->m_eventSounds[8] = -1;
    SoundSettingsApply((SoundSettings *)&gGameSound);
    gCardSlotsPtr = __builtin_new(0x46CC);
    func_800AFB98(2);
    if (dbg) {
        if (D_800D49EC == 10) {
            goto end;
        }
        SceneBegin(o->m_A4, &gGameSettings, 0x154, o->m_B4);
        if (o->m_B4) {
            func_800A6788(11, 1);
        }
        goto done;
    } else {
        Words27 u = D_800C5BAC;
        int *pu;
        int i, j;
        // The track loop's counter in $a1 and the entries' offset in $a2, as the original's
        // (pinned; the offset stepped by hand, added in the original's operand order)
        register int k asm("$5");

        for (i = 0; i < 48; i++) {
            ((Name27 *)&gGameSetups)[i] = ((Rec27 *)o->m_AC)[i].m_name;
        }
        for (j = 0, pu = (int *)&u; j < 16; j++) {
            Name27 *dst;
            int off;

            k = 0;
            dst = &((Name27(*)[16]) & gGameTrackSetups)[0][j];
            off = 0;
            for (; k < 11; k++) {
                int m = ((Ent27 *)(off + (u32)D_800C6710->m_04))->m_18 - 1;

                off += sizeof(Ent27);

                *dst = ((Rec27 *)o->m_AC)[*(int *)((char *)pu + (m << 2)) * 16 + j].m_name;
                dst += 16;
            }
        }
        *(Big27 *)&gGameRecords = *D_800C9EDC;
    }
end:
    if (o->m_B4) {
        func_800A6788(0x13, 0);
    }
done:
    return 1;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_27", CModuleMenuStart);
#endif

int CModuleMenuDisplayOn(CModuleMenu *o) {
    Display *p = DisplayTableGetDisplay(&gDisplayTable, o->m_display);
    int r = VCALL1(o, 20, 1);

    if (r) {
        ((Screen *)VCALLD1(p, 14, o->m_A4->m_screen))->m_camera = (Camera *)o->m_A0;
    }
    return r;
}

int CModuleMenuDisplayOff(CModuleMenu *o) {
    int v = VCALL(o, 21);
    int r = 0;

    if (v) {
        r = CModuleDisplayOff(o) != 0;
    }
    return r;
}

/* The race over: what it made freed, the settings kept. */
void CModuleMenuDestroy(CModuleMenu *o) {
    Snd27 *b;
    Scene *a;

    func_800A67E8(0);
    SfxUnloadMenu();
    if ((b = D_800C9CEC)) {
        func_80086EC0(b->m_120);
        func_80086E7C(b->m_120, 2);
        __builtin_delete(b);
        D_800C9CEC = 0;
    }
    func_800AFC0C(o->m_60, o);
    if (D_800C5868) {
        __builtin_vec_delete(D_800C5868);
        D_800C5868 = 0;
    }
    if (gCardSlotsPtr) {
        __builtin_delete(gCardSlotsPtr);
        gCardSlotsPtr = 0;
    }
    if (o->m_A0) {
        __builtin_delete(o->m_A0);
        o->m_A0 = 0;
    }
    if (gFontTable) {
        KeyTableDelete(gFontTable, 3);
        gFontTable = 0;
    }
    if ((a = o->m_A4)) {
        if (a->m_sounds) {
            __builtin_vec_delete(a->m_sounds);
            o->m_A4->m_sounds = 0;
        }
        if (o->m_A4->m_eventSounds) {
            __builtin_vec_delete(o->m_A4->m_eventSounds);
            o->m_A4->m_eventSounds = 0;
        }
    }
    if (o->m_A8) {
        free(o->m_A8);
        o->m_A8 = 0;
    }
    o->m_78 = 0;
    o->m_70 = 0;
    o->m_7C = 0;
    o->m_80 = 0;
    o->m_A4 = 0;
    D_800D5FCC[0] = 1;
    if (o->m_B4) {
        D_800D5FCC[1] = 1;
    }
    if (!o->m_B8) {
        func_8004BA04(o->m_B4 == 0);
    }
    MenuBindingsFree();
    VCALLD(gDisplay, 13);
    VrmFree();
    gCobjetAnims = o->m_70;
    D_800C4938 = o->m_74;
    gModels = o->m_78;
    D_800CBE90 = o->m_7C;
    D_800CBE94 = o->m_80;
    if (o->m_B8) {
        printf(D_800C5BB8);
        DxrRun(D_800C5BC8);
        func_8004BA04(1);
        o->m_B8 = 0;
    }
}

int CModuleMenuDraw(CModuleMenu *o) {
    CModuleKeepDraw(o);
    SceneDraw(o->m_A4, o->m_display);
    return 1;
}

// The game menu's step by the stage's state: 4 sets up the keys, 7 starts the next demo from two tables by D_800D5F64 (clamped to 0-2), 6 quits to the module the flags at 0xB4 and 0xBC pick. func_8004AC78 and func_8004B480 are declared int (chunk_29 has the latter so; the global load after the call takes the original's $v1). D_800C57F8 is declared 8 bytes long (-G8 small data to cc1: its address one la) and D_800C57EC is the header's array (split).
extern int D_800C57F8s[2] __asm__("D_800C57F8");
int CModuleMenuFrame(CModuleMenu *o) {
    int s;

    CModuleKeepFrame(o);
    SceneFrame(o->m_A4);
    {
        Scene *a = o->m_A4;

        a->m_04 = o->m_64;
        s = a->m_state;
    }
    switch (s) {
    case 4:
        func_800AFC0C(o->m_60, o);
        SceneKeysInit(o->m_A4);
        o->m_A4->m_state = 3;
        break;
    case 7: {
        CModuleMenuQuit(o);
        D_800D49EC = 10;
        {
            int v = D_800D5F64;
            int r;

            if (v >= 0) {
                r = 2;
                if (v < 3) {
                    r = v;
                }
            } else {
                r = 0;
            }
            D_800D5F64 = r;
            {
                int k;

                // Two nested do { } while (0)s weigh the scaled index's set by two loop levels: with 7 references it outranks D_800C57F8's la in local alloc and keeps $v1, while the shift written first stays above D_800C57EC's lui/addiu in both schedulers.
                do {
                    do {
                        k = r << 2;
                    } while (0);
                } while (0);
                int c = *(int *)(k + (char *)D_800C57EC);
                int b = *(int *)(k + (char *)D_800C57F8s);

                D_800D5F68 = b;
                func_8004AC78(c);
            }
        }
        if (++D_800D5F64 >= 3) {
            D_800D5F64 = 0;
        }
        break;
    }
    case 6:
        if (o->m_B4) {
            if (o->m_BC[0]) {
                if (o->m_A4->m_layer.m_58h[1] >= o->m_A4->m_layer.m_54) {
                    VCALLD1(gDisplay, 4, 0);
                    CModuleMenuQuit(o);
                    o->m_B8 = 1;
                    o->m_BC[0] = 0;
                    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 2, -1, 2, 0x11, 2, &D_800CB2C0,
                                     7);
                    D_800D49EC = s;
                }
            } else {
                CModuleMenuQuit(o);
                if ((u32)(D_800D49EC - 4) < 2) {
                    if (D_800D49EC == 4) {
                        D_800D5F50 = D_800D496C;
                        D_800D5F54 = D_800D4970;
                    }
                    func_8004B480();
                } else {
                    func_8004AEDC();
                }
            }
        } else if (((Stage27c *)o->m_A4->m_varBuf)->m_1C) {
            CModuleMenuQuit(o);
            D_800D5FC8 = gGameFlagIndex;
            func_8004B480();
        } else {
            CModuleMenuQuit(o);
            ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 2, -1, 2, 0x11, 2, &D_800CB2C0, 7);
        }
        break;
    }
    if (o->m_display != -1) {
        DisplayTableGet(&gDisplayTable, o->m_display)->m_14 |= 1;
    }
    return 1;
}

void CModuleMenuQuit(CModuleMenu *o) {
    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 0, -1, 1, o);
    if (o->m_A4) {
        SceneFree(o->m_A4, 1, 1);
    }
}

int CModuleMenuAttach(CModuleMenu *o) {
    int r = 0;
    Display *p = DisplayTableGetDisplay(&gDisplayTable, o->m_display);

    if (p) {
        r = CModuleKeepSetLayout(o, 1, 1);
        if (r) {
            func_80087900((struct Set27 *)o->m_78, 0x3C, 0x3C);
            if (p->m_08 == 6) {
                int v;
                int a;

                p->m_180 = 1;
                *(int *)p->m_bg = 0; // the colour and m_16F
                p->m_x = ((Stage27b *)o->m_A4->m_shared)->m_FC;
                p->m_y = ((Stage27b *)o->m_A4->m_shared)->m_100;
                DisplayApplySettings(p);
                p->m_hook = SceneDisp;
                p->m_hookArg = o->m_A4;
                p->m_17C = 0;
                r = 1;
                v = func_800B5A1C();
                a = v - 0x8000;
                printf(D_800C5BDC, v);
                VCALLD1(p, 12, (a / 2) & ~3);
            }
        }
    }
    if (!r) {
        VCALL(o, 21);
    }
    return r;
}

void CModuleMenuDetach(CModuleMenu *o) {
    Display *p = DisplayTableGetDisplay(&gDisplayTable, o->m_display);

    if (p->m_08 == 6) {
        p->m_hook = 0;
        p->m_17C = 1;
        p->m_180 = 0;
        DisplayApplySettings(p);
    }
    CModuleKeepDetach(o);
}

void func_800489E4(Obj27b *o, int f) {
    CobjetDtor27(o, f);
}

void func_80048A04(Obj27b *o, int f) {
    o->m_50 = D_800C5CC8;
    CobjetDtor27(o, f);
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
