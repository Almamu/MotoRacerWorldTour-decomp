#include "common.h"
#include "langimg/font.h"
#include "match.h"
#include "psyq.h"
#include "langimg/ui.h"
#include "langimg/display.h"
#include "langimg/camera.h"
#include "langimg/strutil.h"
#include "langimg/archive.h"
#include "langimg/memcard.h"
#include "langimg/sdf.h"
#include "langimg/gamestate.h"
#include "langimg/scene.h"
#include "langimg/menu.h"
#include "langimg/menupages.h"

/* The memory card menus, the data file, the archive and the game state's
 * records, settings and championships (gamestate.h;
 * docs/matching/issue-72-langimg-chunk71.md) */

extern "C" {

// The WORLD pages' data (and the SR pages', the DRAGSTER, TRIAL and TRAFFIC
// pages'): images drawn in pairs of frames
struct Spr71 {
    int m_a[18]; // 0x00
    int m_c[18]; // 0x48
    int m_b[18]; // 0x90
    int m_d[18]; // 0xD8
    u8 m_120[0xC];
    int m_12C, m_130, m_134, m_138;
    int m_13C; // the frame drawn
    int m_140; // the frame to draw
};

// A track (chunk_69's)
struct Trk71 {
    u8 m_00[0x18];
    int m_18;
};
struct Lvl71 {
    int m_00; // how many tracks
    Trk71 *m_04;
};

extern int gSndPreview;
extern s8 gSndPreviewOn;
extern s8 gSndPreviewMaster;
extern short gSndPreviewVolume;
extern int D_800CBF1C; // after it in this file's .sbss; nothing reads it
void SfxStop(int id);
void SndPreviewUpdate(void);

void MenuSaveHandle(Scene *m);
void MenuSaveDraw(Scene *m);
void MenuActionSndMasterCb(Scene *s, int why, Widget *w);
void MenuActionSndCb(Scene *s, int why, Widget *w);
void SndPreviewStop(void);
void MenuSoundHandle(Scene *m);
void MenuSoundClose(Scene *m, int b);
void MenuOptionHandle(Scene *m);
char *func_800A006C(char *p);
extern char D_800C9CD8[];
int func_800AFB98(int a);

void MenuSaveOpen(Scene *m);
void MenuSaveClose(Scene *m);
void ScreenPosKeyLeft(int *key, int x, ScenePlayer *p);
void ScreenPosKeyRight(int *key, int x, ScenePlayer *p);
void ScreenPosKeyUp(int *key, int x, ScenePlayer *p);
void ScreenPosKeyDown(int *key, int x, ScenePlayer *p);
void MenuScreenPosClose(Scene *m, int b);
int func_800A0078(char *d, char *s);

int func_80087468(void *a, int b, int c, int d, int e, int f);
void *__builtin_vec_new(unsigned int n);
extern char *gDbFileName;
extern char gDbFileNameFormat[];
struct Sig71 {
    int m_00; // 0x12345670
    u8 m_04;
};
extern Sig71 *D_800BC888;
extern u8 D_800C9D40;

void MenuDragsterOpen(Scene *m);
void MenuTrialOpen(Scene *m);
void MenuTrafficOpen(Scene *m);
void MenuScreenPosStart(Scene *m);
extern int D_800D5F10[];
char *DbFileName(void);
void MenuWorldDisp(Scene *m);
extern int
    gGameSoundSmall asm("gGameSound"); // gGameState's m_settings.m_sound, declared small (one la)
extern int
    gGameSettingsSmall asm("gGameSettings"); // gGameState's m_settings, declared small (one la)
extern int D_800C9EDC, D_800C9EE0, D_800C9EE4, D_800C9EEC, D_800C9EF0, D_800C9EF4, D_800C9EF8,
    D_800C9EFC;
extern int D_800C6710;
extern Lvl71 *D_800C6710_ asm("D_800C6710");   // also read here as a pointer
extern Lvl71 *D_800C6710a[] asm("D_800C6710"); // and as an array (loaded split)
extern int *D_800C9EF0_ asm("D_800C9EF0");     // also read here as a pointer
extern int D_800C8DC0, D_800D5FC8, D_800D5F6C, D_800CBF20;
// (uninitialized: this file's .sbss, in this order, docs/data_map.md ".bss")
short gSndPreviewVolume;
int D_800CBF1C;
int D_800CBF20;
extern void *gHud;
extern u8 gHudTexts[], gModuleRunner[];
void *__builtin_new(unsigned int n);
void SfxInit(void);
void CobjetAnglesClear(void);
void *HudListInit(void *p);
void HudListAlloc(void *c, int n);
void HudTextPoolAlloc(void *t, int n, short m);
int ModuleRunnerPost(void *a, int b, int c, int d, ...);
int func_8009FE70(void);

void MenuSrDisp(Scene *m);
void MenuOptionClose(Scene *m, int b);
int DbLoad(void);
// A frame counter in the low 30 bits
struct Clock71 {
    int m_t : 30;
};
extern Clock71 gTimerNow;
extern int gSndPreviewStopTime;
extern int gSndWorld[];
void SfxSetVolume(int a, int b);
int SfxPlay(int id, int a);
void func_80014368(int *a, int h, int b);
// A named list's entry (its 32-byte names)
struct Item32 {
    u8 m_00[32];
};
extern char D_800C9D1C[], D_800C9D28[];
extern char D_800C9CF0[], D_800C9CF8[], D_800C9D00[], D_800C9D08[], D_800C9D14[];
void MenuWorldEndDraw(Scene *m);

void SndPreviewUpdate(void);
void MenuWorldOpen(Scene *m);
void SfxSetOutput(int a);
int func_800B5A1C(void);
void *func_800B5730(void *p, int size);
void *malloc(int size);
}

