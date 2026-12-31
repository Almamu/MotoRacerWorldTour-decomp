#include "langimg/dashboard.h"
#include "langimg/font.h"
#include "langimg/mr3.h"
#include "langimg/racehud.h"
#include "langimg/ui.h"
#include <inline_c.h>
#include <libetc.h>

/* The pictures (Mr3Pic): a flat model on the screen and its two lines of
 * text, placed, moved along and drawn; GCC 2.91.66, -G5956, split addresses,
 * -fmove-all-movables -fwritable-strings, after the start lights' file
 * (startlights.cpp) (docs/source_files.md,
 * docs/matching/issue-59-langimg-chunk58.md). */

void Mr3Pic::SetPlace(SVector *place) {
  m_boxFrom = *place;
  m_box = *place;
  m_boxTo = *place;
  m_progress = ONE;
}

void Mr3Pic::MoveTo(SVector *place, int time) {
  m_boxFrom = m_box;
  m_boxTo = *place;
  m_moveStart = gTimer.m_runTime;
  m_moveTime = time;
  m_progress = 0;
}

/* The camera moved along: both pairs interpolated by the time elapsed. The
 * second pair's last three products are in their stores (the original's
 * multiplies there come after the first stores; a permuter hint). */
void Mr3Pic::Update() {
  int elapsed = gTimer.m_runTime - m_moveStart;
  int length;
  int clamped = 0;
  int progress;
  int stepX, stepY, stepW, stepH, stepLineX;

  if (elapsed >= 0) {
    length = m_moveTime;
    if (length < elapsed) {
      clamped = length;
    } else {
      clamped = elapsed;
    }
  } else {
    length = m_moveTime;
  }
  progress = (clamped << 12) / length;
  stepX = (m_boxTo.vx - m_boxFrom.vx) * (short)progress;
  stepY = (m_boxTo.vy - m_boxFrom.vy) * (short)progress;
  stepW = (m_boxTo.vz - m_boxFrom.vz) * (short)progress;
  stepH = (m_boxTo.pad - m_boxFrom.pad) * (short)progress;
  stepLineX = (m_linesTo.vx - m_linesFrom.vx) * (short)progress;
  m_progress = progress;
  m_box.vx = m_boxFrom.vx + (stepX >> 12);
  m_box.vy = m_boxFrom.vy + (stepY >> 12);
  m_box.vz = m_boxFrom.vz + (stepW >> 12);
  m_box.pad = m_boxFrom.pad + (stepH >> 12);
  m_lines.vx = m_linesFrom.vx + (stepLineX >> 12);
  m_lines.vy = m_linesFrom.vy +
               ((m_linesTo.vy - m_linesFrom.vy) * (short)progress >> 12);
  m_lines.vz = m_linesFrom.vz +
               ((m_linesTo.vz - m_linesFrom.vz) * (short)progress >> 12);
  m_lines.pad = m_linesFrom.pad +
                ((m_linesTo.pad - m_linesFrom.pad) * (short)progress >> 12);
}

// A flat model shown on the screen, and its two lines of text (0x5C bytes,
// chunk_32's Cam32)

/* A model drawn flat, scaled to its box on the screen: its points turned
 * into the scratchpad, its faces into flat triangles and quads, then its
 * two lines of text. Matched in group D47 (the text's fields read in the
 * original's order); 6 aligned in group D45 (m_cx and m_cy read into the
 * points' mx and my, the scales' stores without the do and before the
 * translation, the scales pinned), 31 in group D43 (the identity's store order,
 * the translation's three moves, ADD_PRIM and the faces' count pinned), 56 in
 * group D29 (one scratchpad pointer d for both loops). */
