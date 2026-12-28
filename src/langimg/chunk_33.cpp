#include "common.h"
#include "psyq.h"
#include "langimg/font.h"
#include "langimg/frustum.h"
#include "langimg/race.h"
#include "langimg/seq.h"
#include "langimg/spadstack.h"
#include "langimg/anim.h"
#include "langimg/render.h"
#include "langimg/backdrop.h"
#include "langimg/frame.h"
#include "langimg/screen.h"
#include "langimg/display.h"
#include "langimg/vecmath.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/motobase.h"
#include "langimg/rumble.h"
#include "langimg/loading.h"
#include "langimg/sprite.h"
#include "langimg/camera.h"
#include "langimg/gamestate.h"
#include "langimg/bike.h"
#include "langimg/traffic.h"
#include "langimg/trackvis.h"
#include "langimg/hud.h"
#include "langimg/racehud.h"
#include "langimg/particle.h"
#include "langimg/vtable.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-34-langimg-chunk33.md).
 *
 * An entry's m_bits.m_racing is read as its flags' word shifted unsigned
 * (((u32)b->m_flags >> 6) & 1): the original shifts it down (srl), where the
 * bit-field is tested masked (andi 0x40). */

// Codegen: Mr3DrawView matches only with MatRotationY declared void (its
// result unused; vecmath.h's returns m)
void MatRotationYV(MATRIX *m, MATRIX *s) __asm__("MatRotationY");

extern "C" {

extern int D_800C6804[];
extern int gSlipstreamImage0, gSlipstreamImage1, gSlipstreamImage2,
    gSlipstreamImage3; // four images
extern int D_800C6770[2];
extern short D_800C6778[2];
extern int D_800C677C[1]
                     [2]; // where the images go (declared small: its address built in one register)
/* The start of this chunk's .data (0x800C6770), after chunk_32's word: the two
 * flashes' timers and steps, where the images go, the four images and a table
 * nothing reads by name */
int D_800C6770[2] = {0, 0};
short D_800C6778[2] = {0, 0};
int D_800C677C_def[8] asm("D_800C677C") = {15, 0, 11, 6, 6, 9, 0, 13};
int gSlipstreamImage0 = 0;
int gSlipstreamImage1 = 0;
int gSlipstreamImage2 = 0;
int gSlipstreamImage3 = 0;
int D_800C67AC[8] = {3, 10, 27, 28, 29, 30, 5, 7};
extern int gRaceFont1, gRaceFont3; // fonts
extern int D_800D49F0;
}

void Mr3ShowDashboard(CModuleMr3 *o, int i, void *unused) {
    if (!o->m_358) {
        DashboardShow(gScreen->m_right, gScreen->m_bottom);
    }
}

void Mr3MarkNextPoint(CModuleMr3 *o, int i) {
    int k = o->m_470[i];
    Race *r = o->m_race;
    RaceEntry *b = 0;
    RacePath *t;
    int j;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    if (b) {
        t = b->m_path;
        if (t) {
            j = t->m_count - 1;
            do {
                int *e = t->m_points[j].m_1C;
                if (e) {
                    if (j == b->m_540 + 1) {
                        e[1] |= 2;
                    } else {
                        e[1] &= ~2;
                    }
                }
            } while (--j >= 0);
        }
    }
}

void Mr3DrawPoints(CModuleMr3 *o, int a, RaceEntry *l) {
    Screen *scr = gScreen;
    int x;
    int y;
    int m;
    short h[4];
    char buf[16];

    if (!a || !(o->m_race->m_00 & 0xA8) || !D_800D49A4) {
        x = scr->m_left;
        y = scr->m_top;
        m = 0;
    } else {
        x = scr->m_right;
        y = scr->m_top;
        m = 0x20;
    }
    gFontFlags = m;
    if (gFontMode != 8 || gFontGrey) {
        gFontMode = 8;
        gFontGrey = 0;
        FontSetColour();
    }
    if (gFontColour != 0xFFFFFF) {
        gFontColour = 0xFFFFFF;
        FontSetColour();
    }
    FontDraw((Font *)gRaceFont1, Mr3Text(o, 0x32), x, y, h);
    if (gFontColour != 0xFFFF) {
        gFontColour = 0xFFFF;
        FontSetColour();
    }
    y += h[3];
    IntToStr(buf, l->m_points);
    FontDraw((Font *)gRaceFont3, buf, x, y, h);
    if (l->m_pointsToAdd > 0) {
        y += h[3];
        IntToStr(buf, l->m_pointsToAdd);
        FontDraw((Font *)gRaceFont1, buf, x, y, h);
    }
    TrickMsgDraw((TrickMsg *)gTrickMsg, a, l);
}