void MenuSaveOpen(Scene *m) {
    CardTask *s = (CardTask *)m->m_page->m_data;

    CardInit();
    CardSetGameOnly(1);
    SceneSaveState(m);
    CardTaskInit(s, D_800C9CD8, 0, gGameStatePtr, 0x15AC);
    CardTaskReset(s);
}

/* A menu's sound stopped. The sprite is read before the flag's store (the
 * original keeps the menu in $a1, the sound in $a0 for the call). */
void MenuSaveClose(Scene *m) {
    ScenePage *s;

    if (m->m_state == 1 || m->m_state == 4) {
        s = m->m_prev;
    } else {
        s = m->m_page;
    }
    {
        CardTask *p = (CardTask *)s->m_data;

        m->m_flags &= ~0x200;
        CardTaskFree(p);
    }
    CardQuit();
}

void MenuSaveHandle(Scene *m) {
    if (m->m_page->m_data) {
        CardSaveUpdate((CardTask *)m->m_page->m_data);
    }
}

void MenuSaveDraw(Scene *m) {
    if (m->m_page->m_data) {
        CardTaskDrawGauge((CardTask *)m->m_page->m_data);
    }
}

void ScreenPosKeyLeft(int *key, int x, ScenePlayer *c) {
    Scene *m = c->m_scene;
    int code = *key;
    Display *g = gDisplay;
    GameSettings *o = (GameSettings *)m->m_shared;

    if (code == 0xFE) {
        if (--o->m_screenX < -10) {
            o->m_screenX = -10;
        }
        g->m_x = o->m_screenX;
        DisplayApplySettings(g);
    }
}

void ScreenPosKeyRight(int *key, int x, ScenePlayer *c) {
    Scene *m = c->m_scene;
    int code = *key;
    Display *g = gDisplay;
    GameSettings *o = (GameSettings *)m->m_shared;

    if (code == 0xFE) {
        if (++o->m_screenX > 20) {
            o->m_screenX = 20;
        }
        g->m_x = o->m_screenX;
        DisplayApplySettings(g);
    }
}

void ScreenPosKeyUp(int *key, int x, ScenePlayer *c) {
    Scene *m = c->m_scene;
    int code = *key;
    Display *g = gDisplay;
    GameSettings *o = (GameSettings *)m->m_shared;

    if (code == 0xFE) {
        if (--o->m_screenY < 0) {
            o->m_screenY = 0;
        }
        g->m_y = o->m_screenY;
        DisplayApplySettings(g);
    }
}

void ScreenPosKeyDown(int *key, int x, ScenePlayer *c) {
    Scene *m = c->m_scene;
    int code = *key;
    Display *g = gDisplay;
    GameSettings *o = (GameSettings *)m->m_shared;

    if (code == 0xFE) {
        if (++o->m_screenY > 40) {
            o->m_screenY = 40;
        }
        g->m_y = o->m_screenY;
        DisplayApplySettings(g);
    }
}

/* The sound options' keys. */
void MenuScreenPosStart(Scene *m) {
    SceneSetKey(m, 1, 0, ScreenPosKeyUp);
    SceneSetKey(m, 2, 0, ScreenPosKeyDown);
    SceneSetKey(m, 4, 0, ScreenPosKeyLeft);
    SceneSetKey(m, 3, 0, ScreenPosKeyRight);
    m->m_image = 1;
    func_800AFB98(1);
    m->m_light = 0x85;
}

void MenuScreenPosClose(Scene *m, int b) {
    Display *g;
    GameSettings *o;

    m->m_light = 0x84;
    g = gDisplay;
    if (!b) {
        o = (GameSettings *)((u8 *)m->m_varSaved + m->m_localWords * 4 + 8);
    } else {
        o = (GameSettings *)m->m_shared;
    }
    g->m_x = o->m_screenX;
    g->m_y = o->m_screenY;
    DisplayApplySettings(g);
    func_800AFB98(2);
}

void MenuActionSndMasterCb(Scene *s, int why, Widget *w) {
    gSndPreviewMaster = 1;
    MenuActionSndCb(s, why, w);
}

void MenuActionSndCb(Scene *s, int why, Widget *w) {
    gSndPreviewVolume = *(u16 *)((WidgetStepper *)w)->m_var;
    if (why == 3) {
        gSndPreviewOn = 1;
    }
}

