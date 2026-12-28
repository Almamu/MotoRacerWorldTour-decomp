#include "common.h"
#include "sces/boot.h"
#include "sces/movie.h"

/* An unreferenced copy of the path, the file's first .rodata: something
 * compiled out used it (identical literals are merged within a file, so it
 * isn't Startup's). */
extern "C" const char gMr3DatFileName[] = "\\MR3.DAT;1";

/* The file's data (0x8014D3F8-0x8019D480). The global CPair is defined as
 * plain storage: GCC 2.91.66 would write its fini (_GLOBAL_.D) before its
 * init (_GLOBAL_.I), the original has them the other way round, so the two
 * are spelled out at the end of the file (PictureBufStaticInit, PictureBufStaticFini). */
int gPictureBufStorage[2] asm("gPictureBuf") = {0, 0};
MovieEntry gMovies[] = {
    {"intro.dps", 2, 0},   {"podium.dps", 2, 0}, {"Final.dps", 2, 0},
    {"logodsi.dps", 2, 1}, {"logoea.dps", 2, 1},
};
/* PsyQ's startup (__SN_ENTRY_POINT) reads the RAM's size and the stack's
 * from these names; the program defines them. */
unsigned long _ramsize = 0x200000;
unsigned long _stacksize = 0x1000;
/* The movies' VLC buffers (gMovieVlcBuf0, gMovieVlcBuf1); before the intro, the
 * pictures' work area together (gPictureBuf). Without an initialiser GCC
 * writes them at the end of the file's data, which is where they are. */
u8 gWorkBuf0[0x28000];
u8 gWorkBuf1[0x28000];

/* The pad callbacks of the language choice: a button pressed (0xFF) moves
 * the frame over the 3x2 grid, wrapping round, or takes the language. */
void LanguageDown(int *key, Choice *choice) {
    if (*key == 0xFF) {
        if (++choice->row >= 2) {
            choice->row = 0;
        }
        SsUtKeyOn(gMenuVab, 0, 1, 0x71, 0, 0x7F, 0x7F);
    }
}

void LanguageUp(int *key, Choice *choice) {
    if (*key == 0xFF) {
        if (--choice->row < 0) {
            choice->row = 1;
        }
        SsUtKeyOn(gMenuVab, 0, 1, 0x71, 0, 0x7F, 0x7F);
    }
}

void LanguageRight(int *key, Choice *choice) {
    if (*key == 0xFF) {
        if (++choice->col >= 3) {
            choice->col = 0;
        }
        SsUtKeyOn(gMenuVab, 0, 1, 0x71, 0, 0x7F, 0x7F);
    }
}

void LanguageLeft(int *key, Choice *choice) {
    if (*key == 0xFF) {
        if (--choice->col < 0) {
            choice->col = 2;
        }
        SsUtKeyOn(gMenuVab, 0, 1, 0x71, 0, 0x7F, 0x7F);
    }
}

void LanguageSelect(int *key, Choice *choice) {
    if (*key == 0xFF) {
        choice->done = 1;
        SsUtKeyOn(gMenuVab, 0, 0, 0x71, 0, 0x7F, 0x7F);
    }
}

/* Initialises the hardware, shows two pictures and plays the intro movie
 * (again if the first try fails), runs the language choice (Startup, which
 * also loads the game), shuts everything down and jumps to the game's entry
 * point, the first word of LANGIMG.DAT. GCC calls __main (the constructor
 * list) first by itself. */
int main(void) {
    ResetCallback();
    ResetGraph(0);
    CdInit();
    SoundInit();
    GraphicsInit(0, 14, 640, 256, 1, 0x2800, 1, 1);
    GraphicsFlip();
    VSync(20);
    GraphicsFlip();
    InputInit(0, 1);
    InputSetStopAtFirst(1);
    InputSetModes(20);
    MenuVabTransfer();
    ReverbOff();
    ReverbOn();
    VSync(0);
    SoundVolumeMax();
    SsSetSerialAttr(0, 0, 1);
    gPictureBuf.Set((int)gWorkBuf0, 0x50000);
    PictureShow(&gPictureBuf, (BsPicture *)(gPresentsBs + 4), 1, 0, 0);
    VSync(250);
    GraphicsFlip();
    GraphicsEnd();
    gMovieVlcBuf0 = (u_long *)gWorkBuf0;
    gMovieVlcBuf1 = (u_long *)gWorkBuf1;
    if (MoviePlay(3, gMovies, 5, 0) == 0) {
        VSync(3);
        MoviePlay(0, gMovies, 5, 0);
        VSync(3);
    }
    GraphicsInit(0, 14, 640, 256, 1, 0x2800, 1, 1);
    Startup();
    GraphicsEnd();
    GraphicsInit(0, 14, 512, 256, 1, 0x2800, 1, 1);
    GraphicsFlip();
    SetDispMask(0);
    PictureShow(&gPictureBuf, (BsPicture *)(gTitleBs + 4), 1, 0, 0);
    PictureShow(&gPictureBuf, (BsPicture *)(gTitleBs + 4), 1, 0, 256);
    GraphicsFlip();
    SetDispMask(1);
    GraphicsEnd();
    SoundEnd();
    SsQuit();
    InputQuit();
    StopCallback();
    GAME_ENTRY();
    return 0;
}

inline void *operator new(unsigned int, void *p) {
    return p;
}

/* Construction and destruction of the global CPair: GCC's _GLOBAL_.I and
 * _GLOBAL_.D, the end of the file, spelled out (the order, above). */
void PictureBufStaticInit(void) {
    new (&gPictureBuf) CPair;
}

void PictureBufStaticFini(void) {
    gPictureBuf.~CPair();
}
