#include "langimg/loading.h"
#include "common.h"
#include "input.h"
#include "langimg/archive.h"
#include "langimg/cdaudio.h"
#include "langimg/display.h"
#include "langimg/gamestate.h"
#include "langimg/module.h"
#include "langimg/picture.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "langimg/vrm.h"
#include <libetc.h>
#include <libgpu.h>
#include <libgte.h>
#include <stdlib.h>

/* The loading screen's file (loading.h): the spinner, a picture shown full
 * screen, Game::Init and the VRAM bank's table (docs/source_files.md;
 * docs/matching/issue-73-langimg-chunk72.md) */

// A Gouraud-shaded triangle (POLY_G3) as words
struct PolyG3Words {
  u32 m_tag;
  u32 m_colour0;
  u32 m_xy0;
  u32 m_colour1;
  u32 m_xy1;
  u32 m_colour2;
  u32 m_xy2;
};
/* A guest: GameState's, the head of the loading screen's object. It can't
 * join gamestate.cpp, the object before: GCC ends that one's code with its
 * static initializer, after which nothing of the file can come. */
void GameState::ClearRaceFlags(u32 *flags) { *flags = 0; }

/* The loading spinner: LOADING_SPINNER_SEGMENTS triangles out from
 * (LOADING_SPINNER_X, LOADING_SPINNER_Y), yellow in the middle and red at the
 * ends, their length swinging between 11 and 16. */
void Loading::DrawSpinner(void) {
  PolyG3Words triangle;
  PolyG3Words *packet = &triangle;
  int angle, radius;

  // the tag: the packet's length in words, after it
  triangle.m_tag = (sizeof(triangle) / sizeof(u32) - 1) << 24;
  packet->m_colour0 = GPU_POLY_G3 << GPU_CODE_SHIFT | RGB(0x7F, 0x7F, 0);
  packet->m_colour1 = RGB(0x7F, 0, 0);
  packet->m_colour2 = RGB(0x7F, 0, 0);
  packet->m_xy0 = LOADING_SPINNER_Y << 16 | LOADING_SPINNER_X;
  radius = LOADING_SPINNER_RADIUS - s_spinnerSize;
  for (angle = 0; angle < DEGREES(360);) {
    int nextAngle;

    packet->m_xy1 =
        (u16)(radius * rcossin_tbl[angle & (DEGREES(360) - 1)][0] / FIXED(1) +
              LOADING_SPINNER_X) |
        ((radius * rcossin_tbl[angle & (DEGREES(360) - 1)][1] / FIXED(1) +
          LOADING_SPINNER_Y)
         << 16);
    nextAngle = angle + DEGREES(360) / LOADING_SPINNER_SEGMENTS;
    packet->m_xy2 =
        (u16)(radius * rcossin_tbl[nextAngle & (DEGREES(360) - 1)][0] /
                  FIXED(1) +
              LOADING_SPINNER_X) |
        ((radius * rcossin_tbl[nextAngle & (DEGREES(360) - 1)][1] / FIXED(1) +
          LOADING_SPINNER_Y)
         << 16);
    DrawPrim(packet);
    angle = nextAngle;
  }
  s_spinnerSize += s_spinnerStep;
  if (s_spinnerStep > 0) {
    if (s_spinnerSize >= LOADING_SPINNER_SWING) {
      s_spinnerStep = -1;
    }
  } else if (s_spinnerSize <= 0) {
    s_spinnerStep = 1;
  }
}

/* A picture shown full screen: the named one, or the default one. */
void Loading::ShowPicture(int unused, const char *name) {
  WorkBuf decoder;
  RECT vram;
  void *work;

  DrawSync(0);
  VSync(0);
  work = malloc(LOADING_PICTURE_WORK_SIZE);
  if (work) {
    u8 *img;

    if (name) {
      img = (u8 *)Archive::LoadFile(name, 0, 0);
    } else {
      img = 0;
    }
    if (!img) {
      img = (u8 *)Archive::LoadFile(s_defaultPicture, 0, 0);
    }
    // both display buffers, one above the other
    vram.w = 512;
    vram.h = 512;
    vram.x = 0;
    vram.y = 0;
    ClearImage(&vram, 0, 0, 0);
    DrawSync(0);
    SetDispMask(0);
    decoder.Set(work, LOADING_PICTURE_WORK_SIZE);
    // into each display buffer (y 0 and 256)
    decoder.DecodePicture((BsPicture *)(img + 4), 1, 0, 0, 0);
    DrawSync(0);
    decoder.DecodePicture((BsPicture *)(img + 4), 1, 0, 0x100, 0);
    DrawSync(0);
    SetDispMask(1);
    if (img) {
      free(img);
    }
    CdAudio::SetWaitCallback((void (*)(int))DrawSpinner);
    if (work) {
      free(work);
    }
  }
}

