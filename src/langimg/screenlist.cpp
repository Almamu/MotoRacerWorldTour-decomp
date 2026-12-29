#include "common.h"
#include "gte.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/screen.h"
#include "langimg/ui.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include "psyq.h"

#include "langimg/camera.h"
#include "langimg/cobjet.h"
#include "langimg/dashboard.h"
#include "langimg/frame.h"
#include "langimg/loading.h"
#include "langimg/motobase.h"
#include "langimg/mr3.h"
#include "langimg/picture.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/vrm.h"
#include "langimg/vtable.h"
#include "stdarg.h"

// gPacketNext as this part reads it (with lui: by a second name, not one of the
// small globals; the ordering tables' code further on reads it with $gp)
extern int gPacketNext_far; // gPacketNext by its second name, not one of the
                            // small globals
SECOND_NAME("gPacketNext_far", "gPacketNext");
#define gPacketNext58 (*(u8 **)&gPacketNext_far)

/* One file (docs/source_files.md): the texts' lookup (TextsGet) and the
 * functions after it (the old chunk_58's tail;
 * docs/matching/issue-59-langimg-chunk58.md), the screens' list (the old
 * chunk_59) and the ordering tables (chunk_60's head, to OtBufferDelete). Its
 * data: the texts in the language played, the languages' names, the packets'
 * buffer, and the ordering tables' two vtables, which end it. */

char *TextsGet(Texts *t, int id) { return t->m_byId[id]; }

void TrackMapInit(TrackMap *c, int a, int b) {
  c->m_x = a;
  c->m_y = b;
  c->m_dot = (VrmTexture *)gVrmTable[33];
  c->m_image = (VrmTexture *)gVrmTable[34];
}

/* The draw mode packet and the map's quad are linked with ADD_PRIM_E (a
 * statement expression, not a do { } while (0)), the first followed by
 * gPacketNext58 += 8: the original keeps a copy of the packet pointer for the
 * link and bumps another. */
void TrackMapDraw(TrackMap *m) {
  Race *r = gRace->m_race;

  if ((u32)(r->m_settings->m_discipline - 5) >= 2) {
    if (m->m_dot) {
      int *pl = r->m_placeOf;
      int i = 0;
      RaceEntry *b = r->m_entries;

      for (; i < 5; b++, i++, pl++) {
        if (((u32)b->m_flags >> 6) & 1) {
          Vector3 w, v;
          u32 col;
          u_long *p;

          VecShrTo(&v, &b->m_bike->m_pos, 12);
          VecRotate(&m->m_mat, &v, &w);
          VecAdd(&w, (Vector3 *)m->m_mat.t);
          col = 0xF04020;
          if ((int)(b->m_flags << 26) >> 27 == 1) {
            col = 0xFF40;
          } else if (!*pl) {
            col = 0xFF;
          }
          p = (u_long *)gPacketNext58;
          p[0] = 0x4000000;
          p[1] = col | 0x64000000;
          p[2] = XY(m->m_x + w.vx - 3, m->m_y + w.vy - 3);
          {
            VrmTexture *im = m->m_dot;
            int u = im->m_u0;
            int t = im->m_v0;
            int c = im->m_clut;

            p[4] = 0x80008;
            p[3] = u | (t << 8) | (c << 16);
          }
          ADD_PRIM(gOt + 1, gPacketNext58);
          gPacketNext58 += 0x14;
        }
      }
      {
        DR_TPAGE *p = (DR_TPAGE *)gPacketNext58;

        p->tag = 0x1000000;
        p->code[0] = (m->m_dot->m_tpage & 0x1FF) | 0xE1000200;
        ADD_PRIM_E(gOt + 1, gPacketNext58);
        gPacketNext58 += 8;
      }
    }
    if (m->m_image) {
      u8 *p = gPacketNext58;

      *(u_long *)(p + 0) = 0x9000000;
      *(u_long *)(p + 4) = 0x2EFFFFFF;
      *(short *)(p + 0x08) = m->m_x;
      *(short *)(p + 0x0A) = m->m_y;
      *(short *)(p + 0x10) = m->m_x + 0x68;
      *(short *)(p + 0x12) = m->m_y;
      *(short *)(p + 0x18) = m->m_x;
      *(short *)(p + 0x1A) = m->m_y + 0x40;
      *(short *)(p + 0x20) = m->m_x + 0x68;
      *(short *)(p + 0x22) = m->m_y + 0x40;
      p[0x0C] = m->m_image->m_u0;
      p[0x0D] = m->m_image->m_v0;
      p[0x14] = m->m_image->m_u0 + 0x68;
      p[0x15] = m->m_image->m_v0;
      p[0x1C] = m->m_image->m_u0;
      p[0x1D] = m->m_image->m_v0 + 0x40;
      p[0x24] = m->m_image->m_u0 + 0x68;
      p[0x25] = m->m_image->m_v0 + 0x40;
      *(u16 *)(p + 0x16) = m->m_image->m_tpage;
      *(u16 *)(p + 0x0E) = m->m_image->m_clut;
      ADD_PRIM_E(gOt + 1, gPacketNext58);
      gPacketNext58 += 0x28;
    }
  }
}

WorkBuf *WorkBufInit(WorkBuf *b) {
  b->m_base = 0;
  b->m_size = 0;
  b->m_owned = 0;
  return b;
}

void WorkBufDelete(WorkBuf *b, int flags) {
  WorkBufFree(b);
  if (flags & 1) {
    operator delete(b);
  }
}

