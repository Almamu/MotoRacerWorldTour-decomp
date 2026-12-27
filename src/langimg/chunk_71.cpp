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

/* The end of the memory card pages' file (docs/source_files.md; its first part is
 * chunk_70b): the records' insertions (RecordTableInsert, RecordTableSetOne),
 * which need -fno-cse-follow-jumps, and the data file (DbLoad), then the file's
 * data and .sbss (docs/matching/issue-72-langimg-chunk71.md) */

extern "C" {

extern short gSndPreviewVolume;
extern int D_800CBF1C; // after it in this file's .sbss; nothing reads it
extern int D_800CBF20;
extern char *gDbFileName;
char *DbFileName(void);
extern int D_800C9EDC, D_800C9EE0, D_800C9EE4, D_800C9EEC, D_800C9EF0, D_800C9EF4, D_800C9EF8,
    D_800C9EFC;
extern int D_800C6710;
// (uninitialized: this file's .sbss, in this order, docs/data_map.md ".bss")
short gSndPreviewVolume;
int D_800CBF1C;
int D_800CBF20;

int DbLoad(void);
extern int gSndPreviewStopTime;
extern char D_800C9D1C[], D_800C9D28[];
extern char D_800C9CF0[], D_800C9CF8[], D_800C9D00[], D_800C9D08[], D_800C9D14[];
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
