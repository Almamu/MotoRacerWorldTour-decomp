#include "common.h"
#include "input.h"
#include "langimg/camera.h"
#include "langimg/display.h"
#include "langimg/frame.h"
#include "langimg/gamestate.h"
#include "langimg/loading.h"
#include "langimg/menu.h"
#include "langimg/menupages.h"
#include "langimg/module.h"
#include "langimg/scene.h"
#include "langimg/strutil.h"
#include "langimg/ui.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "match.h"
#include <libgpu.h>
#include <stdio.h>

/* main (which LIBSN's startup calls), the heap's sizes, and the menus' code
 * after it: the old chunk_68's tail (docs/matching/issue-69-langimg-chunk68.md)
 */

// A pad's buttons' layout (gPadLayouts' eight, this file's data, 38 words):
// which of the ten slots each button's image goes in, digital then analog, laid
// out as the handlers' table it describes (controls.h's PadHandlers). Only this
// file reads them, so the type stays here.
struct PadLayout {
  int m_id;          // where PadHandlers has its id and type: -1 in each,
  int m_type;        // nothing reads them
  int m_digital[15]; // 0x08: by ConfigPage::m_images' index ([14] is -1 in
                     // each and nothing reads it)
  int m_analog[21];  // 0x44: [17] and [19] also flags (2: the stick's two
                     // images); [20] is -1 in each and nothing reads it
};

/* After chunk_67's data (0x800C8DBC; its file's or this one's), five words of
 * the game's: a seed chunk_36c sets (chunk_38 reads it), a word Game::Setup
 * clears (nothing reads it), the heap's sizes LIBSN's startup reads (_ramsize,
 * 2 MB, and _stacksize, 4 KB; chunk_28 prints the free memory with them) and a
 * word chunk_27 and chunk_70 read, then this file's layouts and their table. */
int gRaceSeed = 0;
int gUnreadGameSetupWord = 0;
int _ramsize = 0x200000;
int _stacksize = 0x1000;
ConfigPage *ConfigPage::s_instance = 0;
// The layouts, by the configuration chosen (MenuVars::m_padLayouts)
PadLayout gPadLayout0 = {
    -1,
    -1,
    {1, 1, 0, 0, 6, 2, 3, 5, 8, 9, 7, 4, -1, -1, -1},
    {-1, -1, -1, -1, 8, 2, 3, 7, 6, 9, 5, 4, -1, -1, 9, -1, 0, 1, -1, -1, -1}};
PadLayout gPadLayout1 = {-1,
                         -1,
                         {1, 1, 0, 0, 8, 2, 3, 7, 6, 9, 5, 4, -1, -1, -1},
                         {-1, -1, -1, -1, 6,  -1, -1, 5,  8, 9, 7,
                          4,  -1, -1, -1, -1, 0,  1,  -1, 2, -1}};
PadLayout gPadLayout2 = {
    -1,
    -1,
    {1, 1, 0, 0, 6, 2, 3, 5, 8, 4, 7, 9, -1, -1, -1},
    {1, 1, 0, 0, 6, -1, -1, 5, 8, 9, 7, 4, -1, -1, -1, -1, -1, -1, -1, 2, -1}};
PadLayout gPadLayout3 = {-1,
                         -1,
                         {1, 1, 0, 0, 6, 2, 3, 5, 4, 9, 8, 7, -1, -1, -1},
                         {-1, -1, -1, -1, 6, -1, -1, 5, 8, -1, 7,
                          -1, -1, -1, 9,  4, -1, 2,  0, 1, -1}};
PadLayout gPadLayout4 = {
    -1,
    -1,
    {1, 1, 0, 0, 5, 2, 3, 4, 8, 9, 7, 6, -1, -1, -1},
    {-1, -1, -1, -1, -1, 6, -1, -1, 8, 9, 7, 4, -1, -1, 5, 4, 0, 1, -1, 2, -1}};
PadLayout gPadLayout5 = {-1,
                         -1,
                         {1, 1, 0, 0, 3, 5, 6, 2, 8, 9, 7, 4, -1, -1, -1},
                         {-1, -1, -1, -1, 8,  -1, -1, 7, 6, 9, 5,
                          4,  -1, -1, -1, -1, -1, 2,  0, 1, -1}};