// The table row read through one pointer bumped between its two words keeps GCC from
// strength-reducing them (the original indexes it from n each pass). The images' address in a
// local of its own puts its lui before the text's stores, as the original (the permuter's).
void Mr3DrawSlipstream(CModuleMr3 *o, int i) {
    int k;
    RaceEntry *b;
    Race *r;
    int on = o->m_f.m_active; // the flag read into an int: the original sign-extends it (negu)

    if (!on) {
        return;
    }
    if (!gSlipstreamImage0) {
        int a = (int)gVrmTable[27];
        int b = (int)gVrmTable[26];
        int c = (int)gVrmTable[25];
        int d = (int)gVrmTable[24];
        gSlipstreamImage0 = a;
        gSlipstreamImage1 = b;
        gSlipstreamImage2 = c;
        gSlipstreamImage3 = d;
    }
    k = o->m_470[i];
    r = o->m_race;
    b = 0;
    if (k >= 0) {
        b = &r->m_entries[k];
    }
    if (b && (int)(b->m_flags << 26) >> 27 == 1) {
        int v = ((CobjetMotoHumain *)b->m_bike)->m_slipstream;
        if (v > 0x1000) {
            v = 0x1000;
        }
        if (v >= 0x400) {
            Screen *scr;
            int n;
            int *imgs;
            int *p;
            int x;
            int y;
            D_800C6778[i] = (v & 0x1E00) >> 10;
            D_800C6770[i] += D_800C6778[i];
            if (D_800C6770[i] >= 0x10) {
                D_800C6770[i] = 0;
            }
            gSpriteMode = 0;
            gSpriteLevel = 0x80;
            gSpriteColour = 0xFFFFFF;
            scr = gScreen;
            n = D_800C6770[i] >> 2;
            imgs = &gSlipstreamImage0;
            p = imgs + n;
            x = scr->m_right;
            y = scr->m_top;
            do {
                int *e = D_800C677C[n];
                int tx = *e++ - 0x20;
                int ty = *e + 0x20;
                SpriteDraw((VrmTexture *)*p--, 0, x + tx, y + ty);
            } while (--n >= 0);
        } else {
            D_800C6770[i] = 0;
            D_800C6778[i] = 0;
        }
    }
}

void Mr3MarkCells(CModuleMr3 *o, WorldCell **z, int n) {
    Cobjet *last = 0;
    int test = 0;
    int skip;
    Cobjet *s;

    if (!o->m_304 || gGameTrack == 1) {
        test = 1;
    }
    s = *(Cobjet **)o->m_464; // the first player's character (chunk_38's)
    skip = 0;
    if (s && (o->m_race->m_kind == 1 || (s->m_flags & 0x200))) {
        skip = 1;
    }
    test &= 1;
    if (skip) {
        test = 0;
    }
    for (; n; n--, z++) {
        WorldCell *e = *z;
        int k;
        Cobjet **q;
        if (test && !TrackVisCell(gTrackVis, &e->m_x)) {
            *z = 0;
            continue;
        }
        // signed, as the original reads it (lh): bit 15, the visited mark, is clear here
        k = (short)e->m_count;
        q = (Cobjet **)e->m_objects;
        for (; k; k--) {
            Cobjet *x = *q++;
            if (x && x != last) {
                last = x;
                if (!(x->m_flags & 0x10)) {
                    x->m_flags |= 0x10;
                }
            }
        }
    }
}

void Mr3MarkObjects(CModuleMr3 *o) {
    CobjetList *l = (CobjetList *)o->m_74;
    int n = l->m_count;
    Cobjet **p = l->m_items;
    Vector3 v;
    int d[2];

    for (; n; n--) {
        Cobjet *e = *p++;
        if (e && (e->m_flags & 0xE) == 2) {
            Model *x = (Model *)CobjetGetModel(e);
            if (x) {
                ModelMesh *y = x->m_mesh;
                v = e->m_pos;
                if (FrustumContains((Frustum *)&gFrustumSmall, &v, y->m_radius,
                                    o->m_world->m_viewDistance, d)) {
                    e->m_flags |= 0x10;
                }
            }
        }
    }
}

