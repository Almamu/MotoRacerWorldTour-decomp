#include "langimg/display.h"
#include "langimg/menupages.h"
#include "langimg/module.h"
#include "langimg/ui.h"
#include "match.h"
#include <stdio.h>
#include <string.h>

/* The memory card's pages and their task, after the static initializer that
 * ends the menus' file (chunk_69): the old chunk_70's tail
 * (docs/matching/issue-71-langimg-chunk70.md), then the old chunk_71's head, to
 * CardTask::SaveDraw. Each card page's step is followed by its handlers, and
 * the save page's run across the old 8 KB cut (CardTask::SaveUpdate, then
 * CardTask::SaveOpen). The original object goes on with the option pages
 * (optionpages.cpp), the world pages (worldpage.cpp) and the records and data
 * file (database.cpp), which ends with the object's last data
 * (docs/source_files.md). */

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

/* The bikes' page (MotosPage): its handlers sit between the load page's and
 * the save page's in the original, so they stay here: a file of their own
 * would cut the card task's functions in two. */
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

/* The old chunk_71's head: the save page's handlers, from CardTask::SaveOpen
 * (its step, CardTask::SaveUpdate, is above;
 * docs/matching/issue-72-langimg-chunk71.md). */

extern char gCardSaveFileName[]; // database.cpp's (the object's data)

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