/* The memory freed if it's the buffer's own. */
void WorkBufFree(WorkBuf *b) {
  if (b->m_owned && b->m_base) {
    free(b->m_base);
    b->m_base = 0;
  }
  b->m_size = 0;
  b->m_owned = 0;
}

void WorkBufSet(WorkBuf *b, void *p, int n) {
  b->m_base = p;
  b->m_size = n;
}

void WorkBufAlloc(WorkBuf *b, int n) {
  b->m_base = malloc(n);
  b->m_size = n;
  b->m_owned = 1;
}

// The GTE's ORGB: the colour of IR1-IR3, 5 bits each
#define ORGB58()                                                               \
  ({                                                                           \
    int _v;                                                                    \
    __asm__ volatile("mfc2 %0, $29" : "=r"(_v));                               \
    _v;                                                                        \
  })

// One pixel of a row, its dither added: the bytes of the next one are read
// before the colour is taken (each IR its own mtc2, so r dies first and
// takes the first register)
#define PIX58(o, dd, next)                                                     \
  r += dd;                                                                     \
  g += dd;                                                                     \
  b += dd;                                                                     \
  r <<= 4;                                                                     \
  g <<= 4;                                                                     \
  b <<= 4;                                                                     \
  GTE_MTC2(r, 9);                                                              \
  GTE_MTC2(g, 10);                                                             \
  GTE_MTC2(b, 11);                                                             \
  next;                                                                        \
  q[o] = ORGB58();

#define ROW58(d0, d1, d2, d3)                                                  \
  k = n;                                                                       \
  do {                                                                         \
    int r, g, b;                                                               \
    r = s[0];                                                                  \
    g = s[1];                                                                  \
    b = s[2];                                                                  \
    PIX58(0, d0, (r = s[3], g = s[4], b = s[5]))                               \
    PIX58(1, d1, (r = s[6], g = s[7], b = s[8]))                               \
    PIX58(2, d2, (r = s[9], g = s[10], b = s[11]))                             \
    PIX58(3, d3, (k--, s += 12))                                               \
    q += 4;                                                                    \
  } while (k);

/* A decoded movie strip's 24-bit pixels made 15-bit in place, with a 4x4
 * ordered dither, through the GTE's IR and ORGB: each four rows copied to the
 * scratchpad first. */
void PictureRgb24To15(WorkBuf *bf, u_long *p, int w, int h) {
  u16 *q = (u16 *)p;
  u32 *t = (u32 *)q;
  int n;
  int j;
  int k;

  h = (h + 3) >> 2;
  n = (w + 3) >> 2;
  do {
    u8 *s = (u8 *)0x1F800200;
    u32 *c = (u32 *)0x1F800200;

    j = n * 3;
    do {
      u32 a0 = t[0];
      u32 a1 = t[1];
      u32 a2 = t[2];
      u32 a3 = t[3];

      c[0] = a0;
      c[1] = a1;
      c[2] = a2;
      c[3] = a3;
      t += 4;
      c += 4;
    } while (--j);
    ROW58(-4, 0, -3, 1)
    ROW58(2, -2, 3, -1)
    ROW58(-3, 1, -4, 0)
    ROW58(3, -1, 2, -2)
  } while (--h);
}

/* After the tables (0x800C8C0C): the texts in the language played, which
 * TextsGet is given (chunk_03, 22, 27, 37 and 69 read it; chunk_27 and
 * chunk_37 set it), then the languages' names, in Latin-1, and their table,
 * which nothing reads. */
Texts *gTexts = 0;
char gLanguageEnglishName[] = "English";
char gLanguageFrancaisName[] = "Fran\347ais";
char gLanguageDeutschName[] = "Deutsch";
char gLanguageItalianoName[] = "Italiano";
char gLanguageEspanolName[] = "Espa\361ol";
char gLanguageSvenskaName[] = "Svenska";
char *gLanguageNames[6] = {gLanguageEnglishName, gLanguageFrancaisName,
                           gLanguageDeutschName, gLanguageItalianoName,
                           gLanguageEspanolName, gLanguageSvenskaName};

// A screen as the list makes them (new, new[]): its lens set up first
// (chunk_60's LensSetup), then the screen (chunk_65's ScreenInit);
// ScreenDelete when it's deleted. screen.h's Screen is plain C, so the
// constructor and destructor are here, and the list's screens are deleted as
// these.
struct ScreenNew : Screen {
  ScreenNew() {
    CameraLens *l = &m_lens;

    l->m_far = 0xC8;
    l->m_near = 0x96;
    l->m_otLength = 0x800;
    l->m_aspectNum = 0x37;
    l->m_width = 0x200;
    l->m_aspectDen = 0x4C;
    l->m_height = 0x100;
    l->m_fov = l->m_baseFov = 0x2AA;
    l->m_aspectScale = 0x1000;
    LensSetup(l);
    ScreenInit(this);
  }
  ~ScreenNew() { ScreenDelete(this); }
};

/* A movie frame decoded and loaded: by strips (a bitstream each, with the
 * mask or colour key applied), or in one piece. */