void Mr3ScanGround(CModuleMr3 *o) {
    int k;
    WorldCell **p;

    FrustumScanGround((Frustum *)&gFrustumSmall, (int)o->m_world->m_visA, (int)o->m_world->m_visB,
                      (int)o->m_world->m_visC, &o->m_world->m_countA, &o->m_world->m_countB,
                      &o->m_world->m_countC);
    k = o->m_world->m_countA;
    p = o->m_world->m_visA;
    while (k--) {
        (*p++)->m_count &= 0x7FFF;
    }
    k = o->m_world->m_countB;
    p = o->m_world->m_visB;
    while (k--) {
        (*p++)->m_count &= 0x7FFF;
    }
    k = o->m_world->m_countC;
    p = o->m_world->m_visC;
    while (k--) {
        (*p++)->m_count &= 0x7FFF;
    }
}

// The race's bike k, or 0
static inline RaceEntry *RaceEntryAt33(Race *r, int k) {
    RaceEntry *b = 0;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    return b;
}

extern "C" {
extern int gWorldViews; // the players' WorldViews (world.h), declared small: its address is an la
}

// A matrix's translation set from a vector
static inline void SetTrans33(MATRIX *m, Vector3 *v) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

/* A player's view drawn: the camera's matrix for the frustum, then, by the
 * player's flags, the course's items (in three lists, with their sounds)
 * and the bike's position for the overlay. */
void Mr3DrawView(CModuleMr3 *o, int i) {
    u32 f = ((u32 *)o->m_488)[i]; // through a pointer: i * 4 + the array, as the original adds them
    MATRIX t;
    MATRIX u;

    TrackVisSetPlayer(gTrackVis, i);
    {
        MATRIX m;

        MatRotationYV(&m, &gCamera->m_inverse);
        t = m;
    }
    u = t;
    {
        Vector3 v = gCamera->m_pos;

        SetTrans33(&t, &v);
    }
    FrustumTransform(&gFrustum, &t);
    if ((f >> 3) & 1) {
        int sp, sp2, j;

        SpadStackCall((void *)Mr3ScanGround, o);
        GteSetViewMatrix(0, o->m_C68);
        WorldViewBeginFrame(&((WorldView *)&gWorldViews)[i]);
        sp = SetSp(0x1F8003F0);
        Mr3MarkCells(o, o->m_world->m_visA, o->m_world->m_countA);
        SetSp(sp);
        WorldDraw();
        sp2 = SetSp(0x1F8003F0);
        Mr3MarkCells(o, o->m_world->m_visB, o->m_world->m_countB);
        for (j = 0; j < o->m_world->m_countB; j++) {
            WorldViewAddSector(&((WorldView *)&gWorldViews)[i], o->m_world->m_visB[j], 0);
        }
        Mr3MarkCells(o, o->m_world->m_visC, o->m_world->m_countC);
        for (j = 0; j < o->m_world->m_countC; j++) {
            WorldViewAddSector(&((WorldView *)&gWorldViews)[i], o->m_world->m_visC[j], 1);
        }
        SetSp(sp2);
        WorldViewDraw(&((WorldView *)&gWorldViews)[i]);
    }
    if ((f >> 1) & 1) {
        Vector3 v;

        CobjetGetPosition((Cobjet *)RaceEntryAt33(o->m_race, o->m_470[i])->m_bike, &v);
        SpadStackCall((void *)BackdropDraw, o->m_C60, i, 0);
    }
}

