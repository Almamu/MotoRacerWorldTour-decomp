#include "common.h"
#include "langimg/font.h"
#include "langimg/mr3.h"
#include "langimg/scene.h"
#include "langimg/menu.h"
#include "langimg/menupages.h"
#include "langimg/module.h"
#include "langimg/display.h"
#include "langimg/screen.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/rumble.h"
#include "langimg/gamestate.h"
#include "stdarg.h"
#include "langimg/loading.h"
#include "langimg/music.h"
#include "langimg/bikesound.h"

/* The game menu's module: CModuleGameMenu, its entries' texts, the results
 * pages, and CModuleKeep, its base. One file of the original (docs/data_map.md):
 * its strings in one run, shared between the three parts, then the vtables.
 * These were chunk_23's tail (from GameMenuOptionKey), chunk_24 and
 * chunk_25 (docs/matching/issue-24-langimg-chunk23.md,
 * issue-25-langimg-chunk24.md, issue-26-langimg-chunk25.md); the three
 * declared the entry functions with their own structs (NamedEntry, Entry24,
 * Entry25; Holder for ScenePage), one struct now. */

extern "C" {
// The file's short strings (8 bytes or less) declared unsized before their definitions: the
// compiler then takes them as not small data (-G8), its code addressing them with lui/addiu
extern char gGameMenuEndMenuName[], gGameMenuNameFormat[], gGameMenuValueFormat[],
    gGameMenuBtnameName[], gGameMenuIntFormat[], gGameMenuIntStrFormat[];
extern char gGameMenuNameParenFormat[], gGameMenuTwoStrFormat[], gGameMenuParenFormat[];

#define VCALL(o, i) ((o)->m_vtable[i].m_func((char *)(o) + (o)->m_vtable[i].m_delta))
#define VCALL1(o, i, a) \
    (((int (*)(void *, int))(o)->m_vtable[i].m_func)((char *)(o) + (o)->m_vtable[i].m_delta, a))
// The same, for a method whose result isn't used (declared void: its function pointer and vtable take the other
// registers, CModuleGameMenuFrame)
#define VCALL1V(o, i, a) \
    (((void (*)(void *, int))(o)->m_vtable[i].m_func)((char *)(o) + (o)->m_vtable[i].m_delta, a))

// The file's data and .sbss (defined below under names of their own), as its code reads them
extern char gGameMenuTextBuf[]; // a text buffer of 64
extern char gGameMenuTextBuf_la __asm__("gGameMenuTextBuf");
extern char gGameMenuTextBufLast; // its last byte
extern int D_800CABB8;
extern int D_800C54B8[]; // unsized, so its address is split as the original
extern int D_800C5064[]; // two strings read as words (memcpy'd)
extern int D_800C5078[];
}

void GameMenuOptionKey(SceneEvent *ev, int a, SceneEvent *b) {
    Scene *s = b->m_scene;
    int i;

    if (!ev->m_00) {
        int *q = (int *)(s->m_varBuf + 8);
        char **names;

        if (s->m_state == 1 || s->m_state == 4) {
            names = (char **)s->m_prev;
        } else {
            names = (char **)s->m_page;
        }
        if (stricmp(*names, "Option")) {
            for (i = 0; i < 2; i++) {
                SceneSetKey(s, 12, i, 0);
            }
            q[3] = 1;
            s->m_flags |= 4;
        }
    }
}

void GameMenuClearKeys(CModuleGameMenu *o, int a) {
    int i;

    o->m_160 = 1;
    o->m_164 = a;
    for (i = 0; i < o->m_16C; i++) {
        SceneSetKey(o->m_A0, 12, i, 0);
    }
}

/* An entry's text from a format and its arguments, cut to its room. The buffer through a
 * small alias, for its one la; the empty room's test as an if/else around the first strncpy
 * (its length then tested in $v0 and copied to $a2 for the call the branches share). */
MenuEntry *GameMenuEntryFormatV(CModuleGameMenu *o, ScenePage *h, MenuEntry *e, const char *fmt,
                                char *ap) {

    if (e) {
        EntryData *d = e->m_10;
        char *buf;

        if (d->m_00 & 0x40000) {
            return e;
        }
        buf = &gGameMenuTextBuf_la;
        gGameMenuTextBufLast = 0;
        buf[d->m_len] = 0;
        StrFormatV(buf, fmt, ap);
        if (d->m_len < strlen(buf)) {
            if (d->m_len != 0) {
                strncpy(d->m_text,
                        "XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX",
                        d->m_len + 1);
            } else {
                return e;
            }
        } else {
            strncpy(d->m_text, buf, d->m_len + 1);
        }
        d->m_text[d->m_len] = 0;
    }
    return e;
}

MenuEntry *GameMenuSetTextNamed(CModuleGameMenu *o, ScenePage *h, const char *name, const char *fmt,
                                ...) {
    char *ap = (char *)&fmt + sizeof(fmt);
    MenuEntry *e = (MenuEntry *)CobjetListFind(h->m_objects, name, strlen(name));

    GameMenuEntryFormatV(o, h, e, fmt, ap);
    return e;
}

/* GameMenuEntryFormatV with the rest of the arguments as a list; returns the entry. */
MenuEntry *GameMenuSetText(CModuleGameMenu *o, ScenePage *d, MenuEntry *e, const char *fmt, ...) {
    char *ap = (char *)&fmt + sizeof(fmt);

    GameMenuEntryFormatV(o, d, e, fmt, ap);
    return e;
}

MenuEntry *GameMenuSetMr3Text(CModuleGameMenu *o, ScenePage *h, MenuEntry *e, int x) {
    EntryData *d = e->m_10;

    if (d->m_00 & 0x40000) {
        d->m_08 = o->m_mr3->m_37C[x];
    } else {
        e = GameMenuSetText(o, h, e, Mr3Text(o->m_mr3, x));
    }
    return e;
}

void GameMenuSetMr3TextNamed(CModuleGameMenu *o, ScenePage *h, const char *name, int x) {
    MenuEntry *e = (MenuEntry *)CobjetListFind(h->m_objects, name, strlen(name));

    if (e) {
        GameMenuSetMr3Text(o, h, e, x);
    }
}

MenuEntry *GameMenuSetListText(CModuleGameMenu *o, ScenePage *h, const char *name, unsigned int k) {
    MenuEntry *e = (MenuEntry *)CobjetListFind(h->m_objects, name, strlen(name));

    e->m_04f.m_flags &= ~2;
    if (k < 8 && gTeamNames[k].m_name) {
        GameMenuSetText(o, h, e, gTeamNames[k].m_name);
        e->m_04f.m_flags |= 2;
    }
    return e;
}

void GameMenuShowEntry(CModuleGameMenu *o, ScenePage *h, const char *name) {
    ((MenuEntry *)CobjetListFind(h->m_objects, name, strlen(name)))->m_04f.m_flags |= 2;
}

void GameMenuHideEntry(CModuleGameMenu *o, ScenePage *h, const char *name) {
    ((MenuEntry *)CobjetListFind(h->m_objects, name, strlen(name)))->m_04f.m_flags &= ~2;
}

// The subclass's constructor (its vtable gCModuleGameMenuVtable). m_168's store is written after the
// others: the scheduler puts it back with the -1s, and the -1 then takes $a1 as the original's.
CModuleGameMenu *CModuleGameMenuInit(CModuleGameMenu *o) {
    CModuleKeepInit(o);
    o->m_vtable = gCModuleGameMenuVtable;
    GameMenuKeysInit(&o->m_keys);
    o->m_life = -1;
    o->m_display = -1;
    o->m_150 = -1;
    o->m_A0 = 0;
    o->m_kind = 0x12;
    o->m_60 = (void *)D_800C54B8;
    o->m_140 = 0;
    o->m_15C = 0;
    o->m_148 = 0;
    o->m_141 = 0;
    o->m_13C = 0;
    o->m_170 = 0;
    o->m_160 = 0;
    o->m_164 = 0;
    o->m_168 = -1;
    o->m_16C = 0;
    o->m_f.m_b7 = 1;
    CModuleSetName(o, "CModuleGameMenu");
    return o;
}

/* A subclass's destructor (its vtable gCModuleGameMenuVtable). */
void CModuleGameMenuDelete(CModuleGameMenu *o, int flags) {
    o->m_vtable = gCModuleGameMenuVtable;
    CModuleDelete(o, flags);
}

void GameMenuSetupScene(CModuleGameMenu *o) {
    o->m_A0->m_images[0] = 0;
    o->m_A0->m_images[1] = gVrmTable[58];
    o->m_A0->m_images[2] = gVrmTable[59];
    o->m_A0->m_images[3] = gVrmTable[60];
    o->m_A0->m_images[4] = gVrmTable[61];
    o->m_A0->m_images[5] = gVrmTable[62];
    o->m_A0->m_images[6] = gVrmTable[63];
    o->m_A0->m_images[7] = gVrmTable[64];
    o->m_A0->m_images[8] = gVrmTable[65];
    o->m_A0->m_images[9] = gVrmTable[66];
    o->m_A0->m_C0 = &gGameSettingsSmall;
    o->m_A0->m_BC = (int)gVrmTable[16];
    o->m_A0->m_font = gVrmTable[19];
    o->m_A0->m_okX = 0x5A;
    o->m_A0->m_backX = 0x109;
    o->m_A0->m_nextX = 0x19A;
    o->m_A0->m_buttonY = 0xDF;
}

int CModuleGameMenuCreate(CModuleGameMenu *o) {
    CModuleKeepCreate(o);
    o->m_camera = CameraInit((Camera *)__builtin_new(0x194));
    return 1;
}

