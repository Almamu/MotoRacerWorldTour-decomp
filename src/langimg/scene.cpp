#include "common.h"
#include "input.h"
#include "langimg/camera.h"
#include "langimg/cobjet.h"
#include "langimg/cobjetmotion.h"
#include "langimg/display.h"
#include "langimg/envmap.h"
#include "langimg/font.h"
#include "langimg/frame.h"
#include "langimg/frustum.h"
#include "langimg/loading.h"
#include "langimg/menu.h"
#include "langimg/mesh.h"
#include "langimg/picture.h"
#include "langimg/screen.h"
#include "langimg/script.h"
#include "langimg/seq.h"
#include "langimg/sprite.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/vecmath.h"
#include "langimg/vrm.h"
#include <libgpu.h>
#include <libgte.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The scene (Scene): its set-up, state, draw, frame, pages and keys, from
 * Scene::SetupEnd (after the pages' file, scenepage.cpp, itself after the
 * widgets', widget.cpp) to Scene::GetKey. Its functions run across the old
 * 8 KB cuts (Scene::Begin/Scene::SetState, Scene::BackKey/Scene::Disp,
 * Scene::GetKey/Scene::BindPages), and nothing marks a file's end before
 * CModule's vtable (chunk_23). The scene's other objects, for their flags:
 * chunk_22b (the records, -fno-gcse) and chunk_23. GCC 2.91.66, -G1024, split
 * addresses, -fmove-all-movables -fwritable-strings (docs/source_files.md,
 * docs/matching/issue-19-langimg-chunk18.md). */

void Scene::SetupEnd() {}

void Scene::Init(SceneKeys *keys, SceneBindings *b, int *src, unsigned int size,
                 int reuse) {
  m_keys = keys;
  m_bindings = b;
  m_sharedSrc = src;
  SetState(src, size, 0, reuse, 0);
  m_frustum = new Frustum;
  m_frustum->Setup(0, 0, m_fog, m_fog, 0, 0x50, 0, 0, 0, 0);
}

void Scene::Begin(int *src, unsigned int size, int c) {
  int i;

  if (src) {
    SetState(src, size, (u32)-1, 1, 1);
  }
  if (c) {
    for (i = 0; i < m_startCount; i++) {
      if (m_starts[i].m_cond->Eval()) {
        m_page = m_starts[i].m_page;
        // memcpy called as void, as Scene::Begin was built (its result unused)
        ((void (*)(void *, const void *, size_t))memcpy)(
            m_history, m_starts[i].m_history, m_starts[i].m_depth * 4 - 1);
        m_depth = m_starts[i].m_depth - 1;
        return;
      }
    }
  }
}

/* The old chunk_21, from Scene::SetState. */
/* A scene (chunk_23's named object with its items): the items' history,
 * found by name, and its buffers (docs/matching/issue-22-langimg-chunk21.md).
 */

extern char gCurALSelectName[], gCurALUnSelectName[];
extern char gPageCallerFormat[];

extern char gCamMotionName[];
extern int gSceneOverlayOn;
extern int gBlinkTime;

void Scene::SetState(int *src, unsigned int size, unsigned int size2, int reuse,
                     int copy) {
  int n;

  if (size2 != (u32)-1 && !reuse) {
    m_localWords = size2 >> 2;
  }
  m_sharedWords = size >> 2;
  n = m_sharedWords + m_localWords + 2;
  if (!reuse) {
    m_varBuf = new u8[n * 4];
    memset(m_varBuf, 0, (m_sharedWords + m_localWords + 2) * 4);
    m_varSaved = new u8[n * 4];
    memset(m_varSaved, 0, (m_sharedWords + m_localWords + 2) * 4);
  }
  m_shared = (int *)(m_varBuf + (m_localWords + 2) * 4);
  if (!reuse || copy) {
    memcpy(m_shared, src, m_sharedWords * 4);
  }
  memcpy(m_varSaved + ((m_localWords + 2) << 2), m_shared, m_sharedWords << 2);
}

void Scene::Free(int a, int copy) {
  if (!(m_flags & FLAG_FREED)) {
    m_flags |= FLAG_FREED;
    if (copy) {
      SaveState();
    }
    if (m_colours) {
      delete[] m_colours;
      m_colours = 0;
    }
    if (m_frustum) {
      delete m_frustum;
      m_frustum = 0;
    }
  }
}

void Scene::SaveState() { memcpy(m_sharedSrc, m_shared, m_sharedWords * 4); }

SceneList *Scene::FindList(const char *name) {
  SceneList *names = 0;
  SceneList *l;

  for (l = m_lists; l; l = l->m_next) {
    if (!stricmp(l->m_name, name)) {
      names = l;
      break;
    }
  }
  return names;
}

// The file's data, each piece before the first function that reads it. The
// strings are named: Scene::Frame reads "" and "NULL" twice each, and the data
// has them once (the file's literals aren't merged). The extern declarations
// above come first, so GCC doesn't take the short ones for small data.
int gSceneOverlayOn = 1;
char gCamMotionName[] = "CamMotion";

void Scene::Draw(int state) {
  Display *display;

  if (m_flags & FLAG_FREED) {
    return;
  }
  display = gDisplayTable.GetDisplay(state);
  if (display) {
    Screen *cam = (Screen *)gDisplay->SelectScreen(m_screen);
    Camera *v = cam->m_camera;
    ScenePage *page;

    if (m_state == STATE_CLOSING || m_state == STATE_OPEN_DONE) {
      page = m_prev;
    } else {
      page = m_page;
    }
    if (page && v) {
      CobjetCameraMotion *p =
          (CobjetCameraMotion *)page->m_objects->Find(gCamMotionName, 9);
      Cobjet *object;
      CobjetList *l;
      Vector3 *fp;
      int d;

      m_frustum->SetLens(&cam->m_lens);
      object = p;
      m_frustum->SetView(m_fog << 12, p->m_lensAngle * 326 / 4096, 0x800, 0);
      cam->UpdateLens();
      if (p->m_matp) {
        Vector3 t;

        v->m_matrix = *p->m_matp;
        {
          Matrix *mp = p->m_matp;
          int x = mp->t[0];
          int y = mp->t[1];
          int z = mp->t[2];

          t.vx = x;
          t.vy = y;
          t.vz = z;
        }
        fp = &v->m_pos;
        fp->Set(t);
      } else {
        SVector r;
        Vector3 t;

        object->GetAngles(&r);
        v->m_matrix.RotationYXZ(&r);
        t = (object)->m_pos;
        fp = &v->m_pos;
        fp->Set(t);
      }
      v->SetView();
      v->SetLook();
      {
        Matrix m = v->m_inverse;

        ((Vector3 *)m.t)->Set(v->m_pos);
        m_frustum->Transform(&m);
      }
      if (page->m_onDraw) {
        page->m_onDraw(this);
      }
      gDisplay->SelectScreen(m_screen);
      l = page->m_objects;
      d = page->m_flat;
      if (d) {
        int n = (l)->m_count;
        Cobjet **o = (l)->m_items;

        if (n > 0) {
          do {
            if (*o && ((*o)->m_flags & 0x41)) {
              ((Cobjet2dVFonts *)*o)->Draw();
            }
            n--;
            o++;
          } while (n);
        }
      }
      if ((m_page)->m_fog >= 0) {
        int n = (l)->m_count;
        Cobjet **oo = (l)->m_items;

        if (n > 0) {
          do {
            Cobjet *o = *oo;

            if (o && !(o->m_flags & 1)) {
              Model *e = o->GetModel();

              if (e) {
                ModelMesh *m = e->m_mesh;

                if (m) {
                  Vector3 pos = o->m_pos;
                  int depth;

                  if (!m_frustum->Frustum::Contains(&pos, m->m_radius,
                                                    m_fog << 12, &depth)) {
                    o->m_flags &= ~0x10;
                    goto next;
                  }
                }
                o->m_flags |= 0x10;
              }
            }
          next:
            n--;
            oo++;
          } while (n);
        }
      } else {
        l->SetFlags(0x10, 0, 0, 0x10000);
      }
      l->Draw(0, (l)->m_count);
      if (page->m_onEndDraw) {
        page->m_onEndDraw(this);
      }
      if (m_overlay && gSceneOverlayOn && m_overlay->m_count) {
        m_overlay->SetFlags(0x10, 0, 0, 0x10000);
        m_overlay->Draw(0, m_overlay->m_count);
      }
    }
  }
  m_layer.Draw();
  display->SelectScreen(0);
  DrawButtons();
  gBlinkTime += gTimer.m_elapsed;
}

/* The colour zone off (0), set from the table (1) or fading (2, 3). */
void Scene::SetLayer(int mode, SceneLayerSet *set) {
  SceneLayer *layer;

  switch (mode) {
  case SceneLayer::MODE_OFF:
    m_layer.m_mode = SceneLayer::MODE_OFF;
    break;
  case SceneLayer::MODE_TILES:
    if (m_colours) {
      int topLeft = 0;
      int topRight = 0;
      int bottomLeft = 0;
      int bottomRight = 0;

      if (set->m_colour0 >= 0 && set->m_colour0 < m_colourCount) {
        topLeft = m_colours[set->m_colour0];
      }
      if (set->m_colour1 >= 0 && set->m_colour1 < m_colourCount) {
        topRight = m_colours[set->m_colour1];
      }
      if (set->m_colour2 >= 0 && set->m_colour2 < m_colourCount) {
        bottomLeft = m_colours[set->m_colour2];
      }
      if (set->m_colour3 >= 0 && set->m_colour3 < m_colourCount) {
        bottomRight = m_colours[set->m_colour3];
      }
      layer = &m_layer;
      layer->SetTiles(topLeft, topRight, bottomLeft, bottomRight);
      {
        int x = set->m_speedX;
        int y = set->m_speedY;

        layer->m_speedX = x;
        layer->m_speedY = y;
      }
    }
    break;
  case SceneLayer::MODE_COLOURS:
  case SceneLayer::MODE_COLOURS_UNDRAWN: {
    int colours[4];

    colours[0] = set->m_colour0;
    colours[1] = set->m_colour1;
    colours[2] = set->m_colour2;
    colours[3] = set->m_colour3;
    layer = &m_layer;
    layer->SetColours(mode, &colours[0], &colours[1], &colours[2], &colours[3]);
    {
      int topLeft = set->m_speedX;
      int topRight = set->m_speedY;

      layer->m_speedX = topLeft;
      layer->m_speedY = topRight;
      {
        int x = set->m_cellW;
        int y = set->m_cellH;

        layer->m_cellW = x;
        layer->m_cellH = y;
      }
    }
    break;
  }
  }
}
// and item in each other's registers.
extern int
    gSceneKeyTaken[2]; // by player: its press or back key handled this frame
extern char gLightMotionName[];   // "LightMotion"
extern char gHookCloseFormat[];   // "%sCLOSE"
extern s8 gEmptyName[];           // ""
extern char gNullSeqName[];       // "NULL"
extern char gHookPreOpenFormat[]; // "%sPREOPEN"
extern char gHookOpenFormat[];    // "%sOPEN"
extern char gHookStartFormat[];   // "%sSTART"

inline void SceneBindings::FindHook(const char *name, SceneHook **out) {
  int i;

  for (i = 0; i < m_hookCount; i++) {
    if (!stricmp(m_hooks[i].m_name, name)) {
      *out = &m_hooks[i];
      break;
    }
  }
}

// A hook's name: an item's and its step's (in the inline's frame, used by the
// statements after; returned through a copy, as -Wall warns about returning the
// array's own address)
inline char *Scene::HookName(const char *fmt, const char *item) {
  char name[0x40];
  char *p = name;

  sprintf(name, fmt, item);
  return p;
}

// The scene's frame: the light's motion, then the items' change (close the
// next, open the current, start it) and the current item's hooks and sequences
int gSceneKeyTaken[2] = {0, 0};
char gLightMotionName[] = "LightMotion";
char gHookCloseFormat[] = "%sCLOSE";
s8 gEmptyName[] = "";
char gNullSeqName[] = "NULL";
char gHookPreOpenFormat[] = "%sPREOPEN";
char gHookOpenFormat[] = "%sOPEN";
char gHookStartFormat[] = "%sSTART";

void Scene::Frame() {
  ScenePage *page;
  SceneLayer *k;
  ScenePage *cur;
  int started;
  int opened;

  if (m_flags & FLAG_FREED) {
    return;
  }
  if (m_state == STATE_CLOSING) {
    page = this->m_prev;
  } else {
    page = this->m_page;
  }
  if (m_state == STATE_SHOWN) {
    m_page->RunRules(PageRule::PHASE_FRAME);
  }
  m_page->ScenePage::ShowSteppers(this);
  gSceneKeyTaken[0] = 0;
  gSceneKeyTaken[1] = 0;
  if (*m_sharedSrc != *m_shared) {
    *m_sharedSrc = *m_shared;
  }
  k = &m_layer;
  k->SceneLayer::Update();
  Font::BlinkUpdate();
  switch (m_state) {
  case STATE_SHOWN:
  case STATE_TYPING:
    if (m_page == m_prev) {
      m_state = page->m_state;
    }
    break;
  case STATE_LEFT:
  case STATE_TIMED_OUT:
    break;
  }
  if (m_timeLimit != -1) {
    if (m_inputEvents == 0) {
      m_time += gTimer.m_elapsed;
    } else {
      m_time = 0;
    }
    if (m_time > m_timeLimit) {
      m_flags |= FLAG_TIMED_OUT;
    }
  }
  if (m_light != -1) {
    Cobjet *object = page->m_objects->Find(gLightMotionName, 11);
    Vector3 p;

    {
      int i = m_light;

      gEnvMap.m_index = i;
      gEnvMap.m_texture = (VrmTexture *)Vrm::s_table[i];
    }
    p = object->m_pos;
    gEnvMap.m_light.Set(p);
  }
  cur = m_page;
  if (cur != m_prev || (m_flags & (FLAG_TIMED_OUT | FLAG_LEAVE))) {
    switch (m_state) {
    case STATE_SHOWN: {
      m_state = STATE_CLOSING;
      cur->RunRules(PageRule::PHASE_CHANGE);
      started = 0;
      if (m_prev) {
        int kind;
        const s8 *name;
        PageEvent *event;

        ((&this->m_prev->m_seqs)->Find(this->m_prev->m_name))->ResetLinks(-1);
        char n[0x40];
        SceneHook *hook;

        sprintf(n, gHookCloseFormat, this->m_prev->m_name);
        hook = 0;
        m_bindings->FindHook(n, &hook);
        if (hook && hook->m_fn) {
          hook->m_fn(this, (m_flags ^ FLAG_BACK_ONE) & FLAG_BACK_ONE);
        }
        if ((m_flags & FLAG_BACK_ONE) == 0) {
          kind = PageEvent::TYPE_CLOSE_FORWARD;
          name = this->m_prev->m_caller;
        } else {
          kind = PageEvent::TYPE_CLOSE_BACK;
          name = this->m_prev->m_caller;
        }
        event = m_prev->FindEvent(kind, name);
        if (!event) {
          event = m_prev->FindEvent(kind, gEmptyName);
        }
        m_flags &= ~FLAG_OPEN_SEQ;
        if (event && stricmp(event->m_seq->Get(), gNullSeqName)) {
          (&this->m_prev->m_seqs)
              ->Start(event->m_seq, event->m_cont, event->m_back, -1);
          started = 1;
          event->m_seq->Step();
          m_flags |= FLAG_OPEN_SEQ;
        }
        if ((u32)(this->m_prev->m_layer - 2) < 2 && event) {
          int a, b, c, d;

          k->m_fadeTime = event->m_seq->m_duration;
          k->m_fade = 0;
          a = this->m_prev->m_layerSet->m_colour0;
          b = this->m_prev->m_layerSet->m_colour1;
          c = this->m_prev->m_layerSet->m_colour2;
          d = this->m_prev->m_layerSet->m_colour3;
          k->FadeTo(&a, &b, &c, &d);
        }
        if (m_prev && !m_prev->Layer()) {
          SetLayer(0, this->m_prev->m_layerSet);
        }
        m_page->RunRules(PageRule::PHASE_CLOSING);
        if ((m_flags & FLAG_BACK_ONE) == 0) {
          m_page->RunRules(PageRule::PHASE_CLOSING_FORWARD);
        } else {
          m_page->RunRules(PageRule::PHASE_CLOSING_BACK);
        }
        if (started) {
          break;
        }
      } else {
        SetLayer(0, 0);
      }
    }
    case STATE_CLOSING: {
      PageEvent *event;
      SceneHook *hook;

      if (m_prev && this->m_prev->m_seqs.m_results) {
        break;
      }
      opened = 0;
      if (this->m_page->m_fog) {
        m_fog = this->m_page->m_fog;
      } else {
        m_fog = 0xBE;
      }
      m_state = STATE_OPENING;
      if (!(m_flags & FLAG_LEAVE)) {
        m_page->GroupsInit();
      }
      if (m_prev && this->m_prev->m_seqName) {
        Seq *seq = m_seqs.Find(this->m_prev->m_seqName);

        seq->TurnLinks(1, -1);
        seq->FlagObjects(0x180000, 0);
      }
      CobjetAngles::Clear();
      {
        char *n = HookName(gHookPreOpenFormat, this->m_page->m_name);

        hook = 0;
        m_bindings->FindHook(n, &hook);
        if (hook && hook->m_fn) {
          hook->m_fn(this, (m_flags ^ FLAG_BACK_ONE) & FLAG_BACK_ONE);
        }
      }
      if (this->m_page->m_seqName) {
        m_seqs.StartNamed(this->m_page->m_seqName, 0, 0, -1);
      }
      event = 0;
      if (!(m_flags & FLAG_LEAVE)) {
        const s8 *name = 0;
        int kind;

        if ((m_flags & FLAG_BACK_ONE) == 0) {
          kind = PageEvent::TYPE_OPEN_FORWARD;
          if (m_prev) {
            name = this->m_prev->m_caller;
          }
        } else {
          kind = PageEvent::TYPE_OPEN_BACK;
          name = this->m_page->m_caller;
        }
        if (m_page) {
          event = m_page->FindEvent(kind, name);
        }
        if (!event) {
          event = m_page->FindEvent(kind, gEmptyName);
        }
        m_flags &= ~FLAG_OPEN_SEQ;
        if (event && stricmp(event->m_seq->Get(), gNullSeqName)) {
          (&this->m_page->m_seqs)
              ->Start(event->m_seq, event->m_cont, event->m_back, -1);
          opened = 1;
          event->m_seq->Step();
          m_flags |= FLAG_OPEN_SEQ;
        }
      }
      m_page->RunRules(PageRule::PHASE_OPENING);
      // The layer's mode SceneLayer::MODE_COLOURS or MODE_COLOURS_UNDRAWN
      // (the two compares, or a range test, build differently)
      if (m_page && (u32)(this->m_page->m_layer - 2) < 2 && event) {
        int a, b, c, d;

        k->m_fadeTime = event->m_seq->m_duration;
        k->m_fade = 0;
        a = this->m_page->m_layerSet->m_colour0;
        b = this->m_page->m_layerSet->m_colour1;
        c = this->m_page->m_layerSet->m_colour2;
        d = this->m_page->m_layerSet->m_colour3;
        k->FadeTo(&a, &b, &c, &d);
      }
      if (!m_page->Layer()) {
        SetLayer(SceneLayer::MODE_OFF, this->m_page->m_layerSet);
      }
      if ((m_flags & FLAG_BACK_ONE) == 0) {
        m_page->RunRules(PageRule::PHASE_OPENING_FORWARD);
      } else {
        m_page->RunRules(PageRule::PHASE_OPENING_BACK);
      }
      {
        char *n = HookName(gHookOpenFormat, this->m_page->m_name);

        hook = 0;
        m_bindings->FindHook(n, &hook);
        if (hook && hook->m_fn) {
          hook->m_fn(this, (m_flags ^ FLAG_BACK_ONE) & FLAG_BACK_ONE);
        }
      }
      if (opened) {
        break;
      }
    }
    case STATE_OPENING:
      if (!this->m_page->m_seqs.m_results) {
        m_state = STATE_OPEN_DONE;
      }
      break;
    case STATE_OPENED:
      m_prev = cur;
      if (m_flags & FLAG_LEAVE) {
        m_state = STATE_LEFT;
      } else if (m_flags & FLAG_TIMED_OUT) {
        m_state = STATE_TIMED_OUT;
      } else {
        m_state = STATE_SHOWN;
      }
      SetLayer(this->m_page->m_layer, this->m_page->m_layerSet);
      (&this->m_page->m_seqs)
          ->Start((&this->m_page->m_seqs)->Find(this->m_page->m_name), 1, 0,
                  -1);
      if ((m_flags & FLAG_BACK_ONE) == 0) {
        PushHistory();
        memcpy(m_varSaved, m_varBuf, (m_sharedWords + m_localWords + 2) * 4);
      } else {
        memcpy(m_varBuf, m_varSaved, (m_sharedWords + m_localWords + 2) * 4);
      }
      m_flags = (m_flags & ~FLAG_NO_BACK) | (this->m_page->m_noBack << 9);
      {
        char *n = HookName(gHookStartFormat, this->m_page->m_name);
        SceneHook *hook;

        hook = 0;
        m_bindings->FindHook(n, &hook);
        if (hook && hook->m_fn) {
          hook->m_fn(this, (m_flags ^ FLAG_BACK_ONE) & FLAG_BACK_ONE);
        }
      }
      m_flags &= ~FLAG_TIMED_OUT;
      m_flags &= ~FLAG_LEAVE;
      m_flags &= ~FLAG_BACK_JUMP;
      m_flags &= ~FLAG_BACK_ONE;
      break;
    }
  }
  {
    ScenePage *t;

    if (m_state == STATE_CLOSING || m_state == STATE_OPEN_DONE) {
      t = this->m_prev;
    } else {
      t = this->m_page;
    }
    if (t && t->m_onHandle) {
      t->m_onHandle(this);
    }
  }
  if (m_state == STATE_CLOSING) {
    page = this->m_prev;
  } else {
    page = this->m_page;
  }
  if (page) {
    page->m_seqs.Step();
  }
  m_seqs.Step();
}

ScenePage *Scene::FindPage(const char *name) {
  int i = 0;
  ScenePage *page = m_pages;

  do {
    if (!stricmp(page->m_name, name)) {
      return page;
    }
    i++;
    page++;
  } while (i < m_pageCount);
  return 0;
}

/* An item made current by name; two names go back instead. */
char gEndMenuName[] = "EndMenu"; // chunk_23's too
char gGoBackName[] = "GoBack";

ScenePage *Scene::OpenPage(const char *name, int dec) {
  ScenePage *page = 0;

  if (!stricmp(name, gEndMenuName)) {
    m_flags |= FLAG_LEAVE;
  } else if (!stricmp(name, gGoBackName)) {
    Back(1);
  } else {
    page = FindPage(name);
    if (dec) {
      m_depth--;
    }
    if (page) {
      PlaySound(Widget::SOUND_PAGE, m_pageSound);
      m_pageSound = -1;
      m_page = page;
    }
  }
  return page;
}

ScenePage *Scene::SetPage(ScenePage *page, int dec) {
  if (dec) {
    m_depth--;
  }
  m_page = page;
  return page;
}

/* Back n items in the history. */
void Scene::Back(int n) {
  if (!(m_flags & FLAG_BACK_JUMP)) {
    PlaySound(Widget::SOUND_BACK_PAGE, m_backSound);
    m_backSound = -1;
    m_depth -= n;
    if (m_depth > 0) {
      m_page = m_history[m_depth - 1];
      m_flags = (m_flags & ~FLAG_BACK_ONE) | FLAG_BACK_JUMP;
    } else {
      m_depth = 1;
    }
  }
}

void Scene::ClearHistory() { m_depth = 0; }

/* The current item kept in the history. */
void Scene::PushHistory() {
  if (!(m_flags & FLAG_BACK_JUMP) && m_depth < m_pageCount + 1) {
    m_history[m_depth++] = m_page;
  }
}

/* Back one item. */
void Scene::BackOne() {
  if (m_flags & FLAG_BACK_ONE) {
    return;
  }
  if (--m_depth > 0) {
    m_page = m_history[m_depth - 1];
    m_flags = (m_flags | FLAG_BACK_ONE) & ~FLAG_BACK_JUMP;
  } else {
    m_depth = 1;
  }
}

// The value named name, or 0
char gCurALSelectName[] = "_CurALSelect";
char gCurALUnSelectName[] = "_CurALUnSelect";
char gPageCallerFormat[] = "%s@%s";

void Scene::Press(WidgetList *list) {
  ScenePage *page;
  Widget *widget;
  int *p;
  int i;

  if (m_state == STATE_CLOSING || m_state == STATE_OPEN_DONE) {
    page = m_prev;
  } else {
    page = m_page;
  }
  Loading::SetStartPhase(2);
  if (!list || !list->m_count) {
    return;
  }
  widget = list->m_widgets[list->m_focus];
  if ((widget->m_flags & WIDGET_STATE_BITS) != WIDGET_STATE_PRESSABLE) {
    return;
  }
  m_pageSound = widget->m_sounds[4];
  m_backSound = widget->m_sounds[6];
  widget->ControlsPress(page, list, 1);
  p = m_vars.Find(gCurALSelectName);
  m_vars.SlotOf(p)->m_set = 1;
  *p = widget->Selected();
  p = m_vars.Find(gCurALUnSelectName);
  m_vars.SlotOf(p)->m_set = 1;
  *p = widget->Unselected();
  m_flags &= ~FLAG_PAGE_ASKED;
  if (widget->m_scripts) {
    for (i = 0; i < widget->m_scriptCount; i++) {
      widget->m_scripts[i].Eval();
    }
  }
  {
    SceneAction *action = 0;

    m_bindings->FindAction(widget->m_name, &action);
    if (action && action->m_fn) {
      action->m_fn(this, SceneAction::WHY_PRESSED, widget);
    }
  }
  if (widget->m_action != Widget::ACTION_SCRIPTS &&
      widget->m_action != Widget::ACTION_STEP) {
    PlaySound(Widget::SOUND_PRESS, widget->m_sounds[Widget::SOUND_PRESS]);
  }
  switch (widget->m_action) {
  case Widget::ACTION_PAGE:
    if (!page->m_callerFromList) {
      strcpy((char *)page->m_caller, widget->m_name);
    } else {
      strcpy((char *)page->m_caller, widget->SelectedName(page));
    }
    if (((WidgetPage *)widget)->m_suffix) {
      char buf[0x40];

      for (i = 0; (u32)i < strlen((char *)page->m_caller); i++) {
        if (page->m_caller[i] == '_') {
          break;
        }
      }
      sprintf(buf, gPageCallerFormat, ((WidgetPage *)widget)->m_page,
              page->m_caller + i + 1);
      OpenPage(buf, ((WidgetPage *)widget)->m_replace);
    } else {
      OpenPage(((WidgetPage *)widget)->m_page,
               ((WidgetPage *)widget)->m_replace);
    }
    break;
  case Widget::ACTION_SET:
    page->GroupShow(((WidgetSet *)widget)->m_shownGroup,
                    WidgetList::SHOW_UNFOCUSED, 0, 1, -1, 1);
    page->RunRules(PageRule::PHASE_LIST_CHANGED);
    page->m_groups[((WidgetSet *)widget)->m_groupIndex].m_value =
        ((WidgetSet *)widget)->m_groupIndex;
    page->GroupShow(((WidgetSet *)widget)->m_shownGroup,
                    WidgetList::SHOW_FOCUSED, 0, 1, -1, 1);
    PlaySound(Widget::SOUND_SET, widget->m_sounds[Widget::SOUND_SET]);
    break;
  case Widget::ACTION_BACK:
    Back(((WidgetBack *)widget)->m_count);
    break;
  case Widget::ACTION_LEAVE:
    m_flags |= FLAG_LEAVE;
    break;
  }
}

void Scene::BackKey(WidgetList *list) {
  ScenePage *page;
  Widget *widget;
  int *p;

  if (m_state == STATE_CLOSING || m_state == STATE_OPEN_DONE) {
    page = m_prev;
  } else {
    page = m_page;
  }
  if (!list || !list->m_count || !(widget = list->m_widgets[list->m_focus])) {
    return;
  }
  if (m_depth >= 2) {
    PlaySound(Widget::SOUND_BACK, widget->m_sounds[Widget::SOUND_BACK]);
  }
  p = m_vars.Find(gCurALSelectName);
  m_vars.SlotOf(p)->m_set = 1;
  *p = widget->Selected();
  p = m_vars.Find(gCurALUnSelectName);
  m_vars.SlotOf(p)->m_set = 1;
  *p = widget->Unselected();
  switch (widget->m_action) {
  case Widget::ACTION_SCRIPTS:
  case Widget::ACTION_PAGE:
  case Widget::ACTION_BACK:
  case Widget::ACTION_LEAVE:
    BackOne();
    if (!page->m_callerFromList) {
      strcpy((char *)page->m_caller, widget->m_name);
    } else {
      strcpy((char *)page->m_caller, widget->SelectedName(page));
    }
    break;
  case Widget::ACTION_SET:
    break;
  }
}

// A zero word after the jump tables above, which ends this part's .rodata on
// 8 (nothing reads it)
extern const int gSceneRodataPad __attribute__((section(".rodata"))) = 0;

/* The old chunk_22, from Scene::Disp, to the scene's records (chunk_22b,
 * -fno-gcse) (docs/matching/issue-23-langimg-chunk22.md). */
extern int gSceneKeyTakenUnsized[] asm(
    "gSceneKeyTaken"); // gSceneKeyTaken without its size, not small data:
                       // Scene::KeyClear builds its address with lui

int Scene::Disp(Scene *scene) {
  if (scene) {
    ScenePage *page;

    if (scene->m_state == Scene::STATE_CLOSING ||
        scene->m_state == Scene::STATE_OPEN_DONE) {
      page = scene->m_prev;
    } else {
      page = scene->m_page;
    }
    if (page && page->m_onDisp) {
      page->m_onDisp(scene);
    }
  }
  return 1;
}

/* An entry of a named list, by number. */
int Scene::ScriptPageDLInt(void *ctx, int *stack, int) {
  Scene *scene = (Scene *)ctx;
  int value = 0;
  ScenePage *page;
  int i;
  char buf[24];
  SceneList *names;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  i = stack[-1];
  sprintf(buf, "TabInt%02d", stack[-2]);
  names = page->FindList(buf);
  if (names) {
    value = names->m_words[i];
  }
  return value;
}

int Scene::ScriptIf(void *, int *stack, int) {
  return stack[-3] ? stack[-2] : stack[-1];
}

// Read twice, stored once: a named string, not two literals, defined after
// its readers (with -G1024, defined before them, its 9 bytes would make it
// small data to them and its address one la; the original's lui is apart)
extern char gPageListName[];

int Scene::ScriptChangePage(void *ctx, int *stack, int) {
  Scene *scene = (Scene *)ctx;
  ScenePage *page;
  int flags;
  int condition;
  int i;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  flags = scene->m_flags;
  condition = stack[-2];
  i = stack[-1];
  if (!(flags & Scene::FLAG_PAGE_ASKED) && condition) {
    scene->m_flags = flags | Scene::FLAG_PAGE_ASKED;
    if (i == -1) {
      scene->m_flags = flags | (Scene::FLAG_PAGE_ASKED | Scene::FLAG_LEAVE);
    } else {
      SceneList *names = page->FindList(gPageListName);

      if (names) {
        scene->OpenPage(names->m_names[i], 0);
      }
    }
  }
  return 0;
}

int Scene::ScriptCondChangePage(void *ctx, int *stack, int) {
  Scene *scene = (Scene *)ctx;
  ScenePage *page;
  int flags;
  int condition;
  int i;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  flags = scene->m_flags;
  condition = stack[-3];
  if (!(flags & Scene::FLAG_PAGE_ASKED)) {
    scene->m_flags = flags | Scene::FLAG_PAGE_ASKED;
    if (condition) {
      i = stack[-2];
    } else {
      i = stack[-1];
    }
    if (i == -1) {
      scene->m_flags |= Scene::FLAG_LEAVE;
    } else {
      SceneList *names = page->FindList(gPageListName);

      if (names) {
        scene->OpenPage(names->m_names[i], 0);
      }
    }
  }
  return 0;
}

char gPageListName[] = "PAGELIST";

int Scene::ScriptGoBackPage(void *ctx, int *stack, int) {
  Scene *scene = (Scene *)ctx;
  int flags = scene->m_flags;
  int condition = stack[-1];

  if (!(flags & Scene::FLAG_PAGE_ASKED) && condition) {
    scene->m_flags = flags | Scene::FLAG_PAGE_ASKED;
    scene->Back(1);
  }
  return condition;
}

int Scene::ScriptEndMenu(void *ctx, int *stack, int) {
  Scene *scene = (Scene *)ctx;
  int condition = stack[-1];
  int flags = scene->m_flags;

  if (!(flags & Scene::FLAG_PAGE_ASKED) && condition) {
    scene->m_flags = flags | (Scene::FLAG_PAGE_ASKED | Scene::FLAG_LEAVE);
  }
  return condition;
}

int Scene::ScriptPlaySnd(void *ctx, int *stack, int) {
  Scene *scene = (Scene *)ctx;
  int condition = stack[-2];

  if (condition) {
    scene->PlaySound(-1, scene->m_sounds[stack[-1]]);
  }
  return condition;
}

int Scene::ScriptCondPlaySnd(void *ctx, int *stack, int) {
  Scene *scene = (Scene *)ctx;
  int condition = stack[-3];

  if (condition) {
    scene->PlaySound(-1, scene->m_sounds[stack[-2]]);
  } else {
    scene->PlaySound(-1, scene->m_sounds[stack[-1]]);
  }
  return condition;
}

void Scene::KeyClear(Ev *ev, CModule *module, ScenePlayer *player) {
  int i = player->m_bit;

  // A workaround (docs/decomp.md, "Loop-note workarounds"): the load before the
  // table's address, as the original's, behind an empty do-while (0)'s loop
  // notes
  do {
  } while (0);
  gSceneKeyTakenUnsized[i - 1] = 0;
}

/* Once per player (gSceneKeyTaken): with the key 0xFF in mode 5, the view's
 * three entries' letters stepped up; in mode 0, the entries whose number
 * is the key started. */
void Scene::KeyPress(Ev *ev, CModule *module, ScenePlayer *player) {
  ScenePlayer *keyPlayer = player;
  Scene *scene = keyPlayer->m_scene;
  ScenePage *page;
  int i;
  int flags;
  int value;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  i = 0;
  if (gSceneKeyTaken[keyPlayer->m_bit - 1]) {
    return;
  }
  flags = scene->m_flags;
  value = ev->value;
  if (flags & Scene::FLAG_WAIT_RELEASE) {
    if (value) {
      return;
    }
    scene->m_flags = flags & ~Scene::FLAG_WAIT_RELEASE;
  }
  if (scene->m_state == Scene::STATE_TYPING && value == 0xFF) {
    for (; i < 3; i++) {
      WidgetList *list = page->GroupList(i, keyPlayer->m_bit);

      if (list) {
        if (!(list->m_key.m_players & keyPlayer->m_bit)) {
          return;
        }
        list->TextNext(scene);
      }
    }
  } else {
    if (scene->m_state != Scene::STATE_SHOWN) {
      return;
    }
    for (i = 0; i < 3; i++) {
      WidgetList *list = page->GroupList(i, keyPlayer->m_bit);

      if (list) {
        if (!(list->m_key.m_players & keyPlayer->m_bit)) {
          return;
        }
        if (value == (int)list->m_key.m_key) {
          scene->Press(list);
        }
      }
    }
  }
  scene->SetButtonImage();
  gSceneKeyTaken[keyPlayer->m_bit - 1] = 1;
}

/* As Scene::KeyPress, unless the flag 0x200 is set: the letters stepped
 * down, or Scene::BackKey for each entry and again for those whose number
 * (0xFE for 0xFF) is the key. */
void Scene::KeyBack(Ev *ev, CModule *module, ScenePlayer *player) {
  Scene *scene = player->m_scene;
  ScenePage *page;
  int i;
  int flags;
  int value;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  i = 0;
  flags = scene->m_flags;
  value = ev->value;
  if (flags & Scene::FLAG_NO_BACK) {
    return;
  }
  if (gSceneKeyTaken[player->m_bit - 1]) {
    return;
  }
  if (flags & Scene::FLAG_WAIT_RELEASE) {
    if (value) {
      return;
    }
    scene->m_flags = flags & ~Scene::FLAG_WAIT_RELEASE;
  }
  if (scene->m_state == Scene::STATE_TYPING && value == 0xFF) {
    for (; i < 3; i++) {
      WidgetList *list = page->GroupList(i, player->m_bit);

      if (list) {
        if (!(list->m_key.m_players & player->m_bit)) {
          return;
        }
        list->TextPrev(scene);
      }
    }
  } else {
    if (scene->m_state != Scene::STATE_SHOWN) {
      return;
    }
    for (i = 0; i < 3; i++) {
      WidgetList *list = page->GroupList(i, player->m_bit);

      if (list) {
        int n;

        if (!(list->m_key.m_players & player->m_bit)) {
          return;
        }
        scene->BackKey(list);
        n = list->m_key.m_key;
        if (n == 0xFE) {
          n = EV_PRESSED;
        }
        if (value == n) {
          scene->BackKey(list);
        }
      }
    }
  }
  scene->SetButtonImage();
  gSceneKeyTaken[player->m_bit - 1] = 1;
}

void Scene::KeyLeft(Ev *ev, CModule *module, ScenePlayer *player) {
  Scene *scene = player->m_scene;
  ScenePage *page;
  int flags;
  int value;
  WidgetList *list;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  flags = scene->m_flags;
  value = ev->value;
  if (flags & Scene::FLAG_WAIT_RELEASE) {
    if (value) {
      return;
    }
    scene->m_flags = flags & ~Scene::FLAG_WAIT_RELEASE;
  }
  if (scene->m_state == 8) { // a state nothing sets (Scene::m_state)
    return;
  }
  if (scene->m_state != Scene::STATE_SHOWN) {
    return;
  }
  list = page->GroupList(0, player->m_bit);
  if (list) {
    int n;

    if (!(list->m_key.m_players & player->m_bit)) {
      return;
    }
    n = list->m_key.m_key;
    if (!n) {
      n = EV_PRESSED;
    }
    if (value == n) {
      list->FocusPrev(scene);
    }
  }
  scene->SetButtonImage();
}

void Scene::KeyRight(Ev *ev, CModule *module, ScenePlayer *player) {
  Scene *scene = player->m_scene;
  ScenePage *page;
  int flags;
  int value;
  WidgetList *list;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  flags = scene->m_flags;
  value = ev->value;
  if (flags & Scene::FLAG_WAIT_RELEASE) {
    if (value) {
      return;
    }
    scene->m_flags = flags & ~Scene::FLAG_WAIT_RELEASE;
  }
  if (scene->m_state == 8) { // a state nothing sets (Scene::m_state)
    return;
  }
  if (scene->m_state != Scene::STATE_SHOWN) {
    return;
  }
  list = page->GroupList(0, player->m_bit);
  if (list) {
    int n;

    if (!(list->m_key.m_players & player->m_bit)) {
      return;
    }
    n = list->m_key.m_key;
    if (!n) {
      n = EV_PRESSED;
    }
    if (value == n) {
      list->FocusNext(scene);
    }
  }
  scene->SetButtonImage();
}

void Scene::KeyUp(Ev *ev, CModule *module, ScenePlayer *player) {
  ScenePlayer *keyPlayer = player;
  Scene *scene = keyPlayer->m_scene;
  ScenePage *page;
  int flags;
  int value;
  int mode;
  WidgetList *list;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  flags = scene->m_flags;
  value = ev->value;
  if (flags & Scene::FLAG_WAIT_RELEASE) {
    if (value) {
      return;
    }
    scene->m_flags = flags & ~Scene::FLAG_WAIT_RELEASE;
  }
  mode = scene->m_state;
  if (mode == Scene::STATE_TYPING) {
    list = page->GroupList(1, keyPlayer->m_bit);
    if (list) {
      int step;

      if (!(list->m_key.m_players & keyPlayer->m_bit)) {
        return;
      }
      step = 0;
      switch (value) {
      case EV_PRESSED:
        step = 1;
        scene->m_holdTime = gTimer.m_elapsed;
        break;
      case EV_HELD:
        if (!scene->m_holdTime || scene->m_holdTime > SCENE_REPEAT_DELAY) {
          int repeat = scene->m_repeatTime;

          if (repeat > SCENE_REPEAT_RATE) {
            scene->m_repeatTime = 0;
            step = 1;
            repeat = 0;
          }
          {
            int n = repeat + gTimer.m_elapsed;

            scene->m_holdTime = 0;
            scene->m_repeatTime = n;
          }
        } else {
          scene->m_holdTime += gTimer.m_elapsed;
        }
        break;
      case 0:
        scene->m_holdTime = 0;
        break;
      }
      if (step) {
        list->WidgetList::LetterUp(scene);
        scene->SetButtonImage();
      }
    }
  }
  if (mode == 8) { // a state nothing sets (Scene::m_state)
    return;
  }
  if (mode != STATE_SHOWN) {
    return;
  }
  list = page->GroupList(1, keyPlayer->m_bit);
  if (list) {
    int n;

    if (!(list->m_key.m_players & keyPlayer->m_bit)) {
      return;
    }
    n = list->m_key.m_key;
    if (!n) {
      n = EV_PRESSED;
    }
    if (value == n) {
      list->FocusPrev(scene);
    }
  }
  scene->SetButtonImage();
}

void Scene::KeyDown(Ev *ev, CModule *module, ScenePlayer *player) {
  ScenePlayer *keyPlayer = player;
  Scene *scene = keyPlayer->m_scene;
  ScenePage *page;
  int flags;
  int value;
  int mode;
  WidgetList *list;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  flags = scene->m_flags;
  value = ev->value;
  if (flags & Scene::FLAG_WAIT_RELEASE) {
    if (value) {
      return;
    }
    scene->m_flags = flags & ~Scene::FLAG_WAIT_RELEASE;
  }
  mode = scene->m_state;
  if (mode == Scene::STATE_TYPING) {
    list = page->GroupList(1, keyPlayer->m_bit);
    if (list) {
      int step;

      if (!(list->m_key.m_players & keyPlayer->m_bit)) {
        return;
      }
      step = 0;
      switch (value) {
      case EV_PRESSED:
        step = 1;
        scene->m_holdTime = gTimer.m_elapsed;
        break;
      case EV_HELD:
        if (!scene->m_holdTime || scene->m_holdTime > SCENE_REPEAT_DELAY) {
          int repeat = scene->m_repeatTime;

          if (repeat > SCENE_REPEAT_RATE) {
            scene->m_repeatTime = 0;
            step = 1;
            repeat = 0;
          }
          {
            int n = repeat + gTimer.m_elapsed;

            scene->m_holdTime = 0;
            scene->m_repeatTime = n;
          }
        } else {
          scene->m_holdTime += gTimer.m_elapsed;
        }
        break;
      case 0:
        scene->m_holdTime = 0;
        break;
      }
      if (step) {
        list->WidgetList::LetterDown(scene);
        scene->SetButtonImage();
      }
    }
  }
  if (mode == 8) { // a state nothing sets (Scene::m_state)
    return;
  }
  if (mode != STATE_SHOWN) {
    return;
  }
  list = page->GroupList(1, keyPlayer->m_bit);
  if (list) {
    int n;

    if (!(list->m_key.m_players & keyPlayer->m_bit)) {
      return;
    }
    n = list->m_key.m_key;
    if (!n) {
      n = EV_PRESSED;
    }
    if (value == n) {
      list->FocusNext(scene);
    }
  }
  scene->SetButtonImage();
}

void Scene::KeysInit() {
  SetKey(KEY_MENU, 0, 0);
  m_players[0].m_bit = 1;
  m_players[0].m_scene = this;
  m_keys[0].m_player = &m_players[0];
  SetKey(KEY_UP, 0, KeyUp);
  SetKey(KEY_DOWN, 0, KeyDown);
  SetKey(KEY_LEFT, 0, KeyLeft);
  SetKey(KEY_RIGHT, 0, KeyRight);
  SetKey(KEY_PRESS, 0, KeyPress);
  SetKey(KEY_BACK, 0, KeyBack);
  SetKey(KEY_ANY, 0, KeyClear);
  SetKey(KEY_MENU, 1, 0);
  m_players[1].m_bit = 2;
  m_players[1].m_scene = this;
  m_keys[1].m_player = &m_players[1];
  SetKey(KEY_UP, 1, KeyUp);
  SetKey(KEY_DOWN, 1, KeyDown);
  SetKey(KEY_LEFT, 1, KeyLeft);
  SetKey(KEY_RIGHT, 1, KeyRight);
  SetKey(KEY_PRESS, 1, KeyPress);
  SetKey(KEY_BACK, 1, KeyBack);
  SetKey(KEY_ANY, 1, KeyClear);
  SetButtonImage();
}

/* The state from the view's pairs of entries. */
void Scene::SetButtonImage() {
  ScenePage *page = m_page;
  int i;
  WidgetList *list;

  if (!page) {
    return;
  }
  m_image = 0;
  for (i = 0; i < page->m_views + 1; i++) {
    list = page->GroupList(1, i + 1);
    if (list && list->m_wrap != WidgetList::WRAP_FIXED && list->Active(1)) {
      m_image = 3;
    }
    list = page->GroupList(0, i + 1);
    if (list && list->m_wrap != WidgetList::WRAP_FIXED && list->Active(0)) {
      if (m_image == 3) {
        m_image = 1;
      } else {
        m_image = 2;
      }
    }
  }
}

// The shape is the original's (the id's two calls merged, the element's state
// read through it each time); the second packet word's store in a do { } while
// (0) (tools/sweep.py dowhile) gave the next packets' registers; the draw
// mode's word in a local before the call put every instruction in place, and
// the first link as a statement expression (ADD_PRIM22E) gave two of its
// registers (21 off); left: the first loop's counter and flag zeroed in the
// other order, and the links' registers (the original's asm outputs come after
// the pointer and the mode in local alloc's order). Group 2i: p's assignment
// before the draw mode packet's inline in a do { } while (0): 21 to 19. Group
// 2m: the second scan's flag a variable of its own (found2): the first loop's
// flag and counter are zeroed in the original's order; and the draw mode packet
// (an inline before) written out (p[6] = tag, p += 6, p[1] = mode), the pointer
// kept in one register as the original: 17 off, no opcode out of place. Left:
// the links' registers and the draw mode packet's pointer ($a1 where the
// original has $v0). Group 3ai: matched with the mode packet written as
// chunk_44's HudFeed::Draw (matched) writes it.
void Scene::DrawButtons() {
  int mode = m_state;

  if ((mode == STATE_SHOWN || mode == STATE_TYPING) &&
      (m_flags & FLAG_BUTTONS)) {
    void *img = 0;
    Font *font;

    switch (m_image) {
    case 0:
      img = m_images[0];
      break;
    case 1:
      img = m_images[1];
      break;
    case 2:
      img = m_images[2];
      break;
    case 3:
      img = m_images[3];
      break;
    case 4:
      img = m_images[4];
      break;
    case 5:
      img = m_images[5];
      break;
    case 6:
      img = m_images[6];
      break;
    case 7:
      img = m_images[7];
      break;
    }
    font = (Font *)m_font;
    if (font) {
      ScenePage *page;
      char *t;
      int found, i, found2;

      if (mode == STATE_CLOSING || mode == STATE_OPEN_DONE) {
        page = m_prev;
      } else {
        page = m_page;
      }
      Font::s_flags = 0x100;
      if (Font::s_mode || Font::s_grey != 0x80) {
        Font::s_mode = 0;
        Font::s_grey = 0x80;
        Font::SetColour();
      }
      gSpriteMode = 0;
      gSpriteLevel = 0x80;
      if (img) {
        ((VrmTexture *)img)->Draw(0x120, m_okX, m_buttonY);
        t = gTexts->Get(m_okText);
        if (t) {
          font->DrawText(t, m_okX + 5, m_buttonY);
        }
      }
      found = 0;
      for (i = 0; i < (page->m_views + 1) * 3; i++) {
        WidgetList *list = page->GroupList(i, 0);

        if (list && list->m_count &&
            (list->m_widgets[list->m_focus]->m_flags & WIDGET_STATE_BITS) ==
                WIDGET_STATE_PRESSABLE) {
          found = 1;
        }
      }
      if (found) {
        if (m_images[8]) {
          ((VrmTexture *)m_images[8])->Draw(0x120, m_nextX, m_buttonY);
        }
        t = gTexts->Get(m_nextText);
        if (t) {
          font->DrawText(t, m_nextX + 5, m_buttonY);
        }
      }
      found2 = 0;
      if (m_state == STATE_TYPING) {
        for (i = 0; i < 3; i++) {
          WidgetList *list = page->GroupList(i, 0);

          if (list) {
            int j;

            for (j = 0; j < list->m_count; j++) {
              Widget *widget = list->m_widgets[j];

              if ((widget->m_flags & WIDGET_STATE_BITS) &&
                  widget->m_action == Widget::ACTION_TEXT) {
                CobjetText *text;

                text = (widget->m_object->m_flags & Cobjet::FLAG_FLAT)
                           ? ((Cobjet2dVFonts *)widget->m_object)->m_text
                           : ((CobjetVFonts *)widget->m_object)->m_text;
                if ((widget->m_object->m_flags & Cobjet::FLAG_SHOWN) &&
                    (text->m_flags & CobjetText::FLAG_TYPED) &&
                    ((WidgetText *)widget)->m_which > 0) {
                  found2 = 1;
                }
              }
            }
          }
        }
      }
      if ((m_depth != 1 || found2) && !(m_flags & FLAG_NO_BACK)) {
        if (m_images[9]) {
          ((VrmTexture *)m_images[9])->Draw(0x120, m_backX, m_buttonY);
        }
        if (!page->m_30_9) {
          t = gTexts->Get(page->m_title);
        } else {
          t = gTexts->Get(m_backText);
        }
        if (t) {
          font->DrawText(t, m_backX + 5, m_buttonY);
        }
      }
      if (m_buttonBand) {
        u32 *q = (u32 *)gPacketNext;
        u32 *p;

        q[0] = 0x05000000;
        q[1] = 0x2A101010;
        q[2] = XY(0, m_buttonY - 7);
        q[3] = XY(0x200, m_buttonY - 7);
        q[4] = XY(0, m_buttonY + 7);
        q[5] = XY(0x200, m_buttonY + 7);
        ADD_PRIM(gOt + 1, gPacketNext);
        // The mode packet as HudFeed::Draw writes it: the pointer copied from
        // the reloaded global, the add through it. A workaround
        // (docs/decomp.md, "Loop-note workarounds"): its step in a do-while
        // (0), for the registers of the two links' temporaries
        p = (u32 *)gPacketNext;
        p[6] = 0x01000000;
        p += 6;
        p[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER |
                2 << GPU_DRAW_RATE_SHIFT);
        gPacketNext = (u8 *)p;
        ADD_PRIM(gOt + 1, p);
        do {
          p += 2;
        } while (0);
        gPacketNext = (u8 *)p;
      }
    }
  }
}

void Scene::SetPadTypeKey(int player, SceneKeyFn handler) {
  m_keys[player].m_padType = handler;
}

void Scene::SetKey(int i, int set, SceneKeyFn handler) {
  switch (i) {
  case 0:
    m_keys[set].m_digital[0] = handler;
    m_keys[set].m_analog[0] = handler;
    m_keys[set].m_digital[1] = handler;
    m_keys[set].m_analog[1] = handler;
    m_keys[set].m_digital[2] = handler;
    m_keys[set].m_analog[2] = handler;
    m_keys[set].m_digital[3] = handler;
    m_keys[set].m_analog[3] = handler;
    m_keys[set].m_digital[5] = handler;
    m_keys[set].m_analog[5] = handler;
    m_keys[set].m_digital[4] = handler;
    m_keys[set].m_analog[4] = handler;
    m_keys[set].m_digital[6] = handler;
    m_keys[set].m_analog[6] = handler;
    m_keys[set].m_digital[7] = handler;
    m_keys[set].m_analog[7] = handler;
    m_keys[set].m_digital[13] = handler;
    m_keys[set].m_analog[13] = handler;
    m_keys[set].m_digital[8] = handler;
    m_keys[set].m_analog[8] = handler;
    m_keys[set].m_digital[12] = handler;
    m_keys[set].m_analog[12] = handler;
    m_keys[set].m_digital[14] = handler;
    m_keys[set].m_analogAny = handler;
    break;
  case 21:
    m_keys[set].m_digital[14] = handler;
    m_keys[set].m_analogAny = handler;
    break;
  case 1:
    m_keys[set].m_digital[0] = handler;
    m_keys[set].m_analog[0] = handler;
    break;
  case 2:
    m_keys[set].m_digital[1] = handler;
    m_keys[set].m_analog[1] = handler;
    break;
  case 3:
    m_keys[set].m_digital[3] = handler;
    m_keys[set].m_analog[3] = handler;
    break;
  case 4:
    m_keys[set].m_digital[2] = handler;
    m_keys[set].m_analog[2] = handler;
    break;
  case 5:
    m_keys[set].m_digital[5] = handler;
    m_keys[set].m_analog[5] = handler;
    break;
  case 6:
    m_keys[set].m_digital[4] = handler;
    m_keys[set].m_analog[4] = handler;
    break;
  case 7:
    m_keys[set].m_digital[6] = handler;
    m_keys[set].m_analog[6] = handler;
    break;
  case 8:
    m_keys[set].m_digital[7] = handler;
    m_keys[set].m_analog[7] = handler;
    break;
  case 10:
    m_keys[set].m_digital[8] = handler;
    m_keys[set].m_analog[8] = handler;
    break;
  case 11:
    m_keys[set].m_digital[10] = handler;
    m_keys[set].m_analog[10] = handler;
    break;
  case 12:
    m_keys[set].m_digital[12] = handler;
    m_keys[set].m_analog[12] = handler;
    break;
  case 9:
  case 13:
    m_keys[set].m_digital[13] = handler;
    m_keys[set].m_analog[13] = handler;
    break;
  }
}

int Scene::GetKey(int kind, int set) {
  int r = 0;

  switch (kind) {
  case 1:
    r = (int)m_keys[set].m_digital[0];
    break;
  case 2:
    r = (int)m_keys[set].m_digital[1];
    break;
  case 3:
    r = (int)m_keys[set].m_digital[3];
    break;
  case 4:
    r = (int)m_keys[set].m_digital[2];
    break;
  case 5:
    r = (int)m_keys[set].m_digital[5];
    break;
  case 6:
    r = (int)m_keys[set].m_digital[4];
    break;
  case 7:
    r = (int)m_keys[set].m_digital[6];
    break;
  case 8:
    r = (int)m_keys[set].m_digital[7];
    break;
  case 10:
    r = (int)m_keys[set].m_digital[8];
    break;
  case 11:
    r = (int)m_keys[set].m_digital[10];
    break;
  case 12:
    r = (int)m_keys[set].m_digital[12];
    break;
  case 9:
  case 13:
    r = (int)m_keys[set].m_digital[13];
    break;
  }
  return r;
}
