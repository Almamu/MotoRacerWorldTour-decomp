#include "common.h"
#include "langimg/race.h"
#include "langimg/motor.h"
#include "langimg/bike.h"
#include "langimg/cobjet.h"
#include "mulshift.h"

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-13-langimg-chunk12.md). */

extern "C" {
void func_800297B4(Bike *b, Bike *o, int again);
void func_8002993C(Bike *b);
void func_8002A260(void);
int func_8002E684(Bike *b, Motion *m);
int abs(int x);
void func_8002A268(Bike *b, Vector3 *v);
void func_8002A3F0(Bike *b);
void func_8002A7A0(Bike *b, int steer, int f);
void func_8002AF8C(Bike *b);
void func_8002B40C(Bike *b, int front);
extern int D_800D5F40;
extern int D_800D5F30;
Vector3 *func_80099D74(Vector3 *v, int shift); // v << shift
Vector3 *func_80099D48(Vector3 *v, int shift); // v >> shift
Vector3 *func_800995C4(Vector3 *v, int len);
Vector3 *func_800997A4(Vector3 *d, Vector3 *s); // d = -s
void func_800990E8(Vector3 *v, int sh);
void func_80026648(Bike *b, Motion *m);
void func_8002A394(Bike *b);
void func_8002AF3C(Bike *b);
void func_8002ABE8(Bike *b);
Vector3 *func_800994F0(Vector3 *v, int a, int shift); // v * a >> shift
void func_80031078(Bike *b);
void func_80031138(Bike *b);
void func_80031500(Bike *b);
void func_80098F94(Vector3 *v, int shift); // normalized
// func_800998D0 (a - b) as this file's original saw it: returning nothing.
// The definition (chunk_68) returns d; declared so, func_8002A3F0's last
// copy gets its registers swapped.
void func_800998D0_void(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("func_800998D0");
int func_80099C20(Vector3 *a, Vector3 *b, int shift); // a dot product
int func_8009923C(Vector3 *v);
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

/* Slows the bike when it runs into the back of another: o ahead, within
 * its width; checked the other way round too, once. */
void func_800297B4(Bike *b, Bike *o, int again) {
    Vector3 d, h, p;
    int s, t;

    if (b->m_52B || b->m_54->m_189 || b->m_58 || b->m_29C <= 0x1000) {
        return;
    }
    func_800998D0(&d, &o->m_pos, &b->m_pos);
    h = o->m_11C;
    h.vy = 0;
    func_80098F94(&h, 12);
    s = func_80099C20(&h, &d, 12);
    if (s < 0) {
        if (o->m_59 && again) {
            func_800297B4(o, b, 0);
        }
        return;
    }
    p.vx = h.vz;
    p.vy = 0;
    p.vz = -h.vx;
    t = abs(func_80099C20(&p, &d, 12));
    if (t > 0x1000 && s < t) {
        return;
    }
    b->m_43E += b->m_298 * 3;
    if (b->m_43E > 0x1000) {
        b->m_43E = 0x1000;
    }
    b->m_52B = 1;
}