int PictureShow(WorkBuf *d, BsPicture *h, int mode, int x, int y,
                PictureMask *mk) {
  int r = 0;
  u_long *tab = h->m_data;

  if (!bcmp(tab, "MCOL", 4)) {
    int n = h->m_width >> 4;
    u_long *bs = (u_long *)((u8 *)h->m_data + n * 4 + 4);
    int i;

    DecDCTReset(0);
    VlcTableLoad();
    i = 0;
    if (n) {
      int m2 = mode + 2;

      do {
        int sz = DecDCTBufSize(bs) * 4;
        int words = m2 * (h->m_height << 2);
        u_long *buf = (u_long *)d->m_base;
        u_long *out = (u_long *)((u8 *)buf + sz) + 1;

        if (sz + words * 4 < d->m_size) {
          RECT rc;
          u16 *q;

          VlcDecode(bs, (u_long *)d->m_base);
          DecDCTin((u_long *)d->m_base, mode);
          rc.w = 16;
          rc.y = y;
          rc.x = x + i * 16;
          rc.h = h->m_height;
          DecDCTout(out, words);
          DecDCToutSync(0);
          if (mode) {
            PictureRgb24To15(d, out, 16, h->m_height);
          } else if (q = (u16 *)out, mk) {
            int w = h->m_width >> 4;
            u16 *src =
                (u16 *)((u8 *)mk + (i * 2 + 0x34)) + (h->m_height - 2) * w + 13;
            int j;

            for (j = 0; j < words / 8; j++) {
              int bits = Swap16(*src);
              int k;

              for (k = 0; k < 16; k++, q++) {
                if (bits & 0x8000) {
                  *q = 0;
                }
                bits <<= 1;
              }
              src -= w;
            }
          } else {
            int k;

            for (k = 0; k < words * 2; k++, q++) {
              int v = *(short *)q;
              int r5 = v & 0x1F;
              int g5 = v & 0x3E0;
              int b5 = v & 0x7C00;

              if (r5 < 3 || g5 < 0x41 || b5 < 0x801) {
                *q = 0;
              }
            }
          }
          LoadImage(&rc, out);
          r = 1;
        }
        /* The next index in a variable of its own: tab[++i] made
         * &tab[i] a giv stepped by 4 (and the mask's row one stepped
         * by 2), both spilled; the original indexes them afresh. */
        {
          int ni = i + 1;
          bs += *(u_long *)((u8 *)tab + (ni << 2)) >> 2;
          i = ni;
        }
      } while (i < n);
    }
    return r;
  } else {
    int sz = DecDCTBufSize(tab);
    u_long *out = (u_long *)d->m_base + sz + 1;
    int words = h->m_height * 8;

    if (sz * 4 + h->m_height * 32 < d->m_size) {
      RECT rc;

      DecDCTReset(0);
      VlcTableLoad();
      VlcDecode(tab, (u_long *)d->m_base);
      DecDCTin((u_long *)d->m_base, 0);
      rc.w = 16;
      rc.y = y;
      rc.h = h->m_height;
      for (rc.x = x; rc.x < x + h->m_width; rc.x += 16) {
        DecDCTout(out, words);
        DecDCToutSync(0);
        LoadImage(&rc, out);
        DrawSync(0);
      }
      r = 1;
    }
    return r;
  }
}

Mr3Static *func_8008784C(Mr3Static *s) {
  s->m_00.m_a = 1;
  s->m_28 = 0;
  s->m_04 = 0;
  s->m_08 = 0;
  s->m_00.m_b = 0;
  s->m_00.m_c = 0;
  return s;
}

void func_8008788C(Mr3Static *s, int f) {
  if (s->m_28) {
    operator delete(s->m_28);
    s->m_28 = 0;
  }
  if (s->m_04) {
    ModelMeshDelete(s->m_04, 3);
    s->m_04 = 0;
  }
  if (f & 1) {
    operator delete(s);
  }
}

/* Each model's Z averages' scale factors, for its triangles (0x8000000 / 3k)
 * and quads (0x8000000 / 4k), k its m_08 (in 256ths) times the distance: a, or
 * b for a mesh drawn by cells. */
// The two do { } while (0) around the divisions weigh the constant 0x8000000
// above the index and its x4 ($t0, $t2, $t1); p apart from the product
// k gives p $v1, and k = p; k *= b; in the then-arm keeps GCC's jump pass
// from turning the if/else into k = p * a; if (...) k = p * b; (it does when
// both arms are k = p * x;).
void ModelTableSetZScales(ModelTable *s, int a, int b) {
  int i;

  if (s->m_items && s->m_count > 0) {
    i = 0;
    do {
      Model *v = (Model *)s->m_items[i];

      if (v && v->m_mesh) {
        int p = v->m_scale >> 8;
        int k;

        if (v->m_mesh->m_flags & 2) {
          k = p;
          k *= b;
        } else {
          k = p * a;
        }
        do {
          do {
            v->m_zsf3 = 0x8000000 / (k * 3);
            k *= 4;
            // A workaround: the quotient pinned to $a0. At this loop
            // weight local alloc gives the division's unused remainder
            // (4 weighted references over 1 insn) $a0 first, and the
            // quotient $a1; the weight is what the constant needs.
            register int q asm("$4") = 0x8000000 / k;

            ((Model *)s->m_items[i])->m_zsf4 = q;
          } while (0);
        } while (0);
      }
    } while (++i < s->m_count);
  }
}

ScreenList::ScreenList() {
  m_w = 0;
  m_h = 0;
  m_screenCount = 0;
  m_20 = -1;
  m_cur = -1;
  m_leadCount = 0;
  m_rows = 0;
  m_rowLen = 0;
  m_n = 0;
  m_items = 0;
  m_screens = 0;
  m_layout = -1;
  m_ots = 0;
}

ScreenList::~ScreenList() { Free(); }

/* The list made: its screens' arrays, the screens made in order (or backwards),
 * and values given to the edges' and then the rows' screens from the arguments.
 */