/* The menu's music: started, at the options' volume, or stopped. */
void SndPreviewUpdate(void) {
    int t = gTimerNow.m_t;

    if (gSndPreviewOn) {
        if ((u32)(t - gSndPreviewStopTime) > 100) {
            int vol = 0x3F;
            int h;

            if (!gSndPreviewMaster) {
                vol = gSndPreviewVolume * 63 / 100;
            }
            SfxSetVolume(4, vol);
            h = gSndPreview;
            if (h == -1) {
                h = gSndPreview = SfxPlay(10, 0x7F);
            }
            func_80014368(gSndWorld, h, 0x7F);
        }
    } else {
        SfxStop(gSndPreview);
        gSndPreview = -1;
        gSndPreviewStopTime = t;
    }
    gSndPreviewOn = 0;
    gSndPreviewMaster = 0;
}

void SndPreviewStop(void) {
    gSndPreviewMaster = 0;
    gSndPreviewOn = 0;
    SfxStop(gSndPreview);
    gSndPreview = -1;
}

void MenuSoundHandle(Scene *m) {
    SoundSettingsApply(&((GameSettings *)m->m_shared)->m_sound);
    SndPreviewUpdate();
}

void MenuSoundClose(Scene *m, int b) {
    u8 *p;

    if (!b) {
        p = (u8 *)m->m_varSaved + m->m_localWords * 4 + 8;
    } else {
        p = (u8 *)m->m_shared;
    }
    SoundSettingsApply((SoundSettings *)(p + 0xE0));
    SndPreviewStop();
}

void MenuOptionHandle(Scene *m) {
    SoundSettingsApply((SoundSettings *)(m->m_varBuf + 0x40));
    SndPreviewUpdate();
}

// The address passed is set in both branches: the two sets are merged into
// one la after the join (cross-jumping, after combine), so the 0xE0 stays an
// addiu of its own in the call's delay slot, as the original's. Set once
// after the if, GCC folds the offset into the la. The copies' address is one
// la in each branch through the small alias gGameSoundSmall.
/* Seven words saved, or restored. */
void MenuOptionClose(Scene *m, int b) {
    u8 *p = m->m_varBuf;
    u8 *q;

    if (!b) {
        *(SoundSettings *)(p + 0x40) = *(SoundSettings *)&gGameSoundSmall;
        q = (u8 *)&gGameSettingsSmall;
    } else {
        *(SoundSettings *)&gGameSoundSmall = *(SoundSettings *)(p + 0x40);
        q = (u8 *)&gGameSettingsSmall;
    }
    SoundSettingsApply((SoundSettings *)(q + 0xE0));
    SndPreviewStop();
}

// A point on the screen
struct Pt71 {
    short x;
    short y;
};

/* The pointer on the card screen: the line from the selected slot's object
 * to the cursor's, and the cursor's colour by whether the slot is used. */
// The link is ADD_PRIM_E: as ADD_PRIM (a do { } while (0)), the link word and
// the shifted pointer took $a0 and $v1 where the original has $a1 and $a0.
void MenuWorldEndDraw(Scene *m) {
    ScenePage *n;

    if (m->m_state == 1 || m->m_state == 4) {
        n = m->m_prev;
    } else {
        n = m->m_page;
    }
    if (!strnicmp(n->m_name, D_800C9CF0, 5)) {
        Spr71 *s = (Spr71 *)n->m_data;
        Cobjet *from = CobjetListFind(n->m_objects, D_800C9CF8, 6);
        Cobjet *to = CobjetListFind(n->m_objects, D_800C9D00, 4);
        SceneList *r = PageFindList(n, D_800C9D08);
        Cobjet *cur = CobjetListFind(n->m_objects, D_800C9D14, 6);
        WidgetList *k = PageGroupList(n, 1, 0);
        Cobjet *at;
        Pt71 pt[2];
        u_long *p;
        u_long *ot;

        if (s) {
            s->m_140 = k->m_focus;
        }
        at = k->m_widgets[k->m_focus]->m_object;
        ((CobjetVFonts *)to)->m_text->m_model = ((CobjetVFonts *)at)->m_text->m_model;
        if (((int *)r->m_data)[k->m_focus]) {
            PageSetSprite(n, cur, 0x442FD9B);
        } else {
            PageSetSprite(n, cur, 0x2F6FAE58);
        }
        {
            Pt71 *pa = &pt[0];
            Pt71 *pb;

            CobjetScreenPosition(&gCamera->m_view, from, (long *)pa);
            pb = &pt[1];
            CobjetScreenPosition(&gCamera->m_view, at, (long *)pb);
            p = (u_long *)gPacketNext;
            p[0] = 0x06000000;
            p[6] = 0x55555555;
            p[1] = 0x4CFFFFFF;
            p[2] = ((pt[1].x - 2) & 0xFFFF) | ((pb->y - 1) << 16);
            p[3] = ((pb->y - 1) << 16) | 0x118;
            p[4] = (pa->y << 16) | 0x118;
            p[5] = ((pt[0].x + 12) & 0xFFFF) | (pa->y << 16);
        }
        ADD_PRIM_E(gOt + 1, gPacketNext);
        gPacketNext += 0x1C;
    }
}

