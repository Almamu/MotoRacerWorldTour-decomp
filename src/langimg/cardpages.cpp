#include "common.h"
#include "input.h"
#include "langimg/archive.h"
#include "langimg/camera.h"
#include "langimg/cobjet.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/gamestate.h"
#include "langimg/hud.h"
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
 * the old 8 KB cut (CardTask::SaveUpdate, then MenuSaveOpen). The old
 * chunk_71's functions are the file's end, to DbLoad: one object, built with
 * the game's flags. */

extern char gCardLoadFileName[];
extern int gCardStartupDone;
extern char gMotosPagePrefix[];
extern char gMceSaveErrorMessage[], gMceFormatErrMessage[], gMceOpenMessage[],
    gMceCreateMessage[], gMceCloseMessage[], gMceFailureMessage[];
extern char gCardWFormatFFormat[], gCardSaveMessage[], gMceNotFormatedMessage[],
    gMceNoCardFormat[], gCardWFormatFormat[], gMceCardWsFormat[];
int MotosUpdate(Scene *m, ScenePage *h);

void CardTask::StartupText(int i) {
  m_startupMessage->m_model = m_texts[i].m_text;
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
      m_scene->m_flags |= 0x200;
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
      m_scene->m_flags &= ~0x200;
    }
    break;
  case STATE_LOAD_FAILED:
    HideButtons();
    Message(7);
    m_state = STATE_IDLE;
    m_scene->m_flags &= ~0x200;
    break;
  }
  switch (m_result) {
  case CardSlot::RESULT_ERROR:
  case CardSlot::RESULT_NOT_OPENED:
  case CardSlot::RESULT_NOT_CLOSED:
  case CardSlot::RESULT_BAD_SUM:
    if (m_state == STATE_LOADING) {
      if (m_retries >= 6) {
        m_state = STATE_LOAD_FAILED;
        Card::Cancel(0);
        m_timer++;
        HideButtons();
        Message(7);
        m_scene->m_flags &= ~0x200;
      } else {
        Card::RequestLoad(0, m_name, m_buffer, m_size);
        m_retries++;
      }
    } else {
      HideButtons();
      Message(2);
      m_state = STATE_IDLE;
      m_scene->m_flags &= ~0x200;
    }
    break;
  case CardSlot::RESULT_NO_FILES:
    HideButtons();
    Message(3);
    m_state = STATE_IDLE;
    m_scene->m_flags &= ~0x200;
    break;
  case CardSlot::RESULT_UNFORMATTED:
    HideButtons();
    Message(4);
    m_state = STATE_UNFORMATTED;
    m_scene->m_flags &= ~0x200;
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
      m_scene->m_flags &= ~0x200;
    }
    break;
  case CardSlot::RESULT_NEW_CARD:
    if (m_state != STATE_UNFORMATTED) {
      Reset();
    }
    break;
  }
}

void MenuLoadOpen(Scene *m, int) {
  CardTask *o = (CardTask *)m->m_page->m_data;

  Card::Init();
  Card::SetGameOnly(1);
  o->Init(gCardLoadFileName, 0, gGameStatePtr, 0x15AC);
  o->Reset();
}

void MenuLoadClose(Scene *m, int) {
  ScenePage *h;
  CardTask *o;
  GameSettings *d;
  Display *g;

  if (m->m_state == 1 || m->m_state == 4) {
    h = m->m_prev;
  } else {
    h = m->m_page;
  }
  o = (CardTask *)h->m_data;
  m->m_flags &= ~0x200;
  d = (GameSettings *)m->m_shared;
  if (o->m_done) {
    memcpy(gGameStatePtr, o->Data(), 0x15AC);
    m->SetState((int *)&o->Data()->m_settings, 0x154, (u32)-1, 1, 1);
    m->m_light = 0x84;
    g = gDisplay;
    g->m_x = o->Data()->m_settings.m_screenX;
    g->m_y = o->Data()->m_settings.m_screenY;
    g->ApplySettings();
    SoundSettingsApply(&d->m_sound);
  }
  d->m_pageButton[2] = 3;
  o->Free();
  Card::Quit();
}

void MenuLoadHandle(Scene *m) {
  if (m->m_page->m_data) {
    ((CardTask *)m->m_page->m_data)->LoadUpdate();
  }
}

void MenuLoadDraw(Scene *m) {
  if (m->m_page->m_data) {
    ((CardTask *)m->m_page->m_data)->DrawGauge();
  }
}

void MenuLectureHandle(Scene *m) {
  CardTask *o = (CardTask *)m->m_page->m_data;

  if (o && m->m_page != o->m_after) {
    o->StartupUpdate();
    if (!o->m_running && !gCardStartupDone) {
      m->SetPage(o->m_after, 0);
      gCardStartupDone = 1;
    }
  }
}

void *CardTask::Init(char *a, char *b, void *c, int n) {
  void *r;

  m_name = a;
  m_buffer = new u8[0x1FF0];
  memset(m_buffer, 0, 0x1FF0);
  r = memcpy(m_buffer + 0x400, c, n + 0x400);
  m_title = b;
  m_size = 0x1FF0;
  return r;
}

GameState *CardTask::Data() { return (GameState *)(m_buffer + 0x400); }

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
  *m_widgetState &= 0xFFF0FFFF;
  m_scene->SetButtonImage();
}