void Mr3InitShadows(CModuleMr3 *o) {
    int i;
    Vector3 v;
    Vector3 lo;
    Vector3 hi;
    RaceEntry *b = o->m_race->m_entries;

    for (i = 0; i < 5; b++, i++) {
        if (((u32)b->m_flags >> 6) & 1) {
            /* do/while (0), a workaround (the permuter's): without it GCC
             * hoists &v out of the loop */
            do {
                v = b->m_bike->m_08;
                b->m_184 = 0;
                ShadowInit(&b->m_shadows, &v, 0x20);
            } while (0);
            ShadowInit(&b->m_C8, &v, 0x20);
            b->m_16C.vz = 0x7FFFFFFF;
            b->m_16C.vy = 0x7FFFFFFF;
            b->m_16C.vx = 0x7FFFFFFF;
            b->m_178.vz = 0x80000000;
            b->m_178.vy = 0x80000000;
            b->m_178.vx = 0x80000000;
            AnimSubtreeBounds(&b->m_anim, 0, &b->m_16C, &b->m_178, 1);
            b->m_13C.vz = 0x7FFFFFFF;
            b->m_13C.vy = 0x7FFFFFFF;
            b->m_13C.vx = 0x7FFFFFFF;
            b->m_148.vz = 0x80000000;
            b->m_148.vy = 0x80000000;
            b->m_148.vx = 0x80000000;
            AnimChannelBounds(&b->m_anim, 0, &b->m_154, &b->m_160, 1);
            AnimSubtreeBounds(&b->m_anim, 1, &lo, &hi, 1);
            VecMin(&b->m_154, &lo);
            VecMax(&b->m_160, &lo);
            VecMin(&b->m_154, &hi);
            VecMax(&b->m_160, &hi);
            AnimSubtreeBounds(&b->m_anim, 0x15, &lo, &hi, 1);
            VecMin(&b->m_154, &lo);
            VecMax(&b->m_160, &lo);
            VecMin(&b->m_154, &hi);
            VecMax(&b->m_160, &hi);
        }
    }
}

void Mr3QuitHook(CModuleMr3 *o) {
}

// The count and the flag 1 set before the bikes' table is read (the prologue sets them first),
// the vector copied field by field with the flag stored between its loads and stores, a bike
// pointer and count of the second walk's own, c bumped before f, and the vtable entry called as
// returning int (its table in $v1).
void Mr3DrawShadows(CModuleMr3 *o) {
    int i;
    int j;
    RaceEntry *b;
    Vector3 v;
    MATRIX m;
    int *f;
    int *c;
    int one;

    i = 0;
    one = 1;
    b = o->m_race->m_entries;
    for (; i < 5; b++, i++) {
        if (((u32)b->m_flags >> 6) & 1) {
            if (b->m_189) {
                if (!b->m_184) {
                    {
                        long x = b->m_crash.m_riderMatrix.t[0];
                        long y = b->m_crash.m_riderMatrix.t[1];
                        long z = b->m_crash.m_riderMatrix.t[2];

                        b->m_184 = one;
                        v.vx = x;
                        v.vy = y;
                        v.vz = z;
                    }
                    ShadowPlace(&b->m_C8, &v);
                }
                RaceEntryBox(b, &m, 0x4CC);
                ShadowUpdate(&b->m_shadows, b->m_bike->m_34, &b->m_154, &b->m_160);
                ShadowUpdate(&b->m_C8, &m, &b->m_13C, &b->m_148);
            } else {
                b->m_184 = 0;
                ShadowUpdate(&b->m_shadows, b->m_bike->m_34, &b->m_16C, &b->m_178);
            }
        }
    }
    for (j = 0, c = o->m_BC, f = (int *)o->m_488; j < 2; c++, j++, f++) {
        if (*f & 1) {
            Display *g = gDisplay;
            ((int (*)(void *, int))g->m_vt[14].m_func)((char *)g + g->m_vt[14].m_delta, *c);
            RaceEntry *b = o->m_race->m_entries;
            int i;

            for (i = 0; i < 5; b++, i++) {
                if (((u32)b->m_flags >> 6) & 1 && !b->m_325) {
                    ShadowDraw(&b->m_shadows, j);
                    if (b->m_184) {
                        ShadowDraw(&b->m_C8, j);
                    }
                }
            }
        }
    }
}

char *RaceModeName(int i) {
    switch (i) {
    case 0:
        return "UNUSED";
    case 1:
        return "NOTSTARTED";
    case 2:
        return "RUNNING";
    case 3:
        return "ARRIVED";
    case 4:
        return "ELIMINATED";
    }
    return "ERROR";
}