/* The sprite's frame drawn, if it changed. */
void MenuWorldDisp(Scene *m) {
    ScenePage *n;
    Spr71 *s;

    if (m->m_state == 1 || m->m_state == 4) {
        n = m->m_prev;
    } else {
        n = m->m_page;
    }
    s = (Spr71 *)n->m_data;
    if (s) {
        int i = s->m_140;

        if (i != s->m_13C) {
            func_80087468(s->m_120, s->m_a[i], 0, s->m_12C, s->m_130, s->m_b[i]);
            s->m_13C = i;
        }
    }
}

/* The sprite's frame drawn from its second half, if it changed. */
void MenuSrDisp(Scene *m) {
    ScenePage *n;
    Spr71 *s;

    if (m->m_state == 1 || m->m_state == 4) {
        n = m->m_prev;
    } else {
        n = m->m_page;
    }
    s = (Spr71 *)n->m_data;
    if (s) {
        int i = s->m_140;

        if (i != s->m_13C) {
            func_80087468(s->m_120, s->m_c[i], 0, s->m_12C, s->m_130, s->m_d[i]);
            s->m_13C = i;
        }
    }
}

void MenuWorldOpen(Scene *m) {
    ScenePage *n = m->m_page;
    GameSettings *o = (GameSettings *)m->m_shared;
    Spr71 *s = (Spr71 *)n->m_data;
    SceneList *r;
    PageEvent *y;
    int k;

    PageFindList(n, D_800C9D1C);
    s->m_13C = -1;
    if (!o->m_08) {
        k = o->m_114[12];
        r = PageFindList(n, D_800C9D1C);
    } else {
        k = o->m_114[13];
        r = PageFindList(n, D_800C9D28);
    }
    if (k) {
        y = PageFindEventSeq(n, (char *)&((Item32 *)r->m_data)[k - 1]);
        SeqStart(y->m_seq, 1, 0, -1);
    } else {
        y = PageFindEventSeq(n, (char *)r->m_data);
        SeqStart(y->m_seq, 1, 1, -1);
    }
}

void MenuDragsterOpen(Scene *m) {
    Spr71 *s = (Spr71 *)m->m_page->m_data;

    DrawSync(0);
    func_80087468(s->m_120, s->m_c[17], 1, s->m_12C, s->m_130, s->m_d[17]);
    func_80087468(s->m_120, s->m_c[16], 1, s->m_134, s->m_138, s->m_d[16]);
}

void MenuTrialOpen(Scene *m) {
    Spr71 *s = (Spr71 *)m->m_page->m_data;

    DrawSync(0);
    func_80087468(s->m_120, s->m_c[12], 1, s->m_12C, s->m_130, s->m_d[12]);
    func_80087468(s->m_120, s->m_c[11], 1, s->m_134, s->m_138, s->m_d[11]);
}

void MenuTrafficOpen(Scene *m) {
    Spr71 *s = (Spr71 *)m->m_page->m_data;

    DrawSync(0);
    func_80087468(s->m_120, s->m_c[15], 1, s->m_12C, s->m_130, s->m_d[15]);
    func_80087468(s->m_120, s->m_c[14], 1, s->m_134, s->m_138, s->m_d[14]);
}

/* The game's state set up once: counters, the cards, the tracks' laps. */
// gDisplayTable and gGameState are declared small (gGameStateSmall), so their addresses are one la
// at each use, as the original's. The counter's result is held in a local and
// stored after the two flags (0 first): stored straight from the call, the last
// call's stack arguments came out in other registers and order.
int func_8009FE70(void) {
    int r;

    SfxInit();
    CobjetAnglesClear();
    D_800C8DC0 = 0;
    gHud = HudListInit(__builtin_new(0xC));
    HudListAlloc(gHud, 0x40);
    HudTextPoolAlloc(gHudTexts, 0x10, 0x400);
    r = DbLoad();
    GameStateSetFlagPtrs((GameState *)&gGameStateSmall);
    if (r) {
        if (D_800C6710_->m_00 == 0x12) {
            int i;

            for (i = 0; i < 0x12; i++) {
                D_800C9EF0_[i] = D_800C6710_->m_04[i].m_18;
            }
        }
        int t = DisplayTableFind(&gDisplayTable, DisplayTableGet(&gDisplayTable, 0));
        D_800D5F6C = 0;
        D_800D5FC8 = -1;
        D_800CBF20 = t;
        r = ModuleRunnerPost(gModuleRunner, 2, -1, 2, 0x11, 2, &D_800CBF20, 7) != 0;
    }
    return r;
}

/* A data file's name (Data\DB_D_n.sdf), made by its first user. */
char *DbFileName(void) {
    if (!gDbFileName) {
        int v;

        gDbFileName = (char *)__builtin_vec_new(16);
        strncpy(gDbFileName, gDbFileNameFormat, 16);
        gDbFileName[15] = 0;
        gDbFileName[8] = 'D';
        if (D_800BC888 && D_800BC888->m_00 == 0x12345670) {
            v = D_800BC888->m_04;
        } else {
            v = D_800C9D40;
        }
        gDbFileName[10] = v + '0';
    }
    return gDbFileName;
}

