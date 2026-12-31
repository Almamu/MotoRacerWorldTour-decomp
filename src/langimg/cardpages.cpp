#include "common.h"
#include "input.h"
#include "langimg/archive.h"
#include "langimg/camera.h"
#include "langimg/cobjet.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/gamestate.h"
#include "langimg/hud.h"
#include "langimg/loading.h"
#include "langimg/memcard.h"
#include "langimg/menu.h"
#include "langimg/menupages.h"
#include "langimg/module.h"
#include "langimg/picture.h"
#include "langimg/scene.h"
#include "langimg/sdf.h"
#include "langimg/sfx.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/ui.h"
#include "langimg/units.h"
#include "match.h"
#include <libgpu.h>
#include <libgte.h>
#include <stdio.h>
#include <string.h>

/* The memory card's pages and their task, after the static initializer that
 * ends the menus' file (chunk_69): the old chunk_70's tail
 * (docs/matching/issue-71-langimg-chunk70.md), then the old chunk_71's head, to
 * RecordTable::ClearRacers. One file with chunk_71 (docs/source_files.md): each
 * card page's step is followed by its handlers, and the save page's run across
 * the old 8 KB cut (CardTask::SaveUpdate, then CardTask::SaveOpen). The old
 * chunk_71's functions are the file's end, to Database::Load: one object, built
 * with the game's flags. */

extern char gCardLoadFileName[];
extern int gCardStartupDone;
extern char gMotosPagePrefix[];
extern char gMceSaveErrorMessage[], gMceFormatErrMessage[], gMceOpenMessage[],
    gMceCreateMessage[], gMceCloseMessage[], gMceFailureMessage[];
extern char gCardWFormatFFormat[], gCardSaveMessage[], gMceNotFormatedMessage[],
    gMceNoCardFormat[], gCardWFormatFormat[], gMceCardWsFormat[];

void CardTask::StartupText(int text) {
  m_startupMessage->m_model = m_texts[text].m_text;
}

void CardTask::StartupBegin() {
  Card::Init();
  Card::SetGameOnly(1);
  Reset();
  StartupText(0);
  m_running = 1;
}

void CardTask::StartupEnd() {
  Card::Quit();
  Free();
}

/* The demo's playback, each frame. */
int CardTask::StartupUpdate() {
  if (m_running) {
    m_result = Card::Update(0, &m_progress);
    switch (m_state) {
    case STATE_IDLE:
      break;
    case STATE_CHECK:
      if (++m_timer > 800) {
        m_done = 0;
        m_running = 0;
        Reset();
      }
      if (Card::State(0) == CardSlot::STATE_IDLE && !m_failed) {
        Card::RequestLoad(0, m_name, m_buffer, m_size);
        Reset();
        m_state = STATE_LOADING;
        StartupText(5);
        HideBox();
      }
      break;
    case STATE_LOADING:
      m_timer++;
      ShowBox();
      if (m_timer > 800) {
        m_done = 0;
        m_running = 0;
      }
      if (Card::State(0) == CardSlot::STATE_IDLE &&
          m_result == CardSlot::RESULT_DONE) {
        m_done = 1;
        m_running = 0;
      }
      break;
    }
    switch (m_result) {
    case CardSlot::RESULT_NO_CARD:
    case CardSlot::RESULT_ERROR:
    case CardSlot::RESULT_NOT_OPENED:
    case CardSlot::RESULT_NOT_CLOSED:
    case CardSlot::RESULT_NO_FILES:
    case CardSlot::RESULT_UNFORMATTED:
    case CardSlot::RESULT_BAD_SUM:
      m_done = 0;
      m_running = 0;
      m_failed = 1;
      break;
    }
  }
  return 0;
}

/* The memory card load task, each frame: its state (m_00) stepped by the
 * card's last result (m_08). */
void CardTask::LoadUpdate() {
  m_result = Card::Update(0, &m_progress);
  switch (m_state) {
  case STATE_IDLE:
    break;
  case STATE_CHECK:
    if (Card::State(0) == CardSlot::STATE_IDLE) {
      if (m_result != CardSlot::RESULT_BUSY &&
          m_result != CardSlot::RESULT_DONE &&
          m_result != CardSlot::RESULT_DIR_READ) {
        m_state = STATE_IDLE;
      } else {
        Message(9);
        ShowButtons();
        m_state = STATE_ASK_LOAD;
      }
    }
    break;
  case STATE_ASK_LOAD:
    if (*m_answer == ANSWER_YES) {
      Message(5);
      Card::RequestLoad(0, m_name, m_buffer, m_size);
      m_state = STATE_LOADING;
      HideButtons();
      m_scene->m_flags |= Scene::FLAG_NO_BACK;
    } else if (*m_answer == ANSWER_NO) {
      m_state = STATE_IDLE;
      HideButtons();
      m_scene->Back(1);
    }
    break;
  case STATE_LOADING:
    if (Card::State(0) == CardSlot::STATE_IDLE &&
        m_result == CardSlot::RESULT_DONE) {
      m_state = STATE_LOADED;
      m_timer = 0;
    }
    break;
  case STATE_LOADED:
    if (m_timer < 100) {
      m_timer++;
      HideButtons();
      Message(6);
    } else {
      m_scene->Back(1);
      m_done = 1;
      m_scene->m_flags &= ~Scene::FLAG_NO_BACK;
    }
    break;
  case STATE_LOAD_FAILED:
    HideButtons();
    Message(7);
    m_state = STATE_IDLE;
    m_scene->m_flags &= ~Scene::FLAG_NO_BACK;
    break;
  }
  switch (m_result) {
  case CardSlot::RESULT_ERROR:
  case CardSlot::RESULT_NOT_OPENED:
  case CardSlot::RESULT_NOT_CLOSED:
  case CardSlot::RESULT_BAD_SUM:
    if (m_state == STATE_LOADING) {
      if (m_retries >= CARD_TASK_MAX_RETRIES) {
        m_state = STATE_LOAD_FAILED;
        Card::Cancel(0);
        m_timer++;
        HideButtons();
        Message(7);
        m_scene->m_flags &= ~Scene::FLAG_NO_BACK;
      } else {
        Card::RequestLoad(0, m_name, m_buffer, m_size);
        m_retries++;
      }
    } else {
      HideButtons();
      Message(2);
      m_state = STATE_IDLE;
      m_scene->m_flags &= ~Scene::FLAG_NO_BACK;
    }
    break;
  case CardSlot::RESULT_NO_FILES:
    HideButtons();
    Message(3);
    m_state = STATE_IDLE;
    m_scene->m_flags &= ~Scene::FLAG_NO_BACK;
    break;
  case CardSlot::RESULT_UNFORMATTED:
    HideButtons();
    Message(4);
    m_state = STATE_UNFORMATTED;
    m_scene->m_flags &= ~Scene::FLAG_NO_BACK;
    break;
  case CardSlot::RESULT_NO_CARD:
    if (m_state == STATE_LOADING) {
      if (m_timer < 100) {
        m_timer++;
        HideButtons();
        Message(8);
      } else {
        m_scene->Back(1);
      }
    } else {
      Card::Cancel(0);
      m_state = STATE_NO_CARD;
      HideButtons();
      Message(1);
      m_scene->m_flags &= ~Scene::FLAG_NO_BACK;
    }
    break;
  case CardSlot::RESULT_NEW_CARD:
    if (m_state != STATE_UNFORMATTED) {
      Reset();
    }
    break;
  }
}

