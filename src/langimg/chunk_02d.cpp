#include "common.h"
#include "langimg/cobjet.h"
#include "gte.h"

/* chunk_02b from func_80016914 on, built like it without chunk_02c's split
 * addresses (docs/matching/issue-3-langimg-chunk02.md). */

/* An object's angles from the cache, newest first; 0 if not there. */
int func_80016914(Cobjet *o, SVECTOR *out) {
    int i = D_800C493C;
    int start = i;

    if (i >= 0) {
        do {
            if (D_800CA750[i] == o) {
                *out = D_800CA780[i];
                return 1;
            }
            if (--i < 0) {
                i = 9;
            }
        } while (i != start);
    }
    return 0;
}

void func_80016998(Cobjet *o, Vector3 *v) {
}

void func_800169A0(void) {
}

void func_800169A8(void) {
}

void func_800169B0(void) {
}

/* Sets m_44 on the object and, unless already set, its subtree. */
void func_800169B8(Cobjet *o, int v, int force) {
    if (force || o->m_44 == -1) {
        o->m_44 = v;
        if (o->m_40) {
            if (o->m_40->m_first) {
                func_800169B8(o->m_40->m_first, 0, 1);
            }
            if (o->m_40->m_next) {
                func_800169B8(o->m_40->m_next, 0, 1);
            }
        }
    }
}

/* How many objects follow this one along m_40->m_next. */
int func_80016A38(Cobjet *o) {
    int n = 0;
    Cobjet *p = o->m_40 ? o->m_40->m_next : 0;

    while (p) {
        n++;
        p = p->m_40 ? p->m_40->m_next : 0;
    }
    return n;
}

/* The level of detail for a point: its distance to the camera, scaled
 * (0 to 3). */
static inline int CameraLod(Vector3 *pos) {
    Camera *c = D_800C8864;
    Vector3 d;
    CameraLens *l;
    int x, y, z, m, lod;

    func_800998D0(&d, pos, &c->m_pos);
    l = c->m_lens;
    x = d.vx;
    y = d.vy;
    z = d.vz;
    if (x < 0) {
        x = -x;
    }
    if (y < 0) {
        y = -y;
    }
    if (z < 0) {
        z = -z;
    }
    m = x;
    if (m < y) {
        m = y;
    }
    if (m < z) {
        m = z;
    }
    lod = (((m * 2 + x + y + z) * l->m_48) >> 8) * 4 / ((l->m_14 << 12) * 3);
    if ((u32)lod > 3) {
        lod = 3;
    }
    return lod;
}

/* Draws the object's model, its level of detail chosen by its distance to
 * the camera. */
void func_80016A8C(CobjetModel *o, MATRIX *m) {
    Vector3 pos;
    int d;
    int lod;

    pos = *(Vector3 *)o->m_matp->t;
    d = o->m_3C >= 2 ? CameraLod(&pos) : 0;
    lod = d;
    if (lod >= o->m_3C) {
        lod = o->m_3C - 1;
    }
    o->m_3D = lod;
    D_800C8900 = o->m_color;
    {
        int *model = D_800C8C68->m_items[o->m_38[lod]];

        if (o->m_04 & 0x2000) {
            D_800CBCA4 = o->m_54;
            D_800CBCA0 = -1;
        }
        func_8007C354(model, m);
    }
}

#ifdef NON_MATCHING
/* Registers only (7 off, 5 aligned; 22 and 17 before group 1z, 94 and 22
 * after group 1x's greedy sweep, 42 and 40 before it). The page tested
 * twice and the prim read again give the original's copy of the prim in $a2
 * (as func_800194E4). The Z scale's 1.5 half in a variable of its own (as
 * chunk_52b's matched ZSF) puts the lens in $v0, as the original; the
 * translation's three reads inside the ZSF's do-while load all three
 * before their shifts, with no nop. The difference's first word read
 * through m and c before the pointers are taken, and the other two
 * subtracted in place, give a and b m's and c's registers, as the
 * original. Left: tx in $a3 where the original has $a0 (a local of the
 * one block; a0 is free over its life, yet local alloc takes a3). */
/* Projects the point at the matrix's position and, if the triangle
 * around it faces the camera, draws the object's prim there. */