void CardTask::ShowButtons() {
  m_buttons[0]->m_object->m_flags |= Cobjet::FLAG_SHOWN;
  m_buttons[1]->m_object->m_flags |= Cobjet::FLAG_SHOWN;
  *(int *)m_buttons[0] = (*(int *)m_buttons[0] & 0xFFF0FFFF) | 0x10000;
  *(int *)m_buttons[1] = (*(int *)m_buttons[1] & 0xFFF0FFFF) | 0x10000;
  m_scene->SetButtonImage();
  *m_answer = 0;
}

void CardTask::HideButtons() {
  m_buttons[0]->m_object->m_flags &= ~Cobjet::FLAG_SHOWN;
  m_buttons[1]->m_object->m_flags &= ~Cobjet::FLAG_SHOWN;
  *(int *)m_buttons[0] &= 0xFFF0FFFF;
  *(int *)m_buttons[1] &= 0xFFF0FFFF;
  m_scene->SetButtonImage();
}

void CardTask::HideBox() { m_box->m_flags &= ~Cobjet::FLAG_SHOWN; }

void CardTask::ShowBox() { m_box->m_flags |= Cobjet::FLAG_SHOWN; }

void CardTask::Message(int i) {
  ShowBox();
  m_message->m_model = m_texts[i].m_text;
}

void CardTask::DrawGauge() { DrawGaugeAt(0x29, 0xBE, m_progress * 430 / 1000); }

