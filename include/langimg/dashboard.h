#ifndef LANGIMG_DASHBOARD_H
#define LANGIMG_DASHBOARD_H

// The race's dashboard (chunk_04, filled in by chunks 57-58): the rev
// counter's needle turned by the bike's revs, the gear as text, a bar, a
// warning light and the shift light, drawn as sprites of the 2D textures
// (0x98-0x9D) in a wide or a narrow layout. Plain names: no class is known.

#include "common.h"

// Its definition (0x34 bytes, gDashboardDef)
struct DashboardDef {
  int m_00;       // no use as a field (only its place in the struct)
  short m_04;     // no use as a field (only its place in the struct)
  short m_angle0; // 0x06: the needle's angle at no revs
  short m_angle1; // 0x08: and at the most (4.12 between)
  // 0x0A-0x0E: three lengths: m_34 is m_0A - m_0C (never read), m_needleLen
  // m_0A - m_0E; nothing else reads them
  u16 m_0A;
  u16 m_0C;            // (m_0A's)
  u16 m_0E;            // (m_0A's; also half of it added to the needle)
  short m_needleWidth; // 0x10
  short m_needleTail;  // 0x12
  int m_14;            // no use as a field (only its place in the struct)
  int m_18;            // no use as a field (only its place in the struct)
  int m_needleColor;   // 0x1C
  int m_20[5];         // no use as a field (only its place in the struct)
};

// The dashboard (0x50 bytes): its definition and its state. chunk_57 sets its
// fields from 0x44 on through their own symbols
struct Dashboard {
  DashboardDef m_def;
  short m_34; // only written, never read
  short m_needleLen;
  short m_revs;  // 0x38: 4.12
  short m_angle; // 0x3A: the needle's, from them
  short m_x;     // 0x3C: where it's drawn
  short m_y;
  short m_scaleX; // 0x40: the needle's scale (4.12)
  short m_scaleY;
  short m_bar;  // 0x44: how full the bar is (4.12)
  short m_gear; // 0x46: the gear shown
  s8 m_warn;    // 0x48: the warning light
  s8 m_shift;   // 0x49: the shift light
};

#ifdef __cplusplus
extern "C" {
#endif
extern Dashboard gDashboard;
extern DashboardDef gDashboardDef;
// Both declared small (an int), so each address is one `la` (chunks 57, 58),
// and the dashboard's fields from 0x44 as chunk_57 reaches them (through $gp)
extern int gDashboardSmall __asm__("gDashboard");
extern int gDashboardDefSmall __asm__("gDashboardDef");
extern short gDashboardBar, gDashboardGear;
extern s8 gDashboardWarn, gDashboardShift;

void DashboardInit(Dashboard *d, DashboardDef *def);
void DashboardSetScale(Dashboard *d, int x, int y); // the needle's
void DashboardSetPosition(Dashboard *d, int x, int y);
void DashboardSetRevs(Dashboard *d,
                      int revs); // 4.12: the needle turned to them
// Drawn: the wide layout with the needle, or the narrow one
void DashboardDraw(Dashboard *d, int wide);
void DashboardDrawNeedle(Dashboard *d);
// A texture (by id) as a sprite at (x, y) from the dashboard's position, its
// width filled to fill (4.12), with abr's semi-transparency (-1: opaque)
void DashboardDrawSprite(Dashboard *d, int id, int x, int y, int abr, int fill,
                         int color);
#ifdef __cplusplus
}
#endif

#endif