int ScreenList::Make(int a, int b, int c, int n, int w, int h, int k, int fl,
                     va_list ap) {
  int ok = 0;

  if (a >= 0 && c > 0 && b > 0) {
    int ok2 = 0;

    if ((m_items = new Screen *[a + c * b]) != 0) {
      Screen *t = new ScreenNew[n];

      m_screens = t;
      if (t) {
        ok2 = 1;
      }
    }
    if (ok2) {
      ok = 1;
    }
  }
  if (ok) {
    int i, j, y, st, v, x;

    m_rows = b;
    m_leadCount = a;
    m_rowLen = c;
    m_screenCount = n;
    m_n = a + c * b;
    memset(m_items, 0, m_n * 4);
    memset(m_screens, 0, m_screenCount * sizeof(Screen));
    m_w = w;
    m_h = h;
    m_ots = 0;
    m_otKind = k;
    if (!(fl & 8)) {
      j = 0;
      st = 1;
      if (fl & 0x10) {
        st = -1;
        j = m_n - 1;
      }
      for (i = 0; i < m_leadCount; i++) {
        NewScreen(j);
        j += st;
      }
      for (y = 0; y < m_rows; y++) {
        for (i = 0; i < m_rowLen; i++) {
          NewScreen(j);
          j += st;
        }
      }
    }
    for (i = 0; i < m_leadCount; i++) {
      Screen *t = At(i);

      if (fl & 4) {
        v = va_arg(ap, int);
        x = 0;
        if (fl & 0x40) {
          x = va_arg(ap, int);
        }
        ScreenAllocOt(t, m_otKind, v, x);
      }
      if (fl & 2) {
        ScreenSetDepth(t, va_arg(ap, int));
      }
    }
    if (ap) {
      for (i = 0; i < m_rowLen; i++) {
        if (fl & 4) {
          v = va_arg(ap, int);
          x = 0;
          if (fl & 0x40) {
            x = va_arg(ap, int);
          }
          for (y = 0; y < m_rows; y++) {
            ScreenAllocOt(GetAt(y, i), m_otKind, v, x);
          }
        }
        if (fl & 2) {
          x = va_arg(ap, int);
          for (y = 0; y < m_rows; y++) {
            ScreenSetDepth(GetAt(y, i), x);
          }
        }
      }
    }
  } else {
    Free();
  }
  return ok;
}

/* The screens laid out: all reset, the edges' set, then the rows by the mode
 * (from the arguments: a row, two sizes). */
// `h - (x + 8)` goes through Sub59: written in place, fold makes it `(h - 8) -
// x`, where the original subtracts an `x + 8` that loop.c hoists before each
// row's loop. Each case declares its own `first`, `rowfirst` and `prev`
// (shared, they were one pseudo each across cases, in saved registers). Mode
// 2's third tile calls ScreenSetY in each arm of the row test: the original's
// arms share the call's tail by cross-jumping, the value in $a1 (through one
// local it was a global pseudo in $v0). The rows clear `prev` and `rowfirst` at
// their top. The case labels of modes 1 and 2 are the original's jump table's
// (the parked C had them swapped).
static inline int Sub59(int a, int b) { return a - b; }