char *func_800A006C(char *p) {
    *p = 0;
    return p;
}

/* A name of up to three characters copied. */
int func_800A0078(char *d, char *s) {
    int r = 0;

    if (s && *(s8 *)s) {
        if (strlen(s) < 4) {
            strncpy(d, s, 4);
            d[3] = 0;
            r = 1;
        }
    }
    return r;
}

Record *RecordInit(Record *e) {
    func_800A006C(e->m_name);
    RecordClear(e);
    return e;
}

void RecordClear(Record *e) {
    e->m_value = -1;
    e->m_0A = -1;
    e->m_08 = -1;
    e->m_name[0] = 0;
}

void func_800A013C(Record *e) {
    e->m_08 = -1;
}

RecordTable *RecordTableInit(RecordTable *g) {
    int i;
    Record *e = g->m_best;

    for (i = 4; i != -1; i--) {
        RecordInit(e);
        e++;
    }
    RecordInit(&g->m_one);
    g->m_lowFirst = 1;
    RecordTableClear(g);
    return g;
}

void RecordTableClearBest(RecordTable *g) {
    int i;

    for (i = 4; i >= 0; i--) {
        RecordClear(&g->m_best[i]);
    }
}

void RecordTableClearOne(RecordTable *g) {
    RecordClear(&g->m_one);
}

void RecordTableClear(RecordTable *g) {
    RecordTableClearBest(g);
    RecordTableClearOne(g);
}

void func_800A0248(RecordTable *g) {
    int i = 5;
    Record *e = g->m_best;

    for (; i != 0; i--) {
        func_800A013C(e);
        e++;
    }
    func_800A013C(&g->m_one);
}

/* A value put in the group's table of five in its order, the entries after
 * it moved down one; 0 if it doesn't go in. */
// The search loops are written with gotos (a while or a for is rotated, the
// counter's increment duplicated): the ascending one keeps the value read by
// the -1 test in x and jumps back to its compare, the descending one a
// do-while; the chunk's -fno-cse-follow-jumps makes it read its first entry
// again. The copy loop has its own `if (i < 4)`: with only the for's guard,
// j = 4 is set before the guard's branch and takes its delay slot, where the
// original has r = 1.
int RecordTableInsert(RecordTable *g, u32 a, char *name, int d, int e) {
    int r = 0;

    if (a != (u32)-1) {
        int i = 0;
        Record *p = g->m_best;
        int j;
        u32 x;

        if (~p->m_value) {
            if (g->m_lowFirst) {
                x = p->m_value;
            up:
                if (x < a) {
                    p++;
                    if (++i >= 5) {
                        goto out;
                    }
                    x = p->m_value;
                    if (!~x) {
                        goto end;
                    }
                    goto up;
                }
            } else {
                if (a < (u32)p->m_value) {
                    do {
                        p++;
                        if (++i >= 5) {
                            goto out;
                        }
                        x = p->m_value;
                    } while (~x && a < x);
                }
            }
        }
    end:
        if (i < 5) {
            r = 1;
            if (i < 4) {
                for (j = 4; i < j; j--) {
                    Record *q = &g->m_best[j];

                    q->m_value = q[-1].m_value;
                    *(int *)q->m_name = *(int *)q[-1].m_name;
                    q->m_08 = q[-1].m_08;
                    q->m_0A = q[-1].m_0A;
                }
            }
            g->m_best[i].m_0A = d;
            g->m_best[i].m_value = a;
            g->m_best[i].m_08 = e;
            *(int *)g->m_best[i].m_name = *(int *)name;
        }
    }
out:
    return r;
}

/* The last entry set, if it's empty or the value goes the group's way. */
int RecordTableSetOne(RecordTable *g, u32 a, char *name, int d, int e) {
    int r = 0;
    u32 t = g->m_one.m_value;

    if (t == (u32)-1 || (a < t && g->m_lowFirst) || (t < a && !g->m_lowFirst)) {
        g->m_one.m_value = a;
        g->m_one.m_0A = d;
        g->m_one.m_08 = e;
        *(int *)g->m_one.m_name = *(int *)name;
        r = 1;
    }
    return r;
}

/* The data file (Data\DB_D_n.sdf, DbFileName) loaded, its 11 roots to these globals. */
int DbLoad(void) {
    void *t[11];
    void **p = t;

    t[0] = &D_800C9EE0;
    t[1] = &D_800C9EE4;
    t[2] = gChampionships;
    t[3] = &D_800C9EEC;
    t[4] = &D_800C9EF0;
    t[5] = &D_800C9EF4;
    t[6] = &D_800C9EF8;
    t[7] = &D_800C9EFC;
    t[8] = &gKernTables;
    t[9] = &D_800C6710;
    t[10] = &D_800C9EDC;
    DbFileName();
    return SdfLoad(gDbFileName, p, 11, 0, 0, 0, 0) != 0;
}