PadLayout gPadLayout6 = {-1,
                         -1,
                         {1, 1, 0, 0, 3, 8, 7, 2, 6, 9, 5, 4, -1, -1, -1},
                         {-1, -1, -1, -1, 6,  -1, -1, 5, 8, 4, 7,
                          9,  -1, -1, -1, -1, -1, 2,  0, 1, -1}};
PadLayout gPadLayout7 = {-1,
                         -1,
                         {1, 1, 0, 0, 5, 2, 3, 6, 9, 8, 4, 7, -1, -1, -1},
                         {-1, -1, -1, -1, -1, -1, -1, -1, 8, 4, 7,
                          9,  -1, -1, 5,  6,  0,  1,  -1, 2, -1}};
// The layouts by number
PadLayout *gPadLayouts[CONFIG_PAGE_LAST_DIGITAL_LAYOUT + 1] = {
    &gPadLayout0, &gPadLayout1, &gPadLayout2, &gPadLayout3,
    &gPadLayout4, &gPadLayout5, &gPadLayout6, &gPadLayout7};

/* The game's start: the libraries, the cards, then the main loop. GCC calls
 * __main (the constructor list) first by itself, as the boot executable's main.
 */
int main(void) {
  int i;

  i = 0;
  Game::Init();
  Game::Setup();
  Game::StartHook();
  gDisplay = gDisplayTable.GetDisplay(0);
  for (;;) {
    // ModuleRunner::Frame, called with a frame count too (in $a1, unused):
    // through the method's address as a function of two arguments
    ((int (*)(ModuleRunner *, int))&ModuleRunner::Frame)(&gMr3ModuleRunner,
                                                         i++);
  }
}

/* The configuration page's data (Singleton<ConfigPage>::Get(), chunk_27 sets it
 * up): the pad buttons' 24 images, from Vrm::s_table (ConfigPage::Show puts
 * them in the layout's slots). */
void ConfigPage::SetImages() {
  m_images[2] = (int)Vrm::s_table[59];
  m_images[3] = (int)Vrm::s_table[59];
  m_images[0] = (int)Vrm::s_table[60];
  m_images[1] = (int)Vrm::s_table[60];
  m_images[4] = (int)Vrm::s_table[66];
  m_images[5] = (int)Vrm::s_table[65];
  m_images[6] = (int)Vrm::s_table[67];
  m_images[7] = (int)Vrm::s_table[68];
  m_images[10] = (int)Vrm::s_table[71];
  m_images[11] = (int)Vrm::s_table[72];
  m_images[8] = (int)Vrm::s_table[73];
  m_images[9] = (int)Vrm::s_table[74];
  m_images[12] = (int)Vrm::s_table[70];
  m_images[13] = (int)Vrm::s_table[69];
  m_images[14] = (int)Vrm::s_table[85];
  m_images[15] = (int)Vrm::s_table[86];
  m_images[16] = (int)Vrm::s_table[87];
  m_images[17] = (int)Vrm::s_table[88];
  m_images[18] = (int)Vrm::s_table[89];
  m_images[19] = (int)Vrm::s_table[90];
  m_images[20] = (int)Vrm::s_table[91];
  m_images[21] = (int)Vrm::s_table[92];
  m_images[22] = (int)Vrm::s_table[93];
  m_images[23] = (int)Vrm::s_table[94];
}

/* The configuration page shown, each frame (CONFIGURATIONHANDLE's): each
 * player's pad number, its vibration run while asked for
 * (ConfigPage::ActionVib), and its buttons' labels in the chosen layout
 * (gPadLayouts's; type 4 a digital pad, 7 an analog one, otherwise none), the
 * vibration's widgets shown when the pad can vibrate. */