int ScreenList::SetLayout(int force, int mode, va_list ap) {
  int r = 0;
  int i, w, h;
  Screen *t, *prev;

  if (!m_items) {
    goto out;
  }
  if (force || m_layout != mode) {
    m_layout = mode;
    w = (m_w << 5) >> 12;
    h = (m_h << 5) >> 12;
    for (i = 0; i < m_n; i++) {
      t = ScreenList::Get(i);
      t->m_camera = 0;
      t->m_44 = 1;
      t->m_used = 0;
      ScreenSetWidth(t, 0x7FFFFFFF);
      ScreenSetHeight(t, 0x7FFFFFFF);
      ScreenSetX(t, 0x7FFFFFFF);
      ScreenSetY(t, 0x7FFFFFFF);
      ScreenSetMarginLeft(t, 0);
      ScreenSetMarginTop(t, 0);
      ScreenSetMarginRight(t, 0);
      ScreenSetMarginBottom(t, 0);
      t->m_align = 0x110;
    }
    for (i = 0; i < m_leadCount; i++) {
      t = ScreenList::Get(i);
      if ((unsigned)(i - 2) < 8) {
        ScreenSetMarginLeft(t, 0);
        ScreenSetMarginRight(t, 0);
        ScreenSetMarginTop(t, 0);
        ScreenSetMarginBottom(t, 0);
      } else {
        ScreenSetMarginLeft(t, w + 12);
        ScreenSetMarginRight(t, w + 12);
        ScreenSetMarginTop(t, h + 8);
        ScreenSetMarginBottom(t, h + 8);
      }
      ScreenSetLeft(t, 0, 0);
      ScreenSetAbove(t, 0, 0);
      ScreenSetRight(t, 0, 0);
      ScreenSetBelow(t, 0, 0);
      t->m_align = 0x110;
      t->m_used = 1;
    }
    switch (mode) {
    case 3: {
      int row;
      Screen *first, *rowfirst, *prev;
      int x, y;

      (void)va_arg(ap, int);
      (void)va_arg(ap, int);
      x = va_arg(ap, int);
      y = va_arg(ap, int);
      first = 0;
      for (row = 0; row < 2; row++) {
        prev = 0;
        rowfirst = 0;
        for (i = 0; i < m_rowLen; i++) {
          t = ScreenList::Get(m_leadCount + i + m_rowLen * row);
          if (i == 0) {
            rowfirst = t;
            if (row == 0) {
              first = t;
            }
          }
          ScreenSetPrev(t, prev);
          t->m_used = 1;
          if (row == 0) {
            ScreenSetMarginLeft(t, w + 12);
            ScreenSetLeft(t, 0, 0);
            ScreenSetWidth(t, 0x8000);
            t->m_align = 0x100;
          } else {
            ScreenSetMarginLeft(t, w);
            ScreenSetLeft(t, first, 0);
            ScreenSetMarginRight(t, w + 12);
            ScreenSetRight(t, 0, 0);
            t->m_align = 0x120;
          }
          if (i < 2) {
            ScreenSetMarginBottom(t, 8);
            ScreenSetBelow(t, 0, 0);
            ScreenSetY(t, (Sub59(m_h, x + 8)) << 16);
          } else if (i == 2) {
            ScreenSetMarginBottom(t, 0);
            ScreenSetBelow(t, rowfirst, 0);
            ScreenSetY(t, (Sub59(m_h, x + 8) - y) << 16);
          } else if ((unsigned)(i - 3) < 3) {
            ScreenSetMarginTop(t, 8);
            ScreenSetAbove(t, 0, 0);
            ScreenSetBelow(t, rowfirst, 0);
          } else if (i == 6) {
            ScreenSetMarginTop(t, 8);
            ScreenSetAbove(t, 0, 0);
            ScreenSetHeight(t, (y + 8) << 16);
          } else if (i == 7) {
            ScreenSetMarginTop(t, 8);
            ScreenSetAbove(t, 0, 0);
            ScreenSetMarginBottom(t, 8);
            ScreenSetBelow(t, 0, 0);
          }
          prev = t;
        }
      }
      break;
    }
    case 2: {
      int row;
      Screen *first, *rowfirst;
      int x, y;

      (void)va_arg(ap, int);
      (void)va_arg(ap, int);
      x = va_arg(ap, int);
      y = va_arg(ap, int);
      first = 0;
      for (row = 0; row < 2; row++) {
        rowfirst = 0;
        for (i = 0; i < m_rowLen; i++) {
          t = ScreenList::Get(m_leadCount + i + m_rowLen * row);
          if (row == 0 && i == 0) {
            first = t;
          }
          if (i == 0) {
            rowfirst = t;
          }
          ScreenSetLeft(t, 0, 0);
          ScreenSetRight(t, 0, 0);
          ScreenSetMarginLeft(t, w + 12);
          ScreenSetMarginRight(t, w + 12);
          ScreenSetPrev(t, 0);
          t->m_used = 1;
          t->m_align = !row ? 0x10 : 0x210;
          if (i < 2) {
            if (row == 1) {
              ScreenSetMarginBottom(t, 8);
              ScreenSetY(t, (Sub59(m_h, x + 8)) << 16);
              ScreenSetHeight(t, (x + 8) << 16);
            } else {
              ScreenSetMarginBottom(t, 0);
              ScreenSetY(t, (m_h / 2 - x) << 16);
              ScreenSetHeight(t, x << 16);
            }
            ScreenSetBelow(t, 0, 0);
          } else if (i == 2) {
            if (row == 0) {
              ScreenSetY(t, (m_h / 2 - x - y) << 16);
            } else {
              ScreenSetY(t, (Sub59(m_h, x + 8) - y) << 16);
            }
            ScreenSetMarginBottom(t, 0);
            ScreenSetBelow(t, rowfirst, 0);
            ScreenSetHeight(t, y << 16);
          } else if ((unsigned)(i - 3) < 3) {
            if (row == 0) {
              ScreenSetMarginTop(t, 8);
              ScreenSetAbove(t, 0, 0);
            } else {
              ScreenSetMarginTop(t, 0);
              ScreenSetAbove(t, first, 0);
            }
            ScreenSetBelow(t, rowfirst, 0);
          } else if (i == 6) {
            if (row == 0) {
              ScreenSetMarginTop(t, 8);
              ScreenSetAbove(t, 0, 0);
              ScreenSetHeight(t, (y + 8) << 16);
            } else {
              ScreenSetMarginTop(t, 0);
              ScreenSetAbove(t, first, 0);
              ScreenSetHeight(t, y << 16);
            }
          } else if (i == 7) {
            ScreenSetHeight(t, 0x8000);
            if (row == 0) {
              ScreenSetMarginTop(t, 8);
              ScreenSetAbove(t, 0, 0);
            } else {
              ScreenSetY(t, 0x8100);
              ScreenSetMarginBottom(t, 8);
              ScreenSetBelow(t, 0, 0);
            }
          }
        }
      }
      break;
    }
    case 0: {
      Screen *prev, *rowfirst;
      int m, x, y;

      m = va_arg(ap, int);
      (void)va_arg(ap, int);
      x = va_arg(ap, int);
      y = va_arg(ap, int);
      prev = 0;
      rowfirst = 0;
      for (i = 0; i < m_rowLen; i++) {
        t = ScreenList::Get(m_leadCount + m * m_rowLen + i);
        if (i == 0) {
          rowfirst = t;
        }
        t->m_used = 1;
        ScreenSetPrev(t, prev);
        ScreenSetMarginLeft(t, w + 12);
        ScreenSetLeft(t, 0, 0);
        ScreenSetMarginRight(t, w + 12);
        ScreenSetRight(t, 0, 0);
        // Mode 0's 2 in $s2 as the original's, set in the body: otherwise
        // loop.c hoists one pseudo for the 2 of every mode's `i == 2`, which
        // gets no register
        register int two asm("$18") = 2;

        t->m_align = 0x110;
        if (i < 2) {
          ScreenSetMarginBottom(t, 8);
          ScreenSetBelow(t, 0, 0);
          ScreenSetY(t, (Sub59(m_h, x + 8)) << 16);
        } else if (i == two) {
          ScreenSetMarginBottom(t, 0);
          ScreenSetBelow(t, rowfirst, 0);
          ScreenSetY(t, (Sub59(m_h, x + 8) - y) << 16);
        } else if ((unsigned)(i - 3) < 3) {
          ScreenSetMarginTop(t, 8);
          ScreenSetAbove(t, 0, 0);
          ScreenSetBelow(t, rowfirst, 0);
        } else if (i == 6) {
          ScreenSetMarginTop(t, 8);
          ScreenSetAbove(t, 0, 0);
          ScreenSetHeight(t, (y + 8) << 16);
        } else if (i == 7) {
          ScreenSetMarginTop(t, 8);
          ScreenSetAbove(t, 0, 0);
          ScreenSetMarginBottom(t, 8);
          ScreenSetBelow(t, 0, 0);
        }
        prev = t;
      }
      break;
    }
    case 1:
      prev = 0;
      for (i = 0; i < m_n; i++) {
        t = ScreenList::Get(i);
        t->m_used = 1;
        ScreenSetLeft(t, 0, 0);
        ScreenSetAbove(t, 0, 0);
        ScreenSetRight(t, 0, 0);
        ScreenSetBelow(t, 0, 0);
        ScreenSetMarginLeft(t, w + 12);
        ScreenSetMarginRight(t, w + 12);
        ScreenSetMarginTop(t, h + 8);
        ScreenSetMarginBottom(t, h + 8);
        ScreenSetPrev(t, prev);
        t->m_align = 0x110;
        prev = t;
      }
      break;
    case -1:
    default:
      m_layout = -1;
      break;
    }
  } else {
    r = 1;
  }
  if (m_layout != -1) {
    r = Place(0, 0, 0);
  }
out:
  return r;
}