static inline int Mr3MessageAdd(CModuleMr3 *o, u32 i, char *a, int b, int img, int c, int d) {
    return HudFeedAdd((HudFeed *)o->m_310[i], a, b, img, c, 0, 300, d);
}
int Mr3Message(CModuleMr3 *o, char *a, int b, u32 i, int k, int c, int d) {
    int r = -1;

    if (i < 2 && o->m_310[i]) {
        if (k >= 0) {
            if (k < 5) {
                r = k;
            } else {
                r = 4;
            }
        } else {
            r = 0;
        }
        c &= 0xFFFFFF;
        // The image's index scaled by hand: indexed, GCC built m_310's address first.
        r = Mr3MessageAdd(o, i, a, b, *(int *)((u8 *)D_800C6804 + (r << 2)), c, d);
    }
    return r;
}

void Mr3Entry15(void) {
}

// The speed with its lap bonus in a block-local sum, so the product of the multiply by 0xB33
// shares its register
void Mr3DrawCrouch(CModuleMr3 *o, Display *g, int i, int a) {
    int k;
    Race *r;
    RaceEntry *b;
    CobjetMotoHumain *st;
    Screen *s;
    VtEntry *vt;
    int q;
    int v;
    int h;
    int w;
    int lo;
    int sc = 0xB33;
    int x;
    VrmTexture *img;

    if (!g) {
        return;
    }
    k = o->m_470[i];
    r = o->m_race;
    b = 0;
    if (k >= 0) {
        b = &r->m_entries[k];
    }
    if (!b) {
        return;
    }
    st = (CobjetMotoHumain *)b->m_bike;
    if (!st->m_59 || !st->m_motorKind) {
        return;
    }
    vt = g->m_vt;
    s = ((Screen * (*)(void *, int)) vt[14].m_func)((char *)g + vt[14].m_delta,
                                                    o->m_C4[i]); // the screen selected
    v = st->m_crouch.m_value;
    q = st->m_crouchRate / 4;
    h = st->m_takeoffCrouchRate / 2;
    o->m_39C[i] -= 0x51;
    if (o->m_39C[i] < 0) {
        o->m_39C[i] = 0;
    }
    if (h != o->m_3A4[i]) {
        o->m_3A4[i] = h;
        o->m_39C[i] = 0x1000;
    }
    lo = v - 0x1000;
    {
        int d = o->m_3A4[i] - lo - q;
        int u = v + q;

        u += (o->m_39C[i] * d) >> 12;
        w = (u * sc >> 12) + 0x666;
    }
    gSpriteLevel = 0x80;
    img = (VrmTexture *)gVrmTable[151];
    gSpriteMode = 0;
    {
        int y = s->m_right - 1;

        x = y - (img->m_u1 - img->m_u0);
    }
    if (!i && a) {
        x = s->m_left;
    }
    SpriteDrawScaled(img, 0x220, x + 0x21, s->m_top + o->m_3AC, 0x1000, w, 0);
}

extern "C" {
extern int D_800CB374;
}

/* The race's frame: its state, then (unless paused) the bikes' frame (Mr3BikesFrame), their
 * paths, the HUD's lines and the cameras, the countdown's sounds, the views. */