void ConfigPage::Show(Scene *scene) {
  ScenePage *page = scene->m_page;
  int *vibrations;
  int *layouts;
  ConfigPage *pageData;
  int i;
  int j;
  u32 k;
  int found;
  int dead; // the workaround's (below)
  Cobjet **shownObjects;

  if (stricmp(page->m_name, "configuration")) {
    return;
  }
  vibrations = ((GameSettings *)scene->m_shared)->m_padVibration;
  layouts = ((MenuVarBuf *)scene->m_varBuf)->m_menu.m_padLayouts;
  pageData = (ConfigPage *)page->m_data;
  // A workaround, with `dead` (below): through shownObjects, GCSE doesn't fold
  // that address into the m_buttonsShown store's, and both givs add the same
  // register
  shownObjects = m_buttonsShown;
  for (i = 0; i < CONFIG_PAGE_PLAYERS; i++) {
    sprintf(m_padNumber[i]->m_letters, "%d", *m_layout[i]->m_var + 1);
    if (pageData->m_vibrationTime[i] > 0) {
      // A workaround (docs/decomp.md, "Loop-note workarounds"): the call in a
      // do-while (0), its loop notes and weight for the original's registers (9
      // off without)
      do {
        // the second motor full, the first on
        InputRumble::Set(i, ((int *)((u8 *)vibrations + (i << 2)))[0] * 0xFF01);
      } while (0);
      pageData->m_vibrationTime[i]--;
    } else {
      InputRumble::Set(i, 0);
    }
    m_buttonsShown[i]->m_flags |= Cobjet::FLAG_SHOWN;
    if (m_padTypes[i] == ConfigPage::PAD_DIGITAL) {
      m_padType[i]->m_model = m_padImages[0];
      // A workaround: a dead copy of the m_C0 address (flow deletes it, after
      // loop). It is now the m_C0 giv latest in the body (the third arm's
      // reuses the first's register), loop.c combines the others into it and
      // emits the reduced givs' inits latest-first: the m_C0 init goes before
      // the m_E0 one, so sched1 sets $s7 before the vibrations load
      dead = (int)&shownObjects[i];
      PadLayout *layout = gPadLayouts[layouts[i]];
      for (j = 0; j < CONFIG_PAGE_BUTTON_SLOTS; j++) {
        m_buttons[i * CONFIG_PAGE_BUTTON_SLOTS + j]->m_sprite = 0;
        for (k = 0; k < CONFIG_PAGE_DIGITAL_IMAGES; k++) {
          if (layout->m_digital[k] == j) {
            m_buttons[i * CONFIG_PAGE_BUTTON_SLOTS + j]->m_sprite = m_images[k];
            break;
          }
        }
      }
    } else if (m_padTypes[i] == ConfigPage::PAD_ANALOG) {
      m_padType[i]->m_model = m_padImages[1];
      PadLayout *layout = gPadLayouts[layouts[i]];
      for (j = 0; j < CONFIG_PAGE_BUTTON_SLOTS; j++) {
        m_buttons[i * CONFIG_PAGE_BUTTON_SLOTS + j]->m_sprite = 0;
        found = 0;
        if (j == CONFIG_PAGE_SLOT_STICK + 1) {
          if (layout->m_analog[CONFIG_PAGE_ANALOG_STICK] ==
              CONFIG_PAGE_STICK_FLAG) {
            m_buttons[i * CONFIG_PAGE_BUTTON_SLOTS + CONFIG_PAGE_SLOT_STICK]
                ->m_sprite = m_images[CONFIG_PAGE_IMAGE_STICK];
            m_buttons[i * CONFIG_PAGE_BUTTON_SLOTS + CONFIG_PAGE_SLOT_STICK + 1]
                ->m_sprite = m_images[CONFIG_PAGE_IMAGE_STICK + 1];
            found = 1;
          } else if (layout->m_analog[CONFIG_PAGE_ANALOG_STICK2] ==
                     CONFIG_PAGE_STICK_FLAG) {
            m_buttons[i * CONFIG_PAGE_BUTTON_SLOTS + CONFIG_PAGE_SLOT_STICK]
                ->m_sprite = m_images[CONFIG_PAGE_IMAGE_STICK2];
            m_buttons[i * CONFIG_PAGE_BUTTON_SLOTS + CONFIG_PAGE_SLOT_STICK + 1]
                ->m_sprite = m_images[CONFIG_PAGE_IMAGE_STICK2 + 1];
            found = 1;
          }
        }
        if (!found) {
          for (k = 0; k < CONFIG_PAGE_ANALOG_IMAGES; k++) {
            if (layout->m_analog[k] == j) {
              m_buttons[i * CONFIG_PAGE_BUTTON_SLOTS + j]->m_sprite =
                  m_images[k];
              break;
            }
          }
        }
      }
    } else {
      m_padType[i]->m_model = m_padImages[2];
      m_buttonsShown[i]->m_flags &= ~Cobjet::FLAG_SHOWN;
      for (j = 0; j < CONFIG_PAGE_BUTTON_SLOTS; j++) {
        m_buttons[j + i * CONFIG_PAGE_BUTTON_SLOTS]->m_sprite = 0;
      }
    }
    if (InputRumble::Can(i)) {
      m_vibration[i][0]->m_flags |= Cobjet::FLAG_SHOWN;
      m_vibration[i][1]->m_flags |= Cobjet::FLAG_SHOWN;
    } else {
      m_vibration[i][0]->m_flags &= ~Cobjet::FLAG_SHOWN;
      m_vibration[i][1]->m_flags &= ~Cobjet::FLAG_SHOWN;
    }
  }
  found += dead; // keeps `dead` through CSE (the counter is used)
  // A workaround: eight dead steps of a counter (CSE leaves them, flow deletes
  // them) for the insn count GCSE sees. PRE numbers the hoisted addresses'
  // registers in its hash table's bucket order, the table has about half as
  // many buckets as the function has insns, and reload gives the spilled ones
  // their stack slots in register order: with these, 0x60, 0xB8 and 0xD8 take
  // 0x14, 0x18 and 0x1C as the original's (matching with 7 to 9).
  found++;
  found++;
  found++;
  found++;
  found++;
  found++;
  found++;
  found++;
}