/* The stage set up: virtual call 25, its numbers and sounds, its two
 * tables (21 and 9 entries). */
int CModuleGameMenuStart(CModuleGameMenu *o, int a) {
    u8 *p = o->m_A0->m_varBuf;
    int r;

    CModuleKeepStartI(o, a);
    r = VCALL1(o, 25, a);
    GameMenuLoadFonts(o);
    GameMenuSetupScene(o);
    o->m_mr3 = 0;
    o->m_A4 = 0;
    o->m_keys.m_owner = o;
    *(SoundSettings *)(p + 0x40) = *(SoundSettings *)&gGameSoundSmall;
    o->m_A0->m_layer.m_04 = 9;
    o->m_A0->m_sounds = new int[21];
    o->m_A0->m_sounds[1] = 0;
    o->m_A0->m_sounds[2] = 1;
    o->m_A0->m_sounds[3] = 2;
    o->m_A0->m_sounds[4] = 3;
    o->m_A0->m_sounds[5] = 4;
    o->m_A0->m_sounds[6] = 5;
    o->m_A0->m_sounds[7] = 6;
    o->m_A0->m_sounds[8] = 7;
    o->m_A0->m_sounds[9] = 8;
    o->m_A0->m_sounds[10] = 9;
    o->m_A0->m_sounds[11] = -1;
    o->m_A0->m_sounds[12] = -1;
    o->m_A0->m_sounds[13] = -1;
    o->m_A0->m_sounds[14] = -1;
    o->m_A0->m_sounds[15] = -1;
    o->m_A0->m_sounds[16] = -1;
    o->m_A0->m_sounds[17] = -1;
    o->m_A0->m_sounds[18] = -1;
    o->m_A0->m_sounds[19] = -1;
    o->m_A0->m_sounds[20] = -1;
    o->m_A0->m_eventSounds = new int[9];
    o->m_A0->m_eventSounds[0] = 7;
    o->m_A0->m_eventSounds[1] = -1;
    o->m_A0->m_eventSounds[2] = 3;
    o->m_A0->m_eventSounds[3] = 1;
    o->m_A0->m_eventSounds[4] = 9;
    o->m_A0->m_eventSounds[5] = -1;
    o->m_A0->m_eventSounds[6] = 0;
    o->m_A0->m_eventSounds[7] = 7;
    o->m_A0->m_eventSounds[8] = -1;
    return r;
}

int CModuleGameMenuInitScene(CModuleGameMenu *o, int *a) {
    DisplayTableGetDisplay(&gDisplayTable, *a);
    o->m_A0->m_screen = 9;
    OptionBindingsInit();
    o->m_14C = gGameSettingsSmall;
    SceneInit(o->m_A0, (SceneKeys *)o->m_60, gOptionBindings, &o->m_14C, 4, 1);
    SceneBegin(o->m_A0, &o->m_14C, 4, 1);
    SceneBindScript(o->m_A0);
    gCobjetAnims = o->m_anims;
    D_800C4938 = o->m_74;
    gModels = o->m_models;
    D_800CBE90 = o->m_7C;
    D_800CBE94 = o->m_80;
    return 1;
}

void GameMenuLoadFonts(CModuleGameMenu *o) {
    int v;

    FontSetKerning((Font *)gVrmTable[17], (u16)NameListFind((NameList *)gKernTables, "CENTURGI"),
                   0x15E);
    v = (u16)NameListFind((NameList *)gKernTables, "CENTURYG");
    FontSetKerning((Font *)gVrmTable[18], v, 1000);
    FontSetKerning((Font *)gVrmTable[19], v, 1000);
    gFontTable = KeyTableInit((KeyTable *)__builtin_new(0xC));
    KeyTableAlloc(gFontTable, 5);
    KeyTableAdd(gFontTable, (int)gVrmTable[17], 0);
    KeyTableAdd(gFontTable, (int)gVrmTable[18], 0);
    KeyTableAdd(gFontTable, (int)gVrmTable[19], 0);
    KeyTableAdd(gFontTable, (int)gVrmTable[16], 0);
    KeyTableAdd(gFontTable, (int)gVrmTable[20], 0);
    SceneSetupEnd(o->m_A0);
    GameMenuSetupScene(o);
}

int CModuleGameMenuDisplayOn(CModuleGameMenu *o) {
    int r = VCALL1(o, 20, 1);
    Display *p = DisplayTableGetDisplay(&gDisplayTable, o->m_display);

    if (p) {
        ((Screen *)((int (*)(void *, int))p->m_vt[14].m_func)((char *)p + p->m_vt[14].m_delta,
                                                              ((int *)o->m_A0)[2]))
            ->m_camera = (Camera *)o->m_camera;
    }
    return r;
}

int CModuleGameMenuDisplayOff(CModuleGameMenu *o) {
    int v = VCALL(o, 21);
    int r = 0;

    if (v) {
        r = CModuleDisplayOff(o) != 0;
    }
    return r;
}

void CModuleGameMenuDestroy(CModuleGameMenu *o) {
    Scene *a;

    if (o->m_camera) {
        __builtin_delete(o->m_camera);
        o->m_camera = 0;
    }
    if ((a = o->m_A0)) {
        if (a->m_sounds) {
            __builtin_vec_delete(a->m_sounds);
            o->m_A0->m_sounds = 0;
        }
        if (o->m_A0->m_eventSounds) {
            __builtin_vec_delete(o->m_A0->m_eventSounds);
            o->m_A0->m_eventSounds = 0;
        }
    }
}

void CModuleGameMenuStop(CModuleGameMenu *o) {
    InputReleaseAll(o->m_60, o);
    OptionBindingsFree();
    GameMenuFreeScene(o);
    if (gFontTable) {
        KeyTableDelete(gFontTable, 3);
        gFontTable = 0;
    }
}

void GameMenuFreeScene(CModuleGameMenu *o) {
    if (D_800D49EC == 10) {
        SceneFree(o->m_A0, 1, 0);
    }
}

int CModuleGameMenuDraw(CModuleGameMenu *o) {
    CModuleKeepDraw(o);
    if (o->m_15C) {
        SceneDraw(o->m_A0, o->m_display);
    }
    return 1;
}

static inline int Bit23(int n) {
    return 1 << n;
}

// The scene back to mode 0 and its flags 0 to 3 off
static inline void Reset23(void *p) {
    Scene *t = (Scene *)p;

    t->m_state = 0;
    t->m_prev = 0;
    t->m_flags = t->m_flags & ~Bit23(0) & ~Bit23(1) & ~Bit23(2) & ~Bit23(3);
}

char gGameMenuEndMenuName[] = "EndMenu";
char gGameMenuScoreResultsName[] = "SCORE_RESULTS";

/* The menu's frame: by the scene's mode, the key's record started (mode 0) or the keys read
 * (mode 6: back, a choice, the options), then the scene's flag 0x40 from the state. */
