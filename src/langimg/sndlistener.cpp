#include "common.h"
#include "langimg/sound.h"
#include "langimg/units.h"
#include <libgte.h>

/* Empty in the shipped game: SndWorld::Init calls it first, and each
 * listener's SndListener::Init after. */
void SndWorld::PreInit() {}

void SndListener::Init() {}

/* Places the listener; its angle is the facing direction's on the
 * ground. */
void SndListener::Place(Vector3 *atPos, Vector3 *velocity, Vector3 *facing,
                        Vector3 *upward) {
  int x;
  int z;
  int len;

  pos.Set(*atPos);
  dir.Set(*velocity);
  front.Set(*facing);
  up.Set(*upward);
  x = facing->vx;
  z = facing->vz;
  len = MathSqrt(x * x + z * z);
  if (len == 0) {
    len = 1;
  }
  /* x is divided first, back into x (both made unit length, ONE) */
  x = (x << 12) / len;
  angle = ratan2((z << 12) / len, x) - DEGREES(90);
}

void SndListener::Frame() {}

/* An emitter's volume by where the listener faces and where the emitter
 * points: 0x1000 straight on. It has no return statement: callers read
 * the volume it leaves in $v0 (SndEmitter::Frame). Returning it gives the
 * computation other registers, so this file is built with -Wno-return-type
 * (Makefile). */
int SndEmitter::FacingVolume(Vector3 *at, Vector3 *heading) {
  Vector3 toListener = listener->pos - *at;
  Vector3 *facing = &listener->dir;
  int towards, away;

  toListener.Normalize();
  towards = heading->Dot(toListener);
  away = facing->Dot(toListener);
  facingVolume = ((towards / 360 + ONE) * (ONE - away / 360)) / ONE;
}

/* Where an emitter is and which way its sound goes; a moving one's
 * direction is its velocity over dt. */
void SndEmitter::Place(Vector3 *outPos, Vector3 *outDir, int dt) {
  if (flags & FLAG_ATTACHED) {
    outPos->Set(*posRef);
    outDir->Set(*dirRef);
  } else if (flags & FLAG_MOVING) {
    outPos->Set(*posRef);
    Vector3 velocity = (*outPos - lastPos) * (dt >> 6) >> 6;
    outDir->Set(velocity);

  } else {
    outPos->Set(pos);
    outDir->Set(dir);
  }
}