/* n bytes copied backwards. */
void MemCopyBack(u8 *d, u8 *s, int n) {
    d += n;
    s += n;
    while (n) {
        *--d = *--s;
        n--;
    }
}

/* LZ data unpacked: 8 flags to a byte, a literal byte or a 12-bit distance
 * and a 4-bit length (+3). */
void LzssDecompress(u8 *src, u8 *dst) {
    int bits = 0;
    int flags = 0;
    int dist;

    do {
        flags >>= 1;
        if (!bits) {
            bits = 8;
            flags = *src++;
        }
        bits--;
        if (flags & 1) {
            *dst++ = *src++;
            dist = 1;
        } else {
            int w = src[0] | (src[1] << 8);
            u8 *from;
            int k;

            dist = w & 0xFFF;
            src += 2;
            if (!dist) {
                return;
            }
            w = (w >> 12) + 3;
            from = dst - dist;
            k = (u32)from & 3;
            if (k) {
                k = 4 - k;
                w -= k;
                do {
                    *dst++ = *from++;
                } while (--k);
            }
            k = w;
            if (dist >= 5) {
                k &= 3;
                w >>= 2;
                while (w) {
                    u32 t = *(u32 *)from;

                    from += 4;
                    // in C, GCC decrements w before the store
                    STORE_UNALIGNED(dst, t);
                    dst += 4;
                    w--;
                }
            }
            while (k) {
                *dst++ = *from++;
                k--;
            }
        }
    } while (dist);
}

void OpenMainArchive(void) {
    gArchive[0] = OpenArchive("\\MR3.DAT;1", 0);
}

void *LoadFile(char *name, void *buf, int *size) {
    u8 *res;
    int len = FindEntry(gArchive[0], name)->m_size;
    int own = 0;

    if (!buf) {
        int avail;

        own = 1;
        avail = func_800B5A1C() - 16;
        res = (u8 *)malloc(avail);
        buf = (void *)((u32)(res + avail - len - 0x800) & ~3);
    }
    LoadEntry(gArchive[0], name, buf, 0);
    if (*(int *)buf == 0x53535A4C) {
        if (own) {
            len = ((int *)buf)[1];
            LzssDecompress((u8 *)buf + 8, res);
        } else {
            int n = ((int *)buf)[1];
            int k = len - 0x1400;
            u8 *d = (u8 *)buf + ((n - k) & ~3);

            MemCopyBack(d, (u8 *)buf, len);
            LzssDecompress(d + 8, (u8 *)buf);
            len = n;
        }
    } else if (own) {
        memcpy(res, buf, len);
    }
    if (own) {
        res = (u8 *)func_800B5730(res, len);
    }
    if (size) {
        *size = len;
    }
    return res;
}

ChampProgress *ChampProgressInit(ChampProgress *p) {
    ChampProgressClear(p);
    return p;
}

void ChampProgressClear(ChampProgress *p) {
    p->m_stage = 0;
    p->m_race = 0;
    p->m_place[0] = 0;
    p->m_place[1] = 0;
    p->m_place[2] = 0;
}

Seat *SeatInit(Seat *p) {
    SeatClear(p);
    return p;
}

void SeatClear(Seat *p) {
    p->m_01 = 0;
    p->m_kind = 0;
    p->m_02 = 0;
}

/* The sound's settings applied: a mode, then six volumes in percent. */
void SoundSettingsApply(SoundSettings *s) {
    SfxSetOutput(s->m_mode);
    SfxSetVolume(5, s->m_volume[0] * 63 / 100);
    SfxSetVolume(0, s->m_volume[1] * 63 / 100);
    SfxSetVolume(2, s->m_volume[3] * 63 / 100);
    SfxSetVolume(3, s->m_volume[4] * 63 / 100);
    SfxSetVolume(1, s->m_volume[2] * 63 / 100);
    SfxSetVolume(6, s->m_volume[5] * 63 / 100);
}

/* The player's setup saved for the current cell, or 0 (when racing, or past the 11th row). */
MotorSetup *GameStateCurrentSetup(GameState *c) {
    MotorSetup *r;
    int k;

    if (c->m_16A4 == 1) {
        goto none;
    }
    k = c->m_track;
    if (k >= 11) {
        return 0;
    }
    if (!c->m_settings.m_150 || c->m_mode == 4) {
    none:
        return 0;
    }
    if (c->m_settings.m_byTrack) {
        r = &c->m_trackSetups[k][c->m_16B8 + c->m_169C * 8];
    } else {
        int t[3] = {2, 1, 0};
        int j = t[D_800C6710a[0]->m_04[k].m_18 - 1];

        r = &c->m_setups[c->m_16B8 + c->m_169C * 8 + j * 16];
    }
    return r;
}