int CModuleGameMenuFrame(CModuleGameMenu *o) {
    GameMenuVars *k;
    char **v;
    char **names;
    int mode;
    int reset;
    int done;
    int quit;
    int on;
    int one;

    CModuleKeepFrame(o);
    k = (GameMenuVars *)(o->m_A0->m_varBuf + 8);
    SceneFrame(o->m_A0);
    {
        Scene *a = (Scene *)o->m_A0;

        a->m_04 = o->m_64;
        mode = a->m_state;
    }
    {
        // read before the store to m_15C, which ends its value's life for global CSE (read after it, the pointer is
        // kept from here to the end and every register after it changes)
        Scene *b = (Scene *)o->m_A0;

        o->m_15C = 1;
        reset = 0;
        if (b->m_state == 1 || b->m_state == 4) {
            v = (char **)b->m_prev;
        } else {
            v = (char **)b->m_page;
        }
    }
    names = v;
    done = 0;
    on = 1;
    one = 1;
    switch (mode) {
    case 0: {
        GameMenuKeys *l;

        if (o->m_13C == 1) {
            SfxStopRace();
        }
        if (o->m_13C == 3) {
            GameMenuKey *c = GameMenuKeysCurrent(&o->m_keys);

            if (c && (c->m_10 & ~0xFFF) == 0x4000) {
                SfxStopRace();
            }
        }
        l = &o->m_keys;
        if ((u32)(o->m_13C - 2) < 2) {
            VCALL1V(o, 23, 1);
        }
        GameMenuKeysFindCurrent(l);
        if (o->m_keys.m_found != -1) {
            GameMenuKey *r = &o->m_keys.m_keys[o->m_keys.m_found];

            SceneClearHistory(o->m_A0);
            SceneSetPage(o->m_A0, (ScenePage *)r->m_page, 0);
            reset = 1;
            Reset23(o->m_A0);
            r->m_timeLeft = r->m_04;
            if (r->m_10 & 0xC00) {
                SfxStopRace();
            }
            if (r->m_10 & 3) {
                if (r->m_sound == -1) {
                    MusicStop(0);
                } else {
                    MusicPlay(r->m_sound, 1);
                }
            }
            o->m_keys.m_found = -1;
            o->m_13C = 3;
        } else if (o->m_13C == 3) {
            GameMenuKey *c = GameMenuKeysCurrent(l);

            if (c && !o->m_mr3->m_35C) {
                int f = c->m_10;
                int end = 0;

                if ((f & 0xC0) && c->m_timeLeft >= 0) {
                    c->m_timeLeft -= gTimerElapsed;
                    end = c->m_timeLeft < 0;
                }
                if ((f & 0x30) && MusicEnded()) {
                    end = 1;
                }
                if (end && !GameMenuKeysFindNext(l)) {
                    SceneOpenPage(o->m_A0, gGameMenuEndMenuName, 0);
                }
            }
        }
        if (o->m_168 == 0) {
            int i;

            for (i = 0; i < o->m_16C; i++) {
                SceneSetKey(o->m_A0, 12, i, (SceneKeyFn)GameMenuOptionKey);
            }
            o->m_16C = 0;
            o->m_168 = -1;
        } else if (o->m_168 != -1) {
            o->m_168--;
        }
        break;
    }
    case 4:
        InputReleaseAll(o->m_60, o);
        SceneKeysInit(o->m_A0);
        o->m_A0->m_state = 3;
        if (o->m_160) {
            o->m_168 = 10;
        }
        o->m_16C = o->m_164;
        break;
    case 6: {
        int &k34 = k->m_34;
        int &k00 = k->m_00;
        int &k30 = k->m_30;
        int &k04 = k->m_04;
        int &k08 = k->m_08;
        int &k0C = k->m_0C;
        int &k10 = k->m_10;
        int &k14 = k->m_14;
        int &k18 = k->m_18;
        int &k1C = k->m_1C;
        int &k20 = k->m_20;
        int &k24 = k->m_24;
        int &k28 = k->m_28;
        int &k2C = k->m_2C;

        quit = 0;
        D_800CABB8 = k24;
        if (o->m_13C == 3) {
            reset = 1;
            o->m_keys.m_04 = -1;
            if (GameMenuKeysFindNext(&o->m_keys)) {
                Reset23(o->m_A0);
            } else {
                done = 1;
            }
        } else if (o->m_13C == 2) {
            done = 1;
            on = 0;
        } else if (k2C) {
            SceneSetPage(o->m_A0, (ScenePage *)o->m_A4, 0);
        } else if (!k34) {
            if (k00) {
                o->m_mr3->m_304 = 0;
                done = 1;
                o->m_mr3->m_2F4 = one;
            } else if (k08) {
                D_800D5F60++;
                o->m_mr3->m_304 = 0;
                done = 1;
                o->m_mr3->m_2F4 = one;
            } else if (k18) {
                o->m_mr3->m_304 = one;
                o->m_mr3->m_2F4 = one;
                done = 1;
                o->m_A4 = (int)o->m_A0->m_page;
            } else if (!k04) {
                if (k0C || o->m_140) {
                    done = 1;
                    o->m_140 = 0;
                    o->m_170 = 10;
                    o->m_160 = 0;
                } else if (k30) {
                    quit = 1;
                    D_800D49EC = 4;
                } else if (k10) {
                    quit = 1;
                } else if (k14) {
                    D_800D5EC4 = 0;
                    if (o->m_mr3->m_race->m_00 & 0xA8) {
                        D_800D49EC = 6;
                    }
                    quit = 1;
                }
            }
        }
        if (k1C) {
            quit = 1;
        }
        if (quit) {
            SceneFree(o->m_A0, 1, 0);
            Mr3EndRace(o->m_mr3);
        } else {
            if (o->m_mr3->m_2F4) {
                Mr3ScriptStop(o->m_mr3->m_script, o->m_mr3);
            }
            if (done) {
                if (on) {
                    SfxRestartRace();
                }
                VCALL1V(o->m_mr3, 22, 1);
                Reset23(o->m_A0);
                VCALL1V(o, 22, 0);
                VCALL1V(o, 23, 0);
                if (one) {
                    VCALL1V(o->m_mr3, 24, 1);
                    VCALL1V(o, 24, 0);
                }
                o->m_15C = 0;
            }
        }
        o->m_A0->m_state = 0;
        o->m_A0->m_prev = 0;
        SceneClearHistory(o->m_A0);
        o->m_13C = 0;
        SceneSetKey(o->m_A0, 0, 0, 0);
        SceneSetKey(o->m_A0, 0, 1, 0);
        k34 = 0;
        k00 = 0;
        k30 = 0;
        k04 = 0;
        k08 = 0;
        k0C = 0;
        k10 = 0;
        k14 = 0;
        k18 = 0;
        k1C = 0;
        k20 = 0;
        k24 = 0;
        k28 = 0;
        k2C = 0;
        break;
    }
    }
    {
        int b = 0;
        Scene *s = (Scene *)o->m_A0;

        if (o->m_13C == 1 || o->m_13C == 3) {
            b = 1;
        }
        s->m_flags = (s->m_flags & ~0x40) | (b << 6);
    }
    if (o->m_13C == 3) {
        GameMenuKey *c = GameMenuKeysCurrent(&o->m_keys);

        if (c && (c->m_10 & ~0xFFF) == 0x1000) {
            o->m_A0->m_flags &= ~0x40;
        }
    }
    if (reset && names && !strncmp(*v, gGameMenuScoreResultsName, 13)) {
        Mr3HidePlaces(o->m_mr3);
    }
    if (o->m_display != -1) {
        DisplayTableGet(&gDisplayTable, o->m_display)->m_14 |= 1;
    }
    return 1;
}

/* Was chunk_24: the results pages (docs/matching/issue-25-langimg-chunk24.md). */

extern "C" {
// gGameState's m_seats (gamestate.h: its users declare it)
extern Seat gGameSeats[];
}

int CModuleGameMenuAttach(void) {
    return 1;
}

int CModuleGameMenuDetach(void) {
    return 1;
}

char gGameMenuScoreTop5Name[] = "Score_Top5";
char gGameMenuNbItem[] = "f_nb (1)";
char gGameMenuNumberItemFormat[] = "f_%d (1)";
char gGameMenuNameItemFormat[] = "f_name%d (1)";
char gGameMenuNameFormat[] = "name%d";
char gGameMenuScoreItemFormat[] = "f_score%d (1)";
char gGameMenuTimeFormat[] = "%2d:%02d:%02d";
char gGameMenuNoTimeText[] = "--:--:--";
char gGameMenuValueFormat[] = "%5d";
char D_800C5064_def[] asm("D_800C5064") = "f_btname";
char gGameMenuBtnameName[] = "btname";
char D_800C5078_def[] asm("D_800C5078") = "f_btime";
char gGameMenuPheukItem[] = "f_pheuk (1)";

// The results screen: each line's place, name, flag and time, then the best lap's.
void GameMenuShowResults(CModuleGameMenu *o, Race *r) {
    char buf[16];
    int mn, sec, cs;
    Scene *s;
    VtEntry *v;
    RecordTable *res;
    int f;

    SfxStopRace();
    gRumbleOn = 0;
    o->m_13C = 3;
    if (GameMenuKeysFindFrom(&o->m_keys, 0)) {
        s = o->m_A0;
        o->m_13C = 3;
        s->m_state = 0;
        s->m_prev = 0;
        f = s->m_flags;
        f &= ~1;
        f &= ~2;
        f &= ~4;
        f &= ~8;
        s->m_flags = f;
        v = &o->m_vtable[24];
        ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 1);
        v = &o->m_vtable[22];
        ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 1);
        res = r->m_record;
        if (res) {
            ScenePage *d = SceneFindPage(o->m_A0, gGameMenuScoreTop5Name);
            MenuEntry *e;
            MenuEntry *c = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuNbItem, -1);
            Record *l;
            EntryData *t;
            int i, on;

            if (c) {
                if (gGameSettingsSmall == 5) {
                    c->m_04 &= ~2;
                } else {
                    c->m_04 |= 2;
                }
            }
            for (i = 0; i < 5; i++) {
                l = &res->m_best[i];
                on = l->m_racer != -1;
                sprintf(buf, gGameMenuNumberItemFormat, i + 1);
                t = ((MenuEntry *)CobjetListFind(d->m_objects, buf, -1))->m_10;
                t->m_0C[1] = 0;
                t->m_0C[0] = i + '1';
                sprintf(buf, gGameMenuNameItemFormat, i + 1);
                e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
                e->m_10->m_0C = (char *)l->m_name;
                if (((s8 *)l->m_name)[0]) { // read signed, as the original
                    e->m_04f.m_flags |= 2;
                } else {
                    e->m_04f.m_flags &= ~2;
                }
                sprintf(buf, gGameMenuNameFormat, i + 1);
                PageWidgetTextSelect(d, buf, on, 1);
                sprintf(buf, gGameMenuScoreItemFormat, i + 1);
                e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
                if (res->m_lowFirst) {
                    if (TimeSplit(l->m_value, &mn, &sec, &cs)) {
                        GameMenuSetText(o, d, e, gGameMenuTimeFormat, mn, sec, cs)->m_04f.m_flags |=
                            2;
                    } else {
                        GameMenuSetText(o, d, e, gGameMenuNoTimeText)->m_04f.m_flags |= 2;
                    }
                } else {
                    if (l->m_value != 0) {
                        if (l->m_value != -1) {
                            GameMenuSetText(o, d, e, gGameMenuValueFormat, l->m_value)
                                ->m_04f.m_flags |= 2;
                            continue;
                        }
                    }
                    e->m_04f.m_flags &= ~2;
                }
            }
            l = &res->m_one;
            on = l->m_racer != -1;
            memcpy(buf, D_800C5064, 9);
            e = (MenuEntry *)CobjetListFind(d->m_objects, buf, strlen(buf));
            t = e->m_10;
            if (!res->m_lowFirst || gGameMode == 2) {
                e->m_04f.m_flags &= ~2;
            } else {
                e->m_04f.m_flags |= 2;
            }
            t->m_0C = (char *)l->m_name;
            PageWidgetTextSelect(d, gGameMenuBtnameName, on, 1);
            memcpy(buf, D_800C5078, 8);
            e = (MenuEntry *)CobjetListFind(d->m_objects, buf, strlen(buf));
            if (res->m_lowFirst && gGameMode != 2) {
                e->m_04f.m_flags |= 2;
                if (TimeSplit(l->m_value, &mn, &sec, &cs)) {
                    GameMenuSetText(o, d, e, gGameMenuTimeFormat, mn, sec, cs);
                } else {
                    GameMenuSetText(o, d, e, gGameMenuNoTimeText);
                }
            } else {
                e->m_04f.m_flags &= ~2;
            }
            e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuPheukItem, -1);
            if (!res->m_lowFirst || gGameMode == 2) {
                e->m_04f.m_flags &= ~2;
            } else {
                e->m_04f.m_flags |= 2;
            }
            if (on) {
                d->m_state = 5;
            }
        }
        GameMenuFillScore(o, r);
        return;
    }
    o->m_13C = 0;
}

