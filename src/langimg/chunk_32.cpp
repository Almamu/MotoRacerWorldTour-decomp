#include "common.h"
#include "match.h"
#include "langimg/font.h"
#include "langimg/spadstack.h"
#include "langimg/anim.h"
#include "langimg/frame.h"
#include "langimg/screen.h"
#include "langimg/display.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/frustum.h"
#include "langimg/mr3.h"
#include "langimg/motobase.h"
#include "langimg/racepanel.h"
#include "langimg/loading.h"
#include "langimg/sprite.h"
#include "langimg/gamestate.h"
#include "langimg/bike.h"
#include "langimg/cockpit.h"
#include "langimg/seq.h"
#include "langimg/sfx.h"
#include "langimg/music.h"
#include "langimg/skidmark.h"
#include "langimg/bikesound.h"
#include "langimg/hud.h"
#include "langimg/racehud.h"
#include "langimg/particle.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-33-langimg-chunk32.md). */

extern "C" {
// What the vtable's call returns (Mr3DrawBikes)
struct Ob32 {
    u8 m_00[0x9C];
    void *m_9C;
};
// The race (chunk_38's Own38)

/* The file's .data (0x800C675C): a header's colours nothing reads, then a
 * word this file reads with $gp; chunk_33's data follows (one file?) */
static int sColours[4] UNUSED = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};
int D_800C676C = 0;
extern int D_800CB374;
extern int D_800CB3BC;
extern int D_800CB410;
extern int gRaceFont3;
extern u32 D_800D49F0;
extern int D_800D5FD8;

void BikeDraw(CModuleMr3 *o, int i, RaceEntry *b, void *m, void *prev, int l, int z);
void MapMarkersReset(void);
void MapMarkersDraw(Race *r, int a, RaceEntry *b, int s);
void func_80052720_o(CModuleMr3 *o) __asm__("Mr3DrawCheatBits");
// bike.h's MotoPlaceFrom, called with the race's module in $a2 as well
void MotoPlaceFrom32(CobjetMotoHumain *b, CobjetMotoHumain *s, CModuleMr3 *o) asm("MotoPlaceFrom");
}

int RaceEntryCheckpoints(RaceEntry *b, CModuleMr3 *o) {
    int n = RaceEntryPassCheckpoint(b, o);
    int r = 0;

    if (n) {
        b->m_540 += n;
        n = b->m_540;
        if (b->m_544 < n) {
            b->m_544 = n;
            RaceEntryReachCheckpoint(b, n, o);
        }
        if (RaceEntryPathDone(b)) {
            r = 1;
        }
    }
    return r;
}

int RaceEntryPathDone(RaceEntry *b) {
    if (!b->m_path) {
        return 0;
    }
    return b->m_540 >= b->m_path->m_count - 1;
}

void RaceEntryReachCheckpoint(RaceEntry *b, int n, CModuleMr3 *o) {
    Race *r = o->m_race;

    if (!(r->m_00 & 0xA8) && b->m_path) {
        r->m_timeLimit = b->m_path->m_points[n].m_14[D_800D5F30];
        SfxPlay(0x45, 0x7F);
    }
}