void func_80016C3C(CobjetModel *o, MATRIX *m) {
    Camera *c = D_800C8864;
    MATRIX rot;
    MATRIX *rp = &rot;
    long d[3];
    long *a;
    long *b;
    CameraLens *l;
    int *prim;
    int page;
    int zsf3, zsf4;
    int tx, ty, tz;
    int flag;
    int opz;
    int sxy;
    register int r asm("$9");

    func_80098674(&c->m_view, m, rp);
    {
        long x = m->t[0];

        a = m->t;
        x -= c->m_view.t[0];
        b = c->m_view.t;
        {
            long y = a[1];
            long z = a[2];

            y -= b[1];
            z -= b[2];
            d[0] = x;
            d[1] = y;
            d[2] = z;
        }
    }
    func_8009887C(d, rot.t);
    l = D_800C8864->m_lens;
    {
        int num = l->m_1C << 16;
        int h = l->m_14 << 14;

        zsf3 = num / ((l->m_14 << 15) + h);
        zsf4 = num / (l->m_14 << 16);
    }
    do {
        GTE_SET_ZSF(zsf3, zsf4);
        tx = rot.t[0] >> 2;
        tz = rot.t[2] >> 2;
        ty = rot.t[1] >> 2;
    } while (0);
    GTE_SET_ROT(rp);
    GTE_SET_TRANS(tx, ty, tz);
    prim = o->m_prim;
    page = prim[1];
    if (o->m_54) {
        page = o->m_54 ? o->m_54 : prim[1];
    }
    r = 0xFF00FF00;
    GTE_MTC2(r, 0);
    r = 0;
    GTE_MTC2(r, 1);
    r = 0x1000000;
    GTE_MTC2(r, 2);
    r = 0;
    GTE_MTC2(r, 3);
    r = 0x100;
    GTE_MTC2(r, 4);
    r = 0;
    GTE_MTC2(r, 5);
    GTE_RTPT();
    GTE_CFC2(flag, 31);
    GTE_NCLIP();
    GTE_MFC2(opz, 24);
    if (opz > 0) {
        GTE_MTC2(r, 0);
        GTE_MTC2(r, 1);
        GTE_RTPS();
        GTE_MFC2(sxy, 14);
        if ((o->m_prim[0] & 7) == 1) {
            func_80018AEC(o->m_prim, page, (short)sxy, sxy >> 16);
        } else {
            func_80019114(o->m_prim, page, (short)sxy, sxy >> 16);
        }
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_02d", func_80016C3C);
#endif

// out = m0 * m1, translation included, through a local
static inline void CompMatrixTo02b(MATRIX *m0, MATRIX *m1, MATRIX *out) {
    MATRIX tmp;

    func_80098674(m0, m1, &tmp);
    func_8009887C(m1->t, tmp.t);
    func_800997D0(tmp.t, m0->t);
    *out = tmp;
}

// A vector into a matrix's translation
static inline void TSet02d(MATRIX *m, Vector3 *s) {
    long x = s->vx;
    long y = s->vy;
    long z = s->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

// A vector copied through locals
static inline void VSet02d(Vector3 *d, Vector3 *s) {
    long x = s->vx;
    long y = s->vy;
    long z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// The object's position seen from the camera, through a vector of its own
static inline void CamPos02b(Vector3 *pos, CobjetModel *o) {
    Camera *c = D_800C8864;
    Vector3 v;

    func_80098768(&c->m_20, o->m_matp->t, (long *)&v);
    func_800997D0((long *)&v, c->m_20.t);
    func_80099898(pos, &D_800C8864->m_pos, &v);
}

/* The translation copies field by field through locals (TSet02d, VSet02d),
 * and the vectors of the draw (tpos at 0x10, v at 0x20) declared once
 * after the matrix, so that the child block's saved matrix and position go
 * above them at 0x30 and 0x50 (docs/matching/issue-3-langimg-chunk02.md) */
/* Draws an object and its tree: its matrix put on the matrix stack
 * (composed with its parent's, or the camera's for a camera-attached
 * one), the object drawn as its flags say, then its next sibling and its
 * first child. Returns whether it was drawn. */
int func_80016E34(CobjetModel *o, MATRIX *parent, int hidden) {
    int r = 0;
    int flags;
    MATRIX *mat;
    int draw;
    int vis;

    D_800C4944++;
    flags = o->m_04;
    if (!hidden) {
        if (!(flags & 2) && (!o->m_40 || (!o->m_40->m_first && !o->m_40->m_next))) {
            o->m_46 = 1;
        } else if ((flags & 0x300) == 0x100 || (flags & 0x100000)) {
            o->m_46 = 1;
        }
    }
    if (!o->m_46) {
        Camera *c;

        if ((flags & 0x20000) && (c = D_800C8864)) {
            MATRIX *m = o->m_matp;

            mat = &D_800CA350[D_800C4944];
            CompMatrixTo02b(&c->m_20, m, mat);
            {
                Vector3 pos;
                Vector3 *pp = &pos;

                CamPos02b(pp, o);
                {
                    long x = pp->vx;
                    long y = pp->vy;
                    long z = pp->vz;

                    mat->t[0] = x;
                    mat->t[1] = y;
                    mat->t[2] = z;
                }
            }
            flags |= 0x12;
        } else {
            MATRIX *m = o->m_matp;

            if (parent) {
                mat = &D_800CA350[D_800C4944];
                CompMatrixTo02b(parent, m, mat);
            } else {
                mat = m;
            }
        }
        Vector3 tpos;
        Vector3 v;

        draw = 0;
        if (((flags & 0x12) == 0x12 || (flags & 0x10000000)) && !hidden) {
            draw = 1;
        }
        vis = 0;
        if (o->m_38 && o->m_3D != -1 && o->m_38[o->m_3D] != -1) {
            if (!(flags & 0x2000000)) {
                vis = 1;
            }
        }
        if (draw) {
            r = 1;
            if (flags & 0x40) {
                func_80016C3C(o, mat);
            } else if (vis) {
                if (flags & 0x20) {
                    if (flags & 0x200000) {
                        int lod = o->m_3C > 0 ? 0 : o->m_3C - 1;

                        o->m_3D = lod;
                        func_80079DC0(D_800C8C68->m_items[o->m_38[lod]], mat);
                    } else if (flags & 0x400) {
                        {
                            long x = mat->t[0];
                            long y = mat->t[1];
                            long z = mat->t[2];

                            tpos.vx = x;
                            tpos.vy = y;
                            tpos.vz = z;
                        }
                        TSet02d(&D_800C8864->m_C0, &tpos);
                        func_80016A8C(o, &D_800C8864->m_C0);
                    } else if (flags & 0x8000000) {
                        int lod = o->m_3C > 0 ? 0 : o->m_3C - 1;

                        o->m_3D = lod;
                        func_8007A198(D_800C8C68->m_items[o->m_38[lod]], &D_800C8864->m_C0);
                    } else {
                        {
                            long x = mat->t[0];
                            long y = mat->t[1];
                            long z = mat->t[2];

                            tpos.vx = x;
                            tpos.vy = y;
                            tpos.vz = z;
                        }
                        TSet02d(&D_800C8864->m_A0, &tpos);
                        func_80016A8C(o, &D_800C8864->m_A0);
                    }
                } else {
                    D_800C88FC = o->m_47 << 24;
                    func_80016A8C(o, mat);
                }
            }
        }
        {
            long x = mat->t[0];
            long y = mat->t[1];
            long z = mat->t[2];

            tpos.vx = x;
            tpos.vy = y;
            tpos.vz = z;
        }
        VSet02d(&o->m_pos, &tpos);
        if (o->m_40) {
            CobjetModel *child;

            if (o->m_40->m_next) {
                func_80016E34((CobjetModel *)o->m_40->m_next, parent, hidden);
            }
            child = (CobjetModel *)o->m_40->m_first;
            if (child) {
                if (flags & 0x1000) {
                    MATRIX save = *child->m_matp;
                    Vector3 pos;
                    Cobjet *g;

                    if (child->m_40 && (g = child->m_40->m_next) && g->m_matp) {
                        pos = child->m_pos;
                        func_80099898(&v, &o->m_68, &pos);
                        TSet02d(g->m_matp, &v);
                    }
                    pos = *(Vector3 *)child->m_matp->t;
                    *child->m_matp = *o->m_matp;
                    child->m_matp->t[0] = pos.vx;
                    child->m_matp->t[1] = pos.vy;
                    child->m_matp->t[2] = pos.vz;
                    func_80016E34(child, mat, hidden);
                    VSet02d(&pos, (Vector3 *)child->m_matp->t);
                    *child->m_matp = save;
                    child->m_matp->t[0] = pos.vx;
                    child->m_matp->t[1] = pos.vy;
                    child->m_matp->t[2] = pos.vz;
                } else {
                    func_80016E34(child, mat, hidden);
                }
            }
        }
        o->m_46 = 1;
        o->m_04 &= ~0x10;
    }
    D_800C4944--;
    return r;
}

/* Scales the parts that the list's objects of a kind use. */
void func_80017574(CobjetList *l, CobjetPartList *parts, int a, int b, int kind) {
    s8 used[256];
    int n;
    int i;

    if (!parts) {
        return;
    }
    n = parts->m_count;
    memset(used, 0, n);
    for (i = 0; i < l->m_count; i++) {
        Cobjet *o = l->m_items[i];

        if (o && !(o->m_04 & 0x2800D841) && (o->m_04 & 0xC0000000) == (kind << 30) && o->m_38) {
            int k;

            for (k = 0; k < o->m_3C; k++) {
                used[o->m_38[k]] = 1;
            }
        }
    }
    for (i = 0; i < n; i++) {
        if (used[i]) {
            int v = (parts->m_items[i]->m_size >> 8) * a;

            parts->m_items[i]->m_0C = (b << 16) / (v * 3);
            parts->m_items[i]->m_0E = (b << 16) / (v * 4);
        }
    }
}

/* Resets m_44 on the list's objects, then sets it again down their trees
 * (objects with flag 1 left alone). */
void func_80017730(CobjetList *l) {
    int n;
    Cobjet **p;
    Cobjet *o;

    n = l->m_count;
    p = l->m_items;
    do {
        o = *p;
        if (o && !(o->m_04 & 1)) {
            o->m_44 = -1;
        }
        p++;
    } while (--n);
    n = l->m_count;
    p = l->m_items;
    do {
        o = *p;
        if (o && !(o->m_04 & 1)) {
            func_800169B8(o, 1, 0);
        }
        p++;
    } while (--n);
}