// Each draw mode is set just past its primitive through d, a copy of the
// reloaded packet pointer stepped in place, and the next packet's pointer is
// stepped from a copy r of d (addu $a1, $v1, $zero; addiu $v1, $a1, 8):
// MenuCurveDraw's pattern, d pinned to $v1, r a plain local behind OPAQUE (so
// it isn't folded into d), the step behind OPAQUE (see "A copy and a step from
// it" in the techniques); the second step goes into q ($a0), the bar's pointer,
// and each arm's draw mode is copied into j ($v0) for the step at the join (as
// chunk_57's MapMarker::Draw). The next tag is stored through a plain pointer
// (*t) so the line's link reads gPacketNext again; the last draw mode reads it
// through a volatile lvalue (the original loads it again right after the
// store), and the DELAY_SLOT_BARRIER keeps its constant after that store; its
// link and the last step without a do-while put the epilogue's
// restores before the step, as the original's. Nothing may be pinned to $a1:
// the call's 0 argument into $a1 must stay raised in sched1.
/* A gauge: its frame, a tick, and the fill up to w (of 0x1AE). */
void CardTask::DrawGaugeAt(int x, int y, int w) {
  Display *g = gDisplay;
  u_long *p;

  {
    // The method pinned to $v0: q and j set $a0 and $v0 more than once, so
    // neither the this adjustment into $a0 nor the method's load is raised in
    // sched1, and the load (priority 3) goes above the adjustment (4). The
    // display is then live over the load and takes $t0. (Written by hand:
    // g->SelectScreen(0) gives other registers.)
    register void (*f)(void *, int) asm("$2") =
        (void (*)(void *, int))DISPLAY_VT(g)[14].m_func;

    f((char *)g + DISPLAY_VT(g)[14].m_delta, 0);
  }
  {
    // The first packet in a block-local pointer: local alloc gives it $a0
    // before x's low half (p, which lives on to the tail, was a global left
    // with $a1).
    u_long *s = (u_long *)gPacketNext;

    s[0] = 0x06000000;
    s[6] = GPU_POLYLINE_END;
    s[1] = ((GPU_LINE_F4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | 0x808000);
    s[2] = XY(x, y - 7);
    s[3] = XY(x + 0x1AE, y - 7);
    s[4] = XY(x + 0x1AE, y + 5);
    s[5] = XY(x, y + 5);
  }
  ADD_PRIM(gOt + 1, gPacketNext);
  // The do-while's loop note makes the insn after it a barrier in both
  // schedulers. On this empty asm rather than on d's load, 0xE1000220's lui/ori
  // can go above d's copy; it clobbers $v1 (d's, set next), so the link's
  // temporaries still skip $v1 as with d's load there.
  CLOBBER_REG("$3");
  {
    register u_long *d asm("$3");
    u_long *r;
    u_long m; // the line's mode word

    d = (u_long *)gPacketNext;
    d[7] = 0x01000000;
    d += 7;
    d[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER |
            1 << GPU_DRAW_RATE_SHIFT);
    {
      u_long *ot = gOt + 1;

      gPacketNext = (u8 *)d;
      ADD_PRIM(ot, gPacketNext);
    }
    // The original has lui m, r's copy, ori m. m's halves split by an OPAQUE
    // give the ori a luid of its own between r's copy and the step; r set twice
    // (two OPAQUEs) isn't raised in sched1, so it stays in source order. m's
    // life starts next to the link and r's two insns later, so the link's
    // temporaries skip $a0/$a1 for the original's $a3/$a2; m's three OPAQUEs
    // give it the higher priority, so it takes $a0 before r.
    m = ((GPU_LINE_F2 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT);
    OPAQUE(m);
    r = d;
    OPAQUE(r);
    OPAQUE(r);
    OPAQUE(m);
    OPAQUE(m);
    m |= 0x8000;
    d = r + 2;
    OPAQUE(d);
    gPacketNext = (u8 *)d;
    {
      u_long *t = r + 2;

      *t = 0x03000000;
    }
    d[1] = m;
    d[2] = XY(x, y - 7);
    d[3] = XY(x, y + 5);
    ADD_PRIM(gOt + 1, gPacketNext);
  }
  {
    u_long *d;
    u_long *r;
    register u_long *q asm("$4");
    register u_long *j asm("$2");

    d = (u_long *)gPacketNext;
    d[4] = 0x01000000;
    d += 4;
    d[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER |
            1 << GPU_DRAW_RATE_SHIFT);
    {
      u_long *ot = gOt + 1;

      gPacketNext = (u8 *)d;
      ADD_PRIM(ot, gPacketNext);
    }
    r = d;
    OPAQUE(r);
    q = r + 2;
    OPAQUE(q);
    gPacketNext = (u8 *)q;
    if (w < 0x1AE) {
      {
        u_long *t = r + 2;

        *t = 0x05000000;
      }
      q[1] = 0x2A000040;
      q[2] = XY(x, y - 7);
      q[3] = XY(x + w, y - 7);
      q[4] = XY(x, y + 5);
      q[5] = XY(x + w, y + 5);
      ADD_PRIM(gOt + 1, gPacketNext);
      q = (u_long *)gPacketNext;
      q[6] = 0x01000000;
      q += 6;
      q[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER |
              1 << GPU_DRAW_RATE_SHIFT);
      {
        u_long *ot = gOt + 1;

        gPacketNext = (u8 *)q;
        ADD_PRIM(ot, gPacketNext);
      }
      j = q;
    } else {
      {
        u_long *t = r + 2;

        *t = 0x05000000;
      }
      q[1] = 0x2A002000;
      q[2] = XY(x, y - 7);
      q[3] = XY(x + w, y - 7);
      q[4] = XY(x, y + 5);
      q[5] = XY(x + w, y + 5);
      ADD_PRIM(gOt + 1, gPacketNext);
      q = (u_long *)gPacketNext;
      q[6] = 0x01000000;
      q += 6;
      q[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER |
              1 << GPU_DRAW_RATE_SHIFT);
      {
        u_long *ot = gOt + 1;

        gPacketNext = (u8 *)q;
        ADD_PRIM(ot, gPacketNext);
      }
      j = q;
    }
    gPacketNext = (u8 *)(j + 2);
  }
  DELAY_SLOT_BARRIER();
  p = *(u_long *volatile *)&gPacketNext;
  p[0] = 0x01000000;
  p[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER |
          1 << GPU_DRAW_RATE_SHIFT);
  {
    int z = 1;
    int n = gOtBuffer->m_len;

    if (z >= n) {
      z = n - 1;
    }
    ADD_PRIM(gOt + z, gPacketNext);
  }
  gPacketNext += 8;
}

void MenuMotosDraw(Scene *) {}

/* The selected entry's four digits shown; returns its index. */
int MotosUpdate(Scene *m, ScenePage *h) {
  GameSettings *d;
  MenuVars *q;
  MotosPage *p;
  int k;
  int j;
  int r;
  SceneList **e;

  if (strnicmp(h->m_name, gMotosPagePrefix, 5)) {
    return -1;
  }
  d = (GameSettings *)m->m_shared;
  q = (MenuVars *)(m->m_varBuf + 8);
  p = (MotosPage *)h->m_data;
  k = d->m_curTrack[d->m_twoPlayers];
  j = ((int *)p->m_classes->m_data)[k];
  r = p->m_list->Selected();
  q->m_nMotos = r;
  q->m_nMotosType = ((int *)p->m_types->m_data)[k];
  e = p->m_digits;
  e += q->m_nMotosType * (d->m_category[d->m_twoPlayers][j] + 1);
  p->m_digitTexts[0]->m_letters[0] = ((u8 *)(*e)->m_data)[r * 4] + '0';
  p->m_digitTexts[0]->m_letters[1] = 0;
  p->m_digitTexts[1]->m_letters[0] = ((u8 *)(*e)->m_data)[r * 4 + 0x20] + '0';
  p->m_digitTexts[1]->m_letters[1] = 0;
  p->m_digitTexts[2]->m_letters[0] = ((u8 *)(*e)->m_data)[r * 4 + 0x40] + '0';
  p->m_digitTexts[2]->m_letters[1] = 0;
  p->m_digitTexts[3]->m_letters[0] = ((u8 *)(*e)->m_data)[r * 4 + 0x60] + '0';
  p->m_digitTexts[3]->m_letters[1] = 0;
  return j + d->m_category[d->m_twoPlayers][j] * 2;
}

void MenuMotosHandle(Scene *m) { MotosUpdate(m, m->m_page); }

// A workaround (docs/decomp.md, "Loop-note workarounds"): the two do { } while
// (0) weigh their values as in a loop (GCC 2's reference counts; tools/sweep.py
// finds): the image's read puts the page in $s0 and the result in $s1, the
// second y's read gives d and its field $a2 and $a3 (as plain statements, in
// any order, 2 off or more). In the loop, one cell pointer for both rows (a,
// set again for the second) gives the original's $v1 for both and the index
// $a0; through p->m_34[i]->m_38 directly they took $a2/$a1/$a0.
void MenuMotosOpen(Scene *m, int) {
  GameSettings *d = (GameSettings *)m->m_shared;
  MenuVars *q = (MenuVars *)(m->m_varBuf + 8);
  ScenePage *h = m->m_page;
  MotosPage *p = (MotosPage *)h->m_data;
  int y = d->m_bike[0];
  int r;
  int i;
  CobjetText *l;
  u16 v;
  RECT rc;
  MotosPicture *pic;
  MotosImage *img;
  RECT *pr;

  if (d->m_twoPlayers == 1) {
    if (q->m_goMotos2Mode == d->m_twoPlayers) {
      l = p->m_title;
      v = p->m_titleModels[0];
    } else {
      l = p->m_title;
      v = p->m_titleModels[1];
      do {
        y = d->m_bike[1];
      } while (0);
    }
  } else {
    l = p->m_title;
    v = p->m_titleModels[2];
  }
  l->m_model = v;
  r = MotosUpdate(m, h);
  if (r < 0) {
    return;
  }
  p->m_list->SetSelected(y);
  pic = p->m_picture;
  do {
    img = pic->m_image;
  } while (0);
  pr = &rc;
  pr->x = 0;
  pr->y = y << 9;
  pr->w = 0;
  *img->m_rect = rc;
  rc.y--;
  pic->m_rect = rc;
  for (i = 0; i < 8; i++) {
    Cobjet *a = p->m_names[i];

    *a->m_lods = p->m_nameTexts[r].m_text;
    a = p->m_values[i];
    *a->m_lods = p->m_valueTexts[r * 8 + i].m_text;
  }
}

void MenuMotosClose(Scene *m, int a) {
  MenuVars *p = (MenuVars *)(m->m_varSaved + 8);

  if (!a) {
    p->m_goMotos2Mode = 1;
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
      m_scene->m_flags |= 0x200;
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
      m_scene->m_flags |= 0x200;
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
      m_scene->m_flags &= ~0x200;
    }
    break;
  case STATE_SAVE_FAILED:
    Message(13);
    HideButtons();
    m_state = STATE_IDLE;
    m_scene->m_flags &= ~0x200;
    break;
  }
  switch (m_result) {
  case 9: // no result is 9
    printf(gMceSaveErrorMessage);
    HideButtons();
    Message(13);
    m_state = STATE_IDLE;
    m_scene->m_flags &= ~0x200;
    break;
  case CardSlot::RESULT_FORMAT_FAILED:
    printf(gMceFormatErrMessage);
    HideButtons();
    Message(9);
    m_state = STATE_IDLE;
    m_scene->m_flags &= ~0x200;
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
      if (m_retries >= 6) {
        m_state = STATE_SAVE_FAILED;
        Card::Cancel(0);
        m_timer++;
        HideButtons();
        Message(13);
        m_scene->m_flags &= ~0x200;
      } else {
        Card::RequestSave(0, m_name, m_title, m_buffer, m_size);
        m_retries++;
      }
    } else {
      HideButtons();
      Message(13);
      m_state = STATE_IDLE;
      m_scene->m_flags &= ~0x200;
    }
    break;
  case CardSlot::RESULT_UNFORMATTED:
    printf(gMceNotFormatedMessage);
    ShowButtons();
    Message(5);
    m_state = STATE_ASK_FORMAT;
    m_scene->m_flags &= ~0x200;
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
      m_scene->m_flags &= ~0x200;
    } else {
      Card::Cancel(0);
      m_state = STATE_NO_CARD;
      HideButtons();
      Message(1);
      m_scene->m_flags &= ~0x200;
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

/* The old chunk_71's head, from MenuSaveOpen (the save page, whose step
 * CardTask::SaveUpdate is above) to RecordTable::ClearRacers: the screen
 * position, the sound options and preview, the world pages and the records; the
 * file goes on in chunk_71 (docs/matching/issue-72-langimg-chunk71.md). */

extern int gSndPreview;
extern s8 gSndPreviewOn;
extern s8 gSndPreviewMaster;
extern short gSndPreviewVolume;
extern int
    gUnreadCardPagesWord; // after it in this file's .sbss; nothing reads it
void SndPreviewStop(void);
char *RecordNameInit(char *p);
extern char gCardSaveFileName[];
void ScreenPosKeyLeft(Ev *ev, CModule *module, ScenePlayer *p);
void ScreenPosKeyRight(Ev *ev, CModule *module, ScenePlayer *p);
void ScreenPosKeyUp(Ev *ev, CModule *module, ScenePlayer *p);
void ScreenPosKeyDown(Ev *ev, CModule *module, ScenePlayer *p);

extern char *gDbFileName;
extern char gDbFileNameFormat[];
char *DbFileName(void);
extern int gTeams, gTeamNames, gSeriesTable, gPlacePoints, gDemoReplays,
    gDbTexts;
extern int *gTrackTypes; // each track's type (the data file's root 4)
extern int gUnreadGameSetupWord, gCardPagesDisplay;
int GameSetup(void);
int DbLoad(void);
extern int gSndPreviewStopTime;
extern char gWorldSelWorldName[], gWorldSelWorld2Name[];
extern char gWorldPagePrefix[], gWorldBlk2Item[], gWorldT0Item[],
    gWorldTabInt03Name[], gWorldMotoItem[];

void MenuSaveOpen(Scene *m, int) {
  CardTask *s = (CardTask *)m->m_page->m_data;

  Card::Init();
  Card::SetGameOnly(1);
  m->SaveState();
  s->Init(gCardSaveFileName, 0, gGameStatePtr, 0x15AC);
  s->Reset();
}

/* A menu's sound stopped. The sprite is read before the flag's store (the
 * original keeps the menu in $a1, the sound in $a0 for the call). */
void MenuSaveClose(Scene *m, int) {
  ScenePage *s;

  if (m->m_state == 1 || m->m_state == 4) {
    s = m->m_prev;
  } else {
    s = m->m_page;
  }
  {
    CardTask *p = (CardTask *)s->m_data;

    m->m_flags &= ~0x200;
    p->Free();
  }
  Card::Quit();
}

void MenuSaveHandle(Scene *m) {
  if (m->m_page->m_data) {
    ((CardTask *)m->m_page->m_data)->SaveUpdate();
  }
}

void MenuSaveDraw(Scene *m) {
  if (m->m_page->m_data) {
    ((CardTask *)m->m_page->m_data)->DrawGauge();
  }
}

void ScreenPosKeyLeft(Ev *ev, CModule *module, ScenePlayer *c) {
  Scene *m = c->m_scene;
  int code = ev->val;
  Display *g = gDisplay;
  GameSettings *o = (GameSettings *)m->m_shared;

  if (code == 0xFE) {
    if (--o->m_screenX < -10) {
      o->m_screenX = -10;
    }
    g->m_x = o->m_screenX;
    g->ApplySettings();
  }
}

void ScreenPosKeyRight(Ev *ev, CModule *module, ScenePlayer *c) {
  Scene *m = c->m_scene;
  int code = ev->val;
  Display *g = gDisplay;
  GameSettings *o = (GameSettings *)m->m_shared;

  if (code == 0xFE) {
    if (++o->m_screenX > 20) {
      o->m_screenX = 20;
    }
    g->m_x = o->m_screenX;
    g->ApplySettings();
  }
}

void ScreenPosKeyUp(Ev *ev, CModule *module, ScenePlayer *c) {
  Scene *m = c->m_scene;
  int code = ev->val;
  Display *g = gDisplay;
  GameSettings *o = (GameSettings *)m->m_shared;

  if (code == 0xFE) {
    if (--o->m_screenY < 0) {
      o->m_screenY = 0;
    }
    g->m_y = o->m_screenY;
    g->ApplySettings();
  }
}

void ScreenPosKeyDown(Ev *ev, CModule *module, ScenePlayer *c) {
  Scene *m = c->m_scene;
  int code = ev->val;
  Display *g = gDisplay;
  GameSettings *o = (GameSettings *)m->m_shared;

  if (code == 0xFE) {
    if (++o->m_screenY > 40) {
      o->m_screenY = 40;
    }
    g->m_y = o->m_screenY;
    g->ApplySettings();
  }
}

/* The sound options' keys. */
void MenuScreenPosStart(Scene *m, int) {
  m->SetKey(1, 0, ScreenPosKeyUp);
  m->SetKey(2, 0, ScreenPosKeyDown);
  m->SetKey(4, 0, ScreenPosKeyLeft);
  m->SetKey(3, 0, ScreenPosKeyRight);
  m->m_image = 1;
  InputSetPortCount(1);
  m->m_light = 0x85;
}

void MenuScreenPosClose(Scene *m, int b) {
  Display *g;
  GameSettings *o;

  m->m_light = 0x84;
  g = gDisplay;
  if (!b) {
    o = (GameSettings *)(m->m_varSaved + m->m_localWords * 4 + 8);
  } else {
    o = (GameSettings *)m->m_shared;
  }
  g->m_x = o->m_screenX;
  g->m_y = o->m_screenY;
  g->ApplySettings();
  InputSetPortCount(2);
}

void MenuActionSndMasterCb(Scene *s, int why, Widget *w) {
  gSndPreviewMaster = 1;
  MenuActionSndCb(s, why, w);
}

void MenuActionSndCb(Scene *s, int why, Widget *w) {
  gSndPreviewVolume = *(u16 *)((WidgetStepper *)w)->m_var;
  if (why == 3) {
    gSndPreviewOn = 1;
  }
}

/* The menu's music: started, at the options' volume, or stopped. */
void SndPreviewUpdate(void) {
  int t = gTimer.m_now.m_t;

  if (gSndPreviewOn) {
    if ((u32)(t - gSndPreviewStopTime) > 100) {
      int vol = 0x3F;
      int h;

      if (!gSndPreviewMaster) {
        vol = gSndPreviewVolume * 63 / 100;
      }
      SfxSetVolume(4, vol);
      h = gSndPreview;
      if (h == -1) {
        h = gSndPreview = SfxPlay(10, 0x7F);
      }
      gSndWorld.SetVolume(h, 0x7F);
    }
  } else {
    SfxStop(gSndPreview);
    gSndPreview = -1;
    gSndPreviewStopTime = t;
  }
  gSndPreviewOn = 0;
  gSndPreviewMaster = 0;
}

void SndPreviewStop(void) {
  gSndPreviewMaster = 0;
  gSndPreviewOn = 0;
  SfxStop(gSndPreview);
  gSndPreview = -1;
}

void MenuSoundHandle(Scene *m) {
  SoundSettingsApply(&((GameSettings *)m->m_shared)->m_sound);
  SndPreviewUpdate();
}

void MenuSoundClose(Scene *m, int b) {
  GameSettings *p;

  if (!b) {
    p = (GameSettings *)(m->m_varSaved + m->m_localWords * 4 + 8);
  } else {
    p = (GameSettings *)m->m_shared;
  }
  SoundSettingsApply(&p->m_sound);
  SndPreviewStop();
}

void MenuOptionHandle(Scene *m) {
  SoundSettingsApply((SoundSettings *)(m->m_varBuf + 0x40));
  SndPreviewUpdate();
}

// The address passed is set in both branches: the two sets are merged into
// one la after the join (cross-jumping, after combine), so the 0xE0 stays an
// addiu of its own in the call's delay slot, as the original's. Set once
// after the if, GCC folds the offset into the la. The copies' address is one
// la in each branch (gGameState is small data to this file).
/* Seven words saved, or restored. */
void MenuOptionClose(Scene *m, int b) {
  u8 *p = m->m_varBuf;
  u8 *q;

  if (!b) {
    *(SoundSettings *)(p + 0x40) = gGameState.m_settings.m_sound;
    q = (u8 *)&gGameState.m_settings;
  } else {
    gGameState.m_settings.m_sound = *(SoundSettings *)(p + 0x40);
    q = (u8 *)&gGameState.m_settings;
  }
  SoundSettingsApply((SoundSettings *)(q + 0xE0));
  SndPreviewStop();
}

/* The pointer on the card screen: the line from the selected slot's object
 * to the cursor's, and the cursor's colour by whether the slot is used. */
// The link not in a do { } while (0): in one, the link word and
// the shifted pointer took $a0 and $v1 where the original has $a1 and $a0.
void MenuWorldEndDraw(Scene *m) {
  ScenePage *n;

  if (m->m_state == 1 || m->m_state == 4) {
    n = m->m_prev;
  } else {
    n = m->m_page;
  }
  if (!strnicmp(n->m_name, gWorldPagePrefix, 5)) {
    WorldPage *s = (WorldPage *)n->m_data;
    Cobjet *from = n->m_objects->Find(gWorldBlk2Item, 6);
    Cobjet *to = n->m_objects->Find(gWorldT0Item, 4);
    SceneList *r = n->FindList(gWorldTabInt03Name);
    Cobjet *cur = n->m_objects->Find(gWorldMotoItem, 6);
    WidgetList *k = n->GroupList(1, 0);
    Cobjet *at;
    DVECTOR pt[2];
    u_long *p;

    if (s) {
      s->m_next = k->m_focus;
    }
    at = k->m_widgets[k->m_focus]->m_object;
    ((CobjetVFonts *)to)->m_text->m_model =
        ((CobjetVFonts *)at)->m_text->m_model;
    if (((int *)r->m_data)[k->m_focus]) {
      n->SetSprite(cur, 0x442FD9B);
    } else {
      n->SetSprite(cur, 0x2F6FAE58);
    }
    {
      DVECTOR *pa = &pt[0];
      DVECTOR *pb;

      Cobjet::ScreenPosition(&gCamera->m_view, from, (long *)pa);
      pb = &pt[1];
      Cobjet::ScreenPosition(&gCamera->m_view, at, (long *)pb);
      p = (u_long *)gPacketNext;
      p[0] = 0x06000000;
      p[6] = GPU_POLYLINE_END;
      p[1] = (GPU_LINE_F4 << GPU_CODE_SHIFT | 0xFFFFFF);
      p[2] = ((pt[1].vx - 2) & 0xFFFF) | ((pb->vy - 1) << 16);
      p[3] = ((pb->vy - 1) << 16) | 0x118;
      p[4] = (pa->vy << 16) | 0x118;
      p[5] = ((pt[0].vx + 12) & 0xFFFF) | (pa->vy << 16);
    }
    ADD_PRIM(gOt + 1, gPacketNext);
    gPacketNext += 0x1C;
  }
}

/* The sprite's frame drawn, if it changed. */
void MenuWorldDisp(Scene *m) {
  ScenePage *n;
  WorldPage *s;

  if (m->m_state == 1 || m->m_state == 4) {
    n = m->m_prev;
  } else {
    n = m->m_page;
  }
  s = (WorldPage *)n->m_data;
  if (s) {
    int i = s->m_next;

    if (i != s->m_shown) {
      s->m_work.DecodePicture(s->m_pics[i], 0, s->m_x, s->m_y, s->m_masks[i]);
      s->m_shown = i;
    }
  }
}

/* The sprite's frame drawn from its second half, if it changed. */
void MenuSrDisp(Scene *m) {
  ScenePage *n;
  WorldPage *s;

  if (m->m_state == 1 || m->m_state == 4) {
    n = m->m_prev;
  } else {
    n = m->m_page;
  }
  s = (WorldPage *)n->m_data;
  if (s) {
    int i = s->m_next;

    if (i != s->m_shown) {
      s->m_work.DecodePicture(s->m_pics2[i], 0, s->m_x, s->m_y, s->m_masks2[i]);
      s->m_shown = i;
    }
  }
}

void MenuWorldOpen(Scene *m, int) {
  ScenePage *n = m->m_page;
  GameSettings *o = (GameSettings *)m->m_shared;
  WorldPage *s = (WorldPage *)n->m_data;
  SceneList *r;
  PageEvent *y;
  int k;

  n->FindList(gWorldSelWorldName);
  s->m_shown = -1;
  if (!o->m_twoPlayers) {
    k = o->m_pageButton[6];
    r = n->FindList(gWorldSelWorldName);
  } else {
    k = o->m_pageButton[7];
    r = n->FindList(gWorldSelWorld2Name);
  }
  if (k) {
    y = n->FindEventSeq(((char (*)[32])r->m_data)[k - 1]);
    y->m_seq->Start(1, 0, -1);
  } else {
    y = n->FindEventSeq((char *)r->m_data);
    y->m_seq->Start(1, 1, -1);
  }
}

void MenuDragsterOpen(Scene *m, int) {
  WorldPage *s = (WorldPage *)m->m_page->m_data;

  DrawSync(0);
  s->m_work.DecodePicture(s->m_pics2[17], 1, s->m_x, s->m_y, s->m_masks2[17]);
  s->m_work.DecodePicture(s->m_pics2[16], 1, s->m_x2, s->m_y2, s->m_masks2[16]);
}

void MenuTrialOpen(Scene *m, int) {
  WorldPage *s = (WorldPage *)m->m_page->m_data;

  DrawSync(0);
  s->m_work.DecodePicture(s->m_pics2[12], 1, s->m_x, s->m_y, s->m_masks2[12]);
  s->m_work.DecodePicture(s->m_pics2[11], 1, s->m_x2, s->m_y2, s->m_masks2[11]);
}

void MenuTrafficOpen(Scene *m, int) {
  WorldPage *s = (WorldPage *)m->m_page->m_data;

  DrawSync(0);
  s->m_work.DecodePicture(s->m_pics2[15], 1, s->m_x, s->m_y, s->m_masks2[15]);
  s->m_work.DecodePicture(s->m_pics2[14], 1, s->m_x2, s->m_y2, s->m_masks2[14]);
}

/* The game's state set up once: counters, the cards, the tracks' laps. */
// gDisplayTable and gGameState are small data (gGameState from -G5956), so
// their addresses are one la at each use, as the original's. The counter's
// result is held in a local and stored after the two flags (0 first): stored
// straight from the call, the last call's stack arguments came out in other
// registers and order.
int GameSetup(void) {
  int r;

  SfxInit();
  CobjetAngles::Clear();
  gUnreadGameSetupWord = 0;
  gHudVisibleList = new HudList;
  gHudVisibleList->Alloc(0x40);
  gHudTextObjects.Alloc(0x10, 0x400);
  r = DbLoad();
  gGameState.SetFlagPtrs();
  if (r) {
    if (gTrackList->m_count == 0x12) {
      int i;

      for (i = 0; i < 0x12; i++) {
        gTrackTypes[i] = gTrackList->m_tracks[i].m_class;
      }
    }
    int t = gDisplayTable.Find(gDisplayTable.Get(0));
    gGameState.m_demo = 0;
    gGameState.m_bonus = -1;
    gCardPagesDisplay = t;
    r = gMr3ModuleRunner.Post(2, -1, ModuleMsg::WHAT_CREATE, CModule::KIND_MENU,
                              2, &gCardPagesDisplay,
                              CModule::FLAG_ACTIVE | CModule::FLAG_VISIBLE |
                                  CModule::FLAG_INPUT) != 0;
  }
  return r;
}

/* A data file's name (Data\DB_D_n.sdf), made by its first user. */
char *DbFileName(void) {
  if (!gDbFileName) {
    int v;

    gDbFileName = new char[16];
    strncpy(gDbFileName, gDbFileNameFormat, 16);
    gDbFileName[15] = 0;
    gDbFileName[8] = 'D';
    if (gBootInfo && gBootInfo->m_magic == 0x12345670) {
      v = gBootInfo->m_languageB;
    } else {
      v = (u8)gDefaultLanguage[0];
    }
    gDbFileName[10] = v + '0';
  }
  return gDbFileName;
}

char *RecordNameInit(char *p) {
  *p = 0;
  return p;
}

/* A name of up to three characters copied. */
int RecordNameSet(char *d, char *s) {
  int r = 0;

  if (s && *(s8 *)s) {
    if (strlen(s) < 4) {
      strncpy(d, s, 4);
      d[3] = 0;
      r = 1;
    }
  }
  return r;
}

Record::Record() {
  RecordNameInit(m_name);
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

  for (i = 4; i >= 0; i--) {
    m_best[i].Clear();
  }
}

void RecordTable::ClearOne() { m_one.Clear(); }

void RecordTable::Clear() {
  ClearBest();
  ClearOne();
}

void RecordTable::ClearRacers() {
  int i = 5;
  Record *e = m_best;

  for (; i != 0; i--) {
    e->ClearRacer();
    e++;
  }
  m_one.ClearRacer();
}

/* The file's end (the old chunk_71): the records' insertions
 * (RecordTable::Insert, RecordTable::SetOne) and the data file (DbLoad), then
 * the file's data and .sbss (docs/matching/issue-72-langimg-chunk71.md) */

extern short gSndPreviewVolume;
extern int
    gUnreadCardPagesWord; // after it in this file's .sbss; nothing reads it
extern int gCardPagesDisplay;
extern char *gDbFileName;
char *DbFileName(void);
// (uninitialized: this file's .sbss, in this order, docs/data_map.md ".bss")
short gSndPreviewVolume;
int gUnreadCardPagesWord;
int gCardPagesDisplay;

int DbLoad(void);
extern int gSndPreviewStopTime;
extern char gWorldSelWorldName[], gWorldSelWorld2Name[];
extern char gWorldPagePrefix[], gWorldBlk2Item[], gWorldT0Item[],
    gWorldTabInt03Name[], gWorldMotoItem[];

/* A value put in the group's table of five in its order, the entries after
 * it moved down one; 0 if it doesn't go in. */
// The two searches are the same shape, a first compare and a do-while (a while
// or a for is rotated, the counter's increment duplicated): the ascending one
// compares the value the -1 test read (x), the descending one reads its first
// entry again. Written with gotos, the ascending loop let CSE follow the jump
// into the descending one and reuse that value, which only
// -fno-cse-follow-jumps undid. The copy loop has its own `if (i < 4)`: with
// only the for's guard, j = 4 is set before the guard's branch and takes its
// delay slot, where the original has r = 1.
int RecordTable::Insert(u32 a, char *name, int d, int e) {
  int r = 0;

  if (a != (u32)-1) {
    int i = 0;
    Record *p = m_best;
    int j;
    u32 x;

    if (~p->m_value) {
      if (m_lowFirst) {
        x = p->m_value;
        if (x < a) {
          do {
            p++;
            if (++i >= 5) {
              goto out;
            }
            x = p->m_value;
          } while (~x && x < a);
        }
      } else {
        if (a < (u32)p->m_value) {
          do {
            p++;
            if (++i >= 5) {
              goto out;
            }
            x = p->m_value;
          } while (~x && a < x);
        }
      }
    }
    if (i < 5) {
      r = 1;
      if (i < 4) {
        for (j = 4; i < j; j--) {
          Record *q = &m_best[j];

          q->m_value = q[-1].m_value;
          q->m_nameWord = q[-1].m_nameWord;
          q->m_racer = q[-1].m_racer;
          q->m_grid = q[-1].m_grid;
        }
      }
      m_best[i].m_grid = d;
      m_best[i].m_value = a;
      m_best[i].m_racer = e;
      // the name's word stored through m_name: as m_nameWord (the union's
      // member) the stores are scheduled otherwise (94 instructions)
      *(int *)m_best[i].m_name = *(int *)name;
    }
  }
out:
  return r;
}

/* The last entry set, if it's empty or the value goes the group's way. */
int RecordTable::SetOne(u32 a, char *name, int d, int e) {
  int r = 0;
  u32 t = m_one.m_value;

  if (t == (u32)-1 || (a < t && m_lowFirst) || (t < a && !m_lowFirst)) {
    m_one.m_value = a;
    m_one.m_grid = d;
    m_one.m_racer = e;
    m_one.m_nameWord = *(int *)name;
    r = 1;
  }
  return r;
}

/* The data file (Data\DB_D_n.sdf, DbFileName) loaded, its 11 roots to these
 * globals. */
int DbLoad(void) {
  void *t[11];
  void **p = t;

  t[0] = &gTeams;
  t[1] = &gTeamNames;
  t[2] = Championship::s_all;
  t[3] = &gSeriesTable;
  t[4] = &gTrackTypes;
  t[5] = &gPlacePoints;
  t[6] = &gDemoReplays;
  t[7] = &gDbTexts;
  t[8] = &gKernTables;
  t[9] = &gTrackList;
  t[10] = &gDefaultRecords;
  DbFileName();
  return Sdf::Load(gDbFileName, p, 11, 0, 0, 0, 0) != 0;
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
int gSndPreview = -1;
int gSndPreviewStopTime = 0;
s8 gSndPreviewOn = 0;
s8 gSndPreviewMaster = 0;
WorldPage *gWorldPage = 0;
char gWorldPagePrefix[] = "WORLD";
char gWorldBlk2Item[] = "f_blk2";
char gWorldT0Item[] = "f_t0";
char gWorldTabInt03Name[] = "TabInt03";
char gWorldMotoItem[] = "f_MOTO";
char gWorldSelWorldName[] = "SelWorld";
char gWorldSelWorld2Name[] = "SelWorld2";
int gUnreadSndPreviewWords[2] = {-1, 0}; // nothing reads it

s8 gGameInitDone = 0; // set to 1 by GameInit; nothing reads it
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
    {0, gGameModeFreeStyleName},    {1, gGameModeTrafficName},
    {2, gGameModeTrialName},        {3, gGameModeDragsterName},
    {4, gGameModeQuickArcadeName},  {5, gGameModeTrainingName},
    {6, gGameModeTimeAttackName},   {7, gGameModeSingleRaceName},
    {8, gGameModeChampionshipName}, {9, gGameModeTrainingWithShadowName},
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
char *gDbFileName = 0;
char gDbFileNameFormat[] = "Data\\DB_X_X.sdf";