int Mr3Frame(CModuleMr3 *o) {
    int two = (o->m_race->m_00 & 0xA8) != 0;
    int ran = 0;
    int a, v;

    if (!o->m_304) {
        gRumbleOn = 1;
    } else {
        gRumbleOn = 0;
    }
    gRace = (CModuleMr3 *)gModuleAdding;
    CModuleKeepFrame(o);
    o->m_348 = 0;
    Mr3EndCrashes(o);
    SPAD_STACK(0x1F8003F8);
    Mr3FrameBegin(o);
    SPAD_STACK_END();
    if (!o->m_348 && !o->m_35C) {
        o->m_380 = o->m_382 != 0;
        SPAD_STACK(0x1F800300);
        HudListUpdate(gHud, 0);
        SPAD_STACK_END();
        HudFeedUpdate((HudFeed *)o->m_310[0]);
        if (o->m_310[1]) {
            HudFeedUpdate((HudFeed *)o->m_310[1]);
        }
        if (o->m_358 || (o->m_498->m_19)) {
            if (o->m_race->m_kind != 1) {
                Mr3ClockUpdate(o);
            }
            o->m_490 |= o->m_race->m_1E3A || o->m_358;
            switch (o->m_race->m_kind) {
            case 1:
                break;
            case 2:
                Mr3CountdownUpdate(o);
                break;
            case 3:
            case 4:
                Mr3RacingUpdate(o);
                break;
            case 5:
            case 6:
                Mr3EndMenu(o);
                break;
            case 7:
            case 8:
                Mr3EndMenuRanked(o);
                break;
            }
            if ((o->m_380 = o->m_380 && o->m_382)) {
                Mr3BikesFrame(o);
                ran = 1;
                SPAD_STACK(0x1F8003F8);
                ParticlesStep(&gParticles);
                SPAD_STACK_END();
                if (gGameMode == 2) {
                    int i;
                    RaceEntry *b;

                    for (i = 0, b = o->m_race->m_entries; i < 5; b++, i++) {
                        if ((b->m_flags & 0x7E) == 0x42 && RaceEntryCheckpoints(b, o)) {
                            RaceEntrySetMode(b, 3);
                            if (!o->m_304) {
                                RaceSortPlaces(o->m_race, 0);
                                {
                                    int p = o->m_race->m_placeOf[i];

                                    b->m_place = p;
                                }
                            }
                            Mr3EntryFinished(o, b, i);
                        }
                    }
                }
                if (o->m_race->m_00 == 2) {
                    Mr3ScriptUpdate(o->m_script, o);
                }
                AnimListUpdate((AnimList *)o->m_3E0, gTimerGameTime);
                SPAD_STACK(0x1F8003F8);
                TrafficUpdate((Traffic *)o->m_3F4, o->m_track);
                SPAD_STACK_END();
                if (gRaceGap) {
                    int k;

                    k = two;
                    do {
                        RaceGapSlide((RaceGap *)gRaceGap, k);
                    } while (--k >= 0);
                }
                if (gTrickMsg) {
                    int k;

                    k = two;
                    do {
                        TrickMsgUpdate((TrickMsg *)gTrickMsg, k,
                                       RaceEntryAt33(o->m_race, o->m_470[k]));
                    } while (--k >= 0);
                }
                if (two) {
                    RaceEntry *b = RaceEntryAt33(o->m_race, o->m_470[1]);

                    if (b) {
                        MotoBaseGetPlace(b->m_bike, &a, &v);
                        TrackVisSetPlayer(gTrackVis, 1);
                        TrackVisFollow(gTrackVis, v);
                    }
                }
                {
                    RaceEntry *b = RaceEntryAt33(o->m_race, o->m_470[0]);

                    if (b) {
                        MotoBaseGetPlace(b->m_bike, &a, &v);
                        if (a) {
                            v = 0;
                        }
                        TrackVisSetPlayer(gTrackVis, 0);
                        TrackVisFollow(gTrackVis, v);
                    }
                }
            }
            {
                int k;

                k = 2;
                do {
                    Mr3PicUpdate(&o->m_3B8[k]);
                } while (--k >= 0);
            }
        }
        {
            Race *r = o->m_race;
            int t = r->m_1DF4;

            if ((u32)(r->m_kind - 2) < 2) {
                if (t < -5499 || !D_800CB374) {
                    StartLightsInit((StartLights *)&gStartLights, t);
                } else if ((u32)(t + 5499) < 7000) {
                    StartLightsUpdate((StartLights *)&gStartLights, t);
                }
            }
        }
        if (o->m_race->m_kind == 1) {
            Mr3IntroUpdate(o);
        }
        SPAD_STACK(0x1F8003F8);
        SeqSetStep(o->m_seqs);
        SPAD_STACK_END();
    }
    SPAD_STACK(0x1F8003F8);
    Mr3FrameRecord(o);
    SPAD_STACK_END();
    if (!o->m_348) {
        if (o->m_304) {
            GameMenuFillResultPages(o->m_gameMenu, o->m_race);
        }
        Mr3CamerasUpdate(o);
        SPAD_STACK(0x1F8003F8);
        Mr3UpdateFrustums(o);
        SPAD_STACK_END();
        if (!o->m_358 && o->m_380 && o->m_382 == 1) {
            Mr3SoundsUpdate(o, ran);
        }
    }
    if (o->m_382 < 0) {
        o->m_382++;
    }
    gRace = 0;
    o->m_358 = 0;
    if (o->m_gameMenu->m_170 > 0) {
        o->m_gameMenu->m_170--;
    }
    return 1;
}

