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
void *malloc(unsigned int n);
// A work buffer (chunk_58's Buf58)
struct Buf72 {
    void *m_00;
    int m_04;
    int m_08;
};
Buf72 *func_80086E68(Buf72 *b);
void func_80086E7C(Buf72 *b, int f);
void func_80086F14(Buf72 *b, void *p, int n);
int func_80087468(Buf72 *b, void *img, int c, int d, int e, int f);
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
extern char gModuleRunner[];

void func_800A1B4C(void);
void func_800A2290(void);
void func_800A22B0(void);
int func_800A22D0(void);
void func_800A22D8(void);
void func_800A22F8(int a);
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

void func_800A164C(u32 *p) {
    *p = 0;
}

/* The loading spinner: 32 lines out from (460, 425), their length
 * swinging between 11 and 16. */
void LoadingSpinnerDraw(void) {
    Line72 p;
    Line72 *l = &p;
    int a, r;

    p.m_tag = 0x06000000;
    l->m_c0 = 0x30007F7F;
    l->m_c1 = 0x7F;
    l->m_c2 = 0x7F;
    l->m_xy0 = 0x01A901CC;
    r = 16 - gSpinnerSize;
    for (a = 0; a < 0x1000;) {
        int n;

        l->m_xy1 = (u16)(r * gSinCosTable[a & 0xFFF][0] / 4096 + 0x1CC) |
                   ((r * gSinCosTable[a & 0xFFF][1] / 4096 + 0x1A9) << 16);
        n = a + 0x80;
        l->m_xy2 = (u16)(r * gSinCosTable[n & 0xFFF][0] / 4096 + 0x1CC) |
                   ((r * gSinCosTable[n & 0xFFF][1] / 4096 + 0x1A9) << 16);
        DrawPrim(l);
        a = n;
    }
    gSpinnerSize += gSpinnerStep;
    if (gSpinnerStep > 0) {
        if (gSpinnerSize >= 5) {
            gSpinnerStep = -1;
        }
    } else if (gSpinnerSize <= 0) {
        gSpinnerStep = 1;
    }
}

/* A picture shown full screen: the named one, or the default one. */
void ShowPicture(int x, char *name) {
    Buf72 b;
    RECT r;
    void *work;

    func_80086E68(&b);
    DrawSync(0);
    VSync(0);
    work = malloc(0x7000);
    if (work) {
        u8 *img;

        if (name) {
            img = (u8 *)LoadFile(name, 0, 0);
        } else {
            img = 0;
        }
        if (!img) {
            img = (u8 *)LoadFile(gDefaultPicture, 0, 0);
        }
        r.w = 512;
        r.h = 512;
        r.x = 0;
        r.y = 0;
        ClearImage(&r, 0, 0, 0);
        DrawSync(0);
        SetDispMask(0);
        func_80086F14(&b, work, 0x7000);
        func_80087468(&b, img + 4, 1, 0, 0, 0);
        DrawSync(0);
        func_80087468(&b, img + 4, 1, 0, 0x100, 0);
        DrawSync(0);
        SetDispMask(1);
        if (img) {
            free(img);
        }
        func_80015678(LoadingSpinnerDraw);
        if (work) {
            free(work);
        }
    }
    func_80086E7C(&b, 2);
}

/* The game started: its state, the GTE, the sound, the loading spinner, the
 * display and its primitives' layout. */
// The state's address is one `la` (gGameStateSmall, declared small), which
// can't go into GameStateReset's delay slot: the 1 kept in $s0 goes there.
int GameInit(void) {
    DisplayHolder *g;
    int on = 1;

    func_8009793C();
    GameStateReset((GameState *)&gGameStateSmall);
    ResetCallback();
    InitGeom();
    func_800AEBF0(0, 2);
    func_800AFB8C(0x16);
    func_800B0258(1);
    CdStart(0);
    func_80015678(LoadingSpinnerDraw);
    D_800C9D3C = on;
    ModuleRunnerTick(gModuleRunner, 1);
    g = DisplayHolderInit((DisplayHolder *)__builtin_new(0x20), -1, -1, 0x200, 0x100, 6);
    DisplayTableAdd(&gDisplayTable, g);
    func_80078C78(g->m_display, 0xE, 2, 8, 4, g->m_display->m_0C, g->m_display->m_10, on, 0x44, 2,
                  0, 2, 0, 7, on, 2, on, 2, on, 2, on, 2, on, 2, on, 2, on, 7, on, 2, 0, 2, 0, 2, 0,
                  2, 0, 2, 0, 2, 0, 2, 0, 7, on, 2, 0, 2, 0, 2, 0, 0x800, 0xC0);
    gDisplay = g->m_display;
    SetGeomScreen(0x100);
    OpenMainArchive();
    return 1;
}