/* The settings' defaults: words of the block from 0 to 0x150 (the championships' progress, past the first 15), the three blocks of five reset between them. */
void GameSettingsDefaults(GameSettings *t) {
    int *w = (int *)t;
    unsigned int i;

    w[0] = 0;
    w[1] = 2;
    w[2] = 0;
    w[3] = 7;
    w[4] = 7;
    w[5] = 0;
    w[6] = 0;
    w[7] = 16;
    w[9] = 14;
    w[8] = 11;
    w[10] = 0;
    w[12] = 0;
    w[11] = 0;
    w[13] = 0;
    w[14] = 0;
    for (i = 0; i < 3; i++) {
        ChampProgressClear(&t->m_champ[i]);
    }
    w[31] = 0;
    w[30] = 0;
    w[32] = 0;
    w[33] = 1;
    w[34] = 1;
    w[35] = 0;
    w[36] = 0;
    w[37] = 1;
    w[38] = 1;
    w[39] = 0;
    w[40] = 0;
    w[41] = 0;
    w[42] = 0;
    w[43] = 0;
    w[44] = 0;
    w[45] = 0;
    w[46] = 0;
    w[47] = 0;
    w[48] = 0;
    w[49] = 0;
    w[50] = 0;
    w[51] = 0;
    w[52] = 0;
    w[53] = 0;
    w[54] = 0;
    w[55] = 0;
    w[56] = 1;
    w[57] = 100;
    w[58] = 60;
    w[59] = 100;
    w[60] = 100;
    w[61] = 100;
    w[62] = 100;
    w[63] = 0;
    w[64] = 14;
    w[65] = 1;
    w[66] = 0;
    w[67] = 1;
    w[68] = 1;
    w[69] = -1;
    w[70] = -1;
    w[71] = -1;
    w[72] = -1;
    w[73] = 0;
    w[74] = 0;
    w[83] = -1;
    w[84] = 0;
}

GameSettings *GameSettingsInit(GameSettings *t) {
    int i;
    ChampProgress *p = t->m_champ;

    for (i = 2; i != -1; i--) {
        ChampProgressInit(p);
        p++;
    }
    GameSettingsDefaults(t);
    return t;
}

int func_800A0CBC(GameState *c) {
    return 1;
}

void GameStateReset(GameState *c) {
    c->m_b2 = 0;
    c->m_b1 = 1;
    c->m_b0 = 0;
    c->m_b3 = 0;
    c->m_b5 = 0;
    c->m_b4 = 0;
    GameSettingsDefaults(&c->m_settings);
    RecordTableClear(&c->m_15D8);
    c->m_00 = 0x18;
    c->m_16CC = 0;
    c->m_16D4 = 0;
    c->m_15AC = 0;
    c->m_cheats = 0;
    c->m_1740 = 0;
}

int GameStateRaceDone(GameState *c) {
    int r = 0;

    func_800A164C(&c->m_raceFlags);
    if (c->m_mode == 8 || c->m_1730 != -1) {
        r = GameStateChampRaceDone(c);
    } else if (c->m_mode == 4) {
        r = func_800A1170(c);
    }
    return r;
}

/* A directory chosen, if it has that file. */
int GameStateChampChoose(GameState *c, int a, int b) {
    int r = 0;
    GameSettings *t = &c->m_settings;
    ChampProgress *p;

    ChampionshipGet(a);
    p = ChampProgressGet(a);
    if (p->m_place[b] >= 0) {
        t->m_curChamp = a;
        p->m_stage = b;
        p->m_race = 0;
        GameStateClearPoints(c);
        r = 1;
    }
    return r;
}

int GameStateChampRaceDone(GameState *c) {
    GameSettings *t = &c->m_settings;
    int fd;

    c->m_settings.m_150 = 2;
    if (c->m_settings.m_flagIndex != -1) {
        *c->m_flagPtrs[c->m_settings.m_flagIndex] = 1;
    }
    fd = c->m_1730;
    if (fd != -1) {
        c->m_1730 = -1;
        c->m_mode = 8;
    } else if (c->m_162C) {
        int dir = t->m_curChamp;
        Championship *d = ChampionshipGet(dir);
        ChampProgress *p = ChampProgressGet(dir);
        int k = p->m_stage;

        if (ChampAtLastRace(d, p)) {
            int r = GameStateRankOf(c, 0);

            if (r < 3) {
                c->m_raceFlags |= 1;
                p->m_place[k] = r + 1;
                if (k < 2 && p->m_place[k + 1] == fd) {
                    p->m_place[k + 1] = 0;
                }
                if (ChampAtLastStage(p)) {
                    ChampProgress *a, *b, *e;

                    c->m_raceFlags |= 8;
                    a = ChampProgressGet(0);
                    b = ChampProgressGet(1);
                    e = ChampProgressGet(2);
                    if (a->m_place[0] > 0 && a->m_place[1] > 0 && a->m_place[2] > 0 &&
                        b->m_place[0] > 0 && b->m_place[1] > 0 && b->m_place[2] > 0 &&
                        !c->m_settings.m_thirdChamp) {
                        c->m_settings.m_thirdChamp = 1;
                        if (e->m_place[0] == -1) {
                            e->m_place[0] = 0;
                        }
                    }
                }
            } else {
                c->m_raceFlags |= 2;
                GameStateChampChoose(c, t->m_curChamp, k);
            }
            if ((c->m_raceFlags >> 1) & 1) {
            } else if (k < 2) {
                GameStateChampChoose(c, t->m_curChamp, k + 1);
            }
        } else {
            p->m_race++;
            c->m_settings.m_150 = 5;
        }
    }
    GameStateRankOf(c, 0);
    if (c->m_162C && !c->m_settings.m_tracks[c->m_track]) {
        D_800D5F10[0] = c->m_track;
        c->m_settings.m_tracks[c->m_track] = 1;
    }
    return 0;
}

