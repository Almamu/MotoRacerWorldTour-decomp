#include "common.h"
#include "sces/boot.h"
#include "sces/movie.h"
#include <libcd.h>
#include <libetc.h>
#include <libgpu.h>
#include <libsnd.h>

/* An unreferenced copy of the path, the file's first .rodata: something
 * compiled out used it (identical literals are merged within a file, so it
 * isn't LanguageChoice::Run's). */
extern const char gMr3DatFileName[] = "\\MR3.DAT;1";

/* The file's data (0x8014D3F8-0x8019D480). The global WorkBuf is defined as
 * plain storage: GCC 2.91.66 would write its fini (_GLOBAL_.D) before its
 * init (_GLOBAL_.I), the original has them the other way round, so the two
 * are spelled out at the end of the file (PictureBufStaticInit,
 * PictureBufStaticFini). */
int gPictureBufStorage[2] asm("gPictureBuf") = {0, 0};
MovieEntry gMovies[] = {
    {"intro.dps", 2, 0},   {"podium.dps", 2, 0}, {"Final.dps", 2, 0},
    {"logodsi.dps", 2, 1}, {"logoea.dps", 2, 1},
};
/* PsyQ's startup (__SN_ENTRY_POINT) reads the RAM's size and the stack's
 * from these names; the program defines them. */
unsigned long _ramsize = 0x200000;
unsigned long _stacksize = 0x1000;
/* The movies' VLC buffers (Movie::s_vlcBuf0, Movie::s_vlcBuf1); before the
 * intro, the pictures' work area together (gPictureBuf). Without an initialiser
 * GCC writes them at the end of the file's data, which is where they are. */
u8 gWorkBuf0[0x28000];
u8 gWorkBuf1[0x28000];

/* The pad callbacks of the language choice: a button pressed (INPUT_PRESSED)
 * moves the frame over the 3x2 grid, wrapping round, or takes the language. */
void LanguageChoice::Down(Ev *event, LanguageChoice *choice) {
  if (event->value == INPUT_PRESSED) {
    if (++choice->row >= LANGUAGE_ROWS) {
      choice->row = 0;
    }
    SsUtKeyOn(Sound::s_menuVab, 0, TONE_MOVE, LANGUAGE_NOTE, 0,
              SOUND_VOLUME_MAX, SOUND_VOLUME_MAX);
  }
}

void LanguageChoice::Up(Ev *event, LanguageChoice *choice) {
  if (event->value == INPUT_PRESSED) {
    if (--choice->row < 0) {
      choice->row = LANGUAGE_ROWS - 1;
    }
    SsUtKeyOn(Sound::s_menuVab, 0, TONE_MOVE, LANGUAGE_NOTE, 0,
              SOUND_VOLUME_MAX, SOUND_VOLUME_MAX);
  }
}

void LanguageChoice::Right(Ev *event, LanguageChoice *choice) {
  if (event->value == INPUT_PRESSED) {
    if (++choice->col >= LANGUAGE_COLUMNS) {
      choice->col = 0;
    }
    SsUtKeyOn(Sound::s_menuVab, 0, TONE_MOVE, LANGUAGE_NOTE, 0,
              SOUND_VOLUME_MAX, SOUND_VOLUME_MAX);
  }
}

void LanguageChoice::Left(Ev *event, LanguageChoice *choice) {
  if (event->value == INPUT_PRESSED) {
    if (--choice->col < 0) {
      choice->col = LANGUAGE_COLUMNS - 1;
    }
    SsUtKeyOn(Sound::s_menuVab, 0, TONE_MOVE, LANGUAGE_NOTE, 0,
              SOUND_VOLUME_MAX, SOUND_VOLUME_MAX);
  }
}

void LanguageChoice::Select(Ev *event, LanguageChoice *choice) {
  if (event->value == INPUT_PRESSED) {
    choice->done = 1;
    SsUtKeyOn(Sound::s_menuVab, 0, TONE_SELECT, LANGUAGE_NOTE, 0,
              SOUND_VOLUME_MAX, SOUND_VOLUME_MAX);
  }
}

/* Initialises the hardware, shows two pictures and plays the DSI logo's
 * movie, then the intro's if the logo's ran to its end, runs the language
 * choice (LanguageChoice::Run, which also loads the game), shuts everything
 * down and jumps to the game's entry point, the first word of LANGIMG.DAT. GCC
 * calls
 * __main (the constructor list) first by itself. */
int main(void) {
  ResetCallback();
  ResetGraph(0);
  CdInit();
  Sound::Init();
  Graphics::Init(0, 14, 640, 256, Graphics::VIDEO_PAL, 0x2800, 1, 1);
  Graphics::Flip();
  VSync(20);
  Graphics::Flip();
  Input::Init(0, 1);
  InputEvents::SetStopAtFirst(1);
  Input::SetModes(INPUT_MODE_DIGITAL | INPUT_MODE_ANALOG);
  Sound::MenuVabTransfer();
  Sound::ReverbOff();
  Sound::ReverbOn();
  VSync(0);
  Sound::VolumeMax();
  SsSetSerialAttr(SS_SERIAL_A, SS_MIX, SS_SON);
  gPictureBuf.Set(gWorkBuf0, sizeof(gWorkBuf0) + sizeof(gWorkBuf1));
  gPictureBuf.DecodePicture((BsPicture *)(gPresentsBs + 4),
                            WorkBuf::DECODE_24BIT, 0, 0);
  VSync(250); // five seconds
  Graphics::Flip();
  Graphics::End();
  Movie::s_vlcBuf0 = (u_long *)gWorkBuf0;
  Movie::s_vlcBuf1 = (u_long *)gWorkBuf1;
  if (Movie::Play(Movie::MOVIE_LOGO_DSI, gMovies, MOVIE_COUNT, 0) == 0) {
    VSync(3);
    Movie::Play(Movie::MOVIE_INTRO, gMovies, MOVIE_COUNT, 0);
    VSync(3);
  }
  Graphics::Init(0, 14, 640, 256, Graphics::VIDEO_PAL, 0x2800, 1, 1);
  LanguageChoice::Run();
  Graphics::End();
  Graphics::Init(0, 14, 512, 256, Graphics::VIDEO_PAL, 0x2800, 1, 1);
  Graphics::Flip();
  SetDispMask(0);
  gPictureBuf.DecodePicture((BsPicture *)(gTitleBs + 4), WorkBuf::DECODE_24BIT,
                            0, 0);
  gPictureBuf.DecodePicture((BsPicture *)(gTitleBs + 4), WorkBuf::DECODE_24BIT,
                            0, 256);
  Graphics::Flip();
  SetDispMask(1);
  Graphics::End();
  Sound::End();
  SsQuit();
  Input::Quit();
  StopCallback();
  (*gGameEntry)();
  return 0;
}

/* Construction and destruction of the global WorkBuf: GCC's _GLOBAL_.I and
 * _GLOBAL_.D, the end of the file, spelled out (the order, above). Named
 * <Name>StaticInit and <Name>StaticFini, they go in the constructor and
 * destructor lists in this object's place (tools/ctors.py). */
void PictureBufStaticInit(void) { new (&gPictureBuf) WorkBuf; }

void PictureBufStaticFini(void) { gPictureBuf.~WorkBuf(); }