void func_800A1B4C(void) {
}

void func_800A1B54(void) {
    int i = 0;
    char **out = D_800CC030;
    int *ids = D_800C9F30;

    for (; i < 163; i++) {
        VrmChunk *e = VrmFindChunk(*ids);
        char *p = 0;

        if (e) {
            p = gVrmData + e->m_offset;
        }
        *out++ = p;
        ids++;
    }
}

void CdReadingBegin(void) {
    gCdReading[0] = 1;
}

void CdReadingEnd(void) {
    gCdReading[0] = 0;
}

/* The archive's entries' size, 0x30 when it gives none. */
int ArchiveEntrySize(Archive *p) {
    int r = 0;

    if (p) {
        r = p->m_entrySize;
        if (!r) {
            r = 0x30;
        }
    }
    return r;
}

int CdStart(int a) {
    CdInit();
    func_800A7660(0);
    func_80015684(a);
    if (!CdReadVolume()) {
        return -1;
    }
    if (!func_80015650()) {
        return -1;
    }
    return 1;
}

/* A file looked for on the CD, twice. */
CdlFILE *CdFindFile(CdlFILE *fp, char *name) {
    int tries;
    CdlFILE *r;

    CdReadingBegin();
    VSync(0);
    tries = 2;
    do {
        r = CdSearchFile(fp, name);
    } while (!r && --tries);
    CdReadingEnd();
    VSync(0);
    return r;
}

/* size bytes read from loc into buf (allocated if none is given), the sector
 * read again twice on an error. Mode 2 reads an archive's header: its first sector gives
 * its size. */
void *CdReadSectors(int mode, CdlLOC *loc, int size, void *buf) {
    u_char param[8];
    CdlLOC pos = *loc;
    int ours = 0;
    int sectors;
    int tries;
    int n;
    int r;
    u8 *p;

    CdReadingBegin();
    VSync(0);
    sectors = (u32)(size + 0x7FF) >> 11;
    if (!buf) {
        buf = malloc(sectors << 11);
        ours = 1;
        if (!buf) {
            goto out;
        }
    }
    tries = 2;
retry:
    n = sectors;
    p = (u8 *)buf;
    param[0] = 0x80;
    CdControlB(0xE, param, 0);
    CdControl(6, (u_char *)&pos, 0);
    for (n--; n != -1; n--) {
        r = CdReady(0, 0);
        if (r == 5) {
        fail:
            if (!tries) {
                break;
            }
            CdControlB(9, 0, 0);
            tries--;
            goto retry;
        }
        if (r == 1) {
            if (CdGetSector(p, 0x200) != r) {
                goto fail;
            }
            if (mode == 2 && p == buf) {
                int len = ((Archive *)buf)->m_count * ArchiveEntrySize((Archive *)buf);

                size = len + 0x10;
                sectors = (u32)(len + 0x80F) >> 11;
                if (ours) {
                    func_800B5730(buf, sectors << 11);
                }
                p = (u8 *)buf;
                n = sectors - 1;
            }
            p += 0x800;
        }
    }
    CdControlB(9, 0, 0);
    if (gCdReadHook[0]) {
        (*gCdReadHook[0])(buf);
    }
    if (ours) {
        buf = func_800B5730(buf, size);
    }
out:
    CdReadingEnd();
    VSync(0);
    return buf;
}

/* The result is set where each search finds it (inside the binary search's
 * loop, its first probe's else and the linear search's loop): set there, its
 * references count at the loops' depth and global alloc gives it $s3 ahead
 * of h and the step. The last entry's address is taken before the first
 * test (last), as the original multiplies it first. Each probe's hash is
 * read into a variable of its own and copied into x (y = p->m_hash; x = y;
 * if (hash == y) ...), the original's copy in the loop's delay slot: the exit
 * test uses y after the copy, so y lives past it and combine can't merge the
 * load into it. The first probe goes straight into x and the loop is an if
 * around a for (;;). */