void GameMenuFillScore(CModuleGameMenu *o, Race *r) {
    Scene *s = o->m_A0;
    ScenePage *d;

    if (s->m_state == 1 || s->m_state == 4) {
        d = s->m_prev;
    } else {
        d = s->m_page;
    }
    if (d) {
        if (!strcmp(d->m_name, gGameMenuScoreResultsName)) {
            GameMenuFillResults(o, r, d);
        } else if (!strcmp(d->m_name, "SCORE_ENDRACE")) {
            GameMenuFillEndRace(o, r, d);
        } else if (!strcmp(d->m_name, "SCORE_TOP5")) {
            GameMenuFillTop5(o, r, d);
        } else if (!strcmp(d->m_name, "SCORE_CHAMP")) {
            GameMenuFillChamp(o, r, d);
        }
    }
}

char gGameMenuLabel1Item[] = "f_label1 (1)";
char gGameMenuLabel2Item[] = "f_label2 (1)";
char gGameMenuLabel3Item[] = "f_label3 (1)";
char gGameMenuValue1Item[] = "f_value1 (1)";
char gGameMenuValue2Item[] = "f_value2 (1)";
char gGameMenuValue3Item[] = "f_value3 (1)";
char gGameMenuIntFormat[] = "%d";
char gGameMenuIntStrFormat[] = "%d %s";
char gGameMenuFond2Item[] = "fond2 (1)";
char gGameMenuFond3Item[] = "fond3 (1)";

// The race's summary: the place, the time and the best lap.
void GameMenuFillResults(CModuleGameMenu *o, Race *r, ScenePage *d) {
    int f[3];
    char buf[16];
    MenuEntry *pl, *tm, *bl, *pn, *tn, *bn;
    RaceEntry *b;
    int k;

    memset(f, 0, sizeof(f));
    pl = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuLabel1Item, -1);
    tm = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuLabel2Item, -1);
    bl = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuLabel3Item, -1);
    pn = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuValue1Item, -1);
    tn = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuValue2Item, -1);
    bn = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuValue3Item, -1);
    pl->m_04f.m_flags &= ~2;
    tm->m_04f.m_flags &= ~2;
    bl->m_04f.m_flags &= ~2;
    pn->m_04f.m_flags &= ~2;
    tn->m_04f.m_flags &= ~2;
    bn->m_04f.m_flags &= ~2;
    k = r->m_1E24[0];
    if (k != -1) {
        b = 0;
        if (k >= 0) {
            b = &r->m_entries[k];
        }
        if (b) {
            int n = 0;
            RaceEntry *e0 = r->m_entries;
            RaceEntry *p = e0 + 4;

            do {
                if (((u32)p->m_flags >> 6) & 1) {
                    n++;
                }
            } while (p-- != e0);
            if (n >= 2 && !(r->m_00 & 0x3D)) {
                int place = r->m_placeOf[k];

                if (place >= 3) {
                    GameMenuSetMr3Text(o, d, pl, 0x23)->m_04f.m_flags |= 2;
                    GameMenuSetText(o, d, pn, gGameMenuIntFormat, place + 1)->m_04f.m_flags |= 2;
                    f[0] = 1;
                }
            }
            if (r->m_00 != 0x10 && r->m_00 != 4) {
                if (TimeToStr(buf, b->m_time, 0)) {
                    GameMenuSetMr3Text(o, d, tm, 0x24)->m_04f.m_flags |= 2;
                    GameMenuSetText(o, d, tn, buf)->m_04f.m_flags |= 2;
                    f[1] = 1;
                }
            }
            if (r->m_00 == 0x10) {
                GameMenuSetMr3Text(o, d, bl, 0x2B)->m_04f.m_flags |= 2;
                GameMenuSetText(o, d, bn, gGameMenuIntStrFormat, b->m_points,
                                Mr3Text(o->m_mr3, 0x31))
                    ->m_04f.m_flags |= 2;
                f[2] = 1;
            } else if (r->m_00 == 4) {
                if (TimeToStr(buf, b->m_time, 0)) {
                    GameMenuSetMr3Text(o, d, bl, 0x24)->m_04f.m_flags |= 2;
                    GameMenuSetText(o, d, bn, buf)->m_04f.m_flags |= 2;
                    f[2] = 1;
                }
            } else if (!(r->m_00 & 0x3C)) {
                u32 best = (u32)-1;
                int i;

                for (i = r->m_laps - 1; i >= 0; i--) {
                    if (i > 0 || !r->m_10->m_4DC) {
                        u32 t = r->m_lapTimes[k][i];

                        if (t != (u32)-1 && (t < best || best == (u32)-1)) {
                            best = t;
                        }
                    }
                }
                if (best != (u32)-1) {
                    TimeToStr(buf, best, 0);
                    GameMenuSetMr3Text(o, d, bl, 0x2E)->m_04f.m_flags |= 2;
                    GameMenuSetText(o, d, bn, buf)->m_04f.m_flags |= 2;
                    f[1] = 1;
                } else {
                    bn->m_04f.m_flags &= ~2;
                }
            }
        }
    }
    {
        MenuEntry *a = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuFond2Item, -1);
        MenuEntry *c = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuFond3Item, -1);

        if (f[0]) {
            a->m_04 |= 2;
            c->m_04 &= ~2;
        } else {
            c->m_04 |= 2;
            a->m_04 &= ~2;
        }
    }
}

char gGameMenuOvItemFormat[] = "f_ov%d (1)";

/* The five bikes' lines: number, name, model and time or state. The time's two sources as
 * one test (`w->m_304 || state == 3`, the time chosen by a ternary on the same flag), the
 * states as an if/else chain, and the kind compared through a (short) cast (as an int
 * bitfield compare GCC masks it with andi; the original shifts it out). */
void GameMenuFillEndRace(CModuleGameMenu *o, Race *r, ScenePage *d) {
    char buf[16];
    int i;

    for (i = 0; i < 5; i++) {
        int k = r->m_byPlace[i];
        RaceEntry *b = 0;
        RaceEntry *on;
        MenuEntry *e;
        EntryData *ed;

        if (k >= 0) {
            b = &r->m_entries[k];
        }
        sprintf(buf, gGameMenuOvItemFormat, i + 1);
        e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
        on = b;
        if (on) {
            e->m_04f.m_flags |= 2;
        } else {
            e->m_04f.m_flags &= ~2;
        }
        sprintf(buf, gGameMenuNumberItemFormat, i + 1);
        e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
        ed = e->m_10;
        if (on) {
            ed->m_0C[1] = 0;
            ed->m_0C[0] = i + '1';
            e->m_04f.m_flags |= 2;
            e->m_0C = 0xFFFFFF;
        } else {
            e->m_04f.m_flags &= ~2;
        }
        sprintf(buf, gGameMenuNameItemFormat, i + 1);
        e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
        if (on) {
            GameMenuSetText(o, d, e, b->m_name);
            e->m_0C = 0xFFFFFF;
            e->m_04f.m_flags |= 2;
            if ((short)b->m_bits.m_kind == 1) {
                e->m_0C = 0xFFFF;
            } else {
                e->m_0C = 0xFFFFFF;
            }
        } else {
            e->m_04f.m_flags &= ~2;
        }
        sprintf(buf, gGameMenuScoreItemFormat, i + 1);
        e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
        if (on) {
            CModuleMr3 *w = o->m_mr3;
            int t;

            if (w->m_304 || b->m_flagBytes[1] == 3) {
                t = w->m_304 ? r->m_194[k] : b->m_time;
                if (t != -1) {
                    int mn, sec, cs;

                    TimeSplit(t, &mn, &sec, &cs);
                    GameMenuSetText(o, d, e, gGameMenuTimeFormat, mn, sec, cs);
                } else {
                    GameMenuSetText(o, d, e, gGameMenuNoTimeText);
                }
            } else if (b->m_flagBytes[1] == 2) {
                int m = w->m_04 & 3;

                if (m == 0) {
                    GameMenuSetText(o, d, e, "-   ");
                } else if (m == 1) {
                    GameMenuSetText(o, d, e, " -  ");
                } else if (m == 2) {
                    GameMenuSetText(o, d, e, "  - ");
                } else {
                    GameMenuSetText(o, d, e, "   -");
                }
            } else if (b->m_flagBytes[1] == 1) {
                GameMenuSetText(o, d, e, "----");
            } else if (b->m_flagBytes[1] == 4) {
                char *str = Mr3Text(w, 0x29);

                if (str) {
                    GameMenuSetText(o, d, e, str);
                } else {
                    GameMenuSetText(o, d, e, "****");
                }
            }
            if ((short)b->m_bits.m_kind == 1) {
                e->m_0C = 0xFFFF;
            } else {
                e->m_0C = 0xFFFFFF;
            }
            e->m_04f.m_flags |= 2;
        } else {
            e->m_04f.m_flags &= ~2;
        }
    }
}

