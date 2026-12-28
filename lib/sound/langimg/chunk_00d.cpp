#include "common.h"
#include "sound.h"

/* Empty in the shipped game: SndWorldInit calls it first, and each
 * listener's SndListenerInit after. */
void SndWorldPreInit(SndWorld *w) {
}

void SndListenerInit(SndListener *l) {
}

/* Places the listener; its angle is the facing direction's (c) on the
 * ground. */
void SndListenerPlace(SndListener *l, SndVector *a, SndVector *b, SndVector *c, SndVector *d) {
    int x;
    int z;
    int len;

    CopyVector(&l->unk8, a);
    CopyVector(&l->unk14, b);
    CopyVector(&l->unk20, c);
    CopyVector(&l->unk2C, d);
    x = c->vx;
    z = c->vz;
    len = MathSqrt(x * x + z * z);
    if (len == 0) {
        len = 1;
    }
    /* x is divided first, back into x */
    x = (x << 12) / len;
    l->angle = ratan2((z << 12) / len, x) - 0x400;
}

void SndListenerFrame(SndListener *l) {
}

/* An emitter's volume by where the listener faces and where the emitter
 * points: 0x1000 straight on. It has no return statement: callers read
 * the volume it leaves in $v0 (SndEmitterFrame). Returning it, or $v0
 * (RETURN_V0), gives the computation other registers, so this file is
 * built with -Wno-return-type (Makefile). */
int SndEmitterFacingVolume(SndEmitter *e, SndVector *pos, SndVector *dir) {
    SndVector v;
    SndVector *facing;
    int a, b;

    VecSubTo(&v, &e->listener->unk8, pos);
    facing = &e->listener->unk14;
    VecNormalize(&v);
    a = VecDotFix(dir, &v);
    b = VecDotFix(facing, &v);
    e->volume = ((a / 360 + 0x1000) * (0x1000 - b / 360)) / 0x1000;
}

/* Where an emitter is and which way its sound goes; a moving one's
 * direction is its velocity over dt. */
void SndEmitterPlace(SndEmitter *e, SndVector *pos, SndVector *dir, int dt) {
    SndVector t;
    SndVector v;
    SndVector d;

    if (e->flags & 0x400) {
        CopyVector(pos, e->unk3C);
        CopyVector(dir, e->unk40);
    } else if (e->flags & 0x200) {
        SndVector *pv; /* &v, taken before the first call */

        CopyVector(pos, e->unk3C);
        pv = &v;
        VecSubTo(&d, pos, &e->unk44);
        VecMulTo(pv, &d, dt >> 6);
        VecShrTo(&t, pv, 6);
        CopyVector(dir, &t);
    } else {
        CopyVector(pos, &e->unk50);
        CopyVector(dir, &e->unk5C);
    }
}
