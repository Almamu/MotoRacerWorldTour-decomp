#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/mr3.h"
#include "langimg/racehud.h"
#include "langimg/sfx.h"
#include "langimg/sprite.h"
#include <string.h>

/* The start's lights (StartLights): cleared, stepped through the countdown
 * and drawn in the HUD's box; GCC 2.91.66, -G5956, split addresses,
 * -fmove-all-movables -fwritable-strings, after the map markers' file
 * (mapmarker.cpp) (docs/source_files.md,
 * docs/matching/issue-59-langimg-chunk58.md). */

// The steps' lengths (12), reached through $gp (the file's _SMALL list).
// An array: StartLights::Init's read may alias its stores into the lights and
// stays between them, as the original's (a scalar's moves above them).
extern short gStartLightSteps[START_LIGHTS_STEP_COUNT];

/* The lamps cleared: their three images, the size, the first step. */
void StartLights::Init(int now) {
  memset(this, 0, sizeof(StartLights));
  m_img[LAMP_OFF] = (VrmTexture *)Vrm::s_table[159];
  m_img[LAMP_RED] = (VrmTexture *)Vrm::s_table[160];
  m_img[LAMP_GREEN] = (VrmTexture *)Vrm::s_table[161];
  m_w = START_LIGHTS_FULL_W;
  m_h = START_LIGHTS_FULL_H;
  m_len = gStartLightSteps[STEP_GROW];
  m_start = now;
  m_step = STEP_GROW;
}

/* The start's lights stepped at time now: their lamps lit one by one, then the
 * go; their size grows and shrinks. */
// The sizes as an else-if chain, each arm storing both (one else storing a
// size and the 50 either put the 50 in $v0 or had its store cross-jumped
// with the first arm's). The step's length read through a pointer to it
// (indexing the table put its address in $a0 and the length in $v1, the
// other way round). Cases 0 and 10 each store the size (cross-jumping merges
// the two), case 10's 0x1000 put in v first: with one shared tail (a goto)
// v is global and the 0x1000 gets a register of its own.
void StartLights::Update(int now) {
  CModuleMr3 *module = gRace;
  RaceEntry *entry = 0;
  int entryIndex = module->m_playerEntry[0];
  Race *race = module->m_race;
  int progress, size;
  int beep, voice;

  if (entryIndex >= 0) {
    entry = &race->m_entries[entryIndex];
  }
  if (gDisplay->m_screens.m_layout == 2) {
    m_x = 0x80;
    m_y = 0x80;
  } else if (!entry->m_cockpitView) {
    m_x = 0x100;
    m_y = 50;
  } else {
    m_x = 0x80;
    m_y = 50;
  }
  if (m_progress == ONE) {
    m_start = now;
    if (++m_step >= START_LIGHTS_STEP_COUNT) {
      m_step = STEP_DONE;
    }
    {
      short *step = gStartLightSteps + m_step;

      m_len = *step;
    }
  }
  progress = ((now - m_start) << 12) / m_len;
  m_progress = progress;
  {
    int clamped;

    if (progress >= 0) {
      clamped = ONE;
      if (progress <= ONE) {
        clamped = progress;
      }
    } else {
      clamped = 0;
    }
    m_progress = clamped;
  }
  beep = -1;
  voice = -1;
  switch (m_step) {
  case STEP_GROW:
    m_level[0] = 0xFF;
    m_level[1] = 0xFF;
    m_level[2] = 0xFF;
    m_level[3] = 0xFF;
    m_level[4] = 0xFF;
    m_level[5] = 0xFF;
    m_kind[0] = LAMP_OFF;
    m_kind[1] = LAMP_OFF;
    m_kind[2] = LAMP_OFF;
    m_kind[3] = LAMP_OFF;
    m_kind[4] = LAMP_OFF;
    m_kind[5] = LAMP_OFF;
    size = m_progress;
    m_w = (u32)(size * 75) >> 11;
    m_h = (u32)(size * 25) >> 11;
    break;
  case STEP_RED_1:
    m_kind[0] = LAMP_RED;
    m_level[0] = m_progress * 255 >> 12;
    if (!m_progress) {
      beep = 0x42;
      voice = 0x25;
    }
    break;
  case STEP_RED_2:
    m_kind[1] = LAMP_RED;
    m_level[1] = m_progress * 255 >> 12;
    if (!m_progress) {
      beep = 0x42;
      voice = 0x26;
    }
    break;
  case STEP_RED_3:
    m_kind[2] = LAMP_RED;
    m_level[2] = m_progress * 255 >> 12;
    if (!m_progress) {
      beep = 0x42;
      voice = 0x27;
    }
    break;
  case STEP_GO:
    m_kind[5] = m_kind[4] = m_kind[3] = LAMP_GREEN;
    {
      int level = m_progress * 255 >> 12;

      m_level[0] = m_level[1] = m_level[2] = ~level;
      m_level[3] = m_level[4] = m_level[5] = level;
    }
    if (!m_progress) {
      beep = 0x43;
      voice = 0x28;
    }
    break;
  case STEP_SHRINK:
    size = ONE;
    size -= m_progress;
    m_w = (u32)(size * 75) >> 11;
    m_h = (u32)(size * 25) >> 11;
    break;
  }
  Sfx::Play(beep, VOLUME(100));
  Sfx::Play(voice, VOLUME(100));
  m_left = m_x - m_w / 2;
  m_top = m_y - m_h / 2;
}