/* This chunk's .data (0x800C9CD8), its two files': the sound preview's
 * part (the card file's name, the preview's state, a word chunk_27 and
 * chunk_70 read, its pages' names, then two words nothing reads), and from
 * 0x800C9D3C the game state's part (the file of the strings in .rodata):
 * words chunk_72, 26, 27, 71 and 05/27b/65 read (D_800C9D3D, chunk_26's, a
 * second name in the first), the game modes' table (nothing reads it), the
 * tracks' short names (chunk_28 and chunk_29 read the table), the game
 * state's words (gamestate.h) and the data file's name. All declared above
 * or second names. */
char D_800C9CD8[] = "MRWT";
int gSndPreview = -1;
int gSndPreviewStopTime = 0;
s8 gSndPreviewOn = 0;
s8 gSndPreviewMaster = 0;
int D_800C9CEC = 0;
char D_800C9CF0[] = "WORLD";
char D_800C9CF8[] = "f_blk2";
char D_800C9D00[] = "f_t0";
char D_800C9D08[] = "TabInt03";
char D_800C9D14[] = "f_MOTO";
char D_800C9D1C[] = "SelWorld";
char D_800C9D28[] = "SelWorld2";
int D_800C9D34[2] = {-1, 0};

u8 D_800C9D3C_def[4] __asm__("D_800C9D3C") = {0, 0, 0, 0};
__asm__(".globl D_800C9D3D");
SECOND_NAME("D_800C9D3D", "D_800C9D3C + 1");
int D_800C9D40_def[8] __asm__("D_800C9D40") = {0, -1, 0, -1, 0, -1, 0, -1};
int D_800C9D60[5] = {-1, -1, -1, -1, -1};
u8 D_800C9D74[12] = {0, 0, 0, 0, 0x30, 0x75, 0, 0, 0, 0, 0, 0};
char D_800C9D80[] = "FreeStyle";
char D_800C9D8C[] = "Traffic";
char D_800C9D94[] = "Trial";
char D_800C9D9C[] = "Dragster";
char D_800C9DA8[] = "QuickArcade";
char D_800C9DB4[] = "Training";
char D_800C9DC0[] = "TimeAttack";
char D_800C9DCC[] = "SingleRace";
char D_800C9DD8[] = "Championship";
char D_800C9DE8[] = "TrainingWithShadow";
struct GameMode71 {
    int m_id;
    char *m_name;
};
GameMode71 gGameModeNames[10] = {
    {0, D_800C9D80}, {1, D_800C9D8C}, {2, D_800C9D94}, {3, D_800C9D9C}, {4, D_800C9DA8},
    {5, D_800C9DB4}, {6, D_800C9DC0}, {7, D_800C9DCC}, {8, D_800C9DD8}, {9, D_800C9DE8},
};
char D_800C9E4C[] = "Sdf";
char D_800C9E50[] = "Suz";
char D_800C9E54[] = "Bar";
char D_800C9E58[] = "Chi";
char D_800C9E5C[] = "Rey";
char D_800C9E60[] = "Usa";
char D_800C9E64[] = "Sac";
char D_800C9E68[] = "Eas";
char D_800C9E6C[] = "IdM";
char D_800C9E70[] = "IM2";
char D_800C9E74[] = "IM3";
char D_800C9E78[] = "Tri";
char D_800C9E7C[] = "Tr2";
char D_800C9E80[] = "FSt";
char D_800C9E84[] = "Tfc";
char D_800C9E88[] = "Tf2";
char D_800C9E8C[] = "Dr1";
char D_800C9E90[] = "Dr2";
char *D_800C9E94[18] = {
    D_800C9E4C, D_800C9E50, D_800C9E54, D_800C9E58, D_800C9E5C, D_800C9E60,
    D_800C9E64, D_800C9E68, D_800C9E6C, D_800C9E70, D_800C9E74, D_800C9E78,
    D_800C9E7C, D_800C9E80, D_800C9E84, D_800C9E88, D_800C9E8C, D_800C9E90,
};
int D_800C9EDC = 0;
int D_800C9EE0 = 0;
int D_800C9EE4 = 0;
Championship *gChampionships_def[1] __asm__("gChampionships") = {0};
int D_800C9EEC = 0;
int D_800C9EF0 = 0;
int D_800C9EF4 = 0;
int D_800C9EF8 = 0;
int D_800C9EFC = 0;
char *gDbFileName = 0;
char gDbFileNameFormat[] = "Data\\DB_X_X.sdf";