/* The screens resized. */
int ScreenList::Resize(int w, int h) {
  Screen **t;
  int i;
  int r = 0;

  if (w > 0 && h > 0) {
    t = m_items;
    m_w = w;
    m_h = h;
    for (i = 0; i < m_n; i++) {
      if (*t) {
        ScreenSetArea(*t, m_w, m_h);
      }
      t++;
    }
    r = Place(1, 0, 0);
  }
  m_ots = 0;
  return r;
}

/* The screens deleted. */
int ScreenList::Free() {
  int i;

  for (i = 0; i < m_n; i++) {
    if (m_items[i]) {
      delete (ScreenNew *)m_items[i];
      m_items[i] = 0;
    }
  }
  if (m_items) {
    delete[] m_items;
    m_items = 0;
  }
  if (m_screens) {
    delete[] (ScreenNew *)m_screens;
    m_screens = 0;
  }
  m_leadCount = 0;
  m_n = 0;
  m_rows = 0;
  m_ots = 0;
  return 1;
}

/* A screen made anew. */
Screen *ScreenList::NewScreen(int i) {
  Screen *r = 0;

  if (i >= 0 && i < m_n) {
    if (m_items[i]) {
      delete (ScreenNew *)m_items[i];
      m_items[i] = 0;
    }
    m_items[i] = new ScreenNew;
    if (m_items[i]) {
      r = m_items[i];
      ScreenSetArea(r, m_w, m_h);
    }
  }
  m_ots = 0;
  return r;
}

/* The screens brought up to date, in two passes, unless skipped. */
// The search loops are written with gotos, the count's test at the top and the
// jump back to it (a for is rotated), and the second search's test through a
// block-local (int b = m_3C && m_40; if
// (!b) need2 = 1;). The flags are cleared at their declarations and again
// before each search, the "all" case setting them in an else: CSE then finds
// need1 already 0 at the second clear and makes it a copy of need2 (the
// original's addu $a0, $t0), and with need1 = 1 in the else, jump doesn't hoist
// it above the test. The declarations' order (r1, the flags, r2) gives the
// prologue's. The update loops keep the count in a local, read again after each
// call (which may change it).
int ScreenList::Place(int all, int skip1, int skip2) {
  int r1 = 1;
  int need1 = 0;
  int need2 = 0;
  int r2 = 1;
  int i;
  Screen **p;

  if (!skip1) {
    if (!all) {
      need1 = 0;
      p = m_items;
      i = 0;
    loop1:
      if (i < m_n) {
        if ((*p)->m_used) {
          need1 = *p && (*p)->m_placed == 0;
        }
        i++;
        p++;
        if (need1) {
          goto found1;
        }
        goto loop1;
      }
    } else {
      need1 = 1;
    }
    if (need1) {
    found1:
      r1 = 1;
      p = m_items;
      m_ots = 0;
      {
        // Read through a volatile cast so GCSE's PRE doesn't make it one pseudo
        // with the search loops' counts (the original's update loops have
        // theirs in $v1, the searches' in $a1).
        int n = *(volatile int *)&m_n;

        for (i = 0; i < n; i++, p++) {
          if ((*p)->m_used) {
            r1 &= ScreenPlace(*p);
            n = m_n;
          }
        }
      }
    }
  }
  if (!skip2) {
    if (!all) {
      need2 = 0;
      p = m_items;
      i = 0;
    loop2:
      if (i < m_n) {
        if ((*p)->m_used) {
          need2 = 0;
          if (*p) {
            int b = (*p)->m_depthPlaced && (*p)->m_40;
            if (!b) {
              need2 = 1;
            }
          }
        }
        i++;
        p++;
        if (need2) {
          goto found2;
        }
        goto loop2;
      }
    } else {
      need2 = 1;
    }
    if (need2) {
    found2:
      r2 = 1;
      p = m_items;
      m_ots = 0;
      {
        int n = m_n;

        for (i = 0; i < n; i++, p++) {
          if ((*p)->m_used) {
            r2 &= ScreenPlaceDepth(*p) && ScreenPlaceNop(*p);
            n = m_n;
          }
        }
      }
    }
  }
  return r2 && r1;
}