static inline void func_80051618_set(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

int RaceEntryPassCheckpoint(RaceEntry *b, CModuleMr3 *o) {
    int r;
    RacePath *p = b->m_path;
    Vector3 pos;

    if (!p) {
        return 0;
    }
    r = 0;
    pos = b->m_bike->m_pos;
    if (b->m_540 + 1 < p->m_count) {
        RacePathPoint *pt = &p->m_points[b->m_540];
        Vector3 next = pt[1].m_pos;
        Vector3 cur = pt->m_pos;
        Vector3 d1, d2;
        int ok;

        VecSubTo(&d1, &next, &cur);
        d1.vy = 0;
        VecSubTo(&d2, &pos, &next);
        d2.vy = 0;
        ok = VecDotFix(&d2, &d1) > 0;
        if (ok) {
            if (VecLengthSq(&d2) > 0x10000000) {
                ok = 0;
            }
            if (ok) {
                if (b->m_bike->m_frontColl->m_face->m_surface == 6 &&
                    b->m_540 < b->m_path->m_count - 2) {
                    ok = 0;
                }
                if (ok) {
                    func_80051618_set(&b->m_startPos, &next);
                    r = 1;
                    if (b->m_540 < b->m_path->m_count - 1) {
                        b->m_startAngles = pt[1].m_angles;
                    }
                    if (gGameTrack == 11 && b->m_540 == 3 && b->m_playerIndex == 1 && gRace &&
                        (gRace->m_race->m_00 & 0xA8)) {
                        b->m_startAngles.vy = 0;
                    }
                }
            }
        }
    }
    return r;
}

void RaceEntryRespawn(RaceEntry *b) {
    CobjetMotoHumain *s = (CobjetMotoHumain *)b->m_bike;

    if (s && s->m_onSurface6 && s->m_surface6Armed && !RaceEntryPathDone(b)) {
        if (s->m_surface6Time >= 0x899 || (s->m_surface6Time >= 0x1F5 && !s->m_10C)) {
            MotoPlaceAt(s, &b->m_startPos, &b->m_startAngles);
            if (!b->m_540) {
                s->m_surface6Armed = 0;
            }
            b->m_564 = 1;
        }
    }
}

void RaceEntryPenalty(RaceEntry *b, int x) {
    if (gRace->m_race->m_10->m_state == 5) {
        int on = b->m_564;
        int was = on;

        if (x >= 0xF01) {
            on = 0;
        } else if (x < 0x100) {
            on = 1;
        }
        if (on && !was) {
            b->m_560++;
            gRace->m_race->m_lapTimes[b->m_playerIndex][0] += 5000;
            if (b->m_index != -1) {
                HudLayout *p;

                RacePanelSetLap(gRacePanel, b->m_index, b->m_560, 0);
                p = Mr3HudLayout(gRace, b->m_index);
                if (p) {
                    HudLabel *q = HudLayoutGet(p, 2, 1);

                    if (q) {
                        q->m_1C.mask = 1;
                        q->m_1C.timer = 1000;
                        q->m_1C.c1 = 0;
                    }
                }
            }
        }
        b->m_564 = on;
    }
}

void Mr3ScriptStop(Mr3Script *s, CModuleMr3 *o) {
    Mr3ScriptEndStep(s, o);
    s->m_cur = -1;
}

void Mr3ScriptSet(Mr3Script *s, int i, int kind, int a, RaceEntry *b, CobjetMotoHumain *c) {
    Mr3ScriptStep *p = &s->m_steps[i];

    p->m_kind = kind;
    p->m_length = a;
    p->m_entry = b;
    p->m_bike = c;
}

int Mr3ScriptStart(Mr3Script *s, CModuleMr3 *o, int i) {
    int r = 0;
    int n = s->m_count;

    if (i >= 0) {
        goto test;
    next:
        i++;
    test:
        if (i < n) {
            Mr3ScriptStep *p = &s->m_steps[i];
            int kind = p->m_kind;

            p->m_left = p->m_length;
            switch (kind) {
            case 1:
            case 8:
            case 9:
            case 10:
                r = 1;
                // falls through (with a break, GCC lays the cases out differently)
            case 0:
                if (p->m_left >= 0) {
                    r = 1;
                }
                break;
            case 2:
            case 4:
                if (!o->m_304 && !(o->m_race->m_00 & 0x102)) {
                    Race *rr = o->m_race;
                    RaceEntry *b = 0;

                    if (rr->m_1E24[0] >= 0) {
                        b = &((RaceEntry *)rr->m_entries)[rr->m_1E24[0]];
                    }
                    if (b->m_flagBytes[1] == 3 && (!b->m_place || kind == 4) && rr->m_ghostBike) {
                        CobjetMotoHumain *nb, *old;

                        if (kind == 2) {
                            MusicPlay(14, 0);
                        }
                        old = (CobjetMotoHumain *)b->m_bike;
                        nb = (CobjetMotoHumain *)o->m_race->m_ghostBike;
                        p->m_entry = b;
                        p->m_bike = (CobjetMotoHumain *)b->m_bike;
                        b->m_bike = nb;
                        b->m_flags = (b->m_flags & ~0x3E) | 4;
                        nb->m_entry = b;
                        MotoAiCopy((MotoAi *)nb, (MotoAi *)old, o);
                        p->m_left = p->m_length;
                        r = 1;
                    }
                }
                break;
            case 3: {
                Mr3ScriptStep *q = &s->m_steps[s->m_cur];

                if (q->m_kind == 2) {
                    p->m_entry = q->m_entry;
                    p->m_bike = q->m_bike;
                    p->m_left = p->m_length;
                    r = 1;
                }
                break;
            }
            case 5: {
                Race *rr = o->m_race;

                if (!(rr->m_00 & 0xA8)) {
                    RaceEntry *b = 0;

                    if (rr->m_1E24[0] >= 0) {
                        b = &((RaceEntry *)rr->m_entries)[rr->m_1E24[0]];
                    }
                    if (b->m_flagBytes[1] == 3) {
                        r = 1;
                        o->m_43C[0]->m_swingState = 6;
                        o->m_382 = 0;
                        SfxStopRace();
                    }
                }
                break;
            }
            case 7:
                r = SeqSetStart(o->m_seqs, o->m_498->m_seqs[8], 1, 0, -1) != 0;
                break;
            case 6:
                break;
            }
            if (!r) {
                goto next;
            }
        }
    }
    s->m_cur = i;
    return r;
}

int Mr3ScriptEndStep(Mr3Script *s, CModuleMr3 *o) {
    int r = 0;

    if (s->m_cur >= 0 && s->m_cur < s->m_count) {
        Mr3ScriptStep *p = &s->m_steps[s->m_cur];

        r = 1;
        switch (p->m_kind) {
        case 0:
        case 1:
        case 2:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
            break;
        case 3:
        case 4: {
            RaceEntry *b = p->m_entry;
            CobjetMotoHumain *n, *old;

            b->m_flags = (b->m_flags & ~0x3E) | 2;
            n = p->m_bike;
            old = (CobjetMotoHumain *)b->m_bike;
            b->m_bike = n;
            n->m_entry = b;
            MotoPlaceFrom32(n, old, o);
            break;
        }
        case 5:
            o->m_382 = 1;
            break;
        }
    }
    if (r) {
        D_800CB3BC = 1;
    }
    return r;
}

// The search is a goto loop: written as a for or a while, GCC copies its first test before it.
int Mr3ScriptUpdate(Mr3Script *s, CModuleMr3 *o) {
    int r = 0;

    if (s->m_cur >= 0 && s->m_cur < s->m_count) {
        Mr3ScriptStep *p = &s->m_steps[s->m_cur];
        int done = 0;

        r = 1;
        switch (p->m_kind) {
        case 8:
            p->m_left -= gTimerElapsed;
            done = p->m_left < 0 && (u32)(o->m_race->m_kind - 5) < 4;
            break;
        case 10:
            done = !HudListHasId(gHud, 3) && !HudListHasId(gHud, 4);
            break;
        case 9: {
            Seq *n = o->m_seqs->m_first;
            int found = 0;

            goto test;
        next:
            n = n->m_next;
        test:
            if (n) {
                // A workaround: the do { } while (0) weighs the node's uses as a loop's, which
                // puts it in $a0 as in the original (the permuter's find).
                do {
                    // m_state << 30, as below
                    if ((u32)(n->m_mode - 5) >= 3 || !(n->m_state << 30)) {
                        goto next;
                    }
                    found = 1;
                } while (0);
            }
            done = !found;
            break;
        }
        case 1:
            Mr3HidePlaces(o);
            done = 1;
            break;
        case 3:
        case 4:
            p->m_left -= gTimerElapsed;
            if (p->m_left < 0) {
                done = 1;
                o->m_382 = -1;
                SfxStopRace();
            }
            break;
        case 0:
        case 2:
            p->m_left -= gTimerElapsed;
            if (D_800CB410 || p->m_left < 0) {
                done = 1;
            }
            break;
        case 5:
            if (!o->m_43C[0]->m_swingState) {
                done = 1;
            }
            break;
        case 7:
            // m_state << 30: the original tests the two bits with sll; written !m_state, GCC uses andi
            if (!o->m_498->m_seqs[8] || !(o->m_498->m_seqs[8]->m_state << 30)) {
                done = 1;
            }
            break;
        case 6:
            break;
        }
        if (done) {
            Mr3ScriptEndStep(s, o);
            r = Mr3ScriptStart(s, o, s->m_cur + 1);
        }
        if (!r) {
            o->m_gameMenu->m_keys.m_04 = -1;
        }
    }
    return r;
}

Mr3ScriptStep *Mr3ScriptCurrent(Mr3Script *s) {
    Mr3ScriptStep *p = 0;

    if (s->m_cur >= 0 && s->m_cur < s->m_count) {
        p = &s->m_steps[s->m_cur];
    }
    return p;
}

/* The race's draw: the HUD's two sets of lines, then each view's scene (Mr3DrawView), its
 * sprites, the map, the bikes' names, then the text. The index is the original's store-flag
 * (sltu in the delay slot) when written i = m != 0; with the flag in an if under it, or as
 * m && ..., the jump pass makes both store-flags. Needs -fmove-all-movables (the loop's
 * constants hoisted and spilled into $t0) and the loop's index apart from the blocks' (int j).
 * Two shapes from group D25c give the original's registers and branches:
 * - c is one variable for the first block's 0x100 and the second block's flag. It is then live
 *   in the first loop and can't share $s3 with f, takes $s4 first, and the 0x200 gets $s3;
 * - the 0x200 is set in both arms of the flag's if. The else arm then isn't empty, so the jump
 *   pass keeps the branch (no store-flag) and the j over the arm. reorg fills the bne's slot
 *   with the then arm's 0x200 and the j's with the 1. */
// Group X2: no local for o->m_C4, read at each use (12 -> 11 aligned).
int Mr3Draw(CModuleMr3 *o) {
    int i;
    int c;

    gRace = (CModuleMr3 *)gModuleAdding;
    CModuleKeepDraw(o);
    if (gRaceGap && !((s8 *)gRaceGap)[2]) {
        int f;

        if (o->m_race->m_00 & 0xA8) {
            f = -1;
            i = 1;
        } else {
            f = 0x20;
            i = 0;
        }
        c = 0x100; // c, the flag below, is live here: $s4, not f's $s3
        do {
            RaceGapPlace((RaceGap *)gRaceGap, i, f, ScreenListGet(&gDisplay->m_screens, o->m_C4[i]),
                         c);
        } while (--i >= 0);
    }
    if (gTrickMsg && !((s8 *)gTrickMsg)[0]) {
        int w;

        c = 0;
        {
            int m = o->m_race->m_00 & 0xA8;

            i = m != 0;
            if (m && D_800D49A4 == 1) {
                w = 0x200;
                c = 1;
            } else {
                w = 0x200; // in both arms: the branch and the j, not a store-flag
            }
        }
        do {
            TrickMsgPlace((TrickMsg *)gTrickMsg, i, 0x1E,
                          ScreenListGet(&gDisplay->m_screens, o->m_C4[i]), w, c);
        } while (--i >= 0);
    }
    Mr3DrawBikes(o, gDisplay);
    SpadStackCall((void *)Mr3DrawShadows, o);
    RacePanelUpdateRow(gRacePanel, -1, o);
    {
        int j;
        s8 *sel = o->m_470;
        void **grp = (void **)o->m_310;
        int *d4 = o->m_D4;

        for (j = 0; j < 2; j++, grp++, d4++) {
            Mr3Flags fl = o->m_488[j];

            if (fl.b0) {
                DisplayVtEntry *e = &gDisplay->m_vt[14];
                Screen *g = ((Screen * (*)(void *, int)) e->m_func)((char *)gDisplay + e->m_delta,
                                                                    o->m_BC[j]);
                Camera *s = g->m_camera;

                if (s) {
                    Mr3UseCamera(o, s);
                    if (fl.b7) {
                        ParticlesDraw(&gParticles);
                        SPAD_STACK(0x1F800400);
                        SkidMarksDraw(gSkidMarks);
                        SPAD_STACK_END();
                    }
                    Mr3DrawView(o, j);
                    Mr3MarkObjects(o);
                    if (fl.b4 && *o->m_84 > 0) {
                        CobjetListDraw((CobjetList *)o->m_74, 0, *o->m_84);
                    }
                    if (fl.b9 && o->m_race->m_kind == 3) {
                        int a;
                        Display *sys;

                        if (D_800D49F0 & 7) {
                            Race *r;
                            RaceEntry *b;
                            int n;

                            MapMarkersReset();
                            b = 0;
                            n = sel[j];
                            r = o->m_race;
                            if (n >= 0) {
                                b = &((RaceEntry *)r->m_entries)[n];
                            }
                            MapMarkersDraw(r, (int)o->m_43C[j], b, r->m_08);
                        }
                        sys = gDisplay;
                        a = 0;
                        if (D_800D49A4 == 1 && (o->m_race->m_00 == 0x20 || o->m_race->m_00 == 8)) {
                            a = 1;
                        }
                        Mr3DrawCrouch(o, sys, j, a);
                        {
                            int kind = o->m_race->m_10->m_state;

                            if (kind != 1 && kind != 2 && kind != 4 && kind != 5 && kind != 6) {
                                Mr3DrawSlipstream(o, j);
                            }
                        }
                    }
                    if (fl.b2) {
                        AnimListDraw((AnimList *)o->m_3E0, (Camera *)s);
                    }
                    if (fl.b8) {
                        HudListDraw(gHud, o->m_BC[j]);
                    }
                    if (!o->m_304 && fl.b9) {
                        Mr3DrawViewText(o, j);
                        if (o->m_race->m_kind < 4 && !(o->m_race->m_00 & 0xA8) && o->m_map) {
                            TrackMapDraw(o->m_map);
                        }
                    }
                    if (fl.b8) {
                        HudListDraw(gHud, o->m_C4[j]);
                        HudListDraw(gHud, *d4);
                        HudFeedDraw((HudFeed *)*grp);
                    }
                }
            }
        }
    }
    i = *(int *)((char *)gDisplay + 0x34) - 1;
    do {
        HudListDraw(gHud, i);
    } while (--i >= 0);
    Mr3DrawText(o);
    if (o->m_35C) {
        PauseTextDraw();
    }
    o->m_490 = 0;
    func_80052720_o(o);
    gRace = 0;
    return 1;
}

/* Bit 0 of D_800D5FD8 blinks (cleared every 64 frames, set 32 frames later), and its bits 3 to 0
 * are written into gTextBuf as a string of '0's and '1's and drawn. The digit's address is
 * taken before its test, from the text's own name (d, a copy of it, clears the first byte), and
 * the next byte's index is a variable of its own; the call's coordinates are read into locals
 * first. */
void Mr3DrawCheatBits(void) {
    if (gGameCheats & 0x400) {
        int c = ++D_800C676C;
        int m;
        int i;
        DisplayVtEntry *e;

        if (!(c & 0x3F)) {
            D_800D5FD8 &= ~1;
        } else if (!(c & 0x1F)) {
            D_800D5FD8 |= 1;
        }
        m = 8;
        i = 0;
        {
            char *d = &gTextBuf;

            *d = 0;
            while (i < 4) {
                char *p = &(&gTextBuf)[i];
                char c = '0';

                if (D_800D5FD8 & m) {
                    c = '1';
                }
                m >>= 1;
                *p = c;
                {
                    int j = i + 1;
                    (&gTextBuf)[j] = 0;
                    i = j;
                }
            }
        }
        e = &gDisplay->m_vt[14];
        ((int (*)(void *, int))e->m_func)((char *)gDisplay + e->m_delta, 0);
        if (gFontColour != 0xFFFF) {
            gFontColour = 0xFFFF;
            FontSetColour();
        }
        {
            int x = gScreen->m_left + 0x1E;
            int y = gScreen->m_bottom;

            FontDraw((Font *)gVrmTable[19], &gTextBuf, x, y, 0);
        }
    }
}

static inline void VecCopyL32(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* Each bike's detail level for each player's view (by its distance, 4 when unseen), then
 * the bikes drawn for each view at the level the two views agree on. Compiled, not
 * hand-written (docs/matching/issue-33-langimg-chunk32.md, wave 14): the `sub` is
 * MULSHIFT's, the $t1 saved around each call GCC's caller-save. The views' tables are
 * indexed by j, not stepped through pointers: loop.c's givs are the original's stack
 * slots (group D41). */
void Mr3DrawBikes(CModuleMr3 *o, Display *s) {
    int lv[2][5];
    Vector3 w;
    Vector3 t;
    Vector3 d;
    int depth;
    int j;
    int n = o->m_488[0].b0 + o->m_488[1].b0;

    for (j = 0; j < 2; j++) {
        Camera *p;

        if (o->m_488[j].b0 && (p = o->m_43C[j])) {
            int i;
            RaceEntry *b = (RaceEntry *)o->m_race->m_entries;

            for (i = 0; i < 5; b++, i++) {
                if (((u32)b->m_flags >> 6) & 1) {
                    int l = 4;
                    int old;

                    if (i != 1 || o->m_race->m_00 != 2 || b->m_flagBytes[1] != 3) {
                        int hit = FrustumContains(&o->m_49C[j], &b->m_bike->m_pos, 0x3000,
                                                  o->m_world->m_viewDistance, &depth);

                        if (hit || b->m_189) {
                            int ax, ay, az, mx, dist;
                            Vector3 *f = &p->m_pos;

                            if (hit) {
                                VecCopyL32(&w, &b->m_bike->m_pos);
                            } else {
                                VecCopyL32(&t, (Vector3 *)b->m_crash.m_riderMatrix.t);
                                VecCopyL32(&w, &t);
                            }
                            VecSubTo(&d, &w, f);
                            ax = d.vx;
                            ay = d.vy;
                            az = d.vz;
                            if (ax < 0) {
                                ax = -ax;
                            }
                            if (ay < 0) {
                                ay = -ay;
                            }
                            if (az < 0) {
                                az = -az;
                            }
                            mx = ax;
                            if (mx < ay) {
                                mx = ay;
                            }
                            if (mx < az) {
                                mx = az;
                            }
                            dist =
                                MULSHIFT((mx * 2 + ax + ay + az) / 3, gFrustumDistScale * 16, 12);
                            if (dist < 0xC000) {
                                l = 2;
                                if (n == 1) {
                                    l = 3;
                                }
                            } else if (dist < 0xF000) {
                                l = 2;
                            } else if (dist < 0x1E000) {
                                l = 1;
                            } else {
                                l = 0;
                            }
                            // The kind as shifts, not m_f.m_kind: GCC folds the bitfield's
                            // == 1 into andi 0x3E and a compare with 2
                            if ((o->m_race->m_kind == 4 && (int)(b->m_flags << 26) >> 27 == 1) ||
                                b->m_189 || (n == 1 && !gGameMode)) {
                                l = 3;
                            }
                        }
                    }
                    old = b->m_3C8[j];
                    if (l >= old) {
                        b->m_3C8[j] = l;
                        lv[j][i] = l;
                    } else {
                        b->m_3C8[j] = l;
                        lv[j][i] = old;
                    }
                }
            }
        }
    }
    {
        Ob32 *obj = 0;
        int key = -1;
        int i;
        RaceEntry *b;

        o->m_394 = 0;
        b = (RaceEntry *)o->m_race->m_entries;
        for (i = 0; i < 5; b++, i++) {
            if (((u32)b->m_flags >> 6) & 1) {
                void *prev = 0;

                for (j = 0; j < 2; j++) {
                    if (o->m_488[j].b0) {
                        void *mdl;

                        if (key != o->m_BC[j]) {
                            DisplayVtEntry *e;

                            key = o->m_BC[j];
                            e = &s->m_vt[14];
                            obj =
                                ((Ob32 * (*)(void *, int)) e->m_func)((char *)s + e->m_delta, key);
                        }
                        mdl = obj->m_9C;
                        if (mdl) {
                            int z;

                            Mr3UseCamera(o, o->m_43C[j]);
                            if (j != 0 && (u32)(lv[j - 1][i] - 2) >= 2) {
                                prev = 0;
                            }
                            z = b->m_325 == 0;
                            if (b->m_index == j) {
                                if ((u32)(o->m_430[j] - 8) < 2) {
                                    goto next;
                                }
                                if (b->m_320) {
                                    CockpitDraw((Cockpit *)b->m_cockpit, b, (Camera *)mdl);
                                    BikeDraw(o, i, b, mdl, prev, 3, 0);
                                    goto next;
                                }
                            }
                            if (lv[j][i] != 4) {
                                BikeDraw(o, i, b, mdl, prev, lv[j][i], z);
                            }
                        next:
                            prev = mdl;
                            o->m_394 += b->m_anim.m_drawn;
                        }
                    }
                }
            }
        }
    }
}

// The text's mode and colours. The font is read into a local between the colour's
// stores, through an unsized alias: GCC then loads it after the second store, as the original.
void Mr3DrawText(CModuleMr3 *o) {
    int t;
    DisplayVtEntry *e = &gDisplay->m_vt[14];
    Screen *g = ((Screen * (*)(void *, int)) e->m_func)((char *)gDisplay + e->m_delta, 10);

    if (gFontMode != 8 || gFontGrey != 0) {
        gFontMode = 8;
        gFontGrey = 0;
        FontSetColour();
    }
    if (gGameMode == 4 || gGameMode == 0 || o->m_race->m_00 == 4) {
        Mr3DrawTimeLeft(o);
    }
    if (o->m_304) {
        int f;

        gSpriteMode = 4;
        gSpriteColour = 0xFFFFFF;
        f = (int)gVrmTable[21];
        gSpriteLevel = 0x80;
        SpriteDraw((VrmTexture *)f, 0x20, g->m_right, g->m_top);
    }
    t = -(o->m_00 & 1);
    if (t && (u32)(o->m_race->m_1DF4 + 5499) < 7000 && D_800CB374) {
        StartLightsDraw((StartLights *)&gStartLights);
    }
    if ((D_800D49F0 >> 4) & 1) {
        ProgressGaugeDraw(o, gDisplay);
    }
}

void Mr3DrawTimeLeft(CModuleMr3 *o) {
    Race *r = o->m_race;

    if (r->m_kind == 3) {
        int f = -1;

        if (r->m_timeLimit < 2000) {
            f = 2;
        } else if (r->m_timeLimit < 5000) {
            f = 4;
        } else if (r->m_timeLimit < 10000) {
            f = 8;
        }
        if (o->m_04 & f) {
            int x, y, w;

            if (gFontMode != 8 || gFontGrey != 0x80) {
                gFontMode = 8;
                gFontGrey = 0x80;
                FontSetColour();
                r = o->m_race;
            }
            y = 0x10;
            x = gScreen->m_top;
            if (gGameMode == 4) {
                x += 0x1C;
            }
            if ((r->m_00 & 0xA8) && !D_800D49A4) {
                x = gScreen->m_cy;
                y = 0x110;
            }
            gFontFlags = y;
            w = gScreen->m_cx;
            {
                // The font read through a pointer: as the plain global GCC loads it before
                // gRacePanel, the original after (the permuter's find).
                int *font = &gRaceFont3;

                FontDraw((Font *)*font, gRacePanel->m_lapTime, w, x, 0);
            }
        }
    }
}

HudLayout *Mr3HudLayout(CModuleMr3 *o, int i) {
    Race *r = o->m_race;
    int k = o->m_470[i];
    RaceEntry *b = 0;

    if (k >= 0) {
        b = &((RaceEntry *)r->m_entries)[k];
    }
    if (r->m_00 & 0xA8) {
        int v;

        if (b->m_flagBytes[1] == 3) {
            v = 8;
        } else if (b->m_flagBytes[1] == 4) {
            v = 6;
        } else {
            v = r->m_kind;
        }
        return (HudLayout *)HudLayoutFind(gHudLayouts, r->m_00, v, i);
    }
    return (HudLayout *)HudLayoutFind(gHudLayouts, r->m_00, r->m_kind, i);
}

void Mr3DrawViewText(CModuleMr3 *o, int i) {
    DisplayVtEntry *e;
    Race *r;
    int n, m;
    RaceEntry *b;
    HudLayout *sp;
    int k;

    if (gFontMode != 8 || gFontGrey != 0) {
        gFontMode = 8;
        gFontGrey = 0;
        FontSetColour();
    }
    e = &gDisplay->m_vt[14];
    ((int (*)(void *, int))e->m_func)((char *)gDisplay + e->m_delta, o->m_C4[i]);
    for (k = 2; k >= 0; k--) {
        if (o->m_3B8[k].m_owner == o->m_C4[i] && o->m_3B8[k].m_0C.vz > 0 &&
            o->m_3B8[k].m_0C.pad > 0) {
            Mr3PicDraw(&o->m_3B8[k]);
        }
    }
    r = o->m_race;
    n = o->m_470[i];
    b = 0;
    if (n >= 0) {
        b = &((RaceEntry *)r->m_entries)[n];
    }
    if (!HudContextSet((int)r, (int)b, n, (int)gScreen, i, o->m_04)) {
        return;
    }
    sp = Mr3HudLayout(o, i);
    if (sp) {
        int t, t0, t1;
        int f;

        sp->m_shown = sp->m_shown0;
        t = gTimerNow.m_t;
        t0 = o->m_race->m_1E14[i];
        t1 = o->m_race->m_1E1C[i];
        if (t0 != -1 && t1 == -1 && t - t0 > 500 &&
            RacePanelSetTopSpeed(gRacePanel, (RaceEntry *)(void *)b)) {
            HudLabel *q = HudLayoutGet(sp, 11, 1);

            if (q) {
                q->m_1C.mask = 2;
                q->m_1C.timer = 500;
                q->m_1C.c1 = 0;
            }
            o->m_race->m_1E1C[i] = t;
            o->m_490 = 1;
        }
        RacePanelUpdateRow(gRacePanel, i, o);
        f = sp->m_shown;
        if (!*(s8 *)gRacePanel->m_best) {
            f &= ~1;
            f &= ~2;
        } else {
            f |= 3;
        }
        if (o->m_race->m_10->m_state != 7 || !gRacePanel->m_topSpeed[i].m_first) {
            f &= ~0x200;
            f &= ~0x400;
            f &= ~0x800;
        } else {
            f |= 0xE00;
        }
        sp->m_shown = f;
        HudLayoutDraw(sp, 0, 16, !o->m_490);
        if ((gFontPrimColour & 0xFFFFFF) != gFontColour) {
            gFontColour = gFontPrimColour & 0xFFFFFF;
            FontSetColour();
        }
        Mr3ShowDashboard(o, i, sp);
    }
    if (gRaceGap) {
        RaceGapDraw((RaceGap *)gRaceGap, i);
    }
    if (gGameMode == 0 && (o->m_race->m_kind == 3 || o->m_race->m_kind == 4)) {
        RacePanelSetLapTime(gRacePanel, o->m_race);
        Mr3DrawPoints(o, i, b);
    } else if (gGameMode == 2 && o->m_race->m_kind == 3) {
        Mr3MarkNextPoint(o, i);
    }
    if (o->m_race->m_00 == 8 && (m = D_800D49A4) == 1) {
        HudLabel *q = HudLayoutGet(sp, 8, 0);

        if (q) {
            if (i == m) {
                q->m_14.z1 = 0;
                q->m_18.ax = 0;
            } else {
                q->m_14.z1 = 0x20;
                q->m_18.ax = 0x20;
            }
            q->m_0C.fl = 1;
        }
    }
    HudContextClear();
}

/* The file's .sbss (0x800CB368-0x800CB3A0; docs/data_map.md, ".bss"): the start lights'
 * state (chunk_58's Set58, 0x34 bytes), which chunk_33 reads too; D_800CB374, its m_0C, is a
 * second name. */
extern "C" {
int D_800CB368_def[0xD] asm("gStartLights");
}
__asm__(".globl D_800CB374");
SECOND_NAME("D_800CB374", "gStartLights + 0xC");