/* A player's pad type changed (the scene's pad-type key): the layout being
 * chosen kept for the old type, and the new type's put in its place. */
void ConfigPage::PadTypeKey(Ev *event, CModule *module, ScenePlayer *player) {
  Scene *scene = player->m_scene;
  ScenePage *page;
  MenuVarBuf *src;
  MenuVars *menuVars;
  ConfigPage *pageData;
  GameSettings *settings;
  int playerNumber;
  int i;
  int padType;
  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  src = (MenuVarBuf *)scene->m_varBuf;
  playerNumber = player->m_bit;
  pageData = (ConfigPage *)page->m_data;
  menuVars = &src->m_menu;
  i = playerNumber - 1;
  settings = (GameSettings *)scene->m_shared;
  if (pageData->m_padTypes[i] != ConfigPage::PAD_ANALOG) {
    settings->m_padLayouts[i] = src->m_menu.m_padLayouts[i];
  } else {
    // the player's number from 1: GAME_SETTINGS_PAD_LAYOUTS_ANALOG + i
    settings->m_padLayouts[playerNumber + 1] = src->m_menu.m_padLayouts[i];
  }
  padType = event->value;
  pageData->m_padTypes[i] = padType;
  if (padType != ConfigPage::PAD_ANALOG) {
    menuVars->m_padLayouts[i] = settings->m_padLayouts[i];
    pageData->m_layout[i]->m_max = CONFIG_PAGE_LAST_DIGITAL_LAYOUT;
  } else {
    menuVars->m_padLayouts[i] =
        settings->m_padLayouts[i + GAME_SETTINGS_PAD_LAYOUTS_ANALOG];
    pageData->m_layout[i]->m_max = CONFIG_PAGE_LAST_ANALOG_LAYOUT;
  }
}

/* CONFIGURATIONSTART: each player's layout being chosen from the settings, by
 * its pad's type; the pad-type keys set. */
void ConfigPage::Start(Scene *scene, int) {
  GameSettings *settings = (GameSettings *)scene->m_shared;
  MenuVarBuf *src = (MenuVarBuf *)scene->m_varBuf;
  ConfigPage *pageData = (ConfigPage *)scene->m_page->m_data;
  MenuVars *menuVars = &src->m_menu;
  // the types are signed chars (lb)
  InputPads *pads = Input::FindPads();
  int padCount = pads->count;
  int i;

  if (padCount > CONFIG_PAGE_PLAYERS) {
    padCount = CONFIG_PAGE_PLAYERS;
  }
  menuVars->m_padLayouts[0] = settings->m_padLayouts[0];
  menuVars->m_padLayouts[1] = settings->m_padLayouts[1];
  for (i = 0; i < padCount; i++) {
    pageData->m_padTypes[i] = pads->type[i];
    if (pads->type[i] != ConfigPage::PAD_ANALOG) {
      src->m_menu.m_padLayouts[i] = settings->m_padLayouts[i];
    } else {
      src->m_menu.m_padLayouts[i] =
          settings->m_padLayouts[GAME_SETTINGS_PAD_LAYOUTS_ANALOG + i];
    }
  }
  scene->SetPadTypeKey(0, PadTypeKey);
  scene->SetPadTypeKey(1, PadTypeKey);
}