// The HUD box's colour by track (defined below)
extern u32 gTrackBoxColours[18];

// A draw area packet for a rectangle, in the buffer being drawn, through a
// struct: stores to a structure's fields can't reach a
// scalar global, so GCSE takes gPacketNext's later reads for the loaded value
// (as copies)
struct AreaPacket {
  u_long m_00, m_04, m_08; // no use as a field (only its place in the struct)
};
// The start lights drawn: the draw area, the six lights' images and their
// shades, a grey bar, the box's outline and the box in the player's colour,
// then drawing kept to the box. Matched in group D52 (22 aligned before): the
// outline's and the side's links with a scratch output, the grey bar's x + 1
// and y - 20 in locals, its stores in order, and the colour table declared with
// its size. gPacketNext through a one-field struct alias for the middle
// packets: GCC takes a plain scalar global for one the packets' stores can't
// reach and keeps it in a register, the original reloads it before each link.
// The two draw areas read the plain global for their links and steps: their
// stores (a struct's fields, or offsets off the pointer) can't reach it, and
// GCSE turns the reads into the copies of the packet pointer the original links
// and steps through. The images read as an array field (StartLights' m_img) for
// the base-first address.
struct PacketLink {
  u8 *m_next;
};
extern PacketLink gPacketNextLink asm("gPacketNext");
void StartLights::Draw() {
  if (m_step != STEP_DONE) {
    RECT rect;
    u_long *packet;

    gScreen->GetRect(&rect);
    // h first: the original loads it before w (group D46, 54 to 50 aligned)
    rect.h--;
    rect.w--;
    {
      // The first area's packet pointer a local of its own (group D46, 60 to 54
      // aligned): one function-wide p took $t2 in every section, the original's
      // is in $a2, loaded after the rectangle's fields
      u_long *areaPacket = (u_long *)gPacketNext;

      {
        int bufferY;

        ((AreaPacket *)areaPacket)->m_00 = 2 << GPU_TAG_LEN_SHIFT;
        bufferY = gDrawBuffer << 8;
        ((AreaPacket *)areaPacket)->m_04 =
            GPU_DRAW_AREA_TOP_LEFT << GPU_CODE_SHIFT |
            (((rect.y + bufferY) & GPU_AREA_COORD_MASK) << GPU_AREA_Y_SHIFT) |
            (rect.x & GPU_AREA_COORD_MASK);
        ((AreaPacket *)areaPacket)->m_08 =
            GPU_DRAW_AREA_BOTTOM_RIGHT << GPU_CODE_SHIFT |
            (((rect.y + rect.h + bufferY) & GPU_AREA_COORD_MASK)
             << GPU_AREA_Y_SHIFT) |
            ((rect.x + rect.w) & GPU_AREA_COORD_MASK);
      }
      // The global passed as is: a memory operand of the asm, which reload
      // copies into $t3 from the packet's $a2 (inheritance), as the original's
      // link copy; the step then gets its own copy, as the original's.
      // ADD_PRIM alone, not in a do { } while (0): its loop note makes gOt's
      // load a barrier, the copy and the table's add then tie in sched2 and the
      // copy (later) goes after the add, a nop in the load's slot. Without the
      // note the add outranks the copy, which fills the slot (group D37, 61 to
      // 60 aligned, 459 built: the last area still has its copy after the add,
      // see the notes).
      ADD_PRIM(gOt + 1, gPacketNext);
      gSpriteMode = Font::MODE_SEMI_TRANS | 1; // added
      gPacketNext += 12;
    }
    gSpriteLevel = m_level[3];
    m_img[m_kind[3]]->Draw(VrmTexture::ALIGN_CENTRE, m_x - 0x20, m_y - 1);
    gSpriteMode = Font::MODE_SEMI_TRANS | 1; // added
    gSpriteLevel = m_level[4];
    m_img[m_kind[4]]->Draw(VrmTexture::ALIGN_CENTRE, m_x, m_y - 1);
    gSpriteMode = Font::MODE_SEMI_TRANS | 1; // added
    gSpriteLevel = m_level[5];
    m_img[m_kind[5]]->Draw(VrmTexture::ALIGN_CENTRE, m_x + 0x20, m_y - 1);
    gSpriteMode = 0;
    gSpriteLevel = 0xFF - m_level[3];
    m_img[LAMP_OFF]->Draw(VrmTexture::ALIGN_CENTRE, m_x - 0x20, m_y - 1);
    gSpriteMode = 0;
    gSpriteLevel = 0xFF - m_level[4];
    m_img[LAMP_OFF]->Draw(VrmTexture::ALIGN_CENTRE, m_x, m_y - 1);
    gSpriteMode = 0;
    gSpriteLevel = 0xFF - m_level[5];
    m_img[LAMP_OFF]->Draw(VrmTexture::ALIGN_CENTRE, m_x + 0x20, m_y - 1);
    gSpriteMode = Font::MODE_SEMI_TRANS | 1; // added
    gSpriteLevel = m_level[0];
    m_img[m_kind[0]]->Draw(VrmTexture::ALIGN_CENTRE | VrmTexture::ALIGN_BOTTOM,
                           m_x - 0x20, m_y + 1);
    gSpriteMode = Font::MODE_SEMI_TRANS | 1; // added
    gSpriteLevel = m_level[1];
    m_img[m_kind[1]]->Draw(VrmTexture::ALIGN_CENTRE | VrmTexture::ALIGN_BOTTOM,
                           m_x, m_y + 1);
    gSpriteMode = Font::MODE_SEMI_TRANS | 1; // added
    gSpriteLevel = m_level[2];
    m_img[m_kind[2]]->Draw(VrmTexture::ALIGN_CENTRE | VrmTexture::ALIGN_BOTTOM,
                           m_x + 0x20, m_y + 1);
    gSpriteMode = 0;
    gSpriteLevel = 0xFF - m_level[0];
    m_img[LAMP_OFF]->Draw(VrmTexture::ALIGN_CENTRE | VrmTexture::ALIGN_BOTTOM,
                          m_x - 0x20, m_y + 1);
    gSpriteMode = 0;
    gSpriteLevel = 0xFF - m_level[1];
    m_img[LAMP_OFF]->Draw(VrmTexture::ALIGN_CENTRE | VrmTexture::ALIGN_BOTTOM,
                          m_x, m_y + 1);
    gSpriteMode = 0;
    gSpriteLevel = 0xFF - m_level[2];
    m_img[LAMP_OFF]->Draw(VrmTexture::ALIGN_CENTRE | VrmTexture::ALIGN_BOTTOM,
                          m_x + 0x20, m_y + 1);

    // A grey bar over the lights
    {
      int x = m_left;
      int width = m_w;
      int y = m_y;
      // The first point's x + 1 and y - 20 in locals (group D52): computed
      // first, then the mask and the shift, as the original's (written in the
      // expressions, sched2's tie put the mask before y - 20)
      int barLeft = x + 1;
      int barTop = y - 20;
      u_long topLeft, topRight, bottomLeft, bottomRight;

      topLeft = (barLeft & 0xFFFF) | (barTop << 16);
      topRight = ((x + width - 1) & 0xFFFF) | (barTop << 16);
      bottomLeft = (barLeft & 0xFFFF) | ((y - 16) << 16);
      bottomRight = ((x + width - 1) & 0xFFFF) | ((y - 16) << 16);
      // A block local (group D49): the original's $a3, loaded after the fields;
      // with the function's p the pointer was $t2 here and in every later
      // section
      u_long *barPacket = (u_long *)gPacketNextLink.m_next;

      barPacket[0] = 5 << GPU_TAG_LEN_SHIFT;
      barPacket[1] = (GPU_POLY_F4 << GPU_CODE_SHIFT) | RGB(0x40, 0x40, 0x40);
      barPacket[2] = topLeft;
      barPacket[3] = topRight;
      barPacket[4] = bottomLeft;
      barPacket[5] = bottomRight;
    }
    // ADD_PRIM, and the outline's step without a `do` (group D52, 10 to 4
    // aligned: the outline's constants before its pointer copy and step, as the
    // original's)
    ADD_PRIM(gOt + 1, gPacketNextLink.m_next);

    // The box's outline: three sides as a polyline, then the fourth
    {
      u_long *nextPacket;

      packet = (u_long *)gPacketNextLink.m_next;
      nextPacket = packet + 6;
      gPacketNextLink.m_next = (u8 *)nextPacket;
      packet[6] = 6 << GPU_TAG_LEN_SHIFT;
      nextPacket[6] = GPU_POLYLINE_END;
      nextPacket[1] = (GPU_LINE_F4 << GPU_CODE_SHIFT | RGB(0xFF, 0xFF, 0xFF));
      nextPacket[2] = (u16)m_left | (m_top << 16);
      nextPacket[3] = ((m_left + m_w) & 0xFFFF) | (m_top << 16);
      nextPacket[4] = ((m_left + m_w) & 0xFFFF) | ((m_top + m_h) << 16);
      nextPacket[5] = (u16)m_left | ((m_top + m_h) << 16);
    }
    // A statement expression, and the last area's link too, without the step's
    // `do` (group D49: the last area's copy in the gOt load's delay slot); with
    // the scratch output (D52)
    ADD_PRIM_X(gOt + 1, gPacketNextLink.m_next);
    {
      u_long *nextPacket;

      packet = (u_long *)gPacketNextLink.m_next;
      nextPacket = packet + 7;
      gPacketNextLink.m_next = (u8 *)nextPacket;
      packet[7] = 3 << GPU_TAG_LEN_SHIFT;
      nextPacket[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | RGB(0xFF, 0xFF, 0xFF));
      nextPacket[2] = (u16)m_left | ((m_top + m_h) << 16);
      nextPacket[3] = (u16)m_left | (m_top << 16);
    }
    ADD_PRIM(gOt + 1, gPacketNextLink.m_next);

    // The box, in the player's colour
    {
      // Its pointer a local of its own as well (group D46, 50 to 42 aligned)
      u_long *boxPacket = (u_long *)gPacketNextLink.m_next;

      boxPacket[4] = 5 << GPU_TAG_LEN_SHIFT;
      boxPacket += 4;
      gPacketNextLink.m_next = (u8 *)boxPacket;
      boxPacket[1] = gTrackBoxColours[((GameState *)gGameStatePtr)->m_track] |
                     GPU_POLY_F4 << GPU_CODE_SHIFT;
      boxPacket[2] = (u16)m_left | (m_top << 16);
      boxPacket[3] = ((m_left + m_w) & 0xFFFF) | (m_top << 16);
      boxPacket[4] = (u16)m_left | ((m_top + m_h) << 16);
      boxPacket[5] = ((m_left + m_w) & 0xFFFF) | ((m_top + m_h) << 16);
      ADD_PRIM_X(gOt + 1,
                 gPacketNextLink.m_next); // with the scratch output (D52)
    }

    // Drawing kept to the box
    {
      u_long *nextPacket;

      packet = (u_long *)gPacketNextLink.m_next;
      nextPacket = packet + 6;
      packet[6] = 2 << GPU_TAG_LEN_SHIFT;
      gPacketNext = (u8 *)nextPacket;
      {
        int bufferY = gDrawBuffer << 8;

        nextPacket[1] =
            GPU_DRAW_AREA_TOP_LEFT << GPU_CODE_SHIFT |
            (((m_top + bufferY) & GPU_AREA_COORD_MASK) << GPU_AREA_Y_SHIFT) |
            (m_left & GPU_AREA_COORD_MASK);
        nextPacket[2] = GPU_DRAW_AREA_BOTTOM_RIGHT << GPU_CODE_SHIFT |
                        (((m_top + m_h + bufferY) & GPU_AREA_COORD_MASK)
                         << GPU_AREA_Y_SHIFT) |
                        ((m_left + m_w) & GPU_AREA_COORD_MASK);
      }
      ADD_PRIM(gOt + 1, gPacketNext);
      gPacketNext += 12;
    }
  }
}

/* The start lights' tables, after the map's. */
short gStartLightSteps[START_LIGHTS_STEP_COUNT] = {
    SECONDS(0.25), SECONDS(1), SECONDS(0.15), SECONDS(1),
    SECONDS(0.15), SECONDS(1), SECONDS(0.15), SECONDS(1),
    SECONDS(0.15), SECONDS(1), SECONDS(0.25), SECONDS(0.25)};
// The HUD box's colour by track (a POLY_F4's code word)
// clang-format off
u32 gTrackBoxColours[18] = {
    0, RGB(0x69, 0x9D, 0xD1), 0, 0,
    RGB(0, 0x80, 0xFF), RGB(0x7A, 0xAF, 0xFC), RGB(0xA0, 0xA8, 0xB0), RGB(0x8B, 0xAD, 0xC4),
    RGB(0x33, 0x82, 0xCA), RGB(0x4D, 0x84, 0xBE), RGB(0x4D, 0x84, 0xBE), 0,
    0, RGB(0x5D, 0x97, 0xC8), RGB(0xA2, 0xC5, 0xF3), RGB(0xA1, 0xA1, 0xB1),
    RGB(0x48, 0x80, 0xB8), RGB(0x4D, 0x84, 0xBE),
};
// clang-format on
