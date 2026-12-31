#include "common.h"
#include "langimg/sound.h"
#include <libgte.h>

/* Empty in the shipped game: SndWorld::Init calls it first, and each
 * listener's SndListener::Init after. */
void SndWorld::PreInit() {}

void SndListener::Init() {}

/* Places the listener; its angle is the facing direction's (c) on the
 * ground. */
void SndListener::Place(Vector3 *a, Vector3 *b, Vector3 *c, Vector3 *d) {
  int x;
  int z;
  int len;

  pos.Set(*a);
  dir.Set(*b);
  unk20.Set(*c);
  unk2C.Set(*d);
  x = c->vx;
  z = c->vz;
  len = MathSqrt(x * x + z * z);
  if (len == 0) {
    len = 1;
  }
  /* x is divided first, back into x */
  x = (x << 12) / len;
  angle = ratan2((z << 12) / len, x) - 0x400;
}

void SndListener::Frame() {}

/* An emitter's volume by where the listener faces and where the emitter
 * points: 0x1000 straight on. It has no return statement: callers read
 * the volume it leaves in $v0 (SndEmitter::Frame). Returning it gives the
 * computation other registers, so this file is built with -Wno-return-type
 * (Makefile). */
int SndEmitter::FacingVolume(Vector3 *pos, Vector3 *dir) {
  Vector3 v = listener->pos - *pos;
  Vector3 *facing = &listener->dir;
  int a, b;

  v.Normalize();
  a = dir->Dot(v);
  b = facing->Dot(v);
  volume = ((a / 360 + 0x1000) * (0x1000 - b / 360)) / 0x1000;
}

/* Where an emitter is and which way its sound goes; a moving one's
 * direction is its velocity over dt. */
void SndEmitter::Place(Vector3 *pos, Vector3 *dir, int dt) {
  if (flags & 0x400) {
    pos->Set(*unk3C);
    dir->Set(*unk40);
  } else if (flags & 0x200) {
    pos->Set(*unk3C);
    Vector3 t = (*pos - unk44) * (dt >> 6) >> 6;
    dir->Set(t);
  } else {
    pos->Set(unk50);
    dir->Set(unk5C);
  }
}