/* The entry with this name (any case), by its hash. */
ArchiveEntry *FindEntry(Archive *h, char *name) {
    char buf[0x200];
    ArchiveEntry *r = 0;

    if (h) {
        u8 *e = (u8 *)h + 0x10;
        int step = ArchiveEntrySize(h);
        u32 n = h->m_count;
        u32 hash;

        if (*(s8 *)name == '\\') {
            name++;
        }
        if (n) {
            strcpy(buf, name);
            strupr(buf);
            hash = Crc32(buf, strlen(name), 0);
            if (h->m_flags & 8) {
                u32 hi = n - 1;
                u32 lo = 0;
                u32 mid;
                u32 x;
                ArchiveEntry *p;

                {
                    ArchiveEntry *last = (ArchiveEntry *)(e + hi * step);

                    if (hash < ((ArchiveEntry *)e)->m_hash) {
                        goto out;
                    }
                    if (last->m_hash < hash) {
                        goto out;
                    }
                }
                mid = hi >> 1;
                p = (ArchiveEntry *)(e + mid * step);
                x = p->m_hash;
                if (hash != x) {
                    for (;;) {
                        u32 y;

                        if (x < hash) {
                            lo = mid + 1;
                        } else {
                            hi = mid - 1;
                        }
                        if (hi < lo) {
                            goto out;
                        }
                        mid = lo + ((hi - lo) >> 1);
                        p = (ArchiveEntry *)(e + mid * step);
                        y = p->m_hash;
                        x = y;
                        if (hash == y) {
                            r = p;
                            break;
                        }
                    }
                } else {
                    r = p;
                }
            } else {
                for (;;) {
                    if (hash == ((ArchiveEntry *)e)->m_hash) {
                        r = (ArchiveEntry *)e;
                        break;
                    }
                    if (!--n) {
                        goto out;
                    }
                    e += step;
                }
            }
        }
    }
out:
    return r;
}

/* A file's header read; its entries' sectors made positions on the CD. */
Archive *OpenArchive(char *name, void *buf) {
    CdlFILE fp;
    Archive *h = 0;
    u32 i;

    if (CdFindFile(&fp, name)) {
        int step;
        u8 *e;

        h = (Archive *)CdReadSectors(2, &fp.pos, 0x800, buf);
        step = ArchiveEntrySize(h);
        i = 0;
        if (h->m_count) {
            e = (u8 *)h + 0x18;
            do {
                CdIntToPos(CdPosToInt(&fp.pos) + ((*(u32 *)e + 0x7FF) >> 11), (CdlLOC *)e);
                e += step;
                i++;
            } while (i < h->m_count);
        }
    }
    if (h) {
        h->m_08 = 0;
    }
    return h;
}

/* An entry read into buf (allocated if none is given), read again once if its
 * CRC is wrong; its size to *out. */
void *LoadEntryData(Archive *h, ArchiveEntry *b, void *buf, int *out) {
    int tries = 1;
    int ours = buf == 0;
    u32 crc;

again:
    buf = CdReadSectors(0, &b->m_loc, b->m_size, buf);
    CrcTableToScratchpad();
    crc = Crc32(buf, b->m_size, 0);
    CrcTableReset();
    if (b->m_crc != crc) {
        if (tries) {
            if (ours) {
                free(buf);
                buf = 0;
            }
            tries--;
            goto again;
        }
        printf("Unrecoverable CRC error on block load.\n");
    }
    if (out) {
        *out = b->m_size;
    }
    return buf;
}

void *LoadEntry(Archive *h, char *name, void *buf, int *out) {
    ArchiveEntry *b = FindEntry(h, name);

    if (b) {
        buf = LoadEntryData(h, b, buf, out);
    }
    return buf;
}

void func_800A2290(void) {
    func_80015210();
}

void func_800A22B0(void) {
    func_800152E4();
}

int func_800A22D0(void) {
    return 1;
}

void func_800A22D8(void) {
    func_80014CB8();
}

void func_800A22F8(int a) {
    D_800C9F34 = a;
}

/* n bytes of d set to c, by words where it can. */
void MemFill(void *dst, u32 c, int n) {
    u8 *d = (u8 *)dst;
    int k;

    if (n >= 7) {
        c |= c << 8;
        c |= c << 16;
        k = 4 - ((u32)d & 3);
        n -= k;
        while (k) {
            *d++ = c;
            k--;
        }
        k = n >> 2;
        n &= 3;
        while (k) {
            *(u32 *)d = c;
            d += 4;
            k--;
        }
    }
    while (n) {
        *d++ = c;
        n--;
    }
}

/* The loading screen's .data (0x800C9F14): the spinner's state, the default
 * picture, then two words chunk_72b and chunk_72c read too */
int gSpinnerSize = 0;
int gSpinnerStep = 1;
char gDefaultPicture[] = "data\\Final\\fl256.bs";
int *D_800C9F30 = 0;
int D_800C9F34 = 1;
