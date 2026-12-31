#include "langimg/anim.h"

/* The copies and clears of a pose's positions and angles, the end of the
 * scene layers' original object (the old chunk_61b's tail); Pose's blends are
 * anim.cpp's, the next object, which can't take these: they come before its
 * AnimChannel code (docs/matching/issue-62-langimg-chunk61.md). */

// x and y copied as one word
void Pose::CopyPositions(PosePosition *to, PosePosition *from, int count) {
  for (; count != 0; count--) {
    int xy = *(int *)&from->vx;
    u16 z = from->vz;

    *(int *)&to->vx = xy;
    to->vz = z;
    to++;
    from++;
  }
}

void Pose::ClearPositions(PosePosition *to, int count) {
  for (; count != 0; count--) {
    *(int *)&to->vx = 0;
    to->vz = 0;
    to++;
  }
}

void Pose::CopyAngles(PoseAngles *to, PoseAngles *from, int count) {
  for (; count != 0; count--) {
    *to++ = *from++;
  }
}

void Pose::ClearAngles(PoseAngles *to, int count) {
  for (; count != 0; count--) {
    *(int *)to++ = 0;
  }
}
