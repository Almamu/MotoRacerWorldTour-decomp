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
 * before workbuf.cpp). This file reads gPacketNext with lui/lw: it isn't
 * one of its small externs, as it is otbufferbase.cpp's (the ordering tables'
 * code reads it with $gp). */

char *Texts::Get(int id) { return m_byId[id]; }

void TrackMap::Init(int x, int y) {
  m_x = x;
  m_y = y;
  m_dot = (VrmTexture *)Vrm::s_table[TRACK_MAP_DOT_TEXTURE];
  m_image = (VrmTexture *)Vrm::s_table[TRACK_MAP_IMAGE_TEXTURE];
}

/* The draw mode packet and the map's quad are linked with ADD_PRIM (not in
 * a do { } while (0)), the first followed by
 * gPacketNext += 8: the original keeps a copy of the packet pointer for the
 * link and bumps another. */
void TrackMap::Draw() {
  Race *race = gRace->m_race;

  if (race->m_settings->m_discipline != RaceSettings::DISCIPLINE_TRIAL &&
      race->m_settings->m_discipline != RaceSettings::DISCIPLINE_FREESTYLE) {
    if (m_dot) {
      int *placeOf = race->m_placeOf;
      int i = 0;
      RaceEntry *entry = race->m_entries;

      for (; i < 5 /* the race's entries */; entry++, i++, placeOf++) {
        if (((u32)entry->m_flags >> 6) & 1) { // m_bits.m_racing
          Vector3 mapPos;
          u32 colour;
          u_long *packet;

          Vector3 trackPos = entry->m_bike->m_pos >> 12;
          m_mat.Rotate(&trackPos, &mapPos);
          mapPos += *m_mat.Trans();
          colour = TRACK_MAP_DOT_COLOUR;
          if (entry->Kind() == RaceEntry::KIND_PLAYER) {
            colour = TRACK_MAP_PLAYER_DOT_COLOUR;
          } else if (!*placeOf) {
            colour = TRACK_MAP_LEADER_DOT_COLOUR;
          }
          packet = (u_long *)gPacketNext;
          packet[0] = 4 << GPU_TAG_LEN_SHIFT; // a textured sprite, 8 x 8
          packet[1] = colour | GPU_SPRT << GPU_CODE_SHIFT;
          packet[2] = XY(m_x + mapPos.vx - 3, m_y + mapPos.vy - 3);
          {
            VrmTexture *dot = m_dot;
            int dotU = dot->m_u0;
            int dotV = dot->m_v0;
            int dotClut = dot->m_clut;

            packet[4] = XY(TRACK_MAP_DOT_SIZE, TRACK_MAP_DOT_SIZE);
            packet[3] = dotU | (dotV << 8) | (dotClut << 16);
          }
          ADD_PRIM(gOt + 1, gPacketNext);
          gPacketNext += 5 * sizeof(u_long);
        }
      }
      {
        DR_TPAGE *packet = (DR_TPAGE *)gPacketNext;

        packet->tag = 1 << GPU_TAG_LEN_SHIFT;
        packet->code[0] = (m_dot->m_tpage & GPU_TPAGE_MASK) |
                          (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
        ADD_PRIM(gOt + 1, gPacketNext);
        gPacketNext += sizeof(DR_TPAGE);
      }
    }
    if (m_image) {
      PacketFT4 *packet = (PacketFT4 *)gPacketNext;

      packet->tag = 9 << GPU_TAG_LEN_SHIFT;
      packet->rgbc = (GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT |
                     RGB(0xFF, 0xFF, 0xFF);
      packet->x0 = m_x;
      packet->y0 = m_y;
      packet->x1 = m_x + TRACK_MAP_WIDTH;
      packet->y1 = m_y;
      packet->x2 = m_x;
      packet->y2 = m_y + TRACK_MAP_HEIGHT;
      packet->x3 = m_x + TRACK_MAP_WIDTH;
      packet->y3 = m_y + TRACK_MAP_HEIGHT;
      packet->uv0.b.u = m_image->m_u0;
      packet->uv0.b.v = m_image->m_v0;
      packet->uv1.b.u = m_image->m_u0 + TRACK_MAP_WIDTH;
      packet->uv1.b.v = m_image->m_v0;
      packet->uv2.b.u = m_image->m_u0;
      packet->uv2.b.v = m_image->m_v0 + TRACK_MAP_HEIGHT;
      packet->uv3.b.u = m_image->m_u0 + TRACK_MAP_WIDTH;
      packet->uv3.b.v = m_image->m_v0 + TRACK_MAP_HEIGHT;
      packet->uv1.h.attr = m_image->m_tpage;
      packet->uv0.h.attr = m_image->m_clut;
      ADD_PRIM(gOt + 1, gPacketNext);
      gPacketNext += sizeof(PacketFT4);
    }
  }
}
