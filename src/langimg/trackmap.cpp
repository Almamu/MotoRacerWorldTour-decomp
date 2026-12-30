#include "common.h"
#include "langimg/frame.h"
#include "langimg/loading.h"
#include "langimg/motobase.h"
#include "langimg/mr3.h"
#include "langimg/picture.h"
#include "langimg/ui.h"
#include "langimg/vrm.h"
#include <libgpu.h>

/* The texts' lookup and the track's map (the head of the old chunk_58's tail,
 * before screenlist.cpp). This file reads gPacketNext with lui/lw: it isn't
 * one of its small externs, as it is screenlist.cpp's (the ordering tables'
 * code reads it with $gp). */

char *TextsGet(Texts *t, int id) { return t->m_byId[id]; }

void TrackMapInit(TrackMap *c, int a, int b) {
  c->m_x = a;
  c->m_y = b;
  c->m_dot = (VrmTexture *)gVrmTable[33];
  c->m_image = (VrmTexture *)gVrmTable[34];
}

/* The draw mode packet and the map's quad are linked with ADD_PRIM (not in
 * a do { } while (0)), the first followed by
 * gPacketNext += 8: the original keeps a copy of the packet pointer for the
 * link and bumps another. */
void TrackMapDraw(TrackMap *m) {
  Race *r = gRace->m_race;

  if (r->m_settings->m_discipline != RaceSettings::DISCIPLINE_TRIAL &&
      r->m_settings->m_discipline != RaceSettings::DISCIPLINE_FREESTYLE) {
    if (m->m_dot) {
      int *pl = r->m_placeOf;
      int i = 0;
      RaceEntry *b = r->m_entries;

      for (; i < 5; b++, i++, pl++) {
        if (((u32)b->m_flags >> 6) & 1) {
          Vector3 w;
          u32 col;
          u_long *p;

          Vector3 v = b->m_bike->m_pos >> 12;
          m->m_mat.Rotate(&v, &w);
          w += *((Vector3 *)m->m_mat.t);
          col = TrackMap::DOT_COLOUR;
          if ((int)(b->m_flags << 26) >> 27 == RaceEntry::KIND_PLAYER) {
            col = TrackMap::PLAYER_DOT_COLOUR;
          } else if (!*pl) {
            col = TrackMap::LEADER_DOT_COLOUR;
          }
          p = (u_long *)gPacketNext;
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
          ADD_PRIM(gOt + 1, gPacketNext);
          gPacketNext += 0x14;
        }
      }
      {
        DR_TPAGE *p = (DR_TPAGE *)gPacketNext;

        p->tag = 0x1000000;
        p->code[0] = (m->m_dot->m_tpage & 0x1FF) |
                     (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
        ADD_PRIM(gOt + 1, gPacketNext);
        gPacketNext += sizeof(DR_TPAGE);
      }
    }
    if (m->m_image) {
      PacketFT4 *p = (PacketFT4 *)gPacketNext;

      p->tag = 0x9000000;
      p->rgbc = 0x2EFFFFFF;
      p->x0 = m->m_x;
      p->y0 = m->m_y;
      p->x1 = m->m_x + TrackMap::WIDTH;
      p->y1 = m->m_y;
      p->x2 = m->m_x;
      p->y2 = m->m_y + TrackMap::HEIGHT;
      p->x3 = m->m_x + TrackMap::WIDTH;
      p->y3 = m->m_y + TrackMap::HEIGHT;
      p->uv0.b.u = m->m_image->m_u0;
      p->uv0.b.v = m->m_image->m_v0;
      p->uv1.b.u = m->m_image->m_u0 + TrackMap::WIDTH;
      p->uv1.b.v = m->m_image->m_v0;
      p->uv2.b.u = m->m_image->m_u0;
      p->uv2.b.v = m->m_image->m_v0 + TrackMap::HEIGHT;
      p->uv3.b.u = m->m_image->m_u0 + TrackMap::WIDTH;
      p->uv3.b.v = m->m_image->m_v0 + TrackMap::HEIGHT;
      p->uv1.h.attr = m->m_image->m_tpage;
      p->uv0.h.attr = m->m_image->m_clut;
      ADD_PRIM(gOt + 1, gPacketNext);
      gPacketNext += sizeof(PacketFT4);
    }
  }
}