void Mr3Pic::Draw() {
  // A workaround (group D45): the scales pinned to the original's $a2 and $a1
  // (local alloc gives ty, ranked above both, $a1; 18 to 6 aligned)
  register int scaleX asm("$6") = (m_box.vz << 12) / m_w;
  register int scaleY asm("$5") = (m_box.pad << 12) / m_h;
  // The point's two GTE results' variables, as the original's (its $a3 and
  // $t3): set twice, the loads aren't raised by sched1 and stay with the scales
  // (group D45)
  int pointX = m_cx;
  int scaledCX = scaleX * pointX;
  int pointY = m_cy;
  int scaledCY = scaleY * pointY;
  int screenLeft = gScreen->m_left;
  int screenTop = gScreen->m_top;
  ModelMesh *mesh = m_model->m_mesh;
  Matrix scaleMat;
  int x, y, transX, transY;
  u32 *points;

  scaleMat.Identity();
  scaleMat.m[2][2] = 0;
  x = m_box.vx + screenLeft;
  y = m_box.vy + screenTop;
  scaleMat.m[0][0] = scaleX;
  scaleMat.m[1][1] = scaleY;
  transX = x - (scaledCX >> 12);
  transY = y - (scaledCY >> 12);
  GTE_SET_ROT_VA(&scaleMat);
  // Three moves, as the original's (its 0's move between the second and third)
  GTE_CTC2(transX, 5);
  GTE_CTC2(transY, 6);
  GTE_CTC2(0, 7);
  {
    SVector *point = mesh->m_points;
    // A workaround (group D19): the count pinned to $t4, the original's (84 to
    // 62 aligned with the faces' base pinned, which d now replaces).
    points = (u32 *)getScratchAddr(0);
    register int count asm("$12") = mesh->m_pointCount;

    do {
      GTE_LWC2(0, 0, point);
      GTE_LWC2(1, 4, point);
      GTE_MVMVA(1, 0, 0, 0, 0);
      GTE_MFC2(pointX, 25);
      GTE_MFC2(pointY, 26);
      point++;
      *points++ = (pointY << 16) + (pointX & 0xFFFF);
    } while (--count);
  }
  {
    points = (u32 *)getScratchAddr(0); // the points' pointer again: the
                                       // original's $t0 (group D29)
    u_long *orderingTable = gOt;
    u_long *packet = (u_long *)gPacketNext;
    FaceQuad *face =
        (FaceQuad *)mesh->m_faces; // its faces flat: quads and triangles
    // A workaround (group D43): the faces' count pinned to $t4 as well, the
    // original's (39 to 31 aligned)
    register int count asm("$12") = mesh->m_faceCount;
    int otLength = gOtBuffer->m_len;

    do {
      u32 flags = face->m_flags;
      u32 points01 = face->m_p01;
      u32 points23 = face->m_p23;
      int semiTrans = (flags >> 3) & GPU_SEMI_TRANS; // from the face's bit 4

      if ((flags & MESH_FACE_LAST_POINT_MASK) ==
          MeshFace::LAST_POINT_TRIANGLE) {
        packet[0] = 4 << GPU_TAG_LEN_SHIFT;
        packet[1] = face->m_colour;
        ((u8 *)packet)[7] = semiTrans | GPU_POLY_F3;
        packet[2] = points[points01 & 0xFFFF];
        packet[3] = points[points01 >> 16];
        packet[4] = points[points23 & 0xFFFF];
        int otEntry = 0 < otLength - 5 ? 0 : otLength - 6;
        ADD_PRIM(orderingTable + otEntry, packet);
        packet += 5;
      } else {
        packet[0] = 5 << GPU_TAG_LEN_SHIFT;
        packet[1] = face->m_colour;
        ((u8 *)packet)[7] = semiTrans | GPU_POLY_F4;
        packet[2] = points[points01 & 0xFFFF];
        packet[3] = points[points01 >> 16];
        packet[5] = points[points23 & 0xFFFF];
        packet[4] = points[points23 >> 16];
        int otEntry = 0 < otLength - 5 ? 0 : otLength - 6;
        ADD_PRIM(orderingTable + otEntry, packet);
        packet += 6;
      }
      face++;
    } while (--count);
    // The links not in a do { } while (0) (a do counts as a loop for the
    // allocator), and the two stores before the last: group D43, 48 to 39
    // aligned
    packet[0] = 1 << GPU_TAG_LEN_SHIFT;
    packet[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
    ADD_PRIM(orderingTable, packet);
    packet += 2;
    gPacketNext = (u8 *)packet;
  }
  {
    // The fields read in this order, as the original's registers (vx $a0, left
    // $a2, vy $v0, top $a1; group D47)
    int left = gScreen->m_left;
    int lineX = m_lines.vx;
    int top = gScreen->m_top;
    int lineY = m_lines.vy;
    x = lineX + left;
    y = lineY + top;
  }
  if (Font::s_mode != Font::MODE_COLOUR || Font::s_grey != 0) {
    Font::s_mode = Font::MODE_COLOUR;
    Font::s_grey = 0;
    Font::SetColour();
  }
  if (Font::s_colour != RGB(0x80, 0x80, 0x80)) {
    Font::s_colour = RGB(0x80, 0x80, 0x80);
    Font::SetColour();
  }
  Font::s_flags = Font::ANCHOR_X_MIDDLE;
  ((Font *)m_font1)->Draw(m_line1, x, y, 0);
  Font::s_flags = 0;
  {
    // left read before the call: sched1 then places gScreen's load between
    // m_font2 and m_line2, as the original (group D47)
    int left = gScreen->m_left;
    ((Font *)m_font2)
        ->Draw(m_line2, m_lines.vz + left + m_line2Dx,
               m_lines.pad + gScreen->m_top, 0);
  }
}

/* The static initializer of the race HUD's files (racehud.cpp to this one):
 * the HUD's context cleared and the dashboard set up. It ends the original's
 * object, after the pictures, so it stays here. Spelled out: GCC builds the
 * objects in the order they are defined, the original gHudContext first with
 * gDashboard first in .sbss (docs/decomp.md, "C++ names"). Named
 * <Name>StaticInit, it goes in the constructor list in this object's place
 * (tools/ctors.py). */
void DashboardStaticInit(void) {
  HudContext *context = &gHudContext;

  gHudContext.m_race = 0;
  gHudContext.m_entry = 0;
  context->m_index = -1;
  gHudContext.m_screen = 0;
  context->m_player = -1;
  gHudContext.m_frame = 0;
  gDashboard.Init(&gDashboardDef);
}

/* The files' last words (.sbss): the word chunk_29's script binds next to the
 * list, and a word nothing reads after it. */
int gLevelRoot21;
int gUnreadDashboardWord;
