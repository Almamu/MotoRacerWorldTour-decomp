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
extern int D_800C9EDC, D_800C9EE0, D_800C9EE4, D_800C9EF0, D_800C9EF4, D_800C9EF8, D_800C9EFC;
extern int D_800C6710;
extern Lvl71 *D_800C6710_ asm("D_800C6710");   // also read here as a pointer
extern Lvl71 *D_800C6710a[] asm("D_800C6710"); // and as an array (loaded split)
extern int *D_800C9EF0_ asm("D_800C9EF0");     // also read here as a pointer
extern int D_800C8DC0, D_800D5FC8, D_800D5F6C, D_800CBF20;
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

#include "common.h"
#include "psyq.h"
#include "langimg/display.h"
#include "langimg/strutil.h"
#include "langimg/archive.h"
#include "langimg/vrm.h"
#include "langimg/loading.h"
#include "langimg/gamestate.h"

/* The game state's functions (gamestate.h), the start-up and the loading
 * screens, the CD reader (docs/matching/issue-73-langimg-chunk72.md) */

extern "C" {

extern int D_800C9F34;
extern int gGameCurChamp[];         // not one of the small globals
extern ChampProgress gGameChamps[]; // gGameState's m_settings.m_champ
void func_80015210(void);
void func_800152E4(void);
void func_80014CB8(void);
int _card_chan(void);
extern int D_800C9D60[];
extern int *D_800C9EEC[]; // an array: its address is taken apart (lui, then lw %lo)
extern int D_800BC88C[];  // where m_flagPtrs[0] and [3] point
extern int D_800D4958[];  // gGameState's m_settings.m_flags[4]

int TestEvent(int ev);
int CdInit(void);
void func_800A7660(int a);
void func_80015684(int a);
int func_80015650(void);
extern int *D_800C9F30;
extern char *D_800CC030[];

void func_800A1B54(void);
extern int D_800D4790[];
void qsort(void *base, int n, int size, int (*cmp)(int *, int *));

int DisableEvent(int ev);
int CloseEvent(int ev);
int printf(const char *fmt, ...);
// A work buffer (chunk_58's Buf58)
struct Buf72 {
    void *m_00;
    int m_04;
    int m_08;
};
Buf72 *func_80086E68(Buf72 *b);
void func_80086E7C(Buf72 *b, int f);
void func_80086F14(Buf72 *b, void *p, int n);
void func_80015678(void (*f)(void));
// A three-point Gouraud line (LINE_G3) as words
struct Line72 {
    u32 m_tag;
    u32 m_c0;
    u32 m_xy0;
    u32 m_c1;
    u32 m_xy1;
    u32 m_c2;
    u32 m_xy2;
};
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
void DrawPrim(void *p);
void *func_800B5730(void *p, int size);

void *__builtin_new(unsigned int n);
void func_8009793C(void);
void func_800AEBF0(int a, int b);
void func_800AFB8C(int a);
void func_800B0258(int a);
void ModuleRunnerTick(char *s, int a);
// It ends with func_80087A58's call, whose result it leaves in $v0
int func_80078C78(Display *o, int a, int b, int c, int e, int f, int g, int h, int i, ...);
extern s8 D_800C9D3C;

void func_800A1B4C(void);
void func_800A2290(void);
void func_800A22B0(void);
int func_800A22D0(void);
void func_800A22D8(void);
void func_800A22F8(int a);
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

/* The file to start at: the one asked for, within the directory. */
int func_800A1110(GameState *c) {
    c->m_1694 = 0;
    if (D_800C9D60[0] != -1) {
        int v = 0;

        if (D_800C9D60[0] >= 0) {
            int m = *D_800C9EEC[0] - 1;

            if (!(m < D_800C9D60[0])) {
                v = D_800C9D60[0];
            } else {
                v = m;
            }
        }
        c->m_1694 = v;
    }
    c->m_16C8 = 0;
    return 1;
}

/* On to the next file; past the last, every flag set. */
int func_800A1170(GameState *c) {
    int r = 0;

    if (c->m_mode == 4) {
        if (c->m_162C) {
            int n = c->m_1694;

            if (n >= *D_800C9EEC[0] - 1) {
                c->m_settings.m_tracks[0] = 1;
                c->m_settings.m_tracks[1] = 1;
                c->m_settings.m_tracks[2] = 1;
                c->m_settings.m_tracks[3] = 1;
                c->m_settings.m_tracks[4] = 1;
                c->m_settings.m_tracks[5] = 1;
                c->m_settings.m_tracks[6] = 1;
                c->m_settings.m_tracks[7] = 1;
                c->m_settings.m_tracks[8] = 1;
                c->m_settings.m_tracks[9] = 1;
                c->m_settings.m_tracks[10] = 1;
                c->m_raceFlags |= 4;
            } else {
                c->m_1694 = n + 1;
                r = 1;
            }
        } else {
            func_800A1110(c);
        }
    }
    return r;
}

void GameStateClearPoints(GameState *c) {
    int i;

    for (i = 4; i >= 0; i--) {
        c->m_points[i] = 0;
    }
}

void func_800A1248(GameState *c) {
    int i;

    for (i = 1; i >= 0; i--) {
        c->m_1728[i] = 0;
    }
}

void func_800A1268(GameState *c) {
    int i;

    for (i = 4; i >= 0; i--) {
        c->m_16EC = -1;
    }
}

/* A sort's comparison, ignoring the low 4 bits. */
int RankCompare(int *a, int *b) {
    int x = *a & ~15;
    int y = *b & ~15;

    return y - x;
}

void GameStateClearRanks(GameState *c) {
    int i;

    for (i = 4; i >= 0; i--) {
        c->m_ranks[i] = -1;
    }
}

/* The slots with a card, by their counts. */
void GameStateRank(GameState *c) {
    int n = 0;
    int i;

    GameStateClearRanks(c);
    for (i = 4; i >= 0; i--) {
        if (c->m_seats[i].m_02) {
            c->m_ranks[n++] = i | (c->m_points[i] << 8);
        }
    }
    if (n >= 2) {
        qsort(c->m_ranks, n, 4, RankCompare);
    }
    for (i = n - 1; i >= 0; i--) {
        c->m_ranks[i] &= 0xF;
    }
}

int GameStateRankOf(GameState *c, int x) {
    int i = 4;
    int *p = &c->m_ranks[4];

    do {
        if (*p-- == x) {
            return i;
        }
    } while (--i >= 0);
    return -1;
}

void GameStateSetFlagPtrs(GameState *c) {
    c->m_flagPtrs[0] = D_800BC88C;
    c->m_flagPtrs[1] = &c->m_settings.m_flags[7];
    c->m_flagPtrs[2] = &c->m_settings.m_flags[5];
    c->m_flagPtrs[3] = D_800BC88C;
    c->m_flagPtrs[4] = &c->m_settings.m_flags[8];
    c->m_flagPtrs[5] = &c->m_settings.m_flags[2];
    c->m_flagPtrs[6] = &c->m_settings.m_flags[3];
    c->m_flagPtrs[7] = &c->m_settings.m_flags[0];
    c->m_flagPtrs[8] = &c->m_settings.m_flags[6];
    c->m_flagPtrs[9] = D_800D4958;
    c->m_flagPtrs[10] = D_800D4958 - 3;
}

/* The current file's number, at the directory's last file. */
int GameStateFinalStage(GameState *c) {
    int r = -1;

    if (c->m_mode == 8) {
        Championship *d = ChampionshipCurrent();
        ChampProgress *p = ChampProgressCurrent();

        if (p->m_race >= d->m_stages[p->m_stage].m_races - 1) {
            r = c->m_settings.m_curChamp * 3 + p->m_stage;
        }
    }
    return r;
}

Championship *ChampionshipGet(int i) {
    return &gChampionships[0][i];
}

Championship *ChampionshipCurrent(void) {
    return &gChampionships[0][gGameCurChamp[0]];
}

ChampProgress *ChampProgressGet(int i) {
    return &gGameChamps[i];
}

ChampProgress *ChampProgressCurrent(void) {
    return &gGameState.m_settings.m_champ[gGameState.m_settings.m_curChamp];
}

/* At the directory's last file. */
int ChampAtLastRace(Championship *d, ChampProgress *p) {
    return p->m_race >= d->m_stages[p->m_stage].m_races - 1;
}

int ChampCurrentAtLastRace(void) {
    ChampProgress *p = ChampProgressCurrent();

    return ChampAtLastRace(ChampionshipCurrent(), p);
}

int ChampAtLastStage(ChampProgress *p) {
    return p->m_stage >= 2;
}

/* The state set up, by its first user: the settings, the records, the seats. */
void GameStateInit(void) {
    int i;
    int j;
    TrackRecords *p;
    Seat *s;

    if (++D_800D4790[0] == 1) {
        GameState *c = &gGameState;

        GameSettingsInit(&c->m_settings);
        p = c->m_records;
        for (i = 17; i != -1; i--) {
            RecordTableInit(&p->m_a);
            RecordTableInit(&p->m_b);
            p++;
        }
        s = c->m_seats;
        for (j = 4; j != -1; j--) {
            SeatInit(s);
            s++;
        }
        RecordTableInit(&c->m_15D8);
    }
}

/* The end of the game state's file, built with -G0 as the original was (no
 * $gp in its code), so its data is .data before the libraries' (0x800B887C)
 * and its uninitialized globals .bss (0x800D4788), in this order
 * (docs/data_map.md, ".bss"; definitions under their own names, so the order
 * is theirs, not the headers'). gGameState, 0x1744 bytes, is the users count
 * D_800D4790's (GameStateInit); the words nothing reads keep placeholders.
 * The names other chunks read gGameState's fields by are second names. */
extern "C" {
// archive.h: a CD read is going on (chunk_72d)
int gCdReading_def[2] asm("gCdReading") = {0, 0};

/* An arc cosine table (chunks 40, 42, 43, 62, 67) */
short gAcosTable_def[4096] asm("gAcosTable") = {
    2048, 2027, 2019, 2012, 2007, 2002, 1998, 1994, 1990, 1986, 1983, 1980, 1977, 1974, 1971, 1969,
    1966, 1963, 1961, 1959, 1956, 1954, 1952, 1950, 1948, 1946, 1944, 1942, 1940, 1938, 1936, 1934,
    1932, 1930, 1929, 1927, 1925, 1923, 1922, 1920, 1918, 1917, 1915, 1914, 1912, 1911, 1909, 1908,
    1906, 1905, 1903, 1902, 1900, 1899, 1897, 1896, 1895, 1893, 1892, 1891, 1889, 1888, 1887, 1885,
    1884, 1883, 1882, 1880, 1879, 1878, 1877, 1875, 1874, 1873, 1872, 1871, 1869, 1868, 1867, 1866,
    1865, 1864, 1862, 1861, 1860, 1859, 1858, 1857, 1856, 1855, 1854, 1852, 1851, 1850, 1849, 1848,
    1847, 1846, 1845, 1844, 1843, 1842, 1841, 1840, 1839, 1838, 1837, 1836, 1835, 1834, 1833, 1832,
    1831, 1830, 1829, 1828, 1827, 1826, 1825, 1824, 1823, 1822, 1821, 1820, 1819, 1819, 1818, 1817,
    1816, 1815, 1814, 1813, 1812, 1811, 1810, 1809, 1809, 1808, 1807, 1806, 1805, 1804, 1803, 1802,
    1802, 1801, 1800, 1799, 1798, 1797, 1796, 1796, 1795, 1794, 1793, 1792, 1791, 1791, 1790, 1789,
    1788, 1787, 1786, 1786, 1785, 1784, 1783, 1782, 1782, 1781, 1780, 1779, 1778, 1778, 1777, 1776,
    1775, 1774, 1774, 1773, 1772, 1771, 1771, 1770, 1769, 1768, 1768, 1767, 1766, 1765, 1764, 1764,
    1763, 1762, 1761, 1761, 1760, 1759, 1758, 1758, 1757, 1756, 1756, 1755, 1754, 1753, 1753, 1752,
    1751, 1750, 1750, 1749, 1748, 1748, 1747, 1746, 1745, 1745, 1744, 1743, 1743, 1742, 1741, 1740,
    1740, 1739, 1738, 1738, 1737, 1736, 1736, 1735, 1734, 1734, 1733, 1732, 1731, 1731, 1730, 1729,
    1729, 1728, 1727, 1727, 1726, 1725, 1725, 1724, 1723, 1723, 1722, 1721, 1721, 1720, 1719, 1719,
    1718, 1717, 1717, 1716, 1715, 1715, 1714, 1713, 1713, 1712, 1712, 1711, 1710, 1710, 1709, 1708,
    1708, 1707, 1706, 1706, 1705, 1705, 1704, 1703, 1703, 1702, 1701, 1701, 1700, 1699, 1699, 1698,
    1698, 1697, 1696, 1696, 1695, 1694, 1694, 1693, 1693, 1692, 1691, 1691, 1690, 1690, 1689, 1688,
    1688, 1687, 1687, 1686, 1685, 1685, 1684, 1684, 1683, 1682, 1682, 1681, 1681, 1680, 1679, 1679,
    1678, 1678, 1677, 1676, 1676, 1675, 1675, 1674, 1673, 1673, 1672, 1672, 1671, 1671, 1670, 1669,
    1669, 1668, 1668, 1667, 1666, 1666, 1665, 1665, 1664, 1664, 1663, 1662, 1662, 1661, 1661, 1660,
    1660, 1659, 1658, 1658, 1657, 1657, 1656, 1656, 1655, 1655, 1654, 1653, 1653, 1652, 1652, 1651,
    1651, 1650, 1649, 1649, 1648, 1648, 1647, 1647, 1646, 1646, 1645, 1645, 1644, 1643, 1643, 1642,
    1642, 1641, 1641, 1640, 1640, 1639, 1639, 1638, 1637, 1637, 1636, 1636, 1635, 1635, 1634, 1634,
    1633, 1633, 1632, 1632, 1631, 1630, 1630, 1629, 1629, 1628, 1628, 1627, 1627, 1626, 1626, 1625,
    1625, 1624, 1624, 1623, 1623, 1622, 1621, 1621, 1620, 1620, 1619, 1619, 1618, 1618, 1617, 1617,
    1616, 1616, 1615, 1615, 1614, 1614, 1613, 1613, 1612, 1612, 1611, 1611, 1610, 1610, 1609, 1609,
    1608, 1608, 1607, 1607, 1606, 1605, 1605, 1604, 1604, 1603, 1603, 1602, 1602, 1601, 1601, 1600,
    1600, 1599, 1599, 1598, 1598, 1597, 1597, 1596, 1596, 1595, 1595, 1594, 1594, 1593, 1593, 1592,
    1592, 1591, 1591, 1590, 1590, 1589, 1589, 1589, 1588, 1588, 1587, 1587, 1586, 1586, 1585, 1585,
    1584, 1584, 1583, 1583, 1582, 1582, 1581, 1581, 1580, 1580, 1579, 1579, 1578, 1578, 1577, 1577,
    1576, 1576, 1575, 1575, 1574, 1574, 1573, 1573, 1573, 1572, 1572, 1571, 1571, 1570, 1570, 1569,
    1569, 1568, 1568, 1567, 1567, 1566, 1566, 1565, 1565, 1564, 1564, 1563, 1563, 1563, 1562, 1562,
    1561, 1561, 1560, 1560, 1559, 1559, 1558, 1558, 1557, 1557, 1556, 1556, 1556, 1555, 1555, 1554,
    1554, 1553, 1553, 1552, 1552, 1551, 1551, 1550, 1550, 1550, 1549, 1549, 1548, 1548, 1547, 1547,
    1546, 1546, 1545, 1545, 1544, 1544, 1544, 1543, 1543, 1542, 1542, 1541, 1541, 1540, 1540, 1539,
    1539, 1539, 1538, 1538, 1537, 1537, 1536, 1536, 1535, 1535, 1535, 1534, 1534, 1533, 1533, 1532,
    1532, 1531, 1531, 1530, 1530, 1530, 1529, 1529, 1528, 1528, 1527, 1527, 1526, 1526, 1526, 1525,
    1525, 1524, 1524, 1523, 1523, 1523, 1522, 1522, 1521, 1521, 1520, 1520, 1519, 1519, 1519, 1518,
    1518, 1517, 1517, 1516, 1516, 1515, 1515, 1515, 1514, 1514, 1513, 1513, 1512, 1512, 1512, 1511,
    1511, 1510, 1510, 1509, 1509, 1509, 1508, 1508, 1507, 1507, 1506, 1506, 1505, 1505, 1505, 1504,
    1504, 1503, 1503, 1502, 1502, 1502, 1501, 1501, 1500, 1500, 1499, 1499, 1499, 1498, 1498, 1497,
    1497, 1497, 1496, 1496, 1495, 1495, 1494, 1494, 1494, 1493, 1493, 1492, 1492, 1491, 1491, 1491,
    1490, 1490, 1489, 1489, 1488, 1488, 1488, 1487, 1487, 1486, 1486, 1486, 1485, 1485, 1484, 1484,
    1483, 1483, 1483, 1482, 1482, 1481, 1481, 1481, 1480, 1480, 1479, 1479, 1478, 1478, 1478, 1477,
    1477, 1476, 1476, 1476, 1475, 1475, 1474, 1474, 1473, 1473, 1473, 1472, 1472, 1471, 1471, 1471,
    1470, 1470, 1469, 1469, 1469, 1468, 1468, 1467, 1467, 1466, 1466, 1466, 1465, 1465, 1464, 1464,
    1464, 1463, 1463, 1462, 1462, 1462, 1461, 1461, 1460, 1460, 1460, 1459, 1459, 1458, 1458, 1458,
    1457, 1457, 1456, 1456, 1456, 1455, 1455, 1454, 1454, 1453, 1453, 1453, 1452, 1452, 1451, 1451,
    1451, 1450, 1450, 1449, 1449, 1449, 1448, 1448, 1447, 1447, 1447, 1446, 1446, 1445, 1445, 1445,
    1444, 1444, 1443, 1443, 1443, 1442, 1442, 1441, 1441, 1441, 1440, 1440, 1440, 1439, 1439, 1438,
    1438, 1438, 1437, 1437, 1436, 1436, 1436, 1435, 1435, 1434, 1434, 1434, 1433, 1433, 1432, 1432,
    1432, 1431, 1431, 1430, 1430, 1430, 1429, 1429, 1428, 1428, 1428, 1427, 1427, 1427, 1426, 1426,
    1425, 1425, 1425, 1424, 1424, 1423, 1423, 1423, 1422, 1422, 1421, 1421, 1421, 1420, 1420, 1420,
    1419, 1419, 1418, 1418, 1418, 1417, 1417, 1416, 1416, 1416, 1415, 1415, 1414, 1414, 1414, 1413,
    1413, 1413, 1412, 1412, 1411, 1411, 1411, 1410, 1410, 1409, 1409, 1409, 1408, 1408, 1408, 1407,
    1407, 1406, 1406, 1406, 1405, 1405, 1405, 1404, 1404, 1403, 1403, 1403, 1402, 1402, 1401, 1401,
    1401, 1400, 1400, 1400, 1399, 1399, 1398, 1398, 1398, 1397, 1397, 1397, 1396, 1396, 1395, 1395,
    1395, 1394, 1394, 1394, 1393, 1393, 1392, 1392, 1392, 1391, 1391, 1390, 1390, 1390, 1389, 1389,
    1389, 1388, 1388, 1387, 1387, 1387, 1386, 1386, 1386, 1385, 1385, 1384, 1384, 1384, 1383, 1383,
    1383, 1382, 1382, 1381, 1381, 1381, 1380, 1380, 1380, 1379, 1379, 1379, 1378, 1378, 1377, 1377,
    1377, 1376, 1376, 1376, 1375, 1375, 1374, 1374, 1374, 1373, 1373, 1373, 1372, 1372, 1371, 1371,
    1371, 1370, 1370, 1370, 1369, 1369, 1369, 1368, 1368, 1367, 1367, 1367, 1366, 1366, 1366, 1365,
    1365, 1364, 1364, 1364, 1363, 1363, 1363, 1362, 1362, 1362, 1361, 1361, 1360, 1360, 1360, 1359,
    1359, 1359, 1358, 1358, 1358, 1357, 1357, 1356, 1356, 1356, 1355, 1355, 1355, 1354, 1354, 1353,
    1353, 1353, 1352, 1352, 1352, 1351, 1351, 1351, 1350, 1350, 1349, 1349, 1349, 1348, 1348, 1348,
    1347, 1347, 1347, 1346, 1346, 1346, 1345, 1345, 1344, 1344, 1344, 1343, 1343, 1343, 1342, 1342,
    1342, 1341, 1341, 1340, 1340, 1340, 1339, 1339, 1339, 1338, 1338, 1338, 1337, 1337, 1337, 1336,
    1336, 1335, 1335, 1335, 1334, 1334, 1334, 1333, 1333, 1333, 1332, 1332, 1331, 1331, 1331, 1330,
    1330, 1330, 1329, 1329, 1329, 1328, 1328, 1328, 1327, 1327, 1327, 1326, 1326, 1325, 1325, 1325,
    1324, 1324, 1324, 1323, 1323, 1323, 1322, 1322, 1322, 1321, 1321, 1320, 1320, 1320, 1319, 1319,
    1319, 1318, 1318, 1318, 1317, 1317, 1317, 1316, 1316, 1316, 1315, 1315, 1314, 1314, 1314, 1313,
    1313, 1313, 1312, 1312, 1312, 1311, 1311, 1311, 1310, 1310, 1310, 1309, 1309, 1308, 1308, 1308,
    1307, 1307, 1307, 1306, 1306, 1306, 1305, 1305, 1305, 1304, 1304, 1304, 1303, 1303, 1303, 1302,
    1302, 1301, 1301, 1301, 1300, 1300, 1300, 1299, 1299, 1299, 1298, 1298, 1298, 1297, 1297, 1297,
    1296, 1296, 1296, 1295, 1295, 1294, 1294, 1294, 1293, 1293, 1293, 1292, 1292, 1292, 1291, 1291,
    1291, 1290, 1290, 1290, 1289, 1289, 1289, 1288, 1288, 1288, 1287, 1287, 1286, 1286, 1286, 1285,
    1285, 1285, 1284, 1284, 1284, 1283, 1283, 1283, 1282, 1282, 1282, 1281, 1281, 1281, 1280, 1280,
    1280, 1279, 1279, 1279, 1278, 1278, 1278, 1277, 1277, 1276, 1276, 1276, 1275, 1275, 1275, 1274,
    1274, 1274, 1273, 1273, 1273, 1272, 1272, 1272, 1271, 1271, 1271, 1270, 1270, 1270, 1269, 1269,
    1269, 1268, 1268, 1268, 1267, 1267, 1267, 1266, 1266, 1266, 1265, 1265, 1265, 1264, 1264, 1263,
    1263, 1263, 1262, 1262, 1262, 1261, 1261, 1261, 1260, 1260, 1260, 1259, 1259, 1259, 1258, 1258,
    1258, 1257, 1257, 1257, 1256, 1256, 1256, 1255, 1255, 1255, 1254, 1254, 1254, 1253, 1253, 1253,
    1252, 1252, 1252, 1251, 1251, 1251, 1250, 1250, 1250, 1249, 1249, 1249, 1248, 1248, 1248, 1247,
    1247, 1247, 1246, 1246, 1245, 1245, 1245, 1244, 1244, 1244, 1243, 1243, 1243, 1242, 1242, 1242,
    1241, 1241, 1241, 1240, 1240, 1240, 1239, 1239, 1239, 1238, 1238, 1238, 1237, 1237, 1237, 1236,
    1236, 1236, 1235, 1235, 1235, 1234, 1234, 1234, 1233, 1233, 1233, 1232, 1232, 1232, 1231, 1231,
    1231, 1230, 1230, 1230, 1229, 1229, 1229, 1228, 1228, 1228, 1227, 1227, 1227, 1226, 1226, 1226,
    1225, 1225, 1225, 1224, 1224, 1224, 1223, 1223, 1223, 1222, 1222, 1222, 1221, 1221, 1221, 1220,
    1220, 1220, 1219, 1219, 1219, 1218, 1218, 1218, 1217, 1217, 1217, 1216, 1216, 1216, 1215, 1215,
    1215, 1214, 1214, 1214, 1213, 1213, 1213, 1212, 1212, 1212, 1211, 1211, 1211, 1210, 1210, 1210,
    1209, 1209, 1209, 1208, 1208, 1208, 1207, 1207, 1207, 1206, 1206, 1206, 1205, 1205, 1205, 1204,
    1204, 1204, 1203, 1203, 1203, 1202, 1202, 1202, 1201, 1201, 1201, 1200, 1200, 1200, 1199, 1199,
    1199, 1198, 1198, 1198, 1197, 1197, 1197, 1196, 1196, 1196, 1195, 1195, 1195, 1194, 1194, 1194,
    1193, 1193, 1193, 1192, 1192, 1192, 1192, 1191, 1191, 1191, 1190, 1190, 1190, 1189, 1189, 1189,
    1188, 1188, 1188, 1187, 1187, 1187, 1186, 1186, 1186, 1185, 1185, 1185, 1184, 1184, 1184, 1183,
    1183, 1183, 1182, 1182, 1182, 1181, 1181, 1181, 1180, 1180, 1180, 1179, 1179, 1179, 1178, 1178,
    1178, 1177, 1177, 1177, 1176, 1176, 1176, 1175, 1175, 1175, 1174, 1174, 1174, 1173, 1173, 1173,
    1172, 1172, 1172, 1172, 1171, 1171, 1171, 1170, 1170, 1170, 1169, 1169, 1169, 1168, 1168, 1168,
    1167, 1167, 1167, 1166, 1166, 1166, 1165, 1165, 1165, 1164, 1164, 1164, 1163, 1163, 1163, 1162,
    1162, 1162, 1161, 1161, 1161, 1160, 1160, 1160, 1159, 1159, 1159, 1158, 1158, 1158, 1157, 1157,
    1157, 1157, 1156, 1156, 1156, 1155, 1155, 1155, 1154, 1154, 1154, 1153, 1153, 1153, 1152, 1152,
    1152, 1151, 1151, 1151, 1150, 1150, 1150, 1149, 1149, 1149, 1148, 1148, 1148, 1147, 1147, 1147,
    1146, 1146, 1146, 1145, 1145, 1145, 1145, 1144, 1144, 1144, 1143, 1143, 1143, 1142, 1142, 1142,
    1141, 1141, 1141, 1140, 1140, 1140, 1139, 1139, 1139, 1138, 1138, 1138, 1137, 1137, 1137, 1136,
    1136, 1136, 1135, 1135, 1135, 1134, 1134, 1134, 1134, 1133, 1133, 1133, 1132, 1132, 1132, 1131,
    1131, 1131, 1130, 1130, 1130, 1129, 1129, 1129, 1128, 1128, 1128, 1127, 1127, 1127, 1126, 1126,
    1126, 1125, 1125, 1125, 1124, 1124, 1124, 1124, 1123, 1123, 1123, 1122, 1122, 1122, 1121, 1121,
    1121, 1120, 1120, 1120, 1119, 1119, 1119, 1118, 1118, 1118, 1117, 1117, 1117, 1116, 1116, 1116,
    1115, 1115, 1115, 1115, 1114, 1114, 1114, 1113, 1113, 1113, 1112, 1112, 1112, 1111, 1111, 1111,
    1110, 1110, 1110, 1109, 1109, 1109, 1108, 1108, 1108, 1107, 1107, 1107, 1106, 1106, 1106, 1106,
    1105, 1105, 1105, 1104, 1104, 1104, 1103, 1103, 1103, 1102, 1102, 1102, 1101, 1101, 1101, 1100,
    1100, 1100, 1099, 1099, 1099, 1098, 1098, 1098, 1098, 1097, 1097, 1097, 1096, 1096, 1096, 1095,
    1095, 1095, 1094, 1094, 1094, 1093, 1093, 1093, 1092, 1092, 1092, 1091, 1091, 1091, 1090, 1090,
    1090, 1090, 1089, 1089, 1089, 1088, 1088, 1088, 1087, 1087, 1087, 1086, 1086, 1086, 1085, 1085,
    1085, 1084, 1084, 1084, 1083, 1083, 1083, 1082, 1082, 1082, 1082, 1081, 1081, 1081, 1080, 1080,
    1080, 1079, 1079, 1079, 1078, 1078, 1078, 1077, 1077, 1077, 1076, 1076, 1076, 1075, 1075, 1075,
    1074, 1074, 1074, 1074, 1073, 1073, 1073, 1072, 1072, 1072, 1071, 1071, 1071, 1070, 1070, 1070,
    1069, 1069, 1069, 1068, 1068, 1068, 1067, 1067, 1067, 1067, 1066, 1066, 1066, 1065, 1065, 1065,
    1064, 1064, 1064, 1063, 1063, 1063, 1062, 1062, 1062, 1061, 1061, 1061, 1060, 1060, 1060, 1059,
    1059, 1059, 1059, 1058, 1058, 1058, 1057, 1057, 1057, 1056, 1056, 1056, 1055, 1055, 1055, 1054,
    1054, 1054, 1053, 1053, 1053, 1052, 1052, 1052, 1052, 1051, 1051, 1051, 1050, 1050, 1050, 1049,
    1049, 1049, 1048, 1048, 1048, 1047, 1047, 1047, 1046, 1046, 1046, 1045, 1045, 1045, 1045, 1044,
    1044, 1044, 1043, 1043, 1043, 1042, 1042, 1042, 1041, 1041, 1041, 1040, 1040, 1040, 1039, 1039,
    1039, 1038, 1038, 1038, 1038, 1037, 1037, 1037, 1036, 1036, 1036, 1035, 1035, 1035, 1034, 1034,
    1034, 1033, 1033, 1033, 1032, 1032, 1032, 1031, 1031, 1031, 1031, 1030, 1030, 1030, 1029, 1029,
    1029, 1028, 1028, 1028, 1027, 1027, 1027, 1026, 1026, 1026, 1025, 1025, 1025, 1024, 1024, 1024,
    1024, 1023, 1023, 1023, 1022, 1022, 1022, 1021, 1021, 1021, 1020, 1020, 1020, 1019, 1019, 1019,
    1018, 1018, 1018, 1017, 1017, 1017, 1016, 1016, 1016, 1016, 1015, 1015, 1015, 1014, 1014, 1014,
    1013, 1013, 1013, 1012, 1012, 1012, 1011, 1011, 1011, 1010, 1010, 1010, 1009, 1009, 1009, 1009,
    1008, 1008, 1008, 1007, 1007, 1007, 1006, 1006, 1006, 1005, 1005, 1005, 1004, 1004, 1004, 1003,
    1003, 1003, 1002, 1002, 1002, 1002, 1001, 1001, 1001, 1000, 1000, 1000, 999,  999,  999,  998,
    998,  998,  997,  997,  997,  996,  996,  996,  995,  995,  995,  995,  994,  994,  994,  993,
    993,  993,  992,  992,  992,  991,  991,  991,  990,  990,  990,  989,  989,  989,  988,  988,
    988,  988,  987,  987,  987,  986,  986,  986,  985,  985,  985,  984,  984,  984,  983,  983,
    983,  982,  982,  982,  981,  981,  981,  980,  980,  980,  980,  979,  979,  979,  978,  978,
    978,  977,  977,  977,  976,  976,  976,  975,  975,  975,  974,  974,  974,  973,  973,  973,
    973,  972,  972,  972,  971,  971,  971,  970,  970,  970,  969,  969,  969,  968,  968,  968,
    967,  967,  967,  966,  966,  966,  965,  965,  965,  965,  964,  964,  964,  963,  963,  963,
    962,  962,  962,  961,  961,  961,  960,  960,  960,  959,  959,  959,  958,  958,  958,  957,
    957,  957,  957,  956,  956,  956,  955,  955,  955,  954,  954,  954,  953,  953,  953,  952,
    952,  952,  951,  951,  951,  950,  950,  950,  949,  949,  949,  949,  948,  948,  948,  947,
    947,  947,  946,  946,  946,  945,  945,  945,  944,  944,  944,  943,  943,  943,  942,  942,
    942,  941,  941,  941,  941,  940,  940,  940,  939,  939,  939,  938,  938,  938,  937,  937,
    937,  936,  936,  936,  935,  935,  935,  934,  934,  934,  933,  933,  933,  932,  932,  932,
    932,  931,  931,  931,  930,  930,  930,  929,  929,  929,  928,  928,  928,  927,  927,  927,
    926,  926,  926,  925,  925,  925,  924,  924,  924,  923,  923,  923,  923,  922,  922,  922,
    921,  921,  921,  920,  920,  920,  919,  919,  919,  918,  918,  918,  917,  917,  917,  916,
    916,  916,  915,  915,  915,  914,  914,  914,  913,  913,  913,  913,  912,  912,  912,  911,
    911,  911,  910,  910,  910,  909,  909,  909,  908,  908,  908,  907,  907,  907,  906,  906,
    906,  905,  905,  905,  904,  904,  904,  903,  903,  903,  902,  902,  902,  902,  901,  901,
    901,  900,  900,  900,  899,  899,  899,  898,  898,  898,  897,  897,  897,  896,  896,  896,
    895,  895,  895,  894,  894,  894,  893,  893,  893,  892,  892,  892,  891,  891,  891,  890,
    890,  890,  890,  889,  889,  889,  888,  888,  888,  887,  887,  887,  886,  886,  886,  885,
    885,  885,  884,  884,  884,  883,  883,  883,  882,  882,  882,  881,  881,  881,  880,  880,
    880,  879,  879,  879,  878,  878,  878,  877,  877,  877,  876,  876,  876,  875,  875,  875,
    875,  874,  874,  874,  873,  873,  873,  872,  872,  872,  871,  871,  871,  870,  870,  870,
    869,  869,  869,  868,  868,  868,  867,  867,  867,  866,  866,  866,  865,  865,  865,  864,
    864,  864,  863,  863,  863,  862,  862,  862,  861,  861,  861,  860,  860,  860,  859,  859,
    859,  858,  858,  858,  857,  857,  857,  856,  856,  856,  855,  855,  855,  855,  854,  854,
    854,  853,  853,  853,  852,  852,  852,  851,  851,  851,  850,  850,  850,  849,  849,  849,
    848,  848,  848,  847,  847,  847,  846,  846,  846,  845,  845,  845,  844,  844,  844,  843,
    843,  843,  842,  842,  842,  841,  841,  841,  840,  840,  840,  839,  839,  839,  838,  838,
    838,  837,  837,  837,  836,  836,  836,  835,  835,  835,  834,  834,  834,  833,  833,  833,
    832,  832,  832,  831,  831,  831,  830,  830,  830,  829,  829,  829,  828,  828,  828,  827,
    827,  827,  826,  826,  826,  825,  825,  825,  824,  824,  824,  823,  823,  823,  822,  822,
    822,  821,  821,  821,  820,  820,  820,  819,  819,  819,  818,  818,  818,  817,  817,  817,
    816,  816,  816,  815,  815,  815,  814,  814,  814,  813,  813,  813,  812,  812,  812,  811,
    811,  811,  810,  810,  810,  809,  809,  809,  808,  808,  808,  807,  807,  807,  806,  806,
    806,  805,  805,  805,  804,  804,  804,  803,  803,  803,  802,  802,  802,  801,  801,  800,
    800,  800,  799,  799,  799,  798,  798,  798,  797,  797,  797,  796,  796,  796,  795,  795,
    795,  794,  794,  794,  793,  793,  793,  792,  792,  792,  791,  791,  791,  790,  790,  790,
    789,  789,  789,  788,  788,  788,  787,  787,  787,  786,  786,  786,  785,  785,  785,  784,
    784,  784,  783,  783,  782,  782,  782,  781,  781,  781,  780,  780,  780,  779,  779,  779,
    778,  778,  778,  777,  777,  777,  776,  776,  776,  775,  775,  775,  774,  774,  774,  773,
    773,  773,  772,  772,  772,  771,  771,  771,  770,  770,  769,  769,  769,  768,  768,  768,
    767,  767,  767,  766,  766,  766,  765,  765,  765,  764,  764,  764,  763,  763,  763,  762,
    762,  762,  761,  761,  761,  760,  760,  759,  759,  759,  758,  758,  758,  757,  757,  757,
    756,  756,  756,  755,  755,  755,  754,  754,  754,  753,  753,  753,  752,  752,  751,  751,
    751,  750,  750,  750,  749,  749,  749,  748,  748,  748,  747,  747,  747,  746,  746,  746,
    745,  745,  744,  744,  744,  743,  743,  743,  742,  742,  742,  741,  741,  741,  740,  740,
    740,  739,  739,  739,  738,  738,  737,  737,  737,  736,  736,  736,  735,  735,  735,  734,
    734,  734,  733,  733,  733,  732,  732,  731,  731,  731,  730,  730,  730,  729,  729,  729,
    728,  728,  728,  727,  727,  727,  726,  726,  725,  725,  725,  724,  724,  724,  723,  723,
    723,  722,  722,  722,  721,  721,  720,  720,  720,  719,  719,  719,  718,  718,  718,  717,
    717,  717,  716,  716,  716,  715,  715,  714,  714,  714,  713,  713,  713,  712,  712,  712,
    711,  711,  710,  710,  710,  709,  709,  709,  708,  708,  708,  707,  707,  707,  706,  706,
    705,  705,  705,  704,  704,  704,  703,  703,  703,  702,  702,  701,  701,  701,  700,  700,
    700,  699,  699,  699,  698,  698,  698,  697,  697,  696,  696,  696,  695,  695,  695,  694,
    694,  694,  693,  693,  692,  692,  692,  691,  691,  691,  690,  690,  689,  689,  689,  688,
    688,  688,  687,  687,  687,  686,  686,  685,  685,  685,  684,  684,  684,  683,  683,  683,
    682,  682,  681,  681,  681,  680,  680,  680,  679,  679,  678,  678,  678,  677,  677,  677,
    676,  676,  676,  675,  675,  674,  674,  674,  673,  673,  673,  672,  672,  671,  671,  671,
    670,  670,  670,  669,  669,  668,  668,  668,  667,  667,  667,  666,  666,  666,  665,  665,
    664,  664,  664,  663,  663,  663,  662,  662,  661,  661,  661,  660,  660,  660,  659,  659,
    658,  658,  658,  657,  657,  657,  656,  656,  655,  655,  655,  654,  654,  653,  653,  653,
    652,  652,  652,  651,  651,  650,  650,  650,  649,  649,  649,  648,  648,  647,  647,  647,
    646,  646,  646,  645,  645,  644,  644,  644,  643,  643,  642,  642,  642,  641,  641,  641,
    640,  640,  639,  639,  639,  638,  638,  638,  637,  637,  636,  636,  636,  635,  635,  634,
    634,  634,  633,  633,  633,  632,  632,  631,  631,  631,  630,  630,  629,  629,  629,  628,
    628,  627,  627,  627,  626,  626,  626,  625,  625,  624,  624,  624,  623,  623,  622,  622,
    622,  621,  621,  620,  620,  620,  619,  619,  619,  618,  618,  617,  617,  617,  616,  616,
    615,  615,  615,  614,  614,  613,  613,  613,  612,  612,  611,  611,  611,  610,  610,  609,
    609,  609,  608,  608,  607,  607,  607,  606,  606,  606,  605,  605,  604,  604,  604,  603,
    603,  602,  602,  602,  601,  601,  600,  600,  600,  599,  599,  598,  598,  598,  597,  597,
    596,  596,  596,  595,  595,  594,  594,  594,  593,  593,  592,  592,  591,  591,  591,  590,
    590,  589,  589,  589,  588,  588,  587,  587,  587,  586,  586,  585,  585,  585,  584,  584,
    583,  583,  583,  582,  582,  581,  581,  581,  580,  580,  579,  579,  578,  578,  578,  577,
    577,  576,  576,  576,  575,  575,  574,  574,  574,  573,  573,  572,  572,  571,  571,  571,
    570,  570,  569,  569,  569,  568,  568,  567,  567,  566,  566,  566,  565,  565,  564,  564,
    564,  563,  563,  562,  562,  561,  561,  561,  560,  560,  559,  559,  559,  558,  558,  557,
    557,  556,  556,  556,  555,  555,  554,  554,  553,  553,  553,  552,  552,  551,  551,  550,
    550,  550,  549,  549,  548,  548,  548,  547,  547,  546,  546,  545,  545,  545,  544,  544,
    543,  543,  542,  542,  542,  541,  541,  540,  540,  539,  539,  538,  538,  538,  537,  537,
    536,  536,  535,  535,  535,  534,  534,  533,  533,  532,  532,  532,  531,  531,  530,  530,
    529,  529,  528,  528,  528,  527,  527,  526,  526,  525,  525,  524,  524,  524,  523,  523,
    522,  522,  521,  521,  521,  520,  520,  519,  519,  518,  518,  517,  517,  517,  516,  516,
    515,  515,  514,  514,  513,  513,  512,  512,  512,  511,  511,  510,  510,  509,  509,  508,
    508,  508,  507,  507,  506,  506,  505,  505,  504,  504,  503,  503,  503,  502,  502,  501,
    501,  500,  500,  499,  499,  498,  498,  497,  497,  497,  496,  496,  495,  495,  494,  494,
    493,  493,  492,  492,  491,  491,  491,  490,  490,  489,  489,  488,  488,  487,  487,  486,
    486,  485,  485,  484,  484,  484,  483,  483,  482,  482,  481,  481,  480,  480,  479,  479,
    478,  478,  477,  477,  476,  476,  475,  475,  474,  474,  474,  473,  473,  472,  472,  471,
    471,  470,  470,  469,  469,  468,  468,  467,  467,  466,  466,  465,  465,  464,  464,  463,
    463,  462,  462,  461,  461,  460,  460,  459,  459,  458,  458,  458,  457,  457,  456,  456,
    455,  455,  454,  454,  453,  453,  452,  452,  451,  451,  450,  450,  449,  449,  448,  448,
    447,  447,  446,  446,  445,  445,  444,  444,  443,  443,  442,  442,  441,  440,  440,  439,
    439,  438,  438,  437,  437,  436,  436,  435,  435,  434,  434,  433,  433,  432,  432,  431,
    431,  430,  430,  429,  429,  428,  428,  427,  427,  426,  426,  425,  424,  424,  423,  423,
    422,  422,  421,  421,  420,  420,  419,  419,  418,  418,  417,  417,  416,  415,  415,  414,
    414,  413,  413,  412,  412,  411,  411,  410,  410,  409,  408,  408,  407,  407,  406,  406,
    405,  405,  404,  404,  403,  402,  402,  401,  401,  400,  400,  399,  399,  398,  398,  397,
    396,  396,  395,  395,  394,  394,  393,  392,  392,  391,  391,  390,  390,  389,  389,  388,
    387,  387,  386,  386,  385,  385,  384,  383,  383,  382,  382,  381,  381,  380,  379,  379,
    378,  378,  377,  376,  376,  375,  375,  374,  374,  373,  372,  372,  371,  371,  370,  369,
    369,  368,  368,  367,  366,  366,  365,  365,  364,  363,  363,  362,  362,  361,  360,  360,
    359,  359,  358,  357,  357,  356,  356,  355,  354,  354,  353,  353,  352,  351,  351,  350,
    349,  349,  348,  348,  347,  346,  346,  345,  344,  344,  343,  342,  342,  341,  341,  340,
    339,  339,  338,  337,  337,  336,  335,  335,  334,  334,  333,  332,  332,  331,  330,  330,
    329,  328,  328,  327,  326,  326,  325,  324,  324,  323,  322,  322,  321,  320,  320,  319,
    318,  318,  317,  316,  316,  315,  314,  313,  313,  312,  311,  311,  310,  309,  309,  308,
    307,  307,  306,  305,  304,  304,  303,  302,  302,  301,  300,  299,  299,  298,  297,  297,
    296,  295,  294,  294,  293,  292,  291,  291,  290,  289,  289,  288,  287,  286,  286,  285,
    284,  283,  283,  282,  281,  280,  279,  279,  278,  277,  276,  276,  275,  274,  273,  273,
    272,  271,  270,  269,  269,  268,  267,  266,  265,  265,  264,  263,  262,  261,  261,  260,
    259,  258,  257,  256,  256,  255,  254,  253,  252,  251,  251,  250,  249,  248,  247,  246,
    245,  245,  244,  243,  242,  241,  240,  239,  238,  238,  237,  236,  235,  234,  233,  232,
    231,  230,  229,  228,  228,  227,  226,  225,  224,  223,  222,  221,  220,  219,  218,  217,
    216,  215,  214,  213,  212,  211,  210,  209,  208,  207,  206,  205,  204,  203,  202,  201,
    200,  199,  198,  197,  196,  195,  193,  192,  191,  190,  189,  188,  187,  186,  185,  183,
    182,  181,  180,  179,  178,  176,  175,  174,  173,  172,  170,  169,  168,  167,  165,  164,
    163,  162,  160,  159,  158,  156,  155,  154,  152,  151,  150,  148,  147,  145,  144,  142,
    141,  139,  138,  136,  135,  133,  132,  130,  129,  127,  125,  124,  122,  120,  118,  117,
    115,  113,  111,  109,  107,  105,  103,  101,  99,   97,   95,   93,   91,   88,   86,   84,
    81,   78,   76,   73,   70,   67,   64,   61,   57,   53,   49,   45,   40,   35,   28,   20,
};

/* Tangents by angle (chunks 05, 60, 65, 66) */
short gTanTable_def[4096] asm("gTanTable") = {
    0,      6,      12,     18,     25,     31,     37,     43,     50,     56,     62,     69,
    75,     81,     87,     94,     100,    106,    113,    119,    125,    131,    138,    144,
    150,    157,    163,    169,    176,    182,    188,    194,    201,    207,    213,    220,
    226,    232,    239,    245,    251,    257,    264,    270,    276,    283,    289,    295,
    302,    308,    314,    321,    327,    333,    340,    346,    352,    359,    365,    371,
    378,    384,    390,    397,    403,    409,    416,    422,    428,    435,    441,    447,
    454,    460,    466,    473,    479,    486,    492,    498,    505,    511,    517,    524,
    530,    537,    543,    549,    556,    562,    569,    575,    581,    588,    594,    601,
    607,    614,    620,    626,    633,    639,    646,    652,    659,    665,    671,    678,
    684,    691,    697,    704,    710,    717,    723,    730,    736,    743,    749,    756,
    762,    769,    775,    782,    788,    795,    801,    808,    814,    821,    827,    834,
    840,    847,    854,    860,    867,    873,    880,    886,    893,    900,    906,    913,
    919,    926,    932,    939,    946,    952,    959,    966,    972,    979,    986,    992,
    999,    1005,   1012,   1019,   1025,   1032,   1039,   1046,   1052,   1059,   1066,   1072,
    1079,   1086,   1093,   1099,   1106,   1113,   1119,   1126,   1133,   1140,   1147,   1153,
    1160,   1167,   1174,   1181,   1187,   1194,   1201,   1208,   1215,   1221,   1228,   1235,
    1242,   1249,   1256,   1263,   1270,   1276,   1283,   1290,   1297,   1304,   1311,   1318,
    1325,   1332,   1339,   1346,   1353,   1360,   1367,   1374,   1381,   1388,   1395,   1402,
    1409,   1416,   1423,   1430,   1437,   1444,   1451,   1458,   1465,   1472,   1479,   1486,
    1493,   1501,   1508,   1515,   1522,   1529,   1536,   1544,   1551,   1558,   1565,   1572,
    1580,   1587,   1594,   1601,   1608,   1616,   1623,   1630,   1638,   1645,   1652,   1659,
    1667,   1674,   1681,   1689,   1696,   1703,   1711,   1718,   1726,   1733,   1740,   1748,
    1755,   1763,   1770,   1778,   1785,   1793,   1800,   1808,   1815,   1823,   1830,   1838,
    1845,   1853,   1860,   1868,   1876,   1883,   1891,   1898,   1906,   1914,   1921,   1929,
    1937,   1944,   1952,   1960,   1968,   1975,   1983,   1991,   1999,   2006,   2014,   2022,
    2030,   2038,   2046,   2053,   2061,   2069,   2077,   2085,   2093,   2101,   2109,   2117,
    2125,   2133,   2141,   2149,   2157,   2165,   2173,   2181,   2189,   2197,   2205,   2213,
    2221,   2229,   2238,   2246,   2254,   2262,   2270,   2279,   2287,   2295,   2303,   2312,
    2320,   2328,   2336,   2345,   2353,   2362,   2370,   2378,   2387,   2395,   2404,   2412,
    2421,   2429,   2437,   2446,   2455,   2463,   2472,   2480,   2489,   2497,   2506,   2515,
    2523,   2532,   2541,   2549,   2558,   2567,   2576,   2584,   2593,   2602,   2611,   2620,
    2629,   2637,   2646,   2655,   2664,   2673,   2682,   2691,   2700,   2709,   2718,   2727,
    2736,   2745,   2755,   2764,   2773,   2782,   2791,   2800,   2810,   2819,   2828,   2837,
    2847,   2856,   2865,   2875,   2884,   2894,   2903,   2913,   2922,   2931,   2941,   2951,
    2960,   2970,   2979,   2989,   2999,   3008,   3018,   3028,   3037,   3047,   3057,   3067,
    3076,   3086,   3096,   3106,   3116,   3126,   3136,   3146,   3156,   3166,   3176,   3186,
    3196,   3206,   3216,   3226,   3237,   3247,   3257,   3267,   3278,   3288,   3298,   3309,
    3319,   3330,   3340,   3350,   3361,   3372,   3382,   3393,   3403,   3414,   3425,   3435,
    3446,   3457,   3467,   3478,   3489,   3500,   3511,   3522,   3533,   3544,   3555,   3566,
    3577,   3588,   3599,   3610,   3621,   3633,   3644,   3655,   3666,   3678,   3689,   3700,
    3712,   3723,   3735,   3746,   3758,   3770,   3781,   3793,   3804,   3816,   3828,   3840,
    3852,   3863,   3875,   3887,   3899,   3911,   3923,   3935,   3947,   3960,   3972,   3984,
    3996,   4008,   4021,   4033,   4046,   4058,   4070,   4083,   4096,   4108,   4121,   4133,
    4146,   4159,   4172,   4184,   4197,   4210,   4223,   4236,   4249,   4262,   4275,   4288,
    4302,   4315,   4328,   4342,   4355,   4368,   4382,   4395,   4409,   4422,   4436,   4450,
    4463,   4477,   4491,   4505,   4519,   4533,   4547,   4561,   4575,   4589,   4603,   4617,
    4632,   4646,   4660,   4675,   4689,   4704,   4719,   4733,   4748,   4763,   4777,   4792,
    4807,   4822,   4837,   4852,   4867,   4883,   4898,   4913,   4929,   4944,   4959,   4975,
    4990,   5006,   5022,   5038,   5053,   5069,   5085,   5101,   5117,   5133,   5150,   5166,
    5182,   5199,   5215,   5231,   5248,   5265,   5281,   5298,   5315,   5332,   5349,   5366,
    5383,   5400,   5417,   5435,   5452,   5470,   5487,   5505,   5522,   5540,   5558,   5576,
    5594,   5612,   5630,   5648,   5666,   5685,   5703,   5722,   5740,   5759,   5778,   5796,
    5815,   5834,   5853,   5873,   5892,   5911,   5931,   5950,   5970,   5989,   6009,   6029,
    6049,   6069,   6089,   6109,   6130,   6150,   6170,   6191,   6212,   6233,   6253,   6274,
    6296,   6317,   6338,   6359,   6381,   6402,   6424,   6446,   6468,   6490,   6512,   6534,
    6556,   6579,   6601,   6624,   6647,   6670,   6693,   6716,   6739,   6762,   6786,   6810,
    6833,   6857,   6881,   6905,   6929,   6954,   6978,   7003,   7027,   7052,   7077,   7102,
    7128,   7153,   7179,   7204,   7230,   7256,   7282,   7308,   7335,   7361,   7388,   7414,
    7441,   7469,   7496,   7523,   7551,   7578,   7606,   7634,   7663,   7691,   7719,   7748,
    7777,   7806,   7835,   7865,   7894,   7924,   7954,   7984,   8014,   8044,   8075,   8106,
    8137,   8168,   8199,   8231,   8263,   8295,   8327,   8359,   8392,   8424,   8457,   8491,
    8524,   8558,   8591,   8626,   8660,   8694,   8729,   8764,   8799,   8834,   8870,   8906,
    8942,   8978,   9015,   9052,   9089,   9126,   9164,   9202,   9240,   9278,   9317,   9356,
    9395,   9435,   9474,   9514,   9555,   9595,   9636,   9677,   9719,   9761,   9803,   9845,
    9888,   9931,   9975,   10018,  10062,  10107,  10151,  10196,  10242,  10288,  10334,  10380,
    10427,  10474,  10522,  10570,  10618,  10667,  10716,  10765,  10815,  10865,  10916,  10967,
    11019,  11071,  11123,  11176,  11229,  11283,  11337,  11392,  11447,  11503,  11559,  11615,
    11672,  11730,  11788,  11847,  11906,  11965,  12026,  12086,  12148,  12209,  12272,  12335,
    12398,  12462,  12527,  12593,  12659,  12725,  12792,  12860,  12929,  12998,  13068,  13139,
    13210,  13282,  13355,  13428,  13502,  13577,  13653,  13729,  13807,  13885,  13964,  14043,
    14124,  14205,  14288,  14371,  14455,  14540,  14626,  14713,  14801,  14889,  14979,  15070,
    15162,  15255,  15349,  15444,  15540,  15637,  15736,  15835,  15936,  16038,  16141,  16246,
    16352,  16459,  16567,  16677,  16788,  16901,  17015,  17130,  17247,  17365,  17485,  17607,
    17730,  17855,  17982,  18110,  18240,  18372,  18505,  18641,  18778,  18917,  19059,  19202,
    19347,  19495,  19645,  19797,  19951,  20107,  20266,  20428,  20591,  20758,  20927,  21098,
    21273,  21450,  21630,  21813,  21999,  22188,  22380,  22576,  22775,  22977,  23183,  23392,
    23605,  23822,  24043,  24268,  24497,  24730,  24967,  25209,  25456,  25707,  25964,  26225,
    26492,  26763,  27041,  27324,  27612,  27907,  28208,  28516,  28830,  29151,  29479,  29815,
    30158,  30509,  30868,  31235,  31611,  31996,  32391,  32767,  32767,  32767,  32767,  32767,
    32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,
    32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,
    32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,
    32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,
    32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,
    32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,
    32767,  32767,  32767,  32767,  -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767,
    -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767,
    -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767,
    -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767,
    -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767,
    -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767,
    -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767,
    -32767, -32767, -32391, -31996, -31611, -31235, -30868, -30509, -30158, -29815, -29479, -29151,
    -28830, -28516, -28208, -27907, -27612, -27324, -27041, -26763, -26491, -26225, -25964, -25707,
    -25456, -25209, -24967, -24730, -24497, -24268, -24043, -23822, -23605, -23392, -23183, -22977,
    -22775, -22576, -22380, -22188, -21999, -21813, -21630, -21450, -21273, -21098, -20927, -20758,
    -20591, -20428, -20266, -20107, -19951, -19797, -19645, -19495, -19347, -19202, -19059, -18917,
    -18778, -18641, -18505, -18372, -18240, -18110, -17982, -17855, -17730, -17607, -17485, -17365,
    -17247, -17130, -17015, -16901, -16788, -16677, -16567, -16459, -16352, -16246, -16141, -16038,
    -15936, -15835, -15736, -15637, -15540, -15444, -15349, -15255, -15162, -15070, -14979, -14889,
    -14801, -14713, -14626, -14540, -14455, -14371, -14288, -14205, -14124, -14043, -13964, -13885,
    -13807, -13729, -13653, -13577, -13502, -13428, -13355, -13282, -13210, -13139, -13068, -12998,
    -12929, -12860, -12792, -12725, -12659, -12593, -12527, -12462, -12398, -12335, -12272, -12209,
    -12147, -12086, -12026, -11965, -11906, -11847, -11788, -11730, -11672, -11615, -11559, -11503,
    -11447, -11392, -11337, -11283, -11229, -11176, -11123, -11071, -11019, -10967, -10916, -10865,
    -10815, -10765, -10716, -10667, -10618, -10570, -10522, -10474, -10427, -10380, -10334, -10288,
    -10242, -10196, -10151, -10107, -10062, -10018, -9975,  -9931,  -9888,  -9845,  -9803,  -9761,
    -9719,  -9677,  -9636,  -9595,  -9555,  -9514,  -9474,  -9435,  -9395,  -9356,  -9317,  -9278,
    -9240,  -9202,  -9164,  -9126,  -9089,  -9052,  -9015,  -8978,  -8942,  -8906,  -8870,  -8834,
    -8799,  -8764,  -8729,  -8694,  -8660,  -8626,  -8591,  -8558,  -8524,  -8491,  -8457,  -8424,
    -8392,  -8359,  -8327,  -8295,  -8263,  -8231,  -8199,  -8168,  -8137,  -8106,  -8075,  -8044,
    -8014,  -7984,  -7954,  -7924,  -7894,  -7865,  -7835,  -7806,  -7777,  -7748,  -7719,  -7691,
    -7663,  -7634,  -7606,  -7578,  -7551,  -7523,  -7496,  -7469,  -7441,  -7414,  -7388,  -7361,
    -7335,  -7308,  -7282,  -7256,  -7230,  -7204,  -7179,  -7153,  -7128,  -7102,  -7077,  -7052,
    -7027,  -7003,  -6978,  -6954,  -6929,  -6905,  -6881,  -6857,  -6833,  -6810,  -6786,  -6762,
    -6739,  -6716,  -6693,  -6670,  -6647,  -6624,  -6601,  -6579,  -6556,  -6534,  -6512,  -6490,
    -6468,  -6446,  -6424,  -6402,  -6381,  -6359,  -6338,  -6317,  -6296,  -6274,  -6253,  -6233,
    -6212,  -6191,  -6170,  -6150,  -6130,  -6109,  -6089,  -6069,  -6049,  -6029,  -6009,  -5989,
    -5970,  -5950,  -5931,  -5911,  -5892,  -5873,  -5853,  -5834,  -5815,  -5796,  -5778,  -5759,
    -5740,  -5722,  -5703,  -5685,  -5666,  -5648,  -5630,  -5612,  -5594,  -5576,  -5558,  -5540,
    -5522,  -5505,  -5487,  -5470,  -5452,  -5435,  -5417,  -5400,  -5383,  -5366,  -5349,  -5332,
    -5315,  -5298,  -5281,  -5265,  -5248,  -5231,  -5215,  -5199,  -5182,  -5166,  -5150,  -5133,
    -5117,  -5101,  -5085,  -5069,  -5053,  -5038,  -5022,  -5006,  -4990,  -4975,  -4959,  -4944,
    -4929,  -4913,  -4898,  -4883,  -4867,  -4852,  -4837,  -4822,  -4807,  -4792,  -4777,  -4763,
    -4748,  -4733,  -4719,  -4704,  -4689,  -4675,  -4660,  -4646,  -4632,  -4617,  -4603,  -4589,
    -4575,  -4561,  -4547,  -4533,  -4519,  -4505,  -4491,  -4477,  -4463,  -4450,  -4436,  -4422,
    -4409,  -4395,  -4382,  -4368,  -4355,  -4341,  -4328,  -4315,  -4302,  -4288,  -4275,  -4262,
    -4249,  -4236,  -4223,  -4210,  -4197,  -4184,  -4172,  -4159,  -4146,  -4133,  -4121,  -4108,
    -4095,  -4083,  -4070,  -4058,  -4046,  -4033,  -4021,  -4008,  -3996,  -3984,  -3972,  -3960,
    -3947,  -3935,  -3923,  -3911,  -3899,  -3887,  -3875,  -3863,  -3852,  -3840,  -3828,  -3816,
    -3804,  -3793,  -3781,  -3770,  -3758,  -3746,  -3735,  -3723,  -3712,  -3700,  -3689,  -3678,
    -3666,  -3655,  -3644,  -3633,  -3621,  -3610,  -3599,  -3588,  -3577,  -3566,  -3555,  -3544,
    -3533,  -3522,  -3511,  -3500,  -3489,  -3478,  -3467,  -3457,  -3446,  -3435,  -3425,  -3414,
    -3403,  -3393,  -3382,  -3372,  -3361,  -3350,  -3340,  -3330,  -3319,  -3309,  -3298,  -3288,
    -3278,  -3267,  -3257,  -3247,  -3237,  -3226,  -3216,  -3206,  -3196,  -3186,  -3176,  -3166,
    -3156,  -3146,  -3136,  -3126,  -3116,  -3106,  -3096,  -3086,  -3076,  -3067,  -3057,  -3047,
    -3037,  -3028,  -3018,  -3008,  -2999,  -2989,  -2979,  -2970,  -2960,  -2951,  -2941,  -2931,
    -2922,  -2913,  -2903,  -2894,  -2884,  -2875,  -2865,  -2856,  -2847,  -2837,  -2828,  -2819,
    -2810,  -2800,  -2791,  -2782,  -2773,  -2764,  -2755,  -2745,  -2736,  -2727,  -2718,  -2709,
    -2700,  -2691,  -2682,  -2673,  -2664,  -2655,  -2646,  -2637,  -2629,  -2620,  -2611,  -2602,
    -2593,  -2584,  -2576,  -2567,  -2558,  -2549,  -2541,  -2532,  -2523,  -2515,  -2506,  -2497,
    -2489,  -2480,  -2472,  -2463,  -2455,  -2446,  -2437,  -2429,  -2421,  -2412,  -2404,  -2395,
    -2387,  -2378,  -2370,  -2362,  -2353,  -2345,  -2336,  -2328,  -2320,  -2312,  -2303,  -2295,
    -2287,  -2279,  -2270,  -2262,  -2254,  -2246,  -2238,  -2229,  -2221,  -2213,  -2205,  -2197,
    -2189,  -2181,  -2173,  -2165,  -2157,  -2149,  -2141,  -2133,  -2125,  -2117,  -2109,  -2101,
    -2093,  -2085,  -2077,  -2069,  -2061,  -2053,  -2046,  -2038,  -2030,  -2022,  -2014,  -2006,
    -1999,  -1991,  -1983,  -1975,  -1968,  -1960,  -1952,  -1944,  -1937,  -1929,  -1921,  -1914,
    -1906,  -1898,  -1891,  -1883,  -1876,  -1868,  -1860,  -1853,  -1845,  -1838,  -1830,  -1823,
    -1815,  -1808,  -1800,  -1793,  -1785,  -1778,  -1770,  -1763,  -1755,  -1748,  -1740,  -1733,
    -1726,  -1718,  -1711,  -1703,  -1696,  -1689,  -1681,  -1674,  -1667,  -1659,  -1652,  -1645,
    -1638,  -1630,  -1623,  -1616,  -1608,  -1601,  -1594,  -1587,  -1580,  -1572,  -1565,  -1558,
    -1551,  -1544,  -1536,  -1529,  -1522,  -1515,  -1508,  -1501,  -1493,  -1486,  -1479,  -1472,
    -1465,  -1458,  -1451,  -1444,  -1437,  -1430,  -1423,  -1416,  -1409,  -1402,  -1395,  -1388,
    -1381,  -1374,  -1367,  -1360,  -1353,  -1346,  -1339,  -1332,  -1325,  -1318,  -1311,  -1304,
    -1297,  -1290,  -1283,  -1276,  -1270,  -1263,  -1256,  -1249,  -1242,  -1235,  -1228,  -1221,
    -1215,  -1208,  -1201,  -1194,  -1187,  -1181,  -1174,  -1167,  -1160,  -1153,  -1147,  -1140,
    -1133,  -1126,  -1119,  -1113,  -1106,  -1099,  -1093,  -1086,  -1079,  -1072,  -1066,  -1059,
    -1052,  -1046,  -1039,  -1032,  -1025,  -1019,  -1012,  -1005,  -999,   -992,   -986,   -979,
    -972,   -966,   -959,   -952,   -946,   -939,   -932,   -926,   -919,   -913,   -906,   -900,
    -893,   -886,   -880,   -873,   -867,   -860,   -854,   -847,   -840,   -834,   -827,   -821,
    -814,   -808,   -801,   -795,   -788,   -782,   -775,   -769,   -762,   -756,   -749,   -743,
    -736,   -730,   -723,   -717,   -710,   -704,   -697,   -691,   -684,   -678,   -671,   -665,
    -659,   -652,   -646,   -639,   -633,   -626,   -620,   -614,   -607,   -601,   -594,   -588,
    -581,   -575,   -569,   -562,   -556,   -549,   -543,   -537,   -530,   -524,   -517,   -511,
    -505,   -498,   -492,   -486,   -479,   -473,   -466,   -460,   -454,   -447,   -441,   -435,
    -428,   -422,   -416,   -409,   -403,   -397,   -390,   -384,   -378,   -371,   -365,   -359,
    -352,   -346,   -340,   -333,   -327,   -321,   -314,   -308,   -302,   -295,   -289,   -283,
    -276,   -270,   -264,   -257,   -251,   -245,   -239,   -232,   -226,   -220,   -213,   -207,
    -201,   -194,   -188,   -182,   -176,   -169,   -163,   -157,   -150,   -144,   -138,   -131,
    -125,   -119,   -113,   -106,   -100,   -94,    -87,    -81,    -75,    -69,    -62,    -56,
    -50,    -43,    -37,    -31,    -25,    -18,    -12,    -6,     0,      6,      12,     18,
    25,     31,     37,     43,     50,     56,     62,     69,     75,     81,     87,     94,
    100,    106,    113,    119,    125,    131,    138,    144,    150,    157,    163,    169,
    176,    182,    188,    194,    201,    207,    213,    220,    226,    232,    239,    245,
    251,    257,    264,    270,    276,    283,    289,    295,    302,    308,    314,    321,
    327,    333,    340,    346,    352,    359,    365,    371,    378,    384,    390,    397,
    403,    409,    416,    422,    428,    435,    441,    447,    454,    460,    466,    473,
    479,    486,    492,    498,    505,    511,    517,    524,    530,    537,    543,    549,
    556,    562,    569,    575,    581,    588,    594,    601,    607,    614,    620,    626,
    633,    639,    646,    652,    659,    665,    671,    678,    684,    691,    697,    704,
    710,    717,    723,    730,    736,    743,    749,    756,    762,    769,    775,    782,
    788,    795,    801,    808,    814,    821,    827,    834,    840,    847,    854,    860,
    867,    873,    880,    886,    893,    900,    906,    913,    919,    926,    932,    939,
    946,    952,    959,    966,    972,    979,    986,    992,    999,    1005,   1012,   1019,
    1025,   1032,   1039,   1046,   1052,   1059,   1066,   1072,   1079,   1086,   1093,   1099,
    1106,   1113,   1119,   1126,   1133,   1140,   1147,   1153,   1160,   1167,   1174,   1181,
    1187,   1194,   1201,   1208,   1215,   1221,   1228,   1235,   1242,   1249,   1256,   1263,
    1270,   1276,   1283,   1290,   1297,   1304,   1311,   1318,   1325,   1332,   1339,   1346,
    1353,   1360,   1367,   1374,   1381,   1388,   1395,   1402,   1409,   1416,   1423,   1430,
    1437,   1444,   1451,   1458,   1465,   1472,   1479,   1486,   1493,   1501,   1508,   1515,
    1522,   1529,   1536,   1544,   1551,   1558,   1565,   1572,   1580,   1587,   1594,   1601,
    1608,   1616,   1623,   1630,   1638,   1645,   1652,   1659,   1667,   1674,   1681,   1689,
    1696,   1703,   1711,   1718,   1726,   1733,   1740,   1748,   1755,   1763,   1770,   1778,
    1785,   1793,   1800,   1808,   1815,   1823,   1830,   1838,   1845,   1853,   1860,   1868,
    1876,   1883,   1891,   1898,   1906,   1914,   1921,   1929,   1937,   1944,   1952,   1960,
    1968,   1975,   1983,   1991,   1999,   2006,   2014,   2022,   2030,   2038,   2046,   2053,
    2061,   2069,   2077,   2085,   2093,   2101,   2109,   2117,   2125,   2133,   2141,   2149,
    2157,   2165,   2173,   2181,   2189,   2197,   2205,   2213,   2221,   2229,   2238,   2246,
    2254,   2262,   2270,   2279,   2287,   2295,   2303,   2312,   2320,   2328,   2336,   2345,
    2353,   2362,   2370,   2378,   2387,   2395,   2404,   2412,   2421,   2429,   2437,   2446,
    2455,   2463,   2472,   2480,   2489,   2497,   2506,   2515,   2523,   2532,   2541,   2549,
    2558,   2567,   2576,   2584,   2593,   2602,   2611,   2620,   2629,   2637,   2646,   2655,
    2664,   2673,   2682,   2691,   2700,   2709,   2718,   2727,   2736,   2745,   2755,   2764,
    2773,   2782,   2791,   2800,   2810,   2819,   2828,   2837,   2847,   2856,   2865,   2875,
    2884,   2894,   2903,   2913,   2922,   2931,   2941,   2951,   2960,   2970,   2979,   2989,
    2999,   3008,   3018,   3028,   3037,   3047,   3057,   3067,   3076,   3086,   3096,   3106,
    3116,   3126,   3136,   3146,   3156,   3166,   3176,   3186,   3196,   3206,   3216,   3226,
    3237,   3247,   3257,   3267,   3278,   3288,   3298,   3309,   3319,   3330,   3340,   3350,
    3361,   3372,   3382,   3393,   3403,   3414,   3425,   3435,   3446,   3457,   3468,   3478,
    3489,   3500,   3511,   3522,   3533,   3544,   3555,   3566,   3577,   3588,   3599,   3610,
    3621,   3633,   3644,   3655,   3666,   3678,   3689,   3700,   3712,   3723,   3735,   3746,
    3758,   3770,   3781,   3793,   3804,   3816,   3828,   3840,   3852,   3863,   3875,   3887,
    3899,   3911,   3923,   3935,   3947,   3960,   3972,   3984,   3996,   4008,   4021,   4033,
    4046,   4058,   4070,   4083,   4096,   4108,   4121,   4133,   4146,   4159,   4172,   4184,
    4197,   4210,   4223,   4236,   4249,   4262,   4275,   4288,   4302,   4315,   4328,   4342,
    4355,   4368,   4382,   4395,   4409,   4422,   4436,   4450,   4463,   4477,   4491,   4505,
    4519,   4533,   4547,   4561,   4575,   4589,   4603,   4617,   4632,   4646,   4660,   4675,
    4689,   4704,   4719,   4733,   4748,   4763,   4777,   4792,   4807,   4822,   4837,   4852,
    4867,   4883,   4898,   4913,   4929,   4944,   4959,   4975,   4990,   5006,   5022,   5038,
    5053,   5069,   5085,   5101,   5117,   5133,   5150,   5166,   5182,   5199,   5215,   5231,
    5248,   5265,   5281,   5298,   5315,   5332,   5349,   5366,   5383,   5400,   5417,   5435,
    5452,   5470,   5487,   5505,   5522,   5540,   5558,   5576,   5594,   5612,   5630,   5648,
    5666,   5685,   5703,   5722,   5740,   5759,   5778,   5796,   5815,   5834,   5853,   5873,
    5892,   5911,   5931,   5950,   5970,   5989,   6009,   6029,   6049,   6069,   6089,   6109,
    6130,   6150,   6170,   6191,   6212,   6233,   6253,   6274,   6296,   6317,   6338,   6359,
    6381,   6402,   6424,   6446,   6468,   6490,   6512,   6534,   6556,   6579,   6601,   6624,
    6647,   6670,   6693,   6716,   6739,   6762,   6786,   6810,   6833,   6857,   6881,   6905,
    6929,   6954,   6978,   7003,   7027,   7052,   7077,   7102,   7128,   7153,   7179,   7204,
    7230,   7256,   7282,   7308,   7335,   7361,   7388,   7414,   7441,   7469,   7496,   7523,
    7551,   7578,   7606,   7634,   7663,   7691,   7719,   7748,   7777,   7806,   7835,   7865,
    7894,   7924,   7954,   7984,   8014,   8044,   8075,   8106,   8137,   8168,   8199,   8231,
    8263,   8295,   8327,   8359,   8392,   8425,   8457,   8491,   8524,   8558,   8591,   8626,
    8660,   8694,   8729,   8764,   8799,   8834,   8870,   8906,   8942,   8978,   9015,   9052,
    9089,   9126,   9164,   9202,   9240,   9278,   9317,   9356,   9395,   9435,   9474,   9514,
    9555,   9595,   9636,   9677,   9719,   9761,   9803,   9845,   9888,   9931,   9975,   10018,
    10062,  10107,  10151,  10196,  10242,  10288,  10334,  10380,  10427,  10474,  10522,  10570,
    10618,  10667,  10716,  10765,  10815,  10865,  10916,  10967,  11019,  11071,  11123,  11176,
    11229,  11283,  11337,  11392,  11447,  11503,  11559,  11615,  11672,  11730,  11788,  11847,
    11906,  11965,  12026,  12086,  12148,  12209,  12272,  12335,  12398,  12462,  12527,  12593,
    12659,  12725,  12792,  12860,  12929,  12998,  13068,  13139,  13210,  13282,  13355,  13428,
    13502,  13577,  13653,  13729,  13807,  13885,  13964,  14043,  14124,  14205,  14288,  14371,
    14455,  14540,  14626,  14713,  14801,  14889,  14979,  15070,  15162,  15255,  15349,  15444,
    15540,  15637,  15736,  15835,  15936,  16038,  16141,  16246,  16352,  16459,  16567,  16677,
    16788,  16901,  17015,  17130,  17247,  17365,  17485,  17607,  17730,  17855,  17982,  18110,
    18240,  18372,  18505,  18641,  18778,  18917,  19059,  19202,  19347,  19495,  19645,  19797,
    19951,  20107,  20266,  20428,  20591,  20758,  20927,  21098,  21273,  21450,  21630,  21813,
    21999,  22188,  22380,  22576,  22775,  22977,  23183,  23392,  23605,  23822,  24043,  24268,
    24497,  24730,  24967,  25209,  25456,  25707,  25964,  26225,  26492,  26763,  27041,  27324,
    27613,  27907,  28209,  28516,  28830,  29151,  29479,  29815,  30158,  30509,  30868,  31235,
    31611,  31996,  32391,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,
    32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,
    32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,
    32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,
    32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,
    32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,
    32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,  32767,
    -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767,
    -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767,
    -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767,
    -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767,
    -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767,
    -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767,
    -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32767, -32391, -31996,
    -31611, -31235, -30868, -30509, -30158, -29815, -29479, -29151, -28830, -28516, -28208, -27907,
    -27612, -27324, -27041, -26763, -26491, -26225, -25964, -25707, -25456, -25209, -24967, -24730,
    -24497, -24268, -24043, -23822, -23605, -23392, -23183, -22977, -22775, -22576, -22380, -22188,
    -21999, -21813, -21630, -21450, -21273, -21098, -20927, -20758, -20591, -20428, -20266, -20107,
    -19951, -19797, -19645, -19495, -19347, -19202, -19059, -18917, -18778, -18641, -18505, -18372,
    -18240, -18110, -17982, -17855, -17730, -17607, -17485, -17365, -17247, -17130, -17015, -16901,
    -16788, -16677, -16567, -16459, -16352, -16246, -16141, -16038, -15936, -15835, -15736, -15637,
    -15540, -15444, -15349, -15255, -15162, -15070, -14979, -14889, -14801, -14713, -14626, -14540,
    -14455, -14371, -14288, -14205, -14124, -14043, -13964, -13885, -13807, -13729, -13653, -13577,
    -13502, -13428, -13355, -13282, -13210, -13139, -13068, -12998, -12929, -12860, -12792, -12725,
    -12659, -12593, -12527, -12462, -12398, -12335, -12272, -12209, -12147, -12086, -12026, -11965,
    -11906, -11847, -11788, -11730, -11672, -11615, -11559, -11503, -11447, -11392, -11337, -11283,
    -11229, -11176, -11123, -11071, -11019, -10967, -10916, -10865, -10815, -10765, -10716, -10667,
    -10618, -10570, -10522, -10474, -10427, -10380, -10334, -10288, -10242, -10196, -10151, -10107,
    -10062, -10018, -9975,  -9931,  -9888,  -9845,  -9803,  -9761,  -9719,  -9677,  -9636,  -9595,
    -9555,  -9514,  -9474,  -9435,  -9395,  -9356,  -9317,  -9278,  -9240,  -9202,  -9164,  -9126,
    -9089,  -9052,  -9015,  -8978,  -8942,  -8906,  -8870,  -8834,  -8799,  -8764,  -8729,  -8694,
    -8660,  -8626,  -8591,  -8558,  -8524,  -8491,  -8457,  -8424,  -8392,  -8359,  -8327,  -8295,
    -8263,  -8231,  -8199,  -8168,  -8137,  -8106,  -8075,  -8044,  -8014,  -7984,  -7954,  -7924,
    -7894,  -7865,  -7835,  -7806,  -7777,  -7748,  -7719,  -7691,  -7663,  -7634,  -7606,  -7578,
    -7551,  -7523,  -7496,  -7469,  -7441,  -7414,  -7388,  -7361,  -7335,  -7308,  -7282,  -7256,
    -7230,  -7204,  -7179,  -7153,  -7128,  -7102,  -7077,  -7052,  -7027,  -7003,  -6978,  -6954,
    -6929,  -6905,  -6881,  -6857,  -6833,  -6810,  -6786,  -6762,  -6739,  -6716,  -6693,  -6670,
    -6647,  -6624,  -6601,  -6579,  -6556,  -6534,  -6512,  -6490,  -6468,  -6446,  -6424,  -6402,
    -6381,  -6359,  -6338,  -6317,  -6296,  -6274,  -6253,  -6233,  -6212,  -6191,  -6170,  -6150,
    -6130,  -6109,  -6089,  -6069,  -6049,  -6029,  -6009,  -5989,  -5970,  -5950,  -5931,  -5911,
    -5892,  -5873,  -5853,  -5834,  -5815,  -5796,  -5778,  -5759,  -5740,  -5722,  -5703,  -5685,
    -5666,  -5648,  -5630,  -5612,  -5594,  -5576,  -5558,  -5540,  -5522,  -5505,  -5487,  -5470,
    -5452,  -5435,  -5417,  -5400,  -5383,  -5366,  -5349,  -5332,  -5315,  -5298,  -5281,  -5265,
    -5248,  -5231,  -5215,  -5199,  -5182,  -5166,  -5150,  -5133,  -5117,  -5101,  -5085,  -5069,
    -5053,  -5038,  -5022,  -5006,  -4990,  -4975,  -4959,  -4944,  -4929,  -4913,  -4898,  -4883,
    -4867,  -4852,  -4837,  -4822,  -4807,  -4792,  -4777,  -4763,  -4748,  -4733,  -4719,  -4704,
    -4689,  -4675,  -4660,  -4646,  -4632,  -4617,  -4603,  -4589,  -4575,  -4561,  -4547,  -4533,
    -4519,  -4505,  -4491,  -4477,  -4463,  -4450,  -4436,  -4422,  -4409,  -4395,  -4382,  -4368,
    -4355,  -4341,  -4328,  -4315,  -4302,  -4288,  -4275,  -4262,  -4249,  -4236,  -4223,  -4210,
    -4197,  -4184,  -4172,  -4159,  -4146,  -4133,  -4121,  -4108,  -4095,  -4083,  -4070,  -4058,
    -4046,  -4033,  -4021,  -4008,  -3996,  -3984,  -3972,  -3960,  -3947,  -3935,  -3923,  -3911,
    -3899,  -3887,  -3875,  -3863,  -3852,  -3840,  -3828,  -3816,  -3804,  -3793,  -3781,  -3770,
    -3758,  -3746,  -3735,  -3723,  -3712,  -3700,  -3689,  -3678,  -3666,  -3655,  -3644,  -3633,
    -3621,  -3610,  -3599,  -3588,  -3577,  -3566,  -3555,  -3544,  -3533,  -3522,  -3511,  -3500,
    -3489,  -3478,  -3467,  -3457,  -3446,  -3435,  -3425,  -3414,  -3403,  -3393,  -3382,  -3372,
    -3361,  -3350,  -3340,  -3330,  -3319,  -3309,  -3298,  -3288,  -3278,  -3267,  -3257,  -3247,
    -3237,  -3226,  -3216,  -3206,  -3196,  -3186,  -3176,  -3166,  -3156,  -3146,  -3136,  -3126,
    -3116,  -3106,  -3096,  -3086,  -3076,  -3067,  -3057,  -3047,  -3037,  -3028,  -3018,  -3008,
    -2999,  -2989,  -2979,  -2970,  -2960,  -2951,  -2941,  -2931,  -2922,  -2913,  -2903,  -2894,
    -2884,  -2875,  -2865,  -2856,  -2847,  -2837,  -2828,  -2819,  -2810,  -2800,  -2791,  -2782,
    -2773,  -2764,  -2755,  -2745,  -2736,  -2727,  -2718,  -2709,  -2700,  -2691,  -2682,  -2673,
    -2664,  -2655,  -2646,  -2637,  -2629,  -2620,  -2611,  -2602,  -2593,  -2584,  -2576,  -2567,
    -2558,  -2549,  -2541,  -2532,  -2523,  -2515,  -2506,  -2497,  -2489,  -2480,  -2472,  -2463,
    -2455,  -2446,  -2437,  -2429,  -2421,  -2412,  -2404,  -2395,  -2387,  -2378,  -2370,  -2362,
    -2353,  -2345,  -2336,  -2328,  -2320,  -2312,  -2303,  -2295,  -2287,  -2279,  -2270,  -2262,
    -2254,  -2246,  -2238,  -2229,  -2221,  -2213,  -2205,  -2197,  -2189,  -2181,  -2173,  -2165,
    -2157,  -2149,  -2141,  -2133,  -2125,  -2117,  -2109,  -2101,  -2093,  -2085,  -2077,  -2069,
    -2061,  -2053,  -2046,  -2038,  -2030,  -2022,  -2014,  -2006,  -1999,  -1991,  -1983,  -1975,
    -1968,  -1960,  -1952,  -1944,  -1937,  -1929,  -1921,  -1914,  -1906,  -1898,  -1891,  -1883,
    -1876,  -1868,  -1860,  -1853,  -1845,  -1838,  -1830,  -1823,  -1815,  -1808,  -1800,  -1793,
    -1785,  -1778,  -1770,  -1763,  -1755,  -1748,  -1740,  -1733,  -1726,  -1718,  -1711,  -1703,
    -1696,  -1689,  -1681,  -1674,  -1667,  -1659,  -1652,  -1645,  -1638,  -1630,  -1623,  -1616,
    -1608,  -1601,  -1594,  -1587,  -1580,  -1572,  -1565,  -1558,  -1551,  -1544,  -1536,  -1529,
    -1522,  -1515,  -1508,  -1501,  -1493,  -1486,  -1479,  -1472,  -1465,  -1458,  -1451,  -1444,
    -1437,  -1430,  -1423,  -1416,  -1409,  -1402,  -1395,  -1388,  -1381,  -1374,  -1367,  -1360,
    -1353,  -1346,  -1339,  -1332,  -1325,  -1318,  -1311,  -1304,  -1297,  -1290,  -1283,  -1276,
    -1270,  -1263,  -1256,  -1249,  -1242,  -1235,  -1228,  -1221,  -1215,  -1208,  -1201,  -1194,
    -1187,  -1181,  -1174,  -1167,  -1160,  -1153,  -1147,  -1140,  -1133,  -1126,  -1119,  -1113,
    -1106,  -1099,  -1093,  -1086,  -1079,  -1072,  -1066,  -1059,  -1052,  -1046,  -1039,  -1032,
    -1025,  -1019,  -1012,  -1005,  -999,   -992,   -986,   -979,   -972,   -966,   -959,   -952,
    -946,   -939,   -932,   -926,   -919,   -913,   -906,   -900,   -893,   -886,   -880,   -873,
    -867,   -860,   -854,   -847,   -840,   -834,   -827,   -821,   -814,   -808,   -801,   -795,
    -788,   -782,   -775,   -769,   -762,   -756,   -749,   -743,   -736,   -730,   -723,   -717,
    -710,   -704,   -697,   -691,   -684,   -678,   -671,   -665,   -659,   -652,   -646,   -639,
    -633,   -626,   -620,   -614,   -607,   -601,   -594,   -588,   -581,   -575,   -569,   -562,
    -556,   -549,   -543,   -537,   -530,   -524,   -517,   -511,   -505,   -498,   -492,   -486,
    -479,   -473,   -466,   -460,   -454,   -447,   -441,   -435,   -428,   -422,   -416,   -409,
    -403,   -397,   -390,   -384,   -378,   -371,   -365,   -359,   -352,   -346,   -340,   -333,
    -327,   -321,   -314,   -308,   -302,   -295,   -289,   -283,   -276,   -270,   -264,   -257,
    -251,   -245,   -239,   -232,   -226,   -220,   -213,   -207,   -201,   -194,   -188,   -182,
    -176,   -169,   -163,   -157,   -150,   -144,   -138,   -131,   -125,   -119,   -113,   -106,
    -100,   -94,    -87,    -81,    -75,    -69,    -62,    -56,    -50,    -43,    -37,    -31,
    -25,    -18,    -12,    -6,
};

/* gamestate.h: the game state, handed to the memory card's menus (chunks 14, 38, 58, 69-71) */
void *gGameStatePtr_def asm("gGameStatePtr") = &gGameState;
void *D_800BC888_def asm("D_800BC888") = (void *)0x80010000; /* chunks 27, 71 */
int D_800BC88C_def[3] asm("D_800BC88C") = {
    1, 0, 1}; /* chunk_72: where a card's m_flagPtrs[0] and [3] point */

Archive *gArchive_def[1] asm("gArchive");     // MR3.DAT
int D_800D478C;                               // nothing reads it
int D_800D4790_def asm("D_800D4790");         // gGameState's users (GameStateInit)
char D_800D4798_def[0x100] asm("D_800D4798"); // a text built to be drawn (chunks 11-57)
GameState gGameState_def asm("gGameState");
int D_800D5FDC; // nothing reads them
int D_800D5FE0[8];
}
__asm__(".globl D_800D4799, gGameSettings, D_800D48A8, D_800D48B0, D_800D48B8, D_800D48BC, "
        "D_800D48C0, gGameChamps, gGameCurChamp, D_800D4948, D_800D4950, D_800D4954, D_800D4958, "
        "D_800D495C, D_800D496C, D_800D4970, D_800D4974, gGameSound, D_800D49A0, D_800D49A4, "
        "gSpeedUnits, gGameFlagIndex, D_800D49EC, D_800D49F0, gGameSetups, gGameTrackSetups, "
        "gGameRecords, D_800D53E0, gGameSeats, D_800D5E4C, D_800D5E68, D_800D5E69, D_800D5E6C, "
        "D_800D5E70, gGameRaceFlags, D_800D5EC4, gGameFlagPtrs, D_800D5EF4, D_800D5EF8, "
        "D_800D5EFC, D_800D5F00, D_800D5F04, D_800D5F08, D_800D5F0C, D_800D5F10, D_800D5F14, "
        "D_800D5F18, D_800D5F1C, D_800D5F20, D_800D5F24, D_800D5F28, D_800D5F2C, D_800D5F30, "
        "D_800D5F34, gGameTrack, D_800D5F3C, gGameMode, D_800D5F44, D_800D5F48, D_800D5F4C, "
        "D_800D5F50, D_800D5F54, D_800D5F58, D_800D5F5C, D_800D5F60, D_800D5F64, D_800D5F68, "
        "D_800D5F6C, D_800D5F70, D_800D5F84, gGamePoints, D_800D5FC0, D_800D5FC4, D_800D5FC8, "
        "D_800D5FCC, D_800D5FD0, gGameCheats, D_800D5FD8");
SECOND_NAME("D_800D4799", "D_800D4798 + 1");
SECOND_NAME("gGameSettings", "gGameState + 0x4");
SECOND_NAME("D_800D48A8", "gGameState + 0x10");
SECOND_NAME("D_800D48B0", "gGameState + 0x18");
SECOND_NAME("D_800D48B8", "gGameState + 0x20");
SECOND_NAME("D_800D48BC", "gGameState + 0x24");
SECOND_NAME("D_800D48C0", "gGameState + 0x28");
SECOND_NAME("gGameChamps", "gGameState + 0x40");
SECOND_NAME("gGameCurChamp", "gGameState + 0x7C");
SECOND_NAME("D_800D4948", "gGameState + 0xB0");
SECOND_NAME("D_800D4950", "gGameState + 0xB8");
SECOND_NAME("D_800D4954", "gGameState + 0xBC");
SECOND_NAME("D_800D4958", "gGameState + 0xC0");
SECOND_NAME("D_800D495C", "gGameState + 0xC4");
SECOND_NAME("D_800D496C", "gGameState + 0xD4");
SECOND_NAME("D_800D4970", "gGameState + 0xD8");
SECOND_NAME("D_800D4974", "gGameState + 0xDC");
SECOND_NAME("gGameSound", "gGameState + 0xE4");
SECOND_NAME("D_800D49A0", "gGameState + 0x108");
SECOND_NAME("D_800D49A4", "gGameState + 0x10C");
SECOND_NAME("gSpeedUnits", "gGameState + 0x110");
SECOND_NAME("gGameFlagIndex", "gGameState + 0x150");
SECOND_NAME("D_800D49EC", "gGameState + 0x154");
SECOND_NAME("D_800D49F0", "gGameState + 0x158");
SECOND_NAME("gGameSetups", "gGameState + 0x15C");
SECOND_NAME("gGameTrackSetups", "gGameState + 0x36C");
SECOND_NAME("gGameRecords", "gGameState + 0xAFC");
SECOND_NAME("D_800D53E0", "gGameState + 0xB48");
SECOND_NAME("gGameSeats", "gGameState + 0x15B0");
SECOND_NAME("D_800D5E4C", "gGameState + 0x15B4");
SECOND_NAME("D_800D5E68", "gGameState + 0x15D0");
SECOND_NAME("D_800D5E69", "gGameState + 0x15D1");
SECOND_NAME("D_800D5E6C", "gGameState + 0x15D4");
SECOND_NAME("D_800D5E70", "gGameState + 0x15D8");
SECOND_NAME("gGameRaceFlags", "gGameState + 0x1628");
SECOND_NAME("D_800D5EC4", "gGameState + 0x162C");
SECOND_NAME("gGameFlagPtrs", "gGameState + 0x1630");
SECOND_NAME("D_800D5EF4", "gGameState + 0x165C");
SECOND_NAME("D_800D5EF8", "gGameState + 0x1660");
SECOND_NAME("D_800D5EFC", "gGameState + 0x1664");
SECOND_NAME("D_800D5F00", "gGameState + 0x1668");
SECOND_NAME("D_800D5F04", "gGameState + 0x166C");
SECOND_NAME("D_800D5F08", "gGameState + 0x1670");
SECOND_NAME("D_800D5F0C", "gGameState + 0x1674");
SECOND_NAME("D_800D5F10", "gGameState + 0x1678");
SECOND_NAME("D_800D5F14", "gGameState + 0x167C");
SECOND_NAME("D_800D5F18", "gGameState + 0x1680");
SECOND_NAME("D_800D5F1C", "gGameState + 0x1684");
SECOND_NAME("D_800D5F20", "gGameState + 0x1688");
SECOND_NAME("D_800D5F24", "gGameState + 0x168C");
SECOND_NAME("D_800D5F28", "gGameState + 0x1690");
SECOND_NAME("D_800D5F2C", "gGameState + 0x1694");
SECOND_NAME("D_800D5F30", "gGameState + 0x1698");
SECOND_NAME("D_800D5F34", "gGameState + 0x169C");
SECOND_NAME("gGameTrack", "gGameState + 0x16A0");
SECOND_NAME("D_800D5F3C", "gGameState + 0x16A4");
SECOND_NAME("gGameMode", "gGameState + 0x16A8");
SECOND_NAME("D_800D5F44", "gGameState + 0x16AC");
SECOND_NAME("D_800D5F48", "gGameState + 0x16B0");
SECOND_NAME("D_800D5F4C", "gGameState + 0x16B4");
SECOND_NAME("D_800D5F50", "gGameState + 0x16B8");
SECOND_NAME("D_800D5F54", "gGameState + 0x16BC");
SECOND_NAME("D_800D5F58", "gGameState + 0x16C0");
SECOND_NAME("D_800D5F5C", "gGameState + 0x16C4");
SECOND_NAME("D_800D5F60", "gGameState + 0x16C8");
SECOND_NAME("D_800D5F64", "gGameState + 0x16CC");
SECOND_NAME("D_800D5F68", "gGameState + 0x16D0");
SECOND_NAME("D_800D5F6C", "gGameState + 0x16D4");
SECOND_NAME("D_800D5F70", "gGameState + 0x16D8");
SECOND_NAME("D_800D5F84", "gGameState + 0x16EC");
SECOND_NAME("gGamePoints", "gGameState + 0x1714");
SECOND_NAME("D_800D5FC0", "gGameState + 0x1728");
SECOND_NAME("D_800D5FC4", "gGameState + 0x172C");
SECOND_NAME("D_800D5FC8", "gGameState + 0x1730");
SECOND_NAME("D_800D5FCC", "gGameState + 0x1734");
SECOND_NAME("D_800D5FD0", "gGameState + 0x1738");
SECOND_NAME("gGameCheats", "gGameState + 0x173C");
SECOND_NAME("D_800D5FD8", "gGameState + 0x1740");