void GameMenuFillTop5(CModuleGameMenu *o, Race *r, ScenePage *d) {
    char buf[16];
    RecordTable *base = r->m_record;
    char *name = base->m_best[0].m_name;
    int *id = &base->m_best[0].m_value;
    int i;
    MenuEntry *e;

    for (i = 0; i < 5; i++) {
        if (id && *id != -1) {
            sprintf(buf, gGameMenuNameItemFormat, i + 1);
            e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
            RecordNameSet(name, e->m_10->m_0C);
        }
        name += 12;
        id += 3;
    }
    e = (MenuEntry *)CobjetListFind(d->m_objects, "f_btname (1)", -1);
    RecordNameSet(base->m_one.m_name, e->m_10->m_0C);
}

// Each of the five places' lines: the bike's name, its place digit and its time. The kind's test picks between two identical calls: GCC cross-jumps them after reload and the test's sll/sra stay, as in the original.
void GameMenuFillChamp(CModuleGameMenu *o, Race *r, ScenePage *d) {
    char buf[16];
    int i;

    for (i = 0; i < 5; i++) {
        int k = r->m_18[i];
        Seat *t;
        RaceEntry *b;
        int on;
        MenuEntry *e;
        EntryData *ed;

        if (k != -1) {
            RaceEntry *x;

            t = &gGameSeats[k];
            x = 0;
            if (k >= 0) {
                x = &r->m_entries[k];
            }
            b = x;
        } else {
            t = 0;
            b = 0;
        }
        on = 0;
        if (t) {
            on = t->m_rank != 0;
        }
        sprintf(buf, gGameMenuNameItemFormat, i + 1);
        e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
        ed = e->m_10;
        if (on) {
            e->m_04f.m_flags |= 2;
            if ((b->m_flags << 26 >> 27) == 1) {
                GameMenuSetText(o, d, e, b->m_name);
            } else {
                GameMenuSetText(o, d, e, b->m_name);
            }
        } else {
            e->m_04f.m_flags &= ~2;
        }
        on = on && ((s8 *)ed->m_0C)[0];
        sprintf(buf, gGameMenuNumberItemFormat, i + 1);
        e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
        ed = e->m_10;
        ed->m_0C[1] = 0;
        if (on && k != -1) {
            e->m_04f.m_flags |= 2;
            ed->m_0C[0] = i + '1';
        } else {
            e->m_04f.m_flags &= ~2;
        }
        sprintf(buf, gGameMenuScoreItemFormat, i + 1);
        e = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
        if (on && b) {
            e->m_04f.m_flags |= 2;
            GameMenuSetText(o, d, e, "%4d", b->m_points);
        } else {
            e->m_04f.m_flags &= ~2;
        }
    }
}

void GameMenuOpenPage(CModuleGameMenu *o, char *name, int idx) {
    ScenePage *d;
    MenuEntry *a, *b;
    Scene *s;
    VtEntry *v;
    int f;

    SceneClearHistory(o->m_A0);
    d = SceneOpenPage(o->m_A0, name, 0);
    if (!d) {
        return;
    }
    a = (MenuEntry *)CobjetListFind(d->m_objects, "fond (1)", -1);
    b = (MenuEntry *)CobjetListFind(d->m_objects, "fonda (1)", -1);
    if (b) {
        if (a) {
            if (gGameMode == 8) {
                a->m_04 &= ~2;
                b->m_04 |= 2;
            } else {
                a->m_04 |= 2;
                b->m_04 &= ~2;
            }
        } else {
            b->m_04 |= 2;
        }
    } else if (a) {
        a->m_04 |= 2;
    }
    if (!stricmp(d->m_name, "QA_ELIMINATED")) {
        Widget *p = PageFindWidget(d, "RETRY");
        Widget *q = PageFindWidget(d, "Retire");

        if (p && q) {
            if (D_800D5F60 >= 3) {
                ScriptOp *r;

                ((WidgetWord *)p)->m_state = 0;
                q->m_action = 3;
                r = d->m_groups[1].m_lists->m_init.m_00;
                r->m_04 = 0;
                switch (r->m_06) {
                case 2:
                case 3:
                    *(int *)r->m_00 = 0;
                    break;
                case 4:
                    r->m_00 = 0;
                    break;
                }
            } else {
                ((WidgetWord *)p)->m_state = 1;
            }
        }
    }
    if (idx != -1) {
        GameMenuSetMr3TextNamed(o, d, "f_title (1)", idx);
    }
    s = o->m_A0;
    s->m_state = 0;
    s->m_prev = 0;
    f = s->m_flags;
    f &= ~1;
    f &= ~2;
    f &= ~4;
    f &= ~8;
    s->m_flags = f;
    SfxStopRace();
    gRumbleOn = 0;
    v = &o->m_vtable[24];
    ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 1);
    v = &o->m_vtable[22];
    ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 1);
    v = &o->m_vtable[23];
    ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 1);
}

void GameMenuOpenMenu(CModuleGameMenu *o, char *name, int idx, int unused) {
    GameMenuOpenPage(o, name, idx);
    o->m_13C = 1;
    SfxStopRace();
}

/* As GameMenuOpenPage, from outside: skipped within 2000 of the last one (unless forced) or while busy. */
void GameMenuShowCaption(CModuleGameMenu *o, char *name, int x, int y, int e, int force, int g) {
    Scene *s;
    VtEntry *v;
    int f, b;
    int on;

    if (o->m_154 != -1 && gTimerGameTime - o->m_154 <= 2000 && !force) {
        return;
    }
    b = o->m_f.m_visible;
    if (b) {
        return;
    }
    if (o->m_13C) {
        return;
    }
    SceneClearHistory(o->m_A0);
    if (!SceneOpenPage(o->m_A0, name, 0)) {
        return;
    }
    s = o->m_A0;
    s->m_state = 0;
    s->m_prev = 0;
    f = s->m_flags;
    f &= ~1;
    f &= ~2;
    f &= ~4;
    f &= ~8;
    s->m_flags = f;
    v = &o->m_vtable[24];
    ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, 0);
    v = &o->m_vtable[22];
    // The second call's 1 in a variable: with the literal, GCC sets the flag below to 1 and
    // then -1 over it; the original has two arms. The fifth argument stored first, then x, as
    // the original loads it before storing x (the permuter's find).
    on = 1;
    ((void (*)(void *, int))v->m_func)((char *)o + v->m_delta, on);
    o->m_148 = e;
    o->m_150 = x;
    o->m_141 = y ? -1 : 1;
    o->m_13C = 2;
    o->m_158 = g;
}

// qsort's comparison of two riders' words, (total time << 8) | index (GameMenuFillResultPages)
int GameMenuCompareTotals(const void *a, const void *b) {
    return (*(int *)a & ~7) - (*(int *)b & ~7);
}

/* Was chunk_25: a list of six entries, a class keeping five globals (CModuleKeep), an array of eight items
 * (docs/matching/issue-26-langimg-chunk25.md) */

// The five globals set from the object's copies
static inline void Restore25(CModuleKeep *k) {
    gCobjetAnims = k->m_anims;
    D_800C4938 = k->m_74;
    gModels = k->m_models;
    D_800CBE90 = k->m_7C;
    D_800CBE94 = k->m_80;
}

static inline void Clear25(void) {
    gCobjetAnims = 0;
    D_800C4938 = 0;
    gModels = 0;
    D_800CBE90 = 0;
    D_800CBE94 = 0;
}

extern "C" {
extern int D_800D5F70; // five ints, declared small
}

// A bike of the run by its index, if any
// The race's best lap: its record's time, read unsigned (-1 for none)
#define RACE_BEST24(r) (*(u32 *)(r)->m_1DF8)

static inline RaceEntry *RaceEntryAt24(Race *r, int i) {
    RaceEntry *b = 0;

    if (i >= 0) {
        b = &r->m_entries[i];
    }
    return b;
}

// A bike's name, with its number for some. The name and number read into locals before the call:
// the format's lui then comes before the stack arguments' stores, as the original's (group D61)
#define BIKENAME25(o, d, e, b) \
    { \
        int kind = (b)->m_bits.m_kind; \
        if (kind == 1) { \
            char *nm = (b)->m_name; \
            int no = (b)->m_4C; \
            GameMenuSetText(o, d, e, gGameMenuNameParenFormat, nm, no); \
        } else { \
            GameMenuSetText(o, d, e, (b)->m_name); \
        } \
    }

