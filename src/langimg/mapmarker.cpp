#include "langimg/bike.h"
#include "langimg/racehud.h"
#include "langimg/racepanel.h"
#include "langimg/ui.h"
#include "match.h"
#include <inline_c.h>

/* The map's edge markers (MapMarker): filled, sorted by distance and drawn
 * as triangles; GCC 2.91.66, -G5956, split addresses, -fmove-all-movables
 * -fwritable-strings, after the race HUD's file (racehud.cpp)
 * (docs/source_files.md, docs/matching/issue-59-langimg-chunk58.md). */

extern MapMarker gMapMarkers[RACE_MAX_ENTRIES];
extern int gMapDistanceShifts[7]; // the distances' shifts

// The map's edge markers: fills a marker for each racer shown (not `me`), has
// MapMarker::Sort sort them into a list, and draws each one the flags show as a
// small triangle (a POLY_F3 and a draw mode packet). One pointer, m, walks the
// markers and then the list.
void MapMarker::Draw(Race *race, Camera *camera, RaceEntry *me, int range) {
  u32 bits = gGameState.m_bits;
  int edge = bits >> 1;
  edge &= 1;
  int show = (bits >> 2) & 1;
  MapMarker *list;

  if (bits & 1) {
    show |= (1 << KIND_LEFT) | (1 << KIND_RIGHT);
  }
  if (edge) {
    show |= 1 << KIND_BEHIND;
  }
  if (show) {
    list = 0;
    MotoBase *bodies[RACE_MAX_ENTRIES + 1]; // and a 0
    MotoBase **body = bodies;
    int racing = 0;
    int i;
    int filled;
    RaceEntry *entry;
    MapMarker *marker;
    RaceEntry *last;

    entry = race->m_entries;
    last = &race->m_entries[RACE_MAX_ENTRIES - 1];
    do {
      if ((((u32)last->m_flags) >> 6) & 1) {
        racing++;
      }
    } while (last-- != entry);
    i = 0;
    filled = 0;
    marker = gMapMarkers;
    do {
      if (((((u32)entry->m_flags) >> 6) & 1) && entry != me) {
        *body++ = entry->m_bike;
        marker->m_dist = 0x7FFFFFFF; // the farthest
        marker->place = race->m_placeOf[i];
        marker->who = i;
        marker->m_next = 0;
        marker->kind = KIND_ON_SCREEN;
        if (entry->m_index == -1) {
          marker->m_colour =
              gRacerColours[(int)(((u32)entry->m_flags) << 26) >> 27];
        } else {
          marker->m_colour = RGB(0, 0, 0xFF);
        }
        marker++;
        filled++;
      }
      entry++;
      i++;
    } while (i <= racing - 1);
    *body = 0;
    if (filled > 0) {
      list = MapMarker::Sort(gMapMarkers, camera, bodies, range);
    }
    for (marker = list; marker; marker = marker->m_next) {
      int bit = 1 << marker->kind;

      if (show & bit) {
        int *shift = &gMapDistanceShifts[range];
        u32 colour = ~((marker->m_dist << 8) >> *shift) & 0xFF;
        // Pinned (group D32): the join's pointer in $v0 and each arm's draw
        // mode packet in $a0, as the original's (it copies one to the other in
        // each arm and steps the copy at the join; plain, both share $v1)
        register u32 *modeEnd asm("$2");
        int x;
        int y;
        int baseX;
        int baseY;

        if (marker->kind == KIND_BEHIND) {
          marker->y = gScreen->m_bottom - 14;
        }
        if (bit & ((1 << KIND_LEFT) | (1 << KIND_RIGHT))) {
          x = marker->x;
          y = marker->y;
          baseX = x - 6;
          if (bit & (1 << KIND_LEFT)) {
            baseX = x + 6;
          }
          u32 *packet = (u32 *)gPacketNext;
          packet[0] = 4 << GPU_TAG_LEN_SHIFT;
          packet[1] = colour | (GPU_POLY_F3 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT;
          baseY = y - 4;
          packet[2] = XY(baseX, baseY);
          packet[3] = XY(baseX, y + 4);
          packet[4] = XY(x, y);
          ADD_PRIM(gOt + 1, gPacketNext);
          register u32 *modePacket asm("$4") = (u32 *)gPacketNext;
          modePacket[5] = 1 << GPU_TAG_LEN_SHIFT;
          modePacket += 5;
          modePacket[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
          {
            unsigned long *orderingTable = gOt + 1;

            gPacketNext = (u8 *)modePacket;
            ADD_PRIM(orderingTable, modePacket);
          }
          modeEnd = modePacket;
        } else {
          x = marker->x;
          baseX = x - 4;
          baseY = marker->y;
          y = baseY + 6;
          u32 *packet = (u32 *)gPacketNext;
          packet[1] = colour | (GPU_POLY_F3 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT;
          packet[2] = XY(baseX, baseY);
          packet[0] = 4 << GPU_TAG_LEN_SHIFT;
          packet[3] = XY(x + 4, baseY);
          packet[4] = XY(x, y);
          ADD_PRIM(gOt + 1, gPacketNext);
          register u32 *modePacket asm("$4") = (u32 *)gPacketNext;
          modePacket[5] = 1 << GPU_TAG_LEN_SHIFT;
          modePacket += 5;
          modePacket[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
          {
            unsigned long *orderingTable = gOt + 1;

            gPacketNext = (u8 *)modePacket;
            ADD_PRIM(orderingTable, modePacket);
          }
          modeEnd = modePacket;
        }
        gPacketNext = (u8 *)(modeEnd + 2);
      }
    }
  }
}

/* Was chunk_58's head: the map, its markers, the start's lights
 * (docs/matching/issue-59-langimg-chunk58.md) */

void MapMarker::Reset() {
  int i = 5;
  MapMarker *marker = gMapMarkers;

  for (; i != 0; i--) {
    marker->who = MAP_MARKER_WHO_NONE;
    marker++;
  }
}

// By the map's kind: the values MapMarker::Draw loads into the GTE's data
// register 2 and control register 14
extern int gMapMarkerOffsets[7];
extern int gMapMarkerHeights[7];

/* The bodies' markers on the map's edge, sorted by distance: each body's
 * position projected through the camera, clamped to the screen's bounds. */
MapMarker *MapMarker::Sort(MapMarker *marker, Camera *camera, MotoBase **bodies,
                           int range) {
  // A workaround: list pinned to the original's $s3, set at the top as there.
  // Unpinned, its life from the top puts it under &r's and &r2's pointers
  // (group D36b, 46 to 16 off).
  register MapMarker *list asm("$19") = 0;
  MotoBase *body = *bodies++;
  int limit = 1 << gMapDistanceShifts[range];
  Matrix view;
  Matrix viewBehind;
  Vector3 offset;
  CameraLens *lens;
  int left, right, top, bottom;
  int zsf3, zsf4;
  int distance;
  int screenXY, flag;
  int x, y;
  int dy;
  int dx;
  int dz;
  MapMarker *next, *prev;

  GTE_MTC2(gMapMarkerOffsets[range], 2);
  GTE_MTC2(0, 3);
  GTE_CTC2(0, 13);
  GTE_CTC2(gMapMarkerHeights[range], 14);
  GTE_CTC2(0, 15);
  GTE_CTC2(0, 5);
  GTE_CTC2(0, 6);
  GTE_CTC2(0, 7);
  lens = camera->m_lens;
  {
    int otScale = lens->m_otLength << 16;
    int farHalf = lens->m_curFar << 11;

    zsf3 = otScale / ((lens->m_curFar << 12) + farHalf);
    zsf4 = otScale / (lens->m_curFar << 13);
  }
  GTE_CTC2(zsf3, 29);
  GTE_CTC2(zsf4, 30);
  view = camera->m_viewRot;
  view.ScaleRowY(lens);
  viewBehind = view;
  viewBehind.m[2][0] = -viewBehind.m[2][0];
  viewBehind.m[2][1] = -viewBehind.m[2][1];
  viewBehind.m[2][2] = -viewBehind.m[2][2];
  left = gScreen->m_left;
  right = gScreen->m_right;
  top = gScreen->m_top;
  bottom = gScreen->m_bottom;
  do {
    // The matrices' pointers at the loop's top: loop moves them out, the
    // original's copy of the scaling's $a0 into $s5 and &r2 in $s4.
    Vector3 *offsetPtr =
        &offset; // hoisted first, as the original's $t7 (group D36b)
    Matrix *viewPtr = &view;
    Matrix *viewBehindPtr = &viewBehind;

    if (body->m_matp) {
      body->m_matp->GetTrans(offset);
      *offsetPtr -= camera->m_pos;
      *offsetPtr >>= 5;
      dx = offset.vx;
      dy = offset.vy;
      dz = offset.vz;
      {
        // A workaround: the first shift pinned to the original's $v0 (and sy,
        // below, to $a0): the shifts then take $v0/$a0/$v1 and the sums
        // $v0/$a0/$v1 (group D36c)
        register int scaledX asm("$2") = dx >> 4;

        GTE_SET_IR(scaledX, dy >> 4, dz >> 4);
      }
      gte_sqr0();
      {
        int squareX;
        register int squareY asm("$4");
        int squareZ;

        GTE_MFC2(squareX, 25);
        GTE_MFC2(squareY, 26);
        GTE_MFC2(squareZ, 27);
        distance = squareX + squareY + squareZ;
      }
      // A workaround: the comparison pinned to the original's $v1. A pinned set
      // isn't raised in sched1, so it then went above the store and lim's
      // reload with it; the do-while's loop note makes the store a barrier, and
      // the comparison follows it.
      register int inRange asm("$3");

      do {
      } while (0);
      marker->m_dist = distance;
      inRange = distance < limit;
      if (inRange) {
        GTE_SET_LIGHT_MEM(body->m_matp);
        GTE_MVMVA(1, 1, 1, 1, 0);
        GTE_SET_ROT_MEM(viewPtr);
        {
          int turnedX, turnedY, turnedZ;

          GTE_MFC2(turnedX, 9);
          GTE_MFC2(turnedY, 10);
          GTE_MFC2(turnedZ, 11);
          turnedX += dx;
          turnedY += dy;
          turnedZ += dz;
          {
            // A workaround: the halves' sum pinned to the original's $v0, its
            // high half to $v1 (a hard register gives no tie, so the sum takes
            // the low half's $v0). OPAQUE hides the halves' disjoint bits,
            // which combine otherwise turns into an `or` when it merges the
            // copy into $v0.
            register int highY asm("$3") = turnedY << 16;

            OPAQUE(highY);
            register int pointXY asm("$2") = highY + (turnedX & 0xFFFF);

            GTE_SET_V0(pointXY, turnedZ);
          }
        }
        gte_rtps();
        GTE_MFC2(screenXY, 14);
        GTE_CFC2(flag, 31);
        if (flag < 0) {
          if (flag & 0x40000) {
            GTE_SET_ROT_MEM(viewBehindPtr);
            gte_rtps();
            GTE_MFC2(screenXY, 14);
          }
          {
            // The flag reread into a value of its own, which the original has
            // in $v1 (as flag, its $v0 kept sxy out of $v1 and the bounds moved
            // up one)
            int flagAgain;

            GTE_CFC2(flagAgain, 31);
          }
          marker->kind = KIND_BEHIND;
        }
        x = (short)screenXY;
        y = screenXY >> 16;
        if (x < left + MAP_MARKER_EDGE_MARGIN) {
          marker->x = left + MAP_MARKER_EDGE_MARGIN;
          marker->kind = KIND_LEFT;
        } else if (x > right - MAP_MARKER_EDGE_MARGIN) {
          marker->x = right - MAP_MARKER_EDGE_MARGIN;
          marker->kind = KIND_RIGHT;
        } else {
          marker->x = x;
        }
        if (y > bottom - MAP_MARKER_EDGE_MARGIN) {
          marker->kind = KIND_BEHIND;
        } else if (y < top + MAP_MARKER_EDGE_MARGIN) {
          marker->y = top + MAP_MARKER_EDGE_MARGIN;
        } else {
          marker->y = y;
        }
        if (!list) {
          list = marker;
        } else if (distance < list->m_dist) {
          marker->m_next = list;
          list = marker;
        } else {
          next = list;
          do {
            prev = next;
            next = prev->m_next;
          } while (next && next->m_dist < distance);
          marker->m_next = next;
          prev->m_next = marker;
        }
      }
    }
    body = *bodies++;
    marker++;
  } while (body);
  return list;
}

/* The map's tables (0x800C8B58), the first of the files' tables, and the
 * markers (.sbss 0x800CBD68). */
int gMapDistanceShifts[7] = {0, 15, 14, 14, 15, 0, 0};
int gMapMarkerOffsets[7] = {0x0,      0x730000, 0xC00000, 0x730000,
                            0x730000, 0x0,      0x0};
int gMapMarkerHeights[7] = {0x0, 0xC0, 0xC0, 0xC0, 0x8C, 0x0, 0x0};
MapMarker gMapMarkers[RACE_MAX_ENTRIES];
