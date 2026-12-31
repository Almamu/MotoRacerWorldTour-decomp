#include "langimg/display.h"
#include "langimg/menupages.h"
#include "langimg/sfx.h"
#include "langimg/timer.h"

/* The option pages: the screen's position, the sound options and their
 * music's preview (SndPreview), and the options' page. They follow the card
 * pages (cardpages.cpp) in the original object; SndPreview's words are
 * defined with that object's data, at database.cpp's end
 * (docs/source_files.md). */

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
  Input::SetPortCount(1);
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
  Input::SetPortCount(2);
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