// The game state declared 8 bytes long, as -G8 small data: GCC adds the slot's index
// before the table's address, as the original (934 off to 540). A seat is read as the first
// seat of the state 8 bytes on per index (CARDS25(i)->m_seats[0]): the original keeps
// the base without 0x15B0 and folds 0x15B1 into each load (115 to 113 aligned)
extern Seat gGameStateBySeat[1] __asm__("gGameState");
#define CARDS25(i) ((GameState *)&gGameStateBySeat[i])
char gGameMenuReplayReplayName[] = "REPLAY_REPLAY";
char gGameMenuBeslapItem[] = "f_beslap (1)";
char gGameMenuNamedTimeFormat[] = "%s   %2d:%02d:%02d";
char gGameMenuBandbas2Item[] = "f_bandbas2 (1)";
char gGameMenuReslapItem[] = "f_reslap (1)";
char gGameMenuReplayClastourName[] = "REPLAY_CLASTOUR";
char gGameMenuPosItemFormat[] = "f_pos%d (1)";
char gGameMenuTempsItemFormat[] = "f_temps%d (1)";
char gGameMenuNum1Item[] = "f_num1 (1)";
char gGameMenuNum2Item[] = "f_num2 (1)";
char gGameMenuCircuiItem[] = "f_circui (1)";
char gGameMenuNameParenFormat[] = "%s (%s)";
char gGameMenuReplayDifpilotName[] = "REPLAY_DIFPILOT";
char gGameMenuName1Item[] = "f_name1 (1)";
char gGameMenuName2Item[] = "f_name2 (1)";
char gGameMenuTeam1Item[] = "f_team1 (1)";
char gGameMenuTeam2Item[] = "f_team2 (1)";
char gGameMenuEcurie1Item[] = "f_ecurie1 (1)";
char gGameMenuEcurie2Item[] = "f_ecurie2 (1)";
char gGameMenu9c419136Item[] = "f_9c419136 (1)";
char gGameMenuDbe1ebe6Item[] = "f_dbe1ebe6 (1)";
char gGameMenu02b4d698Item[] = "f_02b4d698 (1)";
char gGameMenuShortTimeFormat[] = "%2d:%02d";
char gGameMenuReplayPiloteName[] = "REPLAY_PILOTE";
char gGameMenuTeamItem[] = "f_team (1)";
char gGameMenuRankItem[] = "f_rank (1)";
char gGameMenuAgeItem[] = "f_age (1)";
char gGameMenuPaysItem[] = "f_pays (1)";
char gGameMenuBandhautItem[] = "f_bandhaut";
char gGameMenuReplayPresentName[] = "REPLAY_PRESENT";
char gGameMenuTwoStrFormat[] = "%s %s";
char gGameMenuBestLapFormat[] = "Best lap %s";
char gGameMenuLapItem[] = "f_lap (1)";
char gGameMenuKlmItem[] = "f_klm (1)";
char gGameMenuParenFormat[] = "(%s)";
char gGameMenuTrackItem[] = "f_track (1)";
char gGameMenuReplayBestlapName[] = "REPLAY_BESTLAP";
char gGameMenuReplayStartingName[] = "REPLAY_STARTING";
char gGameMenuOvalItemFormat[] = "f_oval%d (1)";

// Group D61 (101 -> 56 aligned): first declared after the first loop, the stack arguments in
// locals, the sprites' entries as block locals. Group D63 (56 -> 1 aligned): one e for every
// arm, the run's time split in an if/else, n = 0 after the calls. Group D65: the team line's
// text and count in locals (matched).
/* The results' screens filled in, each by its definition's name: the
 * player's best lap and place, the places and times of a race, a duel's,
 * a bike's best lap, team and place, the run's best lap and course. */
