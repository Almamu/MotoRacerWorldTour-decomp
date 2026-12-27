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

/* The CD reader's file, built with -G0 as the original was (no $gp in its
 * code): its uninitialized globals in .bss (0x800D6000; docs/data_map.md,
 * ".bss"). */
extern "C" {
CdReadHook *gCdReadHook_def[1] asm("gCdReadHook"); // called on what CdReadSectors read
int D_800D6004;                                    // nothing reads it
}
