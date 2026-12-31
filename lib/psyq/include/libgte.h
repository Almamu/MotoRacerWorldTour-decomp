/* libgte: the geometry engine's vectors and matrices, and its set-up. The
 * GTE's instructions as the game's code drives it are inline_c.h's. */
#ifndef _LIBGTE_H_
#define _LIBGTE_H_

/* 1.0 in the GTE's fixed point (4.12): a matrix's unit, a full turn of rsin
 * and rcos */
#define ONE 4096

typedef struct {
  short vx, vy, vz, pad;
} SVECTOR;

typedef struct {
  short vx, vy;
} DVECTOR;

typedef struct {
  short m[3][3]; /* 3x3 rotation, 1.0 = 0x1000 */
  long t[3];     /* translation */
} MATRIX;

#ifdef __cplusplus
extern "C" {
#endif

void InitGeom(void);
void SetGeomScreen(long h);
long ratan2(long y, long x);

#ifdef __cplusplus
}
#endif

#endif