/* VIB: the pad vibrates for CONFIG_PAGE_VIBRATION_FRAMES frames (the widget's
 * name's first character the player, '1' on). */
void ConfigPage::ActionVib(Scene *scene, int unused, Widget *widget) {
  ((ConfigPage *)scene->m_page->m_data)
      ->m_vibrationTime[(s8)widget->m_name[0] - '1'] =
      CONFIG_PAGE_VIBRATION_FRAMES;
}

/* CONFIGURATIONCLOSE: the pad-type keys cleared; going on, the
 * layouts chosen saved. */
void ConfigPage::Close(Scene *scene, int goingOn) {
  ScenePage *page;
  int i;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  scene->SetPadTypeKey(0, 0);
  scene->SetPadTypeKey(1, 0);
  if (goingOn) {
    GameSettings *settings = (GameSettings *)scene->m_shared;
    MenuVarBuf *src = (MenuVarBuf *)scene->m_varBuf;
    ConfigPage *pageData = (ConfigPage *)page->m_data;

    for (i = 0; i < CONFIG_PAGE_PLAYERS; i++) {
      if (pageData->m_padTypes[i] != ConfigPage::PAD_ANALOG) {
        settings->m_padLayouts[i] = src->m_menu.m_padLayouts[i];
      } else {
        settings->m_padLayouts[GAME_SETTINGS_PAD_LAYOUTS_ANALOG + i] =
            src->m_menu.m_padLayouts[i];
      }
    }
  }
}

/* CONFIGURATIONHANDLE */
void ConfigPage::Handle(Scene *scene) {
  if (scene->m_page->m_data) {
    ((ConfigPage *)scene->m_page->m_data)->Show(scene);
  }
}

/* CURVEOPEN: the lap counter's range and value (p's m_18F, the lap kept), the
 * graph's bounds. */
void StandPage::CurveOpen(Scene *scene, int) {
  StandPage *pageData = (StandPage *)scene->m_page->m_data;
  Motor *motor = pageData->m_motor;
  int i;
  int j;

  pageData->m_engine->m_max = motor->m_config.m_parts->m_engines;
  *pageData->m_engine->m_var = motor->m_config.m_setups[1].m_engine + 1;
  pageData->m_curveMaxX = 0;
  pageData->m_curveMaxY = 0;
  pageData->m_curveMinX = 0x7FFFFFFF; // the largest int
  pageData->m_curveMinY = 0x7FFFFFFF;
  for (i = 0; i < motor->m_config.m_parts->m_engines; i++) {
    for (j = 0; j < STAND_PAGE_CURVE_POINTS; j++) {
      pageData->m_curveMaxX = STAND_PAGE_CURVE_MAX_X;
      pageData->m_curveMaxY = STAND_PAGE_CURVE_MAX_Y;
      pageData->m_curveMinX = 0;
      pageData->m_curveMinY = 0;
    }
  }
}

/* CURVECLOSE: going on, the lap chosen kept. */
void StandPage::CurveClose(Scene *scene, int goingOn) {
  ScenePage *page;
  StandPage *pageData;
  Motor *motor;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  pageData = (StandPage *)page->m_data;
  motor = pageData->m_motor;
  if (goingOn) {
    motor->m_config.m_setups[1].m_engine = *pageData->m_engine->m_var - 1;
  }
}

/* A cubic ease: from fromValue at position == from to toValue at position ==
 * to. */
int StandPage::CurveEase(int position, int from, int to, int fromValue,
                         int toValue) {
  int progress = ((position - from) << 12) / (to - from); // 4.12
  int range = toValue - fromValue;
  int value;

  value = (-range * progress + FIXED(0.5)) / FIXED(1) + range;
  value = (value * progress + FIXED(0.5)) / FIXED(1) + range;
  return (value * progress + FIXED(0.5)) / FIXED(1) + fromValue;
}