void CardTask::LoadOpen(Scene *scene, int) {
  CardTask *task = (CardTask *)scene->m_page->m_data;

  Card::Init();
  Card::SetGameOnly(1);
  task->Init(gCardLoadFileName, 0, gGameStatePtr, GAME_STATE_SAVE_SIZE);
  task->Reset();
}

void CardTask::LoadClose(Scene *scene, int) {
  ScenePage *page;
  CardTask *task;
  GameSettings *settings;
  Display *display;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  task = (CardTask *)page->m_data;
  scene->m_flags &= ~Scene::FLAG_NO_BACK;
  settings = (GameSettings *)scene->m_shared;
  if (task->m_done) {
    memcpy(gGameStatePtr, task->Data(), GAME_STATE_SAVE_SIZE);
    scene->SetState((int *)&task->Data()->m_settings, sizeof(GameSettings),
                    (u32)-1, 1, 1);
    scene->m_light = 0x84;
    display = gDisplay;
    display->m_x = task->Data()->m_settings.m_screenX;
    display->m_y = task->Data()->m_settings.m_screenY;
    display->ApplySettings();
    settings->m_sound.Apply();
  }
  settings->m_pageButton[2] = 3; // nBPOptions
  task->Free();
  Card::Quit();
}

void CardTask::LoadHandle(Scene *scene) {
  if (scene->m_page->m_data) {
    ((CardTask *)scene->m_page->m_data)->LoadUpdate();
  }
}

void CardTask::LoadDraw(Scene *scene) {
  if (scene->m_page->m_data) {
    ((CardTask *)scene->m_page->m_data)->DrawGauge();
  }
}

void CardTask::LectureHandle(Scene *scene) {
  CardTask *task = (CardTask *)scene->m_page->m_data;

  if (task && scene->m_page != task->m_after) {
    task->StartupUpdate();
    if (!task->m_running && !gCardStartupDone) {
      scene->SetPage(task->m_after, 0);
      gCardStartupDone = 1;
    }
  }
}

void *CardTask::Init(char *name, char *title, void *data, int size) {
  void *copied;

  m_name = name;
  m_buffer = new u8[CARD_TASK_FILE_SIZE];
  memset(m_buffer, 0, CARD_TASK_FILE_SIZE);
  copied = memcpy(m_buffer + CARD_TASK_HEADER_SIZE, data,
                  size + CARD_TASK_HEADER_SIZE);
  m_title = title;
  m_size = CARD_TASK_FILE_SIZE;
  return copied;
}

GameState *CardTask::Data() {
  return (GameState *)(m_buffer + CARD_TASK_HEADER_SIZE);
}

void CardTask::Free() {
  if (m_buffer) {
    delete[] m_buffer;
    m_buffer = 0;
  }
}

void CardTask::Reset() {
  m_retries = 0;
  m_result = CardSlot::RESULT_BUSY;
  m_progress = 0;
  m_timer = 0;
  m_done = 0;
  m_failed = 0;
  *m_answer = ANSWER_NONE;
  m_state = STATE_CHECK;
  Card::RequestCheck(0);
  HideButtons();
  ClearWidget();
  ShowBox();
  m_message->m_model = m_texts[0].m_text;
}

void CardTask::ClearWidget() {
  *m_widgetState &= ~(WIDGET_STATE_BITS << 16);
  m_scene->SetButtonImage();
}

void CardTask::ShowButtons() {
  m_buttons[0]->m_object->m_flags |= Cobjet::FLAG_SHOWN;
  m_buttons[1]->m_object->m_flags |= Cobjet::FLAG_SHOWN;
  *(int *)m_buttons[0] = (*(int *)m_buttons[0] & ~(WIDGET_STATE_BITS << 16)) |
                         WIDGET_STATE_PRESSABLE << 16;
  *(int *)m_buttons[1] = (*(int *)m_buttons[1] & ~(WIDGET_STATE_BITS << 16)) |
                         WIDGET_STATE_PRESSABLE << 16;
  m_scene->SetButtonImage();
  *m_answer = 0;
}

void CardTask::HideButtons() {
  m_buttons[0]->m_object->m_flags &= ~Cobjet::FLAG_SHOWN;
  m_buttons[1]->m_object->m_flags &= ~Cobjet::FLAG_SHOWN;
  *(int *)m_buttons[0] &= ~(WIDGET_STATE_BITS << 16);
  *(int *)m_buttons[1] &= ~(WIDGET_STATE_BITS << 16);
  m_scene->SetButtonImage();
}

void CardTask::HideBox() { m_box->m_flags &= ~Cobjet::FLAG_SHOWN; }

void CardTask::ShowBox() { m_box->m_flags |= Cobjet::FLAG_SHOWN; }

void CardTask::Message(int message) {
  ShowBox();
  m_message->m_model = m_texts[message].m_text;
}

void CardTask::DrawGauge() {
  DrawGaugeAt(0x29, 0xBE, m_progress * CARD_TASK_GAUGE_WIDTH / 1000);
}

// Each draw mode is set just past its primitive through drawMode, a copy of the
// reloaded packet pointer stepped in place, and the next packet's pointer is
// stepped from a copy next of drawMode (addu $a1, $v1, $zero; addiu $v1, $a1,
// 8): StandPage::CurveDraw's pattern, drawMode pinned to $v1, next a plain
// local behind OPAQUE (so it isn't folded into drawMode), the step behind
// OPAQUE (see "A copy and a step from it" in the techniques); the second step
// goes into bar ($a0), the bar's pointer, and each arm's draw mode is copied
// into barMode ($v0) for the step at the join (as chunk_57's MapMarker::Draw).
// The next tag is stored through a plain pointer
// (*tag) so the line's link reads gPacketNext again; the last draw mode reads
// it through a volatile lvalue (the original loads it again right after the
// store), and the DELAY_SLOT_BARRIER keeps its constant after that store; its
// link and the last step without a do-while put the epilogue's
// restores before the step, as the original's. Nothing may be pinned to $a1:
// the call's 0 argument into $a1 must stay raised in sched1.
/* A gauge: its frame, a tick, and its fill, fill pixels of
 * CARD_TASK_GAUGE_WIDTH. */