void GameMenuFillResultPages(CModuleGameMenu *o, Race *r) {
    char buf[16];
    MenuEntry *e3[5];
    MenuEntry *e2[5];
    MenuEntry *e1[5];
    MenuEntry *e4[5];
    u32 list[5];
    int done[5];
    Scene *s = o->m_A0;
    ScenePage *d;
    // One entry variable for all the arms: its pseudo then sums their references and lives, and the
    // duel's and bike's arms give their bikes $s0 before it, as the original's (group D63)
    MenuEntry *e;

    if (s->m_state == 1 || s->m_state == 4) {
        d = s->m_prev;
    } else {
        d = s->m_page;
    }
    if (o->m_13C != 2 || !d || o->m_f.m_visible >= 0) {
        return;
    }
    if (o->m_150 < 0 || (o->m_150 -= gTimerFrameMs) < 0) {
        o->m_154 = gTimerGameTime;
        SceneOpenPage(o->m_A0, gGameMenuEndMenuName, 0);
        return;
    }
    if (!o->m_141) {
        return;
    }
    if (!strcmp(d->m_name, gGameMenuReplayReplayName)) {
        int mn, sec, cs;
        e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuBeslapItem, -1);
        int f;
        RaceEntry *b;

        e->m_04f.m_flags &= ~2;
        f = 0;
        if (~RACE_BEST24(r) && TimeSplit(RACE_BEST24(r), &mn, &sec, &cs)) {
            s8 *t = (s8 *)Mr3Text(o->m_mr3, 0x2E);

            if (t && *t) {
                GameMenuSetText(o, d, e, gGameMenuNamedTimeFormat, t, mn, sec, cs);
                f = 1;
                e->m_04f.m_flags |= 2;
            }
        }
        e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuBandbas2Item, -1);
        if (f) {
            e->m_04f.m_flags |= 2;
        } else {
            e->m_04f.m_flags &= ~2;
        }
        b = RaceEntryAt24(r, o->m_148);
        e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuReslapItem, -1);
        if (b) {
            int n;

            e->m_04f.m_flags |= 2;
            n = r->m_laps - b->m_lap;
            if (n >= 2) {
                s8 *t = (s8 *)Mr3Text(o->m_mr3, 0x4C);

                if (t && *t) {
                    char *p = IntToStr(&gTextBuf, n);

                    *p = ' ';
                    do {
                        strcpy(p + 1, (char *)t);
                    } while (0);
                    GameMenuSetText(o, d, e, &gTextBuf);
                } else {
                    e->m_04f.m_flags &= ~2;
                }
            } else if (n == 1) {
                s8 *t = (s8 *)Mr3Text(o->m_mr3, 0x2D);

                if (t && *t) {
                    GameMenuSetText(o, d, e, (char *)t);
                } else {
                    e->m_04f.m_flags &= ~2;
                }
            } else {
                e->m_04f.m_flags &= ~2;
            }
        } else {
            e->m_04f.m_flags &= ~2;
        }
    } else if (!strcmp(d->m_name, gGameMenuReplayClastourName)) {
        int i, n, laps, last, mn, sec, cs;
        u32 sum;

        for (i = 0; i < 5; i++) {
            sprintf(buf, gGameMenuOvItemFormat, i + 1);
            e3[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
            e3[i]->m_04f.m_flags &= ~2;
            sprintf(buf, gGameMenuPosItemFormat, i + 1);
            e2[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
            e2[i]->m_04f.m_flags &= ~2;
            sprintf(buf, gGameMenuNameItemFormat, i + 1);
            e1[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
            e1[i]->m_04f.m_flags &= ~2;
            if (i == 0) {
                e1[0]->m_0C = 0xFFFF;
            }
            sprintf(buf, gGameMenuTempsItemFormat, i + 1);
            e4[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
            e4[i]->m_04f.m_flags &= ~2;
            if (i == 0) {
                e4[0]->m_0C = 0xFFFF;
            }
        }
        // first declared here, after the first loop: its pseudo then comes after the loop's
        // hoisted addresses and its spill slot after theirs (0xFC), as the original's (group D61)
        u32 first = (u32)-1;
        laps = o->m_148;
        last = laps - 1;
        GameMenuSetTextNamed(o, d, gGameMenuNum1Item, gGameMenuIntFormat, laps);
        GameMenuSetTextNamed(o, d, gGameMenuNum2Item, gGameMenuIntFormat, r->m_laps);
        GameMenuSetTextNamed(o, d, gGameMenuCircuiItem, r->m_10->m_574);
        strupr(&gTextBuf);
        // n = 0 after the calls: scheduled after the first call's arguments, as the original's
        n = 0;
        for (i = 0; i < 5; i++) {
            int k = last;
            RaceEntry *b = RaceEntryAt24(r, i);

            if (b && ((u32)b->m_flags >> 6) & 1) {
                sum = 0;
                done[i] = 1;
                do {
                    u32 t = r->m_F4[i][k];

                    // a lap not run counts 200000 (the -1 added)
                    if (t == (u32)-1) {
                        sum += 200000 + t;
                        done[i] = 0;
                    } else {
                        sum += t;
                    }
                } while (--k >= 0);
                if (sum != (u32)-1) {
                    list[n++] = (sum << 8) | i;
                }
            }
        }
        if (n >= 2) {
            qsort(list, n, 4, GameMenuCompareTotals);
        }
        if (n > 0) {
            for (i = 0; i < n; i++) {
                u32 v = list[i];
                int k = v & 0xFF;
                RaceEntry *b;

                sum = v >> 8;
                b = RaceEntryAt24(r, k);

                BIKENAME25(o, d, e1[i], b);
                e1[i]->m_04f.m_flags |= 2;
                if (done[k]) {
                    // dt set in an if/else (and no do around the else arm's store): this arm's
                    // flags build their own -0x800 and the else arm's reuse e1's, as the original's
                    // (group D63)
                    u32 dt;

                    if (first == (u32)-1) {
                        dt = sum;
                        first = dt;
                    } else {
                        dt = sum - first;
                    }
                    if (TimeSplit(dt, &mn, &sec, &cs)) {
                        GameMenuSetText(o, d, e4[i], gGameMenuTimeFormat, mn, sec, cs);
                        e4[i]->m_04f.m_flags |= 2;
                    }
                } else {
                    GameMenuSetText(o, d, e4[i], gGameMenuNoTimeText);
                    e4[i]->m_04f.m_flags |= 2;
                }
                e3[i]->m_04f.m_flags |= 2;
                e2[i]->m_04f.m_flags |= 2;
            }
        }
    } else if (!strcmp(d->m_name, gGameMenuReplayDifpilotName)) {
        int mn, sec, cs;
        Mr3Pair *p = (Mr3Pair *)o->m_148; // the caption's argument (chunk_35: the racers' gap)
        int a = p->m_behind;
        int c = p->m_ahead;
        RaceEntry *b0 = RaceEntryAt24(r, a);
        RaceEntry *b1 = RaceEntryAt24(r, c);
        GameState *sa;
        EntryData *t;

        e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuName1Item, -1);
        BIKENAME25(o, d, e, b0);
        e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuName2Item, -1);
        BIKENAME25(o, d, e, b1);
        sa = CARDS25(a);
        GameMenuSetListText(o, d, gGameMenuTeam1Item, sa->m_seats[0].m_bike);
        GameMenuSetListText(o, d, gGameMenuTeam2Item, CARDS25(c)->m_seats[0].m_bike);
        // The sprites' entries as block locals: they don't live across a call, so they stay in
        // $a3, as the original's; e (the names' and the time's) takes $s1 (group D61)
        {
            MenuEntry *e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuEcurie1Item, -1);

            if (o->m_158) {
                e->m_04 |= 2;
                PageSetSprite(d, (Cobjet *)e, o->m_144[sa->m_seats[0].m_bike]);
            } else {
                e->m_04 &= ~2;
            }
        }
        {
            MenuEntry *e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuEcurie2Item, -1);

            if (o->m_158) {
                e->m_04 |= 2;
                PageSetSprite(d, (Cobjet *)e, o->m_144[CARDS25(c)->m_seats[0].m_bike]);
            } else {
                e->m_04 &= ~2;
            }
        }
        t = ((MenuEntry *)CobjetListFind(d->m_objects, gGameMenu9c419136Item, -1))->m_10;
        t->m_0C[0] = p->m_02 + '1';
        t->m_0C[1] = 0;
        t = ((MenuEntry *)CobjetListFind(d->m_objects, gGameMenuDbe1ebe6Item, -1))->m_10;
        t->m_0C[0] = p->m_03 + '1';
        t->m_0C[1] = 0;
        e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenu02b4d698Item, -1);
        TimeSplit(p->m_08 - p->m_04, &mn, &sec, &cs);
        if (mn > 0) {
            GameMenuSetText(o, d, e, gGameMenuTimeFormat, mn, sec, cs);
        } else {
            GameMenuSetText(o, d, e, gGameMenuShortTimeFormat, sec, cs);
        }
    } else if (!strcmp(d->m_name, gGameMenuReplayPiloteName)) {
        int i = o->m_148;
        RaceEntry *b = RaceEntryAt24(r, i);

        if (b) {
            int mn, sec, cs;
            e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuBeslapItem, -1);
            MenuEntry *e5;
            GameState *sl;

            e->m_04f.m_flags &= ~2;
            if (!D_800D5F6C) {
                int k = o->m_mr3->m_race->m_laps - 1;
                u32 best = (u32)-1;

                for (; k >= 0; k--) {
                    u32 t = r->m_F4[i][k];

                    if (t && t != (u32)-1 && (best == (u32)-1 || t < best)) {
                        best = t;
                    }
                }
                if (best && TimeSplit(best, &mn, &sec, &cs)) {
                    s8 *t = (s8 *)Mr3Text(o->m_mr3, 0x2E);

                    if (t && *t) {
                        GameMenuSetText(o, d, e, gGameMenuNamedTimeFormat, t, mn, sec, cs);
                        e->m_04f.m_flags |= 2;
                    }
                }
            }
            sl = CARDS25(i);
            GameMenuSetListText(o, d, gGameMenuTeamItem, sl->m_seats[0].m_bike);
            {
                MenuEntry *e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuEcurie1Item, -1);

                if (o->m_158) {
                    e->m_04 |= 2;
                    PageSetSprite(d, (Cobjet *)e, o->m_144[sl->m_seats[0].m_bike]);
                } else {
                    e->m_04 &= ~2;
                }
            }
            e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuName2Item, -1);
            BIKENAME25(o, d, e, b);
            if (r->m_placeOf[i] != -1) {
                GameMenuSetTextNamed(o, d, gGameMenuRankItem, gGameMenuIntFormat,
                                     r->m_placeOf[i] + 1);
                e->m_04f.m_flags |= 2;
            } else {
                e->m_04f.m_flags &= ~2;
            }
            // The last entries' own variable (group D61)
            MenuEntry *en = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuAgeItem, -1);
            en->m_04f.m_flags &= ~2;
            e5 = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuPaysItem, -1);
            e5->m_04f.m_flags &= ~2;
            if (b->m_team != -1) {
                if (gTeams[b->m_team].m_riders >= 2) {
                    // The text and the count read into locals first, in that order, with
                    // gGameMenuIntStrFormat unsized (its address split): sched1 places the format's lui
                    // after the count's address, as the original (group D65)
                    s8 *t = (s8 *)Mr3Text(o->m_mr3, 4);
                    int c = gTeams[b->m_team].m_riders;
                    GameMenuSetText(o, d, en, gGameMenuIntStrFormat, c, t);
                    en->m_04f.m_flags |= 2;
                    GameMenuShowEntry(o, d, gGameMenuBandhautItem);
                } else {
                    GameMenuHideEntry(o, d, gGameMenuBandhautItem);
                }
                if (gTeams[b->m_team].m_text != -1) {
                    GameMenuSetMr3Text(o, d, e5, gTeams[b->m_team].m_text + 0xE);
                    e5->m_04f.m_flags |= 2;
                }
            }
        } else {
            o->m_150 = 0;
        }
    } else if (!strcmp(d->m_name, gGameMenuReplayPresentName)) {
        e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuBeslapItem, -1);

        if (~RACE_BEST24(r) && gGameTrack != 13) {
            s8 *t = (s8 *)Mr3Text(o->m_mr3, 0x2E);

            TimeToStr(&gTextBuf, RACE_BEST24(r), 0);
            if (t && *t) {
                GameMenuSetText(o, d, e, gGameMenuTwoStrFormat, t, &gTextBuf);
            } else {
                GameMenuSetText(o, d, e, gGameMenuBestLapFormat, &gTextBuf);
            }
            e->m_04f.m_flags |= 2;
        } else {
            e->m_04f.m_flags &= ~2;
        }
        e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuLapItem, -1);
        if (gGameMode == 2 || gGameMode == 0) {
            e->m_04f.m_flags &= ~2;
        } else {
            s8 *t;
            // The buffer's address in a variable for the number and the
            // empty string (the call after them takes it as a constant):
            // set into a pseudo, it is the one already in $s2 for a later
            // call's stack argument, as the original's (113 to 108
            // aligned, the original's 1551 instructions)
            char *buf = &gTextBuf;

            if ((u32)r->m_laps < 2) {
                t = (s8 *)Mr3Text(o->m_mr3, 0x4B);
            } else {
                t = (s8 *)Mr3Text(o->m_mr3, 0x4C);
            }

            if (t && *t) {
                char *p = IntToStr(buf, r->m_laps);

                *p = ' ';
                strcpy(p + 1, (char *)t);
            } else {
                *buf = 0;
            }
            GameMenuSetText(o, d, e, &gTextBuf);
        }
        if (gSpeedUnits) {
            GameMenuSetTextNamed(o, d, gGameMenuKlmItem, r->m_10->m_57C);
        } else {
            GameMenuSetTextNamed(o, d, gGameMenuKlmItem, r->m_10->m_580);
        }
        strcpy(&gTextBuf, r->m_10->m_578);
        strupr(&gTextBuf);
        GameMenuSetTextNamed(o, d, gGameMenuPaysItem, gGameMenuParenFormat, &gTextBuf);
        strcpy(&gTextBuf, r->m_10->m_574);
        strupr(&gTextBuf);
        GameMenuSetTextNamed(o, d, gGameMenuTrackItem, &gTextBuf);
    } else if (!strcmp(d->m_name, gGameMenuReplayBestlapName)) {
        int i = o->m_148;
        RaceEntry *b = RaceEntryAt24(r, i);
        MenuEntry *e = (MenuEntry *)CobjetListFind(d->m_objects, gGameMenuEcurie1Item, -1);
        int k;
        u32 best;
        char *buf6;

        if (o->m_158) {
            // the slot's address first: it takes $v1 and the flags $v0, as the original's
            GameState *g = CARDS25(i);

            e->m_04 |= 2;
            PageSetSprite(d, (Cobjet *)e, o->m_144[g->m_seats[0].m_bike]);
        } else {
            e->m_04 &= ~2;
        }
        k = b->m_lap - 1;
        best = (u32)-1;
        if (k >= 8) {
            k = 7;
        }
        for (; k >= 0; k--) {
            u32 t = r->m_F4[i][k];

            if (t && t != (u32)-1 && (best == (u32)-1 || t < best)) {
                best = t;
            }
        }
        gTextBuf = 0;
        buf6 = &gTextBuf;
        if (best != (u32)-1) {
            TimeToStr(buf6, best, 0);
            GameMenuSetTextNamed(o, d, gGameMenuBeslapItem, buf6)->m_04f.m_flags |= 2;
        } else {
            GameMenuHideEntry(o, d, gGameMenuBeslapItem);
        }
        if (b->m_team != -1) {
            GameMenuSetTextNamed(o, d, gGameMenuTeamItem, gTeamNames[b->m_team].m_name);
        }
        GameMenuSetTextNamed(o, d, gGameMenuName2Item, b->m_name);
    } else if (!strcmp(d->m_name, gGameMenuReplayStartingName)) {
        int i;

        GameMenuSetTextNamed(o, d, gGameMenuCircuiItem, r->m_10->m_574);
        for (i = 0; i < 5; i++) {
            sprintf(buf, gGameMenuNumberItemFormat, i + 1);
            e1[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
            e1[i]->m_04f.m_flags &= ~2;
            sprintf(buf, gGameMenuOvalItemFormat, i + 1);
            e2[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
            e2[i]->m_04f.m_flags &= ~2;
            sprintf(buf, gGameMenuNameItemFormat, i + 1);
            e3[i] = (MenuEntry *)CobjetListFind(d->m_objects, buf, -1);
            e3[i]->m_04f.m_flags &= ~2;
        }
        for (i = 0; i < 5; i++) {
            int k = (&D_800D5F70)[i];

            if (k != -1) {
                RaceEntry *b = RaceEntryAt24(r, k);

                if (((u32)b->m_flags >> 6) & 1) {
                    GameMenuSetText(o, d, e3[i], b->m_name);
                    e3[i]->m_04f.m_flags |= 2;
                    e2[i]->m_04f.m_flags |= 2;
                    e1[i]->m_04f.m_flags |= 2;
                }
            }
        }
    }
    if (o->m_141 == -1) {
        o->m_141 = 0;
    }
}

void GameMenuKeysInit(GameMenuKeys *l) {
    GameMenuKey *e = l->m_keys;
    int i;

    for (i = 6; i != 0; i--) {
        e->m_bits.m_e = 0;
        e->m_bits.m_key = 0;
        e->m_page = 0;
        e->m_04 = -1;
        e->m_bits.m_d = 0;
        e->m_sound = -1;
        e->m_bits.m_a = 0;
        e->m_bits.m_c = 0;
        e++;
    }
    l->m_00 = -1;
    l->m_04 = -1;
    l->m_count = 0;
    l->m_current = -1;
    l->m_found = -1;
}

/* An entry added; returns its index. */
int GameMenuKeysAdd(GameMenuKeys *l, int key, void *a, int f, int b, int c, int x, int y, int z) {
    if (l->m_count < 5) {
        GameMenuKey *e = &l->m_keys[l->m_count];

        // The plain fields' stores between the bitfields' keep the flags word stored three
        // times, as the original (GCC drops a word's store when the next one follows).
        e->m_page = (int)a;
        e->m_bits.m_e = 1;
        e->m_bits.m_key = key;
        e->m_bits.m_f = f;
        e->m_04 = b;
        e->m_bits.m_d = b != -1;
        e->m_sound = c;
        e->m_bits.m_b = z;
        e->m_bits.m_a = y;
        e->m_bits.m_c = x;
        l->m_count++;
    }
    return l->m_count - 1;
}

/* The first entry from i on that's on (m_e) and set (m_00). */
int GameMenuKeysFindFrom(GameMenuKeys *l, int i) {
    int r = 0;

    if (l->m_count > 0 && i >= 0 && i < l->m_count) {
        while (!l->m_keys[i].m_bits.m_e || !l->m_keys[i].m_page) {
            if (++i >= l->m_count) {
                goto done;
            }
        }
        l->m_found = i;
        r = 1;
    }
done:
    return r;
}

int GameMenuKeysFindNext(GameMenuKeys *l) {
    int r = 0;

    if (l->m_00 != -1 && l->m_04 != -1 && l->m_current >= l->m_04) {
        r = GameMenuKeysFindFrom(l, l->m_00);
    } else if (l->m_current < l->m_count - 1) {
        r = GameMenuKeysFindFrom(l, l->m_current + 1);
    }
    return r;
}

int GameMenuKeysFindCurrent(GameMenuKeys *l) {
    int k = (int)l->m_owner->m_A0->m_page;
    int i = -1;

    if (k) {
        GameMenuKey *e;

        i = 5;
        e = &l->m_keys[4];
        if (l->m_keys[5].m_page != k) {
        next:
            if (--i >= 0) {
                if (e->m_page != k) {
                    e--;
                    goto next;
                }
            }
        }
    }
    l->m_current = i;
    return i;
}

GameMenuKey *GameMenuKeysCurrent(GameMenuKeys *l) {
    if (l->m_current != -1) {
        return &l->m_keys[l->m_current];
    }
    return 0;
}

GameMenuKey *GameMenuKeysFind(GameMenuKeys *l, int key) {
    GameMenuKey *e;
    int i;

    for (i = 0, e = l->m_keys; i < 6; i++) {
        int k2 = e->m_bits.m_key;

        e++;
        if (k2 == key) {
            goto found;
        }
    }
    return 0;
found:
    return e - 1;
}

// CModule's entry 13 (CModuleEntry13, 0), 1 for the game menu
int CModuleGameMenuEntry13(void) {
    return 1;
}

CModuleKeep *CModuleKeepInit(CModuleKeep *k) {
    CModuleInit(k);
    k->m_vtable = (VtEntry *)&gCModuleKeepVtableS;
    k->m_anims = 0;
    k->m_74 = 0;
    k->m_models = 0;
    k->m_7C = 0;
    k->m_80 = 0;
    return k;
}

void CModuleKeepStart(CModuleKeep *k, int a) {
    Clear25();
    CobjetAnglesClear();
    CModuleStart(k, a);
}

void CModuleKeepCreate(CModuleKeep *k) {
    Clear25();
    CModuleCreate(k);
}

int CModuleKeepDraw(CModuleKeep *k) {
    Restore25(k);
    return 1;
}

int CModuleKeepFrame(CModuleKeep *k) {
    Restore25(k);
    if ((k->m_00b >> 7) && k->m_74) {
        CobjetListFindTops((CobjetList *)k->m_74);
    }
    k->m_04++;
    return 1;
}

void CModuleKeepStop(CModuleKeep *k) {
    Restore25(k);
}

void CModuleKeepDestroy(CModuleKeep *k) {
    Restore25(k);
    CModuleDestroy(k);
}

int CModuleKeepDetach(CModuleKeep *k) {
    return 1;
}

int CModuleKeepSetLayoutV(CModuleKeep *k, int force, int mode, va_list ap) {
    return DisplaySetLayout(DisplayTableGetDisplay(&gDisplayTable, k->m_display), force, mode, ap);
}

int CModuleKeepSetLayout(CModuleKeep *k, int force, int mode, ...) {
    va_list ap;

    va_start(ap, mode);
    return CModuleKeepSetLayoutV(k, force, mode, ap);
}

void CModuleKeepDelete(CModuleKeep *k, int flags) {
    CModuleDelete(k, flags);
}

// An empty string after the others, which nothing reads (splat joins it to gGameMenuOvalItemFormat)
char gGameMenuEmptyText[] = "";

/* The end of the file's data: the vtables (GCC 2 writes them after the file's other data), with
   a zero table between them (CModuleGameMenuInit's m_60). */
// clang-format off
#define VT24(fn) {0, 0, (int (*)(void *))fn}
VtEntry gCModuleGameMenuVtable[26] = {
    {0, 0, 0},
    VT24(CModuleGameMenuDelete),
    VT24(CModuleGameMenuCreate),
    VT24(CModuleGameMenuStart),
    VT24(CModuleGameMenuDraw),
    VT24(CModuleGameMenuFrame),
    VT24(CModuleGameMenuStop),
    VT24(CModuleGameMenuDestroy),
    VT24(CModuleEntry8),
    VT24(CModuleEntry9),
    VT24(CModuleEntry10),
    VT24(CModuleEntry11),
    VT24(CModuleEntry12),
    VT24(CModuleGameMenuEntry13),
    VT24(CModuleEntry14),
    VT24(CModuleEntry15),
    VT24(CModuleEntry16),
    VT24(CModuleEntry17),
    VT24(CModuleGameMenuDisplayOn),
    VT24(CModuleGameMenuDisplayOff),
    VT24(CModuleGameMenuAttach),
    VT24(CModuleGameMenuDetach),
    VT24(CModuleSetActive),
    VT24(CModuleSetVisible),
    VT24(CModuleTakeInput),
    VT24(CModuleGameMenuInitScene),
};
int D_800C54B8_def[76] asm("D_800C54B8") = {0};
VtEntry gCModuleKeepVtable[25] = {
    {0, 0, 0},
    VT24(CModuleKeepDelete),
    VT24(CModuleKeepCreate),
    VT24(CModuleKeepStart),
    VT24(CModuleKeepDraw),
    VT24(CModuleKeepFrame),
    VT24(CModuleKeepStop),
    VT24(CModuleKeepDestroy),
    VT24(CModuleEntry8),
    VT24(CModuleEntry9),
    VT24(CModuleEntry10),
    VT24(CModuleEntry11),
    VT24(CModuleEntry12),
    VT24(CModuleEntry13),
    VT24(CModuleEntry14),
    VT24(CModuleEntry15),
    VT24(CModuleEntry16),
    VT24(CModuleEntry17),
    VT24(CModuleDisplayOn),
    VT24(CModuleDisplayOff),
    VT24(CModuleAttach),
    VT24(CModuleKeepDetach),
    VT24(CModuleSetActive),
    VT24(CModuleSetVisible),
    VT24(CModuleTakeInput),
};
#undef VT24
// clang-format on

/* The .sbss of the game menu's file (0x800CAB68-0x800CABC0; docs/data_map.md,
 * ".bss"), in this order, under names of their own so the order is theirs:
 * gTrackVis (which chunk_29 and chunk_33 read), a 63-byte buffer and the byte
 * after it (GameMenuEntryFormatV), and two words (CModuleGameMenuFrame). */
extern "C" {
int gTrackVis_def[4] asm("gTrackVis");
char gGameMenuTextBuf_def[0x3F] asm("gGameMenuTextBuf");
char gGameMenuTextBufLast_def asm("gGameMenuTextBufLast");
int D_800CABB8_def[2] asm("D_800CABB8");
}