// Each tick's two packets go through pointers of their own, declared in the
// loop (tick for the tick's line, packet from the draw mode on, packetCopy the
// copy for the next line's tag). The step `packetCopy = packet; packet =
// packetCopy + 2;` is the original's copy and step from the copy (addu $a2,
// $v1, $zero; addiu $v1, $a2, 8) with packet and packetCopy pinned and packet
// behind OPAQUE. CSE makes a copy the head of its class (what later reads are
// rewritten to) only when the source is a hard register or the copy lives past
// the block, so with packet a pseudo it steps packet from itself; with both
// hard, nothing rewrites the step's packetCopy (CSE never replaces a hard
// register; with packet pinned alone packetCopy is the head and takes packet's
// reads). The step is expanded into a temporary copied to $v1; the OPAQUE keeps
// the later reads on $v1, so the temporary dies in that copy and local alloc
// gives it $v1 (without it CSE reads the temporary, which takes $a3). The last
// line's tag is stored through a pointer variable (a plain
// `*tag`, not marked as in a struct): stored as packetCopy[2], GCC's alias
// heuristic took it as unable to touch gPacketNext and reused the pointer for
// the last link where the original reads the global again.
/* CURVEDRAW: a graph of the three points of the lap: the curve through them,
 * eased, in a frame with ticks. */