void CardTask::DrawGaugeAt(int x, int y, int fill) {
  Display *display = gDisplay;
  u_long *lastMode;

  {
    // The method pinned to $v0: bar and barMode set $a0 and $v0 more than once,
    // so neither the this adjustment into $a0 nor the method's load is raised
    // in sched1, and the load (priority 3) goes above the adjustment (4). The
    // display is then live over the load and takes $t0. (Written by hand:
    // display->SelectScreen(0) gives other registers.)
    register void (*selectScreen)(void *, int) asm("$2") =
        (void (*)(void *, int))DISPLAY_VT(display)[14].m_func;

    selectScreen((char *)display + DISPLAY_VT(display)[14].m_delta, 0);
  }
  {
    // The first packet in a block-local pointer: local alloc gives it $a0
    // before x's low half (lastMode, which lives on to the tail, was a global
    // left with $a1).
    u_long *frame = (u_long *)gPacketNext;

    frame[0] = 6 << GPU_TAG_LEN_SHIFT;
    frame[6] = GPU_POLYLINE_END;
    frame[1] =
        ((GPU_LINE_F4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | RGB(0, 128, 128));
    frame[2] = XY(x, y - 7);
    frame[3] = XY(x + CARD_TASK_GAUGE_WIDTH, y - 7);
    frame[4] = XY(x + CARD_TASK_GAUGE_WIDTH, y + 5);
    frame[5] = XY(x, y + 5);
  }
  ADD_PRIM(gOt + 1, gPacketNext);
  // The do-while's loop note makes the insn after it a barrier in both
  // schedulers. On this empty asm rather than on drawMode's load, 0xE1000220's
  // lui/ori can go above drawMode's copy; it clobbers $v1 (drawMode's, set
  // next), so the link's temporaries still skip $v1 as with drawMode's load
  // there.
  CLOBBER_REG("$3");
  {
    register u_long *drawMode asm("$3");
    u_long *next;
    u_long lineMode; // the line's mode word

    drawMode = (u_long *)gPacketNext;
    drawMode[7] = 1 << GPU_TAG_LEN_SHIFT;
    drawMode += 7;
    drawMode[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER |
                   1 << GPU_DRAW_RATE_SHIFT);
    {
      u_long *ot = gOt + 1;

      gPacketNext = (u8 *)drawMode;
      ADD_PRIM(ot, gPacketNext);
    }
    // The original has lui lineMode, next's copy, ori lineMode. lineMode's
    // halves split by an OPAQUE give the ori a luid of its own between next's
    // copy and the step; next set twice (two OPAQUEs) isn't raised in sched1,
    // so it stays in source order. lineMode's life starts next to the link and
    // next's two insns later, so the link's temporaries skip $a0/$a1 for the
    // original's $a3/$a2; lineMode's three OPAQUEs give it the higher priority,
    // so it takes $a0 before next.
    lineMode = ((GPU_LINE_F2 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT);
    OPAQUE(lineMode);
    next = drawMode;
    OPAQUE(next);
    OPAQUE(next);
    OPAQUE(lineMode);
    OPAQUE(lineMode);
    lineMode |= 0x8000;
    drawMode = next + 2;
    OPAQUE(drawMode);
    gPacketNext = (u8 *)drawMode;
    {
      u_long *tag = next + 2;

      *tag = 3 << GPU_TAG_LEN_SHIFT;
    }
    drawMode[1] = lineMode;
    drawMode[2] = XY(x, y - 7);
    drawMode[3] = XY(x, y + 5);
    ADD_PRIM(gOt + 1, gPacketNext);
  }
  {
    u_long *drawMode;
    u_long *next;
    register u_long *bar asm("$4");
    register u_long *barMode asm("$2");

    drawMode = (u_long *)gPacketNext;
    drawMode[4] = 1 << GPU_TAG_LEN_SHIFT;
    drawMode += 4;
    drawMode[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER |
                   1 << GPU_DRAW_RATE_SHIFT);
    {
      u_long *ot = gOt + 1;

      gPacketNext = (u8 *)drawMode;
      ADD_PRIM(ot, gPacketNext);
    }
    next = drawMode;
    OPAQUE(next);
    bar = next + 2;
    OPAQUE(bar);
    gPacketNext = (u8 *)bar;
    if (fill < CARD_TASK_GAUGE_WIDTH) {
      {
        u_long *tag = next + 2;

        *tag = 5 << GPU_TAG_LEN_SHIFT;
      }
      bar[1] = (GPU_POLY_F4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | RGB(64, 0, 0);
      bar[2] = XY(x, y - 7);
      bar[3] = XY(x + fill, y - 7);
      bar[4] = XY(x, y + 5);
      bar[5] = XY(x + fill, y + 5);
      ADD_PRIM(gOt + 1, gPacketNext);
      bar = (u_long *)gPacketNext;
      bar[6] = 1 << GPU_TAG_LEN_SHIFT;
      bar += 6;
      bar[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER |
                1 << GPU_DRAW_RATE_SHIFT);
      {
        u_long *ot = gOt + 1;

        gPacketNext = (u8 *)bar;
        ADD_PRIM(ot, gPacketNext);
      }
      barMode = bar;
    } else {
      {
        u_long *tag = next + 2;

        *tag = 5 << GPU_TAG_LEN_SHIFT;
      }
      bar[1] = (GPU_POLY_F4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT |
               RGB(0, 32, 0); // full
      bar[2] = XY(x, y - 7);
      bar[3] = XY(x + fill, y - 7);
      bar[4] = XY(x, y + 5);
      bar[5] = XY(x + fill, y + 5);
      ADD_PRIM(gOt + 1, gPacketNext);
      bar = (u_long *)gPacketNext;
      bar[6] = 1 << GPU_TAG_LEN_SHIFT;
      bar += 6;
      bar[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER |
                1 << GPU_DRAW_RATE_SHIFT);
      {
        u_long *ot = gOt + 1;

        gPacketNext = (u8 *)bar;
        ADD_PRIM(ot, gPacketNext);
      }
      barMode = bar;
    }
    gPacketNext = (u8 *)(barMode + 2);
  }
  DELAY_SLOT_BARRIER();
  lastMode = *(u_long *volatile *)&gPacketNext;
  lastMode[0] = 1 << GPU_TAG_LEN_SHIFT;
  lastMode[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER |
                 1 << GPU_DRAW_RATE_SHIFT);
  {
    int z = 1;
    int length = gOtBuffer->m_len;

    if (z >= length) {
      z = length - 1;
    }
    ADD_PRIM(gOt + z, gPacketNext);
  }
  gPacketNext += 8;
}

void MotosPage::Draw(Scene *) {}

/* The selected entry's four digits shown; returns its index. */
int MotosPage::Update(Scene *scene, ScenePage *page) {
  GameSettings *settings;
  MenuVars *menuVars;
  MotosPage *motos;
  int track;
  int category;
  int bike;
  SceneList **digits;

  if (strnicmp(page->m_name, gMotosPagePrefix, 5)) {
    return -1;
  }
  settings = (GameSettings *)scene->m_shared;
  menuVars = (MenuVars *)(scene->m_varBuf + 8);
  motos = (MotosPage *)page->m_data;
  track = settings->m_curTrack[settings->m_twoPlayers];
  category = ((int *)motos->m_classes->m_data)[track];
  bike = motos->m_list->Selected();
  menuVars->m_nMotos = bike;
  menuVars->m_nMotosType = ((int *)motos->m_types->m_data)[track];
  digits = motos->m_digits;
  digits += menuVars->m_nMotosType *
            (settings->m_category[settings->m_twoPlayers][category] + 1);
  motos->m_digitTexts[0]->m_letters[0] =
      ((u8 *)(*digits)->m_data)[bike * 4] + '0';
  motos->m_digitTexts[0]->m_letters[1] = 0;
  motos->m_digitTexts[1]->m_letters[0] =
      ((u8 *)(*digits)->m_data)[bike * 4 + 0x20] + '0';
  motos->m_digitTexts[1]->m_letters[1] = 0;
  motos->m_digitTexts[2]->m_letters[0] =
      ((u8 *)(*digits)->m_data)[bike * 4 + 0x40] + '0';
  motos->m_digitTexts[2]->m_letters[1] = 0;
  motos->m_digitTexts[3]->m_letters[0] =
      ((u8 *)(*digits)->m_data)[bike * 4 + 0x60] + '0';
  motos->m_digitTexts[3]->m_letters[1] = 0;
  return category + settings->m_category[settings->m_twoPlayers][category] * 2;
}

void MotosPage::Handle(Scene *scene) { Update(scene, scene->m_page); }

// A workaround (docs/decomp.md, "Loop-note workarounds"): the two do { } while
// (0) weigh their values as in a loop (GCC 2's reference counts; tools/sweep.py
// finds): the image's read puts the page in $s0 and the result in $s1, the
// second y's read gives d and its field $a2 and $a3 (as plain statements, in
// any order, 2 off or more). In the loop, one cell pointer for both rows (a,
// set again for the second) gives the original's $v1 for both and the index
// $a0; through p->m_34[i]->m_38 directly they took $a2/$a1/$a0.
void MotosPage::Open(Scene *scene, int) {
  GameSettings *settings = (GameSettings *)scene->m_shared;
  MenuVars *menuVars = (MenuVars *)(scene->m_varBuf + 8);
  ScenePage *page = scene->m_page;
  MotosPage *motos = (MotosPage *)page->m_data;
  int bike = settings->m_bike[0];
  int entry;
  int i;
  CobjetText *title;
  u16 titleModel;
  RECT rect;
  MotosPicture *pic;
  MotosImage *img;
  RECT *rectPtr;

  if (settings->m_twoPlayers == 1) {
    if (menuVars->m_goMotos2Mode == settings->m_twoPlayers) {
      title = motos->m_title;
      titleModel = motos->m_titleModels[0];
    } else {
      title = motos->m_title;
      titleModel = motos->m_titleModels[1];
      do {
        bike = settings->m_bike[1];
      } while (0);
    }
  } else {
    title = motos->m_title;
    titleModel = motos->m_titleModels[2];
  }
  title->m_model = titleModel;
  entry = Update(scene, page);
  if (entry < 0) {
    return;
  }
  motos->m_list->SetSelected(bike);
  pic = motos->m_picture;
  do {
    img = pic->m_image;
  } while (0);
  rectPtr = &rect;
  rectPtr->x = 0;
  rectPtr->y = bike << 9;
  rectPtr->w = 0;
  *img->m_rect = rect;
  rect.y--;
  pic->m_rect = rect;
  for (i = 0; i < 8; i++) {
    Cobjet *object = motos->m_names[i];

    *object->m_lods = motos->m_nameTexts[entry].m_text;
    object = motos->m_values[i];
    *object->m_lods = motos->m_valueTexts[entry * 8 + i].m_text;
  }
}

void MotosPage::Close(Scene *scene, int forward) {
  MenuVars *menuVars = (MenuVars *)(scene->m_varSaved + 8);

  if (!forward) {
    menuVars->m_goMotos2Mode = 1;
  }
}

/* The memory card task, each frame: its state (m_00) stepped by the card's
 * last result (m_08). */
void CardTask::SaveUpdate() {
  m_result = Card::Update(0, &m_progress);
  switch (m_state) {
  case STATE_IDLE:
    break;
  case STATE_CHECK:
    if (Card::State(0) == CardSlot::STATE_IDLE) {
      if (m_result == CardSlot::RESULT_NO_FILES) {
        if (Card::FreeSpace(0) >= 0x2000) {
          Message(17);
          ShowButtons();
          m_state = STATE_ASK_SAVE;
        } else {
          Message(15);
          m_state = STATE_IDLE;
        }
      } else {
        Message(6);
        ShowButtons();
        m_state = STATE_ASK_OVERWRITE;
      }
    }
    break;
  case STATE_ASK_FORMAT:
    if (*m_answer == ANSWER_YES) {
      Message(7);
      m_state = STATE_FORMAT_SHOW;
      HideButtons();
      m_scene->m_flags |= Scene::FLAG_NO_BACK;
    } else if (*m_answer == ANSWER_NO) {
      m_state = STATE_IDLE;
      HideButtons();
      m_scene->Back(1);
    }
    break;
  case STATE_ASK_OVERWRITE:
    if (*m_answer == ANSWER_YES) {
      Card::Erase(0, m_name);
    }
  case STATE_ASK_SAVE:
    if (*m_answer == ANSWER_YES) {
      Message(11);
      Card::RequestSave(0, m_name, m_title, m_buffer, m_size);
      m_state = STATE_SAVING;
      HideButtons();
      m_scene->m_flags |= Scene::FLAG_NO_BACK;
    } else if (*m_answer == ANSWER_NO) {
      m_state = STATE_IDLE;
      HideButtons();
      m_scene->Back(1);
    }
    break;
  case STATE_FORMAT_SHOW:
    m_state = STATE_FORMAT_SHOWN;
    break;
  case STATE_FORMAT_SHOWN:
    m_state = STATE_FORMAT;
    break;
  case STATE_FORMAT:
    Card::RequestFormat(0);
    m_state = STATE_FORMATTING;
    m_timer = 0;
    break;
  case STATE_FORMATTING:
    switch (m_result) {
    case CardSlot::RESULT_BUSY:
      break;
    case CardSlot::RESULT_DONE:
      m_state = STATE_FORMATTED;
      break;
    }
    break;
  case STATE_FORMATTED:
    if (m_timer < 100) {
      m_timer++;
      HideButtons();
      Message(8);
    } else {
      Message(11);
      Card::RequestSave(0, m_name, m_title, m_buffer, m_size);
      m_state = STATE_SAVING;
      HideButtons();
      m_timer = 0;
    }
    break;
  case STATE_SAVING:
    if (Card::State(0) == CardSlot::STATE_IDLE &&
        m_result == CardSlot::RESULT_DONE) {
      m_state = STATE_SAVED;
      m_timer = 0;
    }
    break;
  case STATE_SAVED:
    if (m_timer < 100) {
      m_timer++;
      HideButtons();
      Message(12);
    } else {
      m_scene->Back(1);
      m_done = 1;
      m_scene->m_flags &= ~Scene::FLAG_NO_BACK;
    }
    break;
  case STATE_SAVE_FAILED:
    Message(13);
    HideButtons();
    m_state = STATE_IDLE;
    m_scene->m_flags &= ~Scene::FLAG_NO_BACK;
    break;
  }
  switch (m_result) {
  case 9: // no result is 9
    printf(gMceSaveErrorMessage);
    HideButtons();
    Message(13);
    m_state = STATE_IDLE;
    m_scene->m_flags &= ~Scene::FLAG_NO_BACK;
    break;
  case CardSlot::RESULT_FORMAT_FAILED:
    printf(gMceFormatErrMessage);
    HideButtons();
    Message(9);
    m_state = STATE_IDLE;
    m_scene->m_flags &= ~Scene::FLAG_NO_BACK;
    break;
  case CardSlot::RESULT_NOT_OPENED:
    if (m_result == CardSlot::RESULT_NOT_OPENED) {
      printf(gMceOpenMessage);
    }
  case CardSlot::RESULT_NOT_CREATED:
    if (m_result == CardSlot::RESULT_NOT_CREATED) {
      printf(gMceCreateMessage);
    }
  case CardSlot::RESULT_NOT_CLOSED:
    if (m_result == CardSlot::RESULT_NOT_CLOSED) {
      printf(gMceCloseMessage);
    }
  case CardSlot::RESULT_ERROR:
    if (m_result == CardSlot::RESULT_ERROR) {
      printf(gMceFailureMessage);
    }
    if (m_state == STATE_FORMATTING) {
      printf(gCardWFormatFFormat, m_timer);
      if (m_timer < 100) {
        m_timer++;
        HideButtons();
        Message(9);
      } else {
        Reset();
        m_timer = 0;
      }
    } else if (m_state == STATE_SAVING) {
      printf(gCardSaveMessage);
      if (m_retries >= CARD_TASK_MAX_RETRIES) {
        m_state = STATE_SAVE_FAILED;
        Card::Cancel(0);
        m_timer++;
        HideButtons();
        Message(13);
        m_scene->m_flags &= ~Scene::FLAG_NO_BACK;
      } else {
        Card::RequestSave(0, m_name, m_title, m_buffer, m_size);
        m_retries++;
      }
    } else {
      HideButtons();
      Message(13);
      m_state = STATE_IDLE;
      m_scene->m_flags &= ~Scene::FLAG_NO_BACK;
    }
    break;
  case CardSlot::RESULT_UNFORMATTED:
    printf(gMceNotFormatedMessage);
    ShowButtons();
    Message(5);
    m_state = STATE_ASK_FORMAT;
    m_scene->m_flags &= ~Scene::FLAG_NO_BACK;
    break;
  case CardSlot::RESULT_NO_CARD:
    printf(gMceNoCardFormat, m_state);
    if (m_state == STATE_FORMATTING || m_state == STATE_FORMAT_NO_CARD) {
      printf(gCardWFormatFormat, m_timer);
      m_state = STATE_FORMAT_NO_CARD;
      if (m_timer < 100) {
        m_timer++;
        HideButtons();
        Message(10);
      } else {
        Reset();
        m_timer = 0;
      }
    } else if (m_state == STATE_SAVING) {
      printf(gMceCardWsFormat, 3);
      HideButtons();
      Message(14);
      m_scene->m_flags &= ~Scene::FLAG_NO_BACK;
    } else {
      Card::Cancel(0);
      m_state = STATE_NO_CARD;
      HideButtons();
      Message(1);
      m_scene->m_flags &= ~Scene::FLAG_NO_BACK;
    }
    break;
  case CardSlot::RESULT_NEW_CARD:
    if (m_state != STATE_ASK_FORMAT) {
      Reset();
    }
    break;
  }
}

/* The rest of the file's .data (0x800C9BF8): the card pages' words (chunk_27
 * reads them too) with the card file's name and the bikes' page prefix, and
 * the card task's messages, all declared above. */
void *gLoadPage = 0;
char gCardLoadFileName[] = "MRWT";
int gCardStartupDone = 0;
void *gMotosPage = 0;
void *gMotos2Page = 0;
char gMotosPagePrefix[] = "MOTOS";
void *gSavePage = 0;
char gMceSaveErrorMessage[] = "MCE_SAVEERROR\n";
char gMceFormatErrMessage[] = "MCE_FORMATERR\n";
char gMceOpenMessage[] = "MCE_OPEN\n";
char gMceCreateMessage[] = "MCE_CREATE\n";
char gMceCloseMessage[] = "MCE_CLOSE\n";
char gMceFailureMessage[] = "MCE_FAILURE\n";
char gCardWFormatFFormat[] = "CARDWFORMAT F (%d)\n";
char gCardSaveMessage[] = "CARDSAVE\n";
char gMceNotFormatedMessage[] = "MCE_NOTFORMATED\n";
char gMceNoCardFormat[] = "MCE_NOCARD(%d)\n";
char gCardWFormatFormat[] = "CARDWFORMAT (%d)\n";
char gMceCardWsFormat[] = "MCE_CARDWS(%d)\n";

/* The old chunk_71's head, from CardTask::SaveOpen (the save page, whose step
 * CardTask::SaveUpdate is above) to RecordTable::ClearRacers: the screen
 * position, the sound options and preview, the world pages and the records; the
 * file goes on in chunk_71 (docs/matching/issue-72-langimg-chunk71.md). */

extern int
    gUnreadCardPagesWord; // after it in this file's .sbss; nothing reads it
extern char gCardSaveFileName[];

extern int gTeams, gTeamNames, gSeriesTable, gPlacePoints, gDemoReplays,
    gDbTexts;
extern int *gTrackTypes; // each track's type (the data file's root 4)
extern int gUnreadGameSetupWord, gCardPagesDisplay;
extern char gWorldSelWorldName[], gWorldSelWorld2Name[];
extern char gWorldPagePrefix[], gWorldBlk2Item[], gWorldT0Item[],
    gWorldTabInt03Name[], gWorldMotoItem[];

void CardTask::SaveOpen(Scene *scene, int) {
  CardTask *task = (CardTask *)scene->m_page->m_data;

  Card::Init();
  Card::SetGameOnly(1);
  scene->SaveState();
  task->Init(gCardSaveFileName, 0, gGameStatePtr, GAME_STATE_SAVE_SIZE);
  task->Reset();
}

/* A menu's sound stopped. The sprite is read before the flag's store (the
 * original keeps the menu in $a1, the sound in $a0 for the call). */
void CardTask::SaveClose(Scene *scene, int) {
  ScenePage *page;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  {
    CardTask *task = (CardTask *)page->m_data;

    scene->m_flags &= ~Scene::FLAG_NO_BACK;
    task->Free();
  }
  Card::Quit();
}

void CardTask::SaveHandle(Scene *scene) {
  if (scene->m_page->m_data) {
    ((CardTask *)scene->m_page->m_data)->SaveUpdate();
  }
}

void CardTask::SaveDraw(Scene *scene) {
  if (scene->m_page->m_data) {
    ((CardTask *)scene->m_page->m_data)->DrawGauge();
  }
}

void ScreenPosPage::KeyLeft(Ev *ev, CModule *module, ScenePlayer *player) {
  Scene *scene = player->m_scene;
  int code = ev->value;
  Display *display = gDisplay;
  GameSettings *settings = (GameSettings *)scene->m_shared;

  if (code == 0xFE) {
    if (--settings->m_screenX < SCREEN_POS_X_MIN) {
      settings->m_screenX = SCREEN_POS_X_MIN;
    }
    display->m_x = settings->m_screenX;
    display->ApplySettings();
  }
}

void ScreenPosPage::KeyRight(Ev *ev, CModule *module, ScenePlayer *player) {
  Scene *scene = player->m_scene;
  int code = ev->value;
  Display *display = gDisplay;
  GameSettings *settings = (GameSettings *)scene->m_shared;

  if (code == 0xFE) {
    if (++settings->m_screenX > SCREEN_POS_X_MAX) {
      settings->m_screenX = SCREEN_POS_X_MAX;
    }
    display->m_x = settings->m_screenX;
    display->ApplySettings();
  }
}

void ScreenPosPage::KeyUp(Ev *ev, CModule *module, ScenePlayer *player) {
  Scene *scene = player->m_scene;
  int code = ev->value;
  Display *display = gDisplay;
  GameSettings *settings = (GameSettings *)scene->m_shared;

  if (code == 0xFE) {
    if (--settings->m_screenY < 0) {
      settings->m_screenY = 0;
    }
    display->m_y = settings->m_screenY;
    display->ApplySettings();
  }
}

void ScreenPosPage::KeyDown(Ev *ev, CModule *module, ScenePlayer *player) {
  Scene *scene = player->m_scene;
  int code = ev->value;
  Display *display = gDisplay;
  GameSettings *settings = (GameSettings *)scene->m_shared;

  if (code == 0xFE) {
    if (++settings->m_screenY > SCREEN_POS_Y_MAX) {
      settings->m_screenY = SCREEN_POS_Y_MAX;
    }
    display->m_y = settings->m_screenY;
    display->ApplySettings();
  }
}

/* The sound options' keys. */
void ScreenPosPage::Start(Scene *scene, int) {
  scene->SetKey(1, 0, KeyUp);
  scene->SetKey(2, 0, KeyDown);
  scene->SetKey(4, 0, KeyLeft);
  scene->SetKey(3, 0, KeyRight);
  scene->m_image = 1;
  InputSetPortCount(1);
  scene->m_light = 0x85;
}

void ScreenPosPage::Close(Scene *scene, int forward) {
  Display *display;
  GameSettings *settings;

  scene->m_light = 0x84;
  display = gDisplay;
  if (!forward) {
    settings =
        (GameSettings *)(scene->m_varSaved + scene->m_localWords * 4 + 8);
  } else {
    settings = (GameSettings *)scene->m_shared;
  }
  display->m_x = settings->m_screenX;
  display->m_y = settings->m_screenY;
  display->ApplySettings();
  InputSetPortCount(2);
}

void SoundPage::ActionMasterVolume(Scene *scene, int why, Widget *widget) {
  SndPreview::s_master = 1;
  ActionVolume(scene, why, widget);
}

void SoundPage::ActionVolume(Scene *scene, int why, Widget *widget) {
  SndPreview::s_volume = *(u16 *)((WidgetStepper *)widget)->m_var;
  if (why == SceneAction::WHY_STEPPED) {
    SndPreview::s_on = 1;
  }
}

/* The menu's music: started, at the options' volume, or stopped. */
void SndPreview::Update(void) {
  int now = gTimer.m_now.m_t;

  if (s_on) {
    if ((u32)(now - s_stopTime) > SECONDS(0.1)) {
      int volume = SFX_CHANNEL_VOLUME_MAX; // the master's: at full
      int handle;

      if (!s_master) {
        volume = s_volume * SFX_CHANNEL_VOLUME_MAX / 100;
      }
      Sfx::SetVolume(Sfx::CHANNEL_SPECIAL, volume);
      handle = s_handle;
      if (handle == -1) {
        handle = s_handle = Sfx::Play(Sfx::SOUND_TICTIC, VOLUME(100));
      }
      gSndWorld.SetVolume(handle, VOLUME(100));
    }
  } else {
    Sfx::Stop(s_handle);
    s_handle = -1;
    s_stopTime = now;
  }
  s_on = 0;
  s_master = 0;
}

void SndPreview::Stop(void) {
  s_master = 0;
  s_on = 0;
  Sfx::Stop(s_handle);
  s_handle = -1;
}

void SoundPage::Handle(Scene *scene) {
  ((GameSettings *)scene->m_shared)->m_sound.Apply();
  SndPreview::Update();
}

void SoundPage::Close(Scene *scene, int forward) {
  GameSettings *settings;

  if (!forward) {
    settings =
        (GameSettings *)(scene->m_varSaved + scene->m_localWords * 4 + 8);
  } else {
    settings = (GameSettings *)scene->m_shared;
  }
  settings->m_sound.Apply();
  SndPreview::Stop();
}

void OptionPage::Handle(Scene *scene) {
  ((SoundSettings *)(scene->m_varBuf + 0x40))->Apply();
  SndPreview::Update();
}

// The address passed is set in both branches: the two sets are merged into
// one la after the join (cross-jumping, after combine), so the 0xE0 stays an
// addiu of its own in the call's delay slot, as the original's. Set once
// after the if, GCC folds the offset into the la. The copies' address is one
// la in each branch (gGameState is small data to this file).
/* Seven words saved, or restored. */
void OptionPage::Close(Scene *scene, int forward) {
  u8 *varBuf = scene->m_varBuf;
  u8 *saved;

  if (!forward) {
    *(SoundSettings *)(varBuf + 0x40) = gGameState.m_settings.m_sound;
    saved = (u8 *)&gGameState.m_settings;
  } else {
    gGameState.m_settings.m_sound = *(SoundSettings *)(varBuf + 0x40);
    saved = (u8 *)&gGameState.m_settings;
  }
  ((SoundSettings *)(saved + 0xE0))->Apply();
  SndPreview::Stop();
}

/* The pointer on the card screen: the line from the selected slot's object
 * to the cursor's, and the cursor's colour by whether the slot is used. */
// The link not in a do { } while (0): in one, the link word and
// the shifted pointer took $a0 and $v1 where the original has $a1 and $a0.
void WorldPage::EndDraw(Scene *scene) {
  ScenePage *page;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  if (!strnicmp(page->m_name, gWorldPagePrefix, 5)) {
    WorldPage *world = (WorldPage *)page->m_data;
    Cobjet *from = page->m_objects->Find(gWorldBlk2Item, 6);
    Cobjet *target = page->m_objects->Find(gWorldT0Item, 4);
    SceneList *list = page->FindList(gWorldTabInt03Name);
    Cobjet *bike = page->m_objects->Find(gWorldMotoItem, 6);
    WidgetList *k = page->GroupList(1, 0);
    Cobjet *marker;
    DVECTOR ends[2];
    u_long *p;

    if (world) {
      world->m_next = k->m_focus;
    }
    marker = k->m_widgets[k->m_focus]->m_object;
    ((CobjetVFonts *)target)->m_text->m_model =
        ((CobjetVFonts *)marker)->m_text->m_model;
    if (((int *)list->m_data)[k->m_focus]) {
      page->SetSprite(bike, 0x442FD9B);
    } else {
      page->SetSprite(bike, 0x2F6FAE58);
    }
    {
      DVECTOR *start = &ends[0];
      DVECTOR *end;

      Cobjet::ScreenPosition(&gCamera->m_view, from, (long *)start);
      end = &ends[1];
      Cobjet::ScreenPosition(&gCamera->m_view, marker, (long *)end);
      p = (u_long *)gPacketNext;
      p[0] = 6 << GPU_TAG_LEN_SHIFT;
      p[6] = GPU_POLYLINE_END;
      p[1] = (GPU_LINE_F4 << GPU_CODE_SHIFT | RGB(255, 255, 255));
      p[2] = ((ends[1].vx - 2) & 0xFFFF) | ((end->vy - 1) << 16);
      p[3] = ((end->vy - 1) << 16) | 0x118;
      p[4] = (start->vy << 16) | 0x118;
      p[5] = ((ends[0].vx + 12) & 0xFFFF) | (start->vy << 16);
    }
    ADD_PRIM(gOt + 1, gPacketNext);
    gPacketNext += 0x1C;
  }
}

/* The sprite's frame drawn, if it changed. */
void WorldPage::Disp(Scene *scene) {
  ScenePage *page;
  WorldPage *world;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  world = (WorldPage *)page->m_data;
  if (world) {
    int i = world->m_next;

    if (i != world->m_shown) {
      world->m_work.DecodePicture(world->m_pics[i], 0, world->m_x, world->m_y,
                                  world->m_masks[i]);
      world->m_shown = i;
    }
  }
}

/* The sprite's frame drawn from its second half, if it changed. */
void WorldPage::SrDisp(Scene *scene) {
  ScenePage *page;
  WorldPage *world;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  world = (WorldPage *)page->m_data;
  if (world) {
    int i = world->m_next;

    if (i != world->m_shown) {
      world->m_work.DecodePicture(world->m_pics2[i], 0, world->m_x, world->m_y,
                                  world->m_masks2[i]);
      world->m_shown = i;
    }
  }
}

void WorldPage::Open(Scene *scene, int) {
  ScenePage *page = scene->m_page;
  GameSettings *settings = (GameSettings *)scene->m_shared;
  WorldPage *world = (WorldPage *)page->m_data;
  SceneList *list;
  PageEvent *y;
  int k;

  page->FindList(gWorldSelWorldName);
  world->m_shown = -1;
  if (!settings->m_twoPlayers) {
    k = settings->m_pageButton[6]; // nBPTrack1
    list = page->FindList(gWorldSelWorldName);
  } else {
    k = settings->m_pageButton[7]; // nBPTrack2
    list = page->FindList(gWorldSelWorld2Name);
  }
  if (k) {
    y = page->FindEventSeq(((char (*)[32])list->m_data)[k - 1]);
    y->m_seq->Start(1, 0, -1);
  } else {
    y = page->FindEventSeq((char *)list->m_data);
    y->m_seq->Start(1, 1, -1);
  }
}

void WorldPage::DragsterOpen(Scene *scene, int) {
  WorldPage *world = (WorldPage *)scene->m_page->m_data;

  DrawSync(0);
  world->m_work.DecodePicture(world->m_pics2[17], 1, world->m_x, world->m_y,
                              world->m_masks2[17]);
  world->m_work.DecodePicture(world->m_pics2[16], 1, world->m_x2, world->m_y2,
                              world->m_masks2[16]);
}

void WorldPage::TrialOpen(Scene *scene, int) {
  WorldPage *world = (WorldPage *)scene->m_page->m_data;

  DrawSync(0);
  world->m_work.DecodePicture(world->m_pics2[12], 1, world->m_x, world->m_y,
                              world->m_masks2[12]);
  world->m_work.DecodePicture(world->m_pics2[11], 1, world->m_x2, world->m_y2,
                              world->m_masks2[11]);
}

void WorldPage::TrafficOpen(Scene *scene, int) {
  WorldPage *world = (WorldPage *)scene->m_page->m_data;

  DrawSync(0);
  world->m_work.DecodePicture(world->m_pics2[15], 1, world->m_x, world->m_y,
                              world->m_masks2[15]);
  world->m_work.DecodePicture(world->m_pics2[14], 1, world->m_x2, world->m_y2,
                              world->m_masks2[14]);
}

/* The game's state set up once: counters, the cards, the tracks' laps. */
// gDisplayTable and gGameState are small data (gGameState from -G5956), so
// their addresses are one la at each use, as the original's. The counter's
// result is held in a local and stored after the two flags (0 first): stored
// straight from the call, the last call's stack arguments came out in other
// registers and order.
int Game::Setup(void) {
  int ok;

  Sfx::Init();
  CobjetAngles::Clear();
  gUnreadGameSetupWord = 0;
  gHudVisibleList = new HudList;
  gHudVisibleList->Alloc(0x40);
  gHudTextObjects.Alloc(0x10, 0x400);
  ok = Database::Load();
  gGameState.SetFlagPtrs();
  if (ok) {
    if (TrackList::Get()->m_count == TRACK_LIST_COUNT) {
      int i;

      for (i = 0; i < TRACK_LIST_COUNT; i++) {
        gTrackTypes[i] = TrackList::Get()->m_tracks[i].m_class;
      }
    }
    int display = gDisplayTable.Find(gDisplayTable.Get(0));
    gGameState.m_demo = 0;
    gGameState.m_bonus = -1;
    gCardPagesDisplay = display;
    ok = gMr3ModuleRunner.Post(2, -1, ModuleMsg::WHAT_CREATE,
                               CModule::KIND_MENU, 2, &gCardPagesDisplay,
                               CModule::FLAG_ACTIVE | CModule::FLAG_VISIBLE |
                                   CModule::FLAG_INPUT) != 0;
  }
  return ok;
}

/* A data file's name (Data\DB_D_n.sdf), made by its first user. */
char *Database::FileName(void) {
  if (!s_fileName) {
    int language;

    s_fileName = new char[16];
    strncpy(s_fileName, s_fileNameFormat, 16);
    s_fileName[15] = 0;
    s_fileName[8] = 'D';
    if (BootInfo::Get() && BootInfo::Get()->m_magic == BOOT_INFO_MAGIC) {
      language = BootInfo::Get()->m_languageB;
    } else {
      language = (u8)gDefaultLanguage[0];
    }
    s_fileName[10] = language + '0'; // DB_D_n's n
  }
  return s_fileName;
}

char *Record::ClearName(char *name) {
  *name = 0;
  return name;
}

/* A name of up to three characters copied. */
int Record::SetName(char *to, char *from) {
  int set = 0;

  if (from && *(s8 *)from) {
    if (strlen(from) < RECORD_NAME_LENGTH) {
      strncpy(to, from, RECORD_NAME_LENGTH);
      to[RECORD_NAME_LENGTH - 1] = 0;
      set = 1;
    }
  }
  return set;
}

Record::Record() {
  ClearName(m_name);
  Clear();
}

void Record::Clear() {
  m_value = -1;
  m_grid = -1;
  m_racer = -1;
  m_name[0] = 0;
}

void Record::ClearRacer() { m_racer = -1; }

RecordTable::RecordTable() {
  m_lowFirst = 1;
  Clear();
}

void RecordTable::ClearBest() {
  int i;

  for (i = RECORD_TABLE_BEST_COUNT - 1; i >= 0; i--) {
    m_best[i].Clear();
  }
}

void RecordTable::ClearOne() { m_one.Clear(); }

void RecordTable::Clear() {
  ClearBest();
  ClearOne();
}

void RecordTable::ClearRacers() {
  int i = RECORD_TABLE_BEST_COUNT;
  Record *record = m_best;

  for (; i != 0; i--) {
    record->ClearRacer();
    record++;
  }
  m_one.ClearRacer();
}

/* The file's end (the old chunk_71): the records' insertions
 * (RecordTable::Insert, RecordTable::SetOne) and the data file
 * (Database::Load), then the file's data and .sbss
 * (docs/matching/issue-72-langimg-chunk71.md) */

// (uninitialized: this file's .sbss, in this order, docs/data_map.md ".bss")
short SndPreview::s_volume;
int gUnreadCardPagesWord;
int gCardPagesDisplay;

/* A value put in the group's table of five in its order, the entries after
 * it moved down one; 0 if it doesn't go in. */
// The two searches are the same shape, a first compare and a do-while (a while
// or a for is rotated, the counter's increment duplicated): the ascending one
// compares the value the -1 test read (entryValue), the descending one reads
// its first entry again. Written with gotos, the ascending loop let CSE follow
// the jump into the descending one and reuse that value, which only
// -fno-cse-follow-jumps undid. The copy loop has its own `if (i <
// RECORD_TABLE_BEST_COUNT - 1)`: with only the for's guard, j =
// RECORD_TABLE_BEST_COUNT - 1 is set before the guard's branch and takes its
// delay slot, where the original has inserted = 1.
int RecordTable::Insert(u32 value, char *name, int grid, int racer) {
  int inserted = 0;

  if (value != (u32)-1) {
    int i = 0;
    Record *record = m_best;
    int j;
    u32 entryValue;

    if (~record->m_value) {
      if (m_lowFirst) {
        entryValue = record->m_value;
        if (entryValue < value) {
          do {
            record++;
            if (++i >= RECORD_TABLE_BEST_COUNT) {
              goto out;
            }
            entryValue = record->m_value;
          } while (~entryValue && entryValue < value);
        }
      } else {
        if (value < (u32)record->m_value) {
          do {
            record++;
            if (++i >= RECORD_TABLE_BEST_COUNT) {
              goto out;
            }
            entryValue = record->m_value;
          } while (~entryValue && value < entryValue);
        }
      }
    }
    if (i < RECORD_TABLE_BEST_COUNT) {
      inserted = 1;
      if (i < RECORD_TABLE_BEST_COUNT - 1) {
        for (j = RECORD_TABLE_BEST_COUNT - 1; i < j; j--) {
          Record *entry = &m_best[j];

          entry->m_value = entry[-1].m_value;
          entry->m_nameWord = entry[-1].m_nameWord;
          entry->m_racer = entry[-1].m_racer;
          entry->m_grid = entry[-1].m_grid;
        }
      }
      m_best[i].m_grid = grid;
      m_best[i].m_value = value;
      m_best[i].m_racer = racer;
      // the name's word stored through m_name: as m_nameWord (the union's
      // member) the stores are scheduled otherwise (94 instructions)
      *(int *)m_best[i].m_name = *(int *)name;
    }
  }
out:
  return inserted;
}

/* The last entry set, if it's empty or the value goes the group's way. */
int RecordTable::SetOne(u32 value, char *name, int grid, int racer) {
  int set = 0;
  u32 oneValue = m_one.m_value;

  if (oneValue == (u32)-1 || (value < oneValue && m_lowFirst) ||
      (oneValue < value && !m_lowFirst)) {
    m_one.m_value = value;
    m_one.m_grid = grid;
    m_one.m_racer = racer;
    m_one.m_nameWord = *(int *)name;
    set = 1;
  }
  return set;
}

/* The data file (Data\DB_D_n.sdf, Database::FileName) loaded, its 11 roots to
 * these globals. */
int Database::Load(void) {
  void *roots[11];
  void **rootList = roots;

  roots[0] = &gTeams;
  roots[1] = &gTeamNames;
  roots[2] = Championship::s_all;
  roots[3] = &gSeriesTable;
  roots[4] = &gTrackTypes;
  roots[5] = &gPlacePoints;
  roots[6] = &gDemoReplays;
  roots[7] = &gDbTexts;
  roots[8] = &KernTables::s_instance;
  roots[9] = &TrackList::s_instance;
  roots[10] = &gDefaultRecords;
  FileName();
  return Sdf::Load(s_fileName, rootList, sizeof(roots) / sizeof(*roots), 0, 0,
                   0, 0) != 0;
}

/* This chunk's .data (0x800C9CD8), its two files': the sound preview's
 * part (the card file's name, the preview's state, a word chunk_27 and
 * chunk_70 read, its pages' names, then two words nothing reads), and from
 * 0x800C9D3C the game state's part (the file of the strings in .rodata):
 * words chunk_72, 26, 27, 71 and 05/27b/65 read (gMenuSkipRaceResult,
 * chunk_26's, a second name in the first), the game modes' table (nothing reads
 * it), the tracks' short names (chunk_28 and chunk_29 read the table), the game
 * state's words (gamestate.h) and the data file's name. All declared above
 * or second names. */
char gCardSaveFileName[] = "MRWT";
int SndPreview::s_handle = -1;
int SndPreview::s_stopTime = 0;
s8 SndPreview::s_on = 0;
s8 SndPreview::s_master = 0;
WorldPage *WorldPage::s_instance = 0;
char gWorldPagePrefix[] = "WORLD";
char gWorldBlk2Item[] = "f_blk2";
char gWorldT0Item[] = "f_t0";
char gWorldTabInt03Name[] = "TabInt03";
char gWorldMotoItem[] = "f_MOTO";
char gWorldSelWorldName[] = "SelWorld";
char gWorldSelWorld2Name[] = "SelWorld2";
int gUnreadSndPreviewWords[2] = {-1, 0}; // nothing reads it

s8 Game::s_initDone = 0; // set to 1 by Game::Init; nothing reads it
// While set, CModuleMenu starts as back from a race (m_fresh 0) but opens no
// race's page; nothing sets it
s8 gMenuSkipRaceResult = 0;
int gDefaultLanguage[8] = {0, -1, 0, -1, 0, -1, 0, -1};
int gSeriesStartEntry[5] = {-1, -1, -1, -1, -1};
s8 gWidescreen = 0;
int gUnreadGameWord0 = 30000; // no code names these two
int gUnreadGameWord1 = 0;
char gGameModeFreeStyleName[] = "FreeStyle";
char gGameModeTrafficName[] = "Traffic";
char gGameModeTrialName[] = "Trial";
char gGameModeDragsterName[] = "Dragster";
char gGameModeQuickArcadeName[] = "QuickArcade";
char gGameModeTrainingName[] = "Training";
char gGameModeTimeAttackName[] = "TimeAttack";
char gGameModeSingleRaceName[] = "SingleRace";
char gGameModeChampionshipName[] = "Championship";
char gGameModeTrainingWithShadowName[] = "TrainingWithShadow";
// A game mode's number and name (this file's own table; no code names it)
struct GameModeName {
  int m_id;
  char *m_name;
};
GameModeName gGameModeNames[10] = {
    {GameState::MODE_FREESTYLE, gGameModeFreeStyleName},
    {GameState::MODE_TRAFFIC, gGameModeTrafficName},
    {GameState::MODE_TRIAL, gGameModeTrialName},
    {GameState::MODE_DRAGSTER, gGameModeDragsterName},
    {GameState::MODE_QUICK_ARCADE, gGameModeQuickArcadeName},
    {GameState::MODE_TRAINING, gGameModeTrainingName},
    {GameState::MODE_TIME_ATTACK, gGameModeTimeAttackName},
    {GameState::MODE_SINGLE_RACE, gGameModeSingleRaceName},
    {GameState::MODE_CHAMPIONSHIP, gGameModeChampionshipName},
    {GameState::MODE_TRAINING_SHADOW, gGameModeTrainingWithShadowName},
};
char gTrackShortSdf[] = "Sdf";
char gTrackShortSuz[] = "Suz";
char gTrackShortBar[] = "Bar";
char gTrackShortChi[] = "Chi";
char gTrackShortRey[] = "Rey";
char gTrackShortUsa[] = "Usa";
char gTrackShortSac[] = "Sac";
char gTrackShortEas[] = "Eas";
char gTrackShortIdM[] = "IdM";
char gTrackShortIM2[] = "IM2";
char gTrackShortIM3[] = "IM3";
char gTrackShortTri[] = "Tri";
char gTrackShortTr2[] = "Tr2";
char gTrackShortFSt[] = "FSt";
char gTrackShortTfc[] = "Tfc";
char gTrackShortTf2[] = "Tf2";
char gTrackShortDr1[] = "Dr1";
char gTrackShortDr2[] = "Dr2";
char *gTrackShortNames[18] = {
    gTrackShortSdf, gTrackShortSuz, gTrackShortBar, gTrackShortChi,
    gTrackShortRey, gTrackShortUsa, gTrackShortSac, gTrackShortEas,
    gTrackShortIdM, gTrackShortIM2, gTrackShortIM3, gTrackShortTri,
    gTrackShortTr2, gTrackShortFSt, gTrackShortTfc, gTrackShortTf2,
    gTrackShortDr1, gTrackShortDr2,
};
GameRecords *gDefaultRecords = 0;
int gTeams = 0;
int gTeamNames = 0;
Championship *Championship::s_all[1] = {0};
int gSeriesTable = 0;
int *gTrackTypes = 0;
int gPlacePoints = 0;
int gDemoReplays = 0;
int gDbTexts = 0;
char *Database::s_fileName = 0;
char Database::s_fileNameFormat[] = "Data\\DB_X_X.sdf";