/* Each live screen's ordering tables told (their vtable's entry 4). */
int ScreenList::ClearOts() {
  int i;
  Screen **t = m_items;

  for (i = 0; i < m_n; i++) {
    if (*t && (*t)->m_used) {
      OtBuffer *o = (*t)->m_ot;

      o->Clear();
    }
    t++;
  }
  m_ots = 0;
  return 1;
}

/* Each drawn screen's primitives linked after the next one's. */
/* The tag searched for is read first (`k`, masked), then the new link, then
 * the list's start: in that order the loads take the original's registers. */
int ScreenList::LinkOts() {
  if (m_n > 0 && m_otKind == 1) {
    int n = ScreenList::Find(1);

    if (n > 0) {
      int i = n - 1;
      Screen *last = m_items[n];
      Screen **p = &m_items[i];
      Screen *prev = last;

      for (; i >= 0; i--, p--) {
        Screen *t = *p;

        if (t && t->m_used && t->m_44) {
          OtBuffer *o = t->m_ot;
          OtBuffer *q = prev->m_ot;
          P_TAG *a = (P_TAG *)o->Last(); // the first primitive
          u32 *b = (u32 *)q->Frame();     // the first and last
          u32 k = b[0] & 0xFFFFFF;
          u32 v = a->addr;
          P_TAG *r = (P_TAG *)(b[1] | 0x80000000);

          while (r->addr != k) {
            r = (P_TAG *)(r->addr | 0x80000000);
          }
          r->addr = v;
        }
        prev = t;
      }
      m_ots = last->m_ot;
    } else {
      m_ots = 0;
    }
  }
  return 1;
}

Screen *ScreenList::GetAt(int y, int x) {
  return ScreenList::Get(m_leadCount + y * m_rowLen + x);
}

Screen *ScreenList::At(int i) { return ScreenList::Get(i); }

Screen *ScreenList::Get(int i) { return m_items[i]; }

/* The models' table (cobjet.h), after the file's data (0x800C8C68) */
ModelTable *gModels = 0;

/* (docs/matching/issue-61-langimg-chunk60.md) */
extern "C" {

extern int D_800C8C74;
}

/* The first entry that can be chosen, from the end or the start. The
 * downward search is a while (1) with its bound tested first inside, so GCC
 * doesn't rotate it (and indexes the entries afresh each time). */
int ScreenList::Find(int last) {
  int r = -1;
  int i;

  if (last) {
    i = m_n - 1;
    while (1) {
      Screen *e;

      if (i < 0) {
        break;
      }
      e = m_items[i];
      if (e && e->m_used && e->m_44) {
        r = i;
      }
      if (r != -1) {
        break;
      }
      i--;
    }
  } else {
    for (i = 0; r == -1 && i < m_n; i++) {
      Screen *e = m_items[i];

      if (e && e->m_used && e->m_44) {
        r = i;
      }
    }
  }
  return r;
}

/* An entry chosen: its object's virtual call 5. */
int ScreenList::Select(int i) {
  gOtBuffer = m_items[i]->m_ot;
  gOt = gOtBuffer->Ot();
  m_cur = i;
  return gOt != 0;
}

/* The selected screen's rectangle, if it has one placed. */
int ScreenList::CurrentRect(RECT *a) {
  int r = 0;

  if (a && m_cur >= 0 && m_cur < m_n && m_items[m_cur]->m_placed) {
    r = ScreenGetRect(m_items[m_cur], a);
  }
  return r;
}

void ScreenDelete(Screen *a) { ScreenFreeOt(a); }

// The projection's derived values: its focal length, the half-height and the
// field of view's angle (as chunk_65's LensUpdate)
void LensSetup(CameraLens *p) {
  int a = p->m_aspectNum * p->m_aspectScale / p->m_aspectDen;
  int t;

  p->m_curFar = p->m_far;
  p->m_curNear = p->m_near;
  p->m_curWidth = p->m_width;
  p->m_curFov = p->m_fov;
  p->m_curHeight = p->m_height;
  p->m_yScale = a;
  t = (p->m_width << 12) / (gTanTable[(p->m_fov / 2) & 0xFFF] * 2);
  p->m_focal = t;
  p->m_vFov = ratan2(p->m_height << 12, t * (a << 1)) * 2;
  p->m_yScaleSq = (p->m_yScale * p->m_yScale) >> 16;
  p->m_lodScale = (gTanTable[(p->m_curFov / 2) & 0xFFF] << 8) /
                  gTanTable[(p->m_baseFov / 2) & 0xFFF];
}

/* The file's data: the packets' buffer, the two vtables, the display's
   settings. */
u8 *gPacketStart = 0;
u8 *gPacketNext = 0;
int D_800C8C74 = 0;
int gPacketSize = 0;