void StandPage::CurveDraw(Scene *scene) {
  StandPage *pageData = (StandPage *)scene->m_page->m_data;
  short corners[4];
  int curveY[256];
  int scaleX, scaleY, left, right, width, bottom, top, height;
  int lastX, lastY, x, y, i, j, motorIndex;
  u32 *frame;

  Cobjet::ScreenPosition(&gCamera->m_view, pageData->m_curveCorners[0],
                         (long *)&corners[0]);
  Cobjet::ScreenPosition(&gCamera->m_view, pageData->m_curveCorners[1],
                         (long *)&corners[2]);
  left = corners[0] + STAND_PAGE_CURVE_MARGIN;
  lastX = left;
  bottom = corners[1] - STAND_PAGE_CURVE_MARGIN;
  lastY = bottom;
  right = corners[2] - STAND_PAGE_CURVE_MARGIN;
  width = corners[2] - corners[0] - 2 * STAND_PAGE_CURVE_MARGIN;
  top = corners[3] + STAND_PAGE_CURVE_MARGIN;
  height = bottom - top;
  if (!width || !height) {
    return;
  }
  motorIndex =
      gGameState.m_p1Bike + gGameState.m_bike * 8 + pageData->m_bankWord * 16;
  sprintf(pageData->m_curvePower->m_letters, gMenuIntFormat,
          pageData->m_motor->m_config.m_parts
                  ->m_curve[1][*pageData->m_engine->m_var - 1]
                  .a *
              pageData->m_motors[motorIndex].m_horsepower / FIXED(1));
  sprintf(pageData->m_curveRpm->m_letters, gMenuIntFormat,
          pageData->m_motor->m_config.m_parts
                  ->m_curve[1][*pageData->m_engine->m_var - 1]
                  .b *
              pageData->m_motors[motorIndex].m_redline / FIXED(1));
  sprintf(pageData->m_curveRedline->m_letters, gMenuIntFormat,
          pageData->m_motors[motorIndex].m_redline);
  scaleX = (pageData->m_curveMaxX - pageData->m_curveMinX) / width;
  scaleY = (pageData->m_curveMaxY - pageData->m_curveMinY) / height;
  for (i = 0; i < STAND_PAGE_CURVE_POINTS; i++) {
    x = (pageData->m_motor->m_config.m_parts
             ->m_curve[i][*pageData->m_engine->m_var - 1]
             .b -
         pageData->m_curveMinX) /
            scaleX +
        left;
    y = bottom - (pageData->m_motor->m_config.m_parts
                      ->m_curve[i][*pageData->m_engine->m_var - 1]
                      .a -
                  pageData->m_curveMinY) /
                     scaleY;
    if (i != 0) {
      if (i == 1) {
        for (j = lastX; j <= x; j++) {
          curveY[j - lastX] = CurveEase(j, lastX, x, lastY, y);
        }
      } else {
        for (j = lastX; j <= x; j++) {
          curveY[j - lastX] = CurveEase(j, x, lastX, y, lastY);
        }
      }
      for (j = lastX; j < x; j++) {
        u32 fromXY = XY(j, curveY[j - lastX]);
        u32 toXY = XY(j + 1, curveY[j - lastX + 1]);
        u32 *line = (u32 *)gPacketNext;

        line[0] = 0x03000000;
        line[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | RGB(0xFF, 0xFF, 0));
        line[2] = fromXY;
        line[3] = toXY;
        ADD_PRIM(gOt + 1, gPacketNext);
        gPacketNext += 0x10;
      }
    }
    lastX = x;
    lastY = y;
  }
  frame = (u32 *)gPacketNext;
  frame[0] = 0x05000000;
  frame[5] = GPU_POLYLINE_END;
  frame[1] = (GPU_LINE_F3 << GPU_CODE_SHIFT | RGB(0, 0xFF, 0));
  frame[2] = XY(left, top);
  frame[3] = XY(left, bottom);
  frame[4] = XY(right, bottom);
  ADD_PRIM(gOt + 1, gPacketNext);
  gPacketNext += 0x18;
  for (i = bottom; top < i; i -= height / STAND_PAGE_CURVE_TICKS) {
    u32 *tick;
    register u32 *packet asm("$3");
    register u32 *packetCopy asm("$6");
    tick = (u32 *)gPacketNext;
    tick[0] = 0x03000000;
    tick[1] =
        ((GPU_LINE_F2 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | RGB(0, 0xFF, 0));
    tick[2] = XY(left - STAND_PAGE_CURVE_TICK_LENGTH, i);
    tick[3] = XY(right, i);
    ADD_PRIM(gOt + 1, gPacketNext);
    packet = (u32 *)gPacketNext;
    packet[4] = 0x01000000;
    packet += 4;
    packet[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
    {
      unsigned long *ot = gOt + 1;

      gPacketNext = (u8 *)packet;
      ADD_PRIM(ot, gPacketNext);
    }
    packetCopy = packet;
    packet = packetCopy + 2;
    OPAQUE(packet);
    gPacketNext = (u8 *)packet;
    {
      u32 *tag = packetCopy + 2;

      *tag = 0x03000000;
    }
    packet[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | RGB(0, 0xFF, 0));
    packet[2] = XY(left - STAND_PAGE_CURVE_TICK_LENGTH, i);
    packet[3] = XY(left + STAND_PAGE_CURVE_TICK_LENGTH, i);
    ADD_PRIM(gOt + 1, gPacketNext);
    gPacketNext += 0x10;
  }
  for (i = left; i < right; i += width / STAND_PAGE_CURVE_TICKS) {
    u32 *tick;
    register u32 *packet asm("$3");
    register u32 *packetCopy asm("$6");
    tick = (u32 *)gPacketNext;
    tick[0] = 0x03000000;
    tick[1] =
        ((GPU_LINE_F2 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | RGB(0, 0xFF, 0));
    tick[2] = XY(i, bottom - STAND_PAGE_CURVE_TICK_LENGTH);
    tick[3] = XY(i, top);
    ADD_PRIM(gOt + 1, gPacketNext);
    packet = (u32 *)gPacketNext;
    packet[4] = 0x01000000;
    packet += 4;
    packet[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER);
    {
      unsigned long *ot = gOt + 1;

      gPacketNext = (u8 *)packet;
      ADD_PRIM(ot, gPacketNext);
    }
    packetCopy = packet;
    packet = packetCopy + 2;
    OPAQUE(packet);
    gPacketNext = (u8 *)packet;
    {
      u32 *tag = packetCopy + 2;

      *tag = 0x03000000;
    }
    packet[1] = (GPU_LINE_F2 << GPU_CODE_SHIFT | RGB(0, 0xFF, 0));
    packet[2] = XY(i, bottom - STAND_PAGE_CURVE_TICK_LENGTH);
    packet[3] = XY(i, bottom + STAND_PAGE_CURVE_TICK_LENGTH);
    ADD_PRIM(gOt + 1, gPacketNext);
    gPacketNext += 0x10;
  }
}

/* After the file's data (0x800C92C4): a word chunk_27 and chunk_70 read, and
 * a format chunk_69 reads too (declared above, so not small data) */
StandPage *StandPage::s_instance = 0;
char gMenuIntFormat[] = "%d";

/* Uninitialized (this file's .sbss, docs/data_map.md ".bss"): two words the
 * game modules' start functions set from their module (m_levelRoot3,
 * m_levelRoot4: chunk_24, 27, 28, 37b) and nothing reads. Between the VRAM
 * bank's file and the menus' file; main's file is the guess. */
int gLevelRoot3, gLevelRoot4;
