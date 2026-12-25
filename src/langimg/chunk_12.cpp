#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "langimg/bike.h"
#include "langimg/cobjet.h"
#include "mulshift.h"
#include "langimg/vecmath.h"

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-13-langimg-chunk12.md). */

extern "C" {
void MotoSlipstream(CobjetMotoHumain *b, CobjetMotoHumain *o, int again);
void MotoGroundDrag(CobjetMotoHumain *b);
void func_8002A260(void);
int MotoForwardSpeed(CobjetMotoHumain *b, MotoState *m);
int abs(int x);
void func_8002A268(CobjetMotoHumain *b, Vector3 *v);
void MotoMove(CobjetMotoHumain *b);
void func_8002A7A0(CobjetMotoHumain *b, int steer, int f);
void MotoSprings(CobjetMotoHumain *b);
void MotoSuspensionTravel(CobjetMotoHumain *b, int front);
extern int D_800D5F40;
extern int D_800D5F30;
void MotoPlaceWheels(CobjetMotoHumain *b, MotoState *m);
void func_8002A394(CobjetMotoHumain *b);
void MotoResetSuspension(CobjetMotoHumain *b);
void MotoGroundForce(CobjetMotoHumain *b);
void MotoSteerAnalog(CobjetMotoHumain *b);
void MotoSteerDigital(CobjetMotoHumain *b);
void func_80031500(CobjetMotoHumain *b);
// VecSubTo (a - b) as this file's original saw it: returning nothing.
// The definition (chunk_68) returns d; declared so, MotoMove's last
// copy gets its registers swapped.
void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");
void func_80022D20(Vector3 *out,
                   Vector3 *in); // returns out (chunk_08), declared void as this file saw it
void func_80023140(Vector3 *v, int len, int shift);
}

#define IABS(x) ((x) < 0 ? -(x) : (x))

static inline void VecCopyF(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

static inline void VecCopyL(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* The slipstream: b behind o (ahead along o's heading, within its width)
 * builds up m_43E, which lowers the air's drag (MotoAirDrag); checked the
 * other way round too, once. */
void MotoSlipstream(CobjetMotoHumain *b, CobjetMotoHumain *o, int again) {
    Vector3 d, h, p;
    int s, t;

    if (b->m_52B || b->m_54->m_189 || b->m_58 || b->m_speed <= 0x1000) {
        return;
    }
    VecSubTo(&d, &o->m_pos, &b->m_pos);
    h = o->m_11C;
    h.vy = 0;
    VecSetLength(&h, 12);
    s = VecDotShift(&h, &d, 12);
    if (s < 0) {
        if (o->m_59 && again) {
            MotoSlipstream(o, b, 0);
        }
        return;
    }
    p.vx = h.vz;
    p.vy = 0;
    p.vz = -h.vx;
    t = abs(VecDotShift(&p, &d, 12));
    if (t > 0x1000 && s < t) {
        return;
    }
    b->m_43E += b->m_frameMs * 3;
    if (b->m_43E > 0x1000) {
        b->m_43E = 0x1000;
    }
    b->m_52B = 1;
}
