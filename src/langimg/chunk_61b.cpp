#include "common.h"
#include "match.h"
#include "psyq.h"
#include "langimg/frame.h"
#include "langimg/display.h"
#include "gte.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/race.h"
#include "langimg/trackcam.h"

/* chunk_61 from TrackCamAtPoint to func_8008C78C, the static initializer that ends the file of
 * chunk_60b and chunk_61, built without -fno-expensive-optimizations
 * (docs/matching/issue-62-langimg-chunk61.md). */

extern int D_800CBDCC;
extern int D_800CBDD4;
extern int D_800CBDE4;
extern int D_800CBDE8;
extern int D_800CBDEC;
extern int D_800CBDF0;
extern int D_800CBDF4;

extern "C" {
void func_8008C78C(void);
}

TrackCam *TrackCamAtPoint(TrackCamSet *o, CModuleMr3 *g, int time, RaceEntry *r, TrackSections *t) {
    int lap, odd, k;

    if (r->m_20 == -1) {
        goto none;
    }
    lap = r->m_lap;
    odd = lap >= 0 ? lap % 2 : 0;
    if (!odd) {
        u32 w = t->m_sections[r->m_20].m_points[r->m_22].m_cams;

        k = (int)(w << 10) >> 25;
    } else {
        u32 w = t->m_sections[r->m_20].m_points[r->m_22].m_cams;

        k = (int)(w << 3) >> 25;
        if ((k & 0x3F) != 0x3F) {
            goto found;
        }
        k = (int)(w << 10) >> 25;
    }
    if ((k & 0x3F) == 0x3F) {
        goto none;
    }
found:
    if (o->m_current != o->m_byId[k]) {
        TrackCamEnter(o->m_byId[k]);
    }
    o->m_current = o->m_byId[k];
    return o->m_byId[k];
none:
    return 0;
}

/* The nearest zone around v that applies to b, else the nearest. */
TrackCam *TrackCamNearest(TrackCamSet *l, CModuleMr3 *g, Vector3 *v, int b) {
    u32 best = 0x7FFFFFFF;
    u32 any = 0x7FFFFFFF;
    TrackCam *r = 0;
    TrackCam *ra = 0;
    TrackCam *p;
    Vector3 t;
    u32 d;

    for (p = l->m_list; p; p = p->m_next) {
        int m = 1 << b;

        VecSubTo(&t, v, &p->m_pos);
        d = VecLength(&t);
        if (!(p->m_skip & m) && TrackCamInZone(p, v) == 1 && d < best) {
            best = d;
            r = p;
        }
        if (d < any) {
            any = d;
            ra = p;
        }
    }
    if (!r) {
        r = ra;
    }
    return r;
}

void func_8008C78C(void) {
    D_800CBDD4++;
    D_800CBDF4++;
    D_800CBDCC++;
    D_800CBDE4++;
    D_800CBDE8++;
    D_800CBDEC++;
    D_800CBDF0++;
}

/* chunk_61's and this chunk's .sbss (0x800CBDC8), one file's: their words
 * interleave, defined here, under names of their own so the order is theirs
 * (docs/data_map.md, ".bss"). From 0x800CBDF8, six vectors of four words (x,
 * y, z and a fourth nothing reads), each on 8; chunk_61 reads their x, y and
 * z by names of their own. */
extern "C" {
short D_800CBDC8_def asm("gTrackCamLensFrom");
short D_800CBDCA_def asm("gTrackCamLens");
int D_800CBDCC_def asm("D_800CBDCC");
int D_800CBDD0_def asm("gTrackCamFrames");
int D_800CBDD4_def asm("D_800CBDD4");
int D_800CBDD8_def asm("D_800CBDD8");
int D_800CBDDC_def asm("D_800CBDDC");
int D_800CBDE0_def asm("D_800CBDE0");
int D_800CBDE4_def asm("D_800CBDE4");
int D_800CBDE8_def asm("D_800CBDE8");
int D_800CBDEC_def asm("D_800CBDEC");
int D_800CBDF0_def asm("D_800CBDF0");
int D_800CBDF4_def asm("D_800CBDF4");
int D_800CBDF8_def[4] asm("D_800CBDF8");
int D_800CBE08_def[4] asm("D_800CBE08");
int D_800CBE18_def[4] asm("D_800CBE18");
int D_800CBE28_def[4] asm("D_800CBE28");
int D_800CBE38_def[4] asm("D_800CBE38");
int D_800CBE48_def[4] asm("D_800CBE48");
}
__asm__(".globl D_800CBDFC, D_800CBE00, D_800CBE0C, D_800CBE10, D_800CBE1C, D_800CBE20, "
        "D_800CBE2C, D_800CBE30, D_800CBE3C, D_800CBE40, D_800CBE4C, D_800CBE50");
SECOND_NAME("D_800CBDFC", "D_800CBDF8 + 4");
SECOND_NAME("D_800CBE00", "D_800CBDF8 + 8");
SECOND_NAME("D_800CBE0C", "D_800CBE08 + 4");
SECOND_NAME("D_800CBE10", "D_800CBE08 + 8");
SECOND_NAME("D_800CBE1C", "D_800CBE18 + 4");
SECOND_NAME("D_800CBE20", "D_800CBE18 + 8");
SECOND_NAME("D_800CBE2C", "D_800CBE28 + 4");
SECOND_NAME("D_800CBE30", "D_800CBE28 + 8");
SECOND_NAME("D_800CBE3C", "D_800CBE38 + 4");
SECOND_NAME("D_800CBE40", "D_800CBE38 + 8");
SECOND_NAME("D_800CBE4C", "D_800CBE48 + 4");
SECOND_NAME("D_800CBE50", "D_800CBE48 + 8");
