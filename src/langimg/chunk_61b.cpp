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
#include "langimg/world.h"

/* chunk_61 from TrackCamAtPoint to WorldViewStaticInit, the static initializer that ends the file of
 * chunk_60b and chunk_61, built without -fno-expensive-optimizations
 * (docs/matching/issue-62-langimg-chunk61.md). */

extern int D_800CBDCC;
extern int D_800CBDD4;
extern int D_800CBDE4;
extern int D_800CBDE8;
extern int D_800CBDEC;
extern int D_800CBDF0;
extern int D_800CBDF4;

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

/* The file's static initializer: seven counters incremented, which nothing else reads (as chunk_27a's,
 * the counts of a header's objects constructed, by the look of them; here nothing is built). */
void WorldViewStaticInit(void) {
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
int D_800CBDD8_def asm("gTrackCamLastX");
int D_800CBDDC_def asm("gTrackCamLastY");
int D_800CBDE0_def asm("gTrackCamLastZ");
int D_800CBDE4_def asm("D_800CBDE4");
int D_800CBDE8_def asm("D_800CBDE8");
int D_800CBDEC_def asm("D_800CBDEC");
int D_800CBDF0_def asm("D_800CBDF0");
int D_800CBDF4_def asm("D_800CBDF4");
int D_800CBDF8_def[4] asm("gTrackCamMoveX");
int D_800CBE08_def[4] asm("gTrackCamCubicX");
int D_800CBE18_def[4] asm("gTrackCamQuadX");
int D_800CBE28_def[4] asm("gTrackCamLinearX");
int D_800CBE38_def[4] asm("gTrackCamStartX");
int D_800CBE48_def[4] asm("gTrackCamEyeX");
}
__asm__(".globl gTrackCamMoveY, gTrackCamMoveZ, gTrackCamCubicY, gTrackCamCubicZ, gTrackCamQuadY, "
        "gTrackCamQuadZ, "
        "gTrackCamLinearY, gTrackCamLinearZ, gTrackCamStartY, gTrackCamStartZ, gTrackCamEyeY, "
        "gTrackCamEyeZ");
SECOND_NAME("gTrackCamMoveY", "gTrackCamMoveX + 4");
SECOND_NAME("gTrackCamMoveZ", "gTrackCamMoveX + 8");
SECOND_NAME("gTrackCamCubicY", "gTrackCamCubicX + 4");
SECOND_NAME("gTrackCamCubicZ", "gTrackCamCubicX + 8");
SECOND_NAME("gTrackCamQuadY", "gTrackCamQuadX + 4");
SECOND_NAME("gTrackCamQuadZ", "gTrackCamQuadX + 8");
SECOND_NAME("gTrackCamLinearY", "gTrackCamLinearX + 4");
SECOND_NAME("gTrackCamLinearZ", "gTrackCamLinearX + 8");
SECOND_NAME("gTrackCamStartY", "gTrackCamStartX + 4");
SECOND_NAME("gTrackCamStartZ", "gTrackCamStartX + 8");
SECOND_NAME("gTrackCamEyeY", "gTrackCamEyeX + 4");
SECOND_NAME("gTrackCamEyeZ", "gTrackCamEyeX + 8");