// The two vtables: their entries, the methods by their symbols (a table can't
// take a method's address as a function)
int DtorVt60(OtBufferBase *b, int f) asm("_._12OtBufferBase");
int SetSizeVt60(OtBufferBase *b, int a, int n) asm("SetSize__12OtBufferBaseii");
int FreeVt60(OtBufferBase *b) asm("Free__12OtBufferBase");
int ClearVt60(OtBufferBase *b) asm("Clear__12OtBufferBase");
int OtVt60(OtBufferBase *b) asm("Ot__12OtBufferBase");
int FrameVt60(OtBufferBase *b) asm("Frame__12OtBufferBase");
int LastVt60(OtBufferBase *b) asm("Last__12OtBufferBase");
int EntryVt60(OtBufferBase *b, int i) asm("Entry__12OtBufferBasei");
int OtDtorVt60(OtBuffer *b, int f) asm("_._8OtBuffer");
int OtSetSizeVt60(OtBuffer *b, int a, int n) asm("SetSize__8OtBufferii");
int OtClearVt60(OtBuffer *b) asm("Clear__8OtBuffer");
// clang-format off
VtEntry gOtBufferBaseVtable[9] asm("_vt.12OtBufferBase") = {
    {0, 0, 0},
    VT_FUNC(DtorVt60),
    VT_FUNC(SetSizeVt60),
    VT_FUNC(FreeVt60),
    VT_FUNC(ClearVt60),
    VT_FUNC(OtVt60),
    VT_FUNC(FrameVt60),
    VT_FUNC(LastVt60),
    VT_FUNC(EntryVt60),
};
VtEntry gOtBufferVtable[9] asm("_vt.8OtBuffer") = {
    {0, 0, 0},
    VT_FUNC(OtDtorVt60),
    VT_FUNC(OtSetSizeVt60),
    VT_FUNC(FreeVt60),
    VT_FUNC(OtClearVt60),
    VT_FUNC(OtVt60),
    VT_FUNC(FrameVt60),
    VT_FUNC(LastVt60),
    VT_FUNC(EntryVt60),
};
// clang-format on

/* The constructor: the vtable, the sizes cleared, the packets reset. */
OtBufferBase::OtBufferBase() {
  gPacketStart = 0;
  m_tables = 0;
  m_len = 0;
  m_margin = 0;
  m_stride = 0;
  PacketsReset();
}

/* The destructor: the vtable, the tables freed. */
OtBufferBase::~OtBufferBase() { OtBufferBase::Free(); }

int PacketsSet(u8 *start, int size) {
  if (!start) {
    return 0;
  }
  gPacketStart = start;
  gPacketSize = size;
  return PacketsReset();
}

int PacketsReset(void) {
  D_800C8C74 = 0;
  gPacketNext = gPacketStart;
  return gPacketStart != 0;
}

int OtBufferBase::Free() {
  if (m_tables) {
    free(m_tables);
    m_tables = 0;
  }
  gPacketStart = 0;
  return 1;
}

int OtBufferBase::SetSize(int a, int n) {
  m_margin = n;
  m_len = a;
  m_stride = n * 2 + a;
  return 1;
}

int OtBuffer::SizeOk(int a, int n) { return a + n * 2 > 0; }

u_long *OtBufferBase::Ot() {
  u_long *v = Frame();

  if (v && m_ready && m_ready == 1) {
    v += m_margin;
  }
  return v;
}

u_long *OtBufferBase::Frame() {
  u_long *r = 0;

  if (m_tables && m_ready && m_ready == 1) {
    r = m_tables + m_stride * gDrawBuffer;
  }
  return r;
}

u_long *OtBufferBase::Last() {
  u_long *r = 0;

  if (m_tables) {
    r = m_tables + m_stride * gDrawBuffer + m_stride - 1;
  }
  return r;
}

u_long *OtBufferBase::Entry(int i) {
  u_long *r = 0;

  if (m_tables) {
    r = m_tables + m_margin + m_stride * gDrawBuffer + i;
  }
  return r;
}

int OtBufferBase::Clear() { return 0; }

/* The constructor: the base's, the vtable, m_ready. */
OtBuffer::OtBuffer() { m_ready = 1; }

int OtBuffer::SetSize(int a, int n) {
  int r = 0;

  if (SizeOk(a, n)) {
    u_long *m = (u_long *)malloc((a + n * 2) * 8);

    if (m) {
      if (m_tables) {
        free(m_tables);
        m_tables = 0;
      }
      OtBufferBase::SetSize(a, n);
      m_tables = m;
      r = 1;
    }
  }
  Clear();
  return r;
}

/* The frame's ordering table cleared. gPacketNext is read here with lui and
 * lw into one register, not through $gp as elsewhere in the file: through its
 * second name, declared as a small object, GCC reads it $gp-relative and
 * maspsx (the name not being one of the chunk's small globals) expands that
 * into the assembler's lw macro, lui and lw on the destination. The register
 * variable gives the original's $v1 for it. */
int OtBuffer::Clear() {
  register int r asm("$3");

  if (!m_tables) {
    return 0;
  }
  ClearOTagR(m_tables + m_stride * gDrawBuffer, m_stride);
  PacketsReset();
  r = gPacketNext_far;
  return r != 0;
}

// OtBuffer's destructor, a plain function under its symbol: the original
// stores no vtable pointer before the base's destructor, which a C++ destructor
// would (so the class declares none; GCC's implicit one isn't emitted)
void OtBufferDtor60(OtBuffer *b, int flags) asm("_._8OtBuffer");

void OtBufferDtor60(OtBuffer *b, int flags) { DtorVt60(b, flags); }

/* frame.h's (uninitialized: this file's .sbss, docs/data_map.md ".bss"): the
 * ordering tables' code sets them */
extern "C" {
u_long *gOt;
OtBuffer *gOtBuffer;
}