void Mr3CountEntries(CModuleMr3 *o) {
    Race *r = o->m_race;
    RaceEntry *p;
    RaceEntry *end;
    RaceEntry *e2;
    int n;
    int m;
    int one;

    o->m_318 = r->m_00;
    o->m_31C = r->m_kind;
    o->m_320 = r->m_laps;
    n = 0;
    end = &r->m_entries[0];
    p = &r->m_entries[4];
    do {
        if (((u32)p->m_flags >> 6) & 1) {
            n++;
        }
    } while (p-- != end);
    o->m_racing = n;
    one = 1;
    m = 0;
    e2 = &o->m_race->m_entries[0];
    p = &o->m_race->m_entries[4];
    do {
        if (((u32)p->m_flags >> 6) & 1 && (int)(p->m_flags << 26) >> 27 == one) {
            m++;
        }
    } while (p-- != e2);
    o->m_playersRacing = m;
    o->m_screens = (o->m_race->m_00 & 0xA8) ? 2 : 1;
}

int Mr3FrameBegin(CModuleMr3 *o) {
    int i;

    o->m_35C = gTimerPaused;
    o->m_race->m_1E3A = 0;
    o->m_300 = 0;
    o->m_380 = 1;
    if (o->m_358 || (o->m_498->m_19)) {
        int a = -1;
        if (!o->m_35C && !o->m_358) {
            o->m_300 = 1;
            a = Mr3ReplayPlay(o);
        }
        TimerEndFrame((Timer *)&gTimerSmall, a);
        CanimGameClockUpdate();
    }
    if (o->m_358) {
        Mr3StartSeqs(o);
    }
    for (i = 3; i >= 0; i--) {
        ((int *)o->m_E4)[i] = 0; // one per object kind (chunk_03)
    }
    // The players' flags as words: b0 cleared and b1-b9 set for the second, b0-b9 for the first
    ((int *)o->m_488)[1] = (((int *)o->m_488)[1] & ~1) | 0x3FE;
    ((int *)o->m_488)[0] |= 0x3FF;
    if ((o->m_race->m_00 & 0xA8) && (o->m_498->m_19) && o->m_race->m_kind != 1) {
        D_800D49F0 |= 0x10;
    } else {
        D_800D49F0 &= ~0x10;
    }
    if (o->m_00b >> 7) { // m_f.m_b7, read unsigned
        FrustumClearCells((Frustum *)&gFrustumSmall);
        Mr3NextIntroSeq(o);
    }
    Mr3CountEntries(o);
    return 1;
}

// Seq's flags word (m_state to m_count) read whole: the original shifts m_mode out
// of it and compares that, where the bit-field is compared masked (and 0xFC0, 0x80)
static inline u32 SeqWord33(Seq *s) {
    return *(u32 *)((char *)s + 0x18);
}

int Mr3StartSeqs(CModuleMr3 *o) {
    Seq *s;

    Mr3PlacesLayout(o);
    for (s = o->m_seqs->m_first; s; s = s->m_next) {
        if (((SeqWord33(s) >> 6) & 0x3F) == 2) { // m_mode
            SeqStart(s, 1, 0, -1);
        }
    }
    if (o->m_498->m_seqs[10]) {
        SeqStart(o->m_498->m_seqs[10], 1, 1, -1);
    }
    return 1;
}

int Mr3FrameRecord(CModuleMr3 *o) {
    if (o->m_300) {
        Mr3ReplayRecord(o);
        Mr3ReplayCheck(o);
    }
    return 1;
}

int Mr3EndCrashes(CModuleMr3 *o) {
    int i;

    if (o->m_2F4) {
        RaceEntry *b = o->m_race->m_entries;
        for (i = 0; i < 5; b++, i++) {
            if (((u32)b->m_flags >> 6) & 1 && b->m_189) {
                b->m_189 = 0;
                b->m_188 = 0;
                b->m_18A = 0;
                b->m_185 = 1;
                RaceEntryCrashEnd((RaceEntry *)b);
            }
        }
        Mr3RaceReset(o);
        o->m_2F4 = 0;
    }
    return 1;
}

/* After the file's strings: the panel images Mr3MessageAdd is given, by
 * kind (0x800C6804) */
int D_800C6804[5] = {0x10, 0x13, 0x12, 0x11, 0x14};
