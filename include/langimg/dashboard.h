#ifndef LANGIMG_DASHBOARD_H
#define LANGIMG_DASHBOARD_H

// The race's dashboard (chunk_04, filled in by chunks 57-58): the rev
// counter's needle turned by the bike's revs, the gear as text, a bar, a
// warning light and the shift light, drawn as sprites of the 2D textures
// (0x98-0x9D) in a wide or a narrow layout. Dashboard is a placeholder name.

#include "common.h"

// Its definition (0x34 bytes, gDashboardDef)
struct DashboardDef {
  int m_unused00;   // nothing reads or writes it as a field
  short m_unused04; // nothing reads or writes it as a field
  short m_angle0;   // 0x06: the needle's angle at no revs
  short m_angle1;   // 0x08: and at the most (4.12 between)
  // 0x0A-0x0E: three lengths (Dashboard's setup): the dial's, the needle's
  // length is the dial's less m_needleInset (half of that added back when
  // drawn), m_unusedLen the dial's less m_unusedInset
  u16 m_dialRadius;
  u16 m_unusedInset;
  u16 m_needleInset;
  short m_needleWidth; // 0x10
  short m_needleTail;  // 0x12
  int m_unused14;      // nothing reads or writes it as a field
  int m_unused18;      // nothing reads or writes it as a field
  int m_needleColor;   // 0x1C
  int m_unused20[5];   // nothing reads or writes them as a field
};

// The dashboard (0x50 bytes): its definition and its state. chunk_57 sets its
// fields from 0x44 on through their own symbols
struct Dashboard {
  DashboardDef m_def;
  short m_unusedLen; // m_def's dial less its m_unusedInset, never read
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

  void Init(DashboardDef *def);
  void SetScale(int x, int y); // the needle's
  void SetPosition(int x, int y);
  void SetRevs(int revs); // 4.12: the needle turned to them
  // Drawn: the wide layout with the needle, or the narrow one
  void Draw(int wide);
  void DrawNeedle();
  // A texture (by id) as a sprite at (x, y) from the dashboard's position, its
  // width filled to fill (4.12), with abr's semi-transparency (-1: opaque)
  void DrawSprite(int id, int x, int y, int abr, int fill, int color);

  // gDashboard drawn at x, y for the racer the HUD shows (gHudContext's): its
  // scale, the engine speed, the gear and its warnings, then whether it's lit
  // (dashboard.cpp)
  static void Show(int x, int y);
};

extern Dashboard gDashboard;
extern DashboardDef gDashboardDef;

#endif