/* The game started: its state, the GTE, the sound, the loading spinner, the
 * display and its primitives' layout. */
// The state's address is one `la` (small data to cc1 at -G5956), which can't
// go into GameState::Reset's delay slot: the 1 kept in $s0 goes there.
int Game::Init(void) {
  DisplayHolder *holder;
  int on = 1;

  InitHook();
  gGameState.Reset();
  ResetCallback();
  InitGeom();
  Input::Init(0, 2);
  // bit 2 is set too: nothing reads it
  Input::SetModes(INPUT_MODE_DIGITAL | INPUT_MODE_ANALOG | 2);
  InputRumble::SetModes(INPUT_RUMBLE_ACTUATORS);
  Cd::Start(0);
  CdAudio::SetWaitCallback((void (*)(int))Loading::DrawSpinner);
  s_initDone = on;
  gMr3ModuleRunner.Tick(1);
  holder =
      new DisplayHolder(-1, -1, 0x200, 0x100, DISPLAY_BASE_KIND_PLAYSTATION);
  gDisplayTable.Add(holder);
  // 14 screens before 2 rows of 8, 4 screens made, the display's size; then
  // each screen's ordering table (Screen::AllocOt's two values), the first 14
  // and then the rows' columns'
  holder->m_display->MakeScreens(
      0xE, 2, 8, 4, holder->m_display->m_width, holder->m_display->m_height, on,
      ScreenList::MAKE_OT | ScreenList::MAKE_OT_SECOND, 2, 0, 2, 0, 7, on, 2,
      on, 2, on, 2, on, 2, on, 2, on, 2, on, 7, on, 2, 0, 2, 0, 2, 0, 2, 0, 2,
      0, 2, 0, 2, 0, 7, on, 2, 0, 2, 0, 2, 0, 0x800, 0xC0);
  gDisplay = holder->m_display;
  SetGeomScreen(0x100);
  Archive::OpenMain();
  return 1;
}

void Game::StartHook(void) {}

/* A guest: the VRAM bank's table filled (Vrm's other methods are vrm.cpp's,
 * another object), at this object's end with the table, Vrm::s_table, in
 * its .sbss, where the original has them. */
void Vrm::FillTable(void) {
  int i = 0;
  void **out = s_table;
  int *ids = s_tableHashes;

  for (; i < VRM_TABLE_HASHES; i++) {
    VrmChunk *chunk = Vrm::FindChunk(*ids);
    char *descriptor = 0;

    if (chunk) {
      descriptor = gVrmData + chunk->m_offset;
    }
    *out++ = descriptor;
    ids++;
  }
}

/* The loading screen's .data (0x800C9F14): the spinner's state, the default
 * picture, then two words chunk_72b and chunk_72c read too */
int Loading::s_spinnerSize = 0;
int Loading::s_spinnerStep = 1;
char Loading::s_defaultPicture[] = "data\\Final\\fl256.bs";
int *Vrm::s_tableHashes = 0;
int Loading::s_startPhase = 1;

/* This file's .sbss (0x800CC030; docs/data_map.md, ".bss"): the VRAM bank's
 * chunks by id (Vrm::FillTable fills the first VRM_TABLE_HASHES), 0x490 bytes,
 * all that's left before the libraries'. */
/* Before it on 8 (the word at 0x800CBF24 is the alignment of this file's .sbss,
 * as at chunk_07c's start): 0x108 bytes nothing reads (docs/data_map.md,
 * ".bss") */
int Loading::s_unreadWords[66];
void *Vrm::s_table[VRM_TABLE_SIZE];
