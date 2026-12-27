#include "common.h"
#include "sces/boot.h"
#include "sces/movie.h"

/* An unreferenced copy of the path, the file's first .rodata: something
 * compiled out used it (identical literals are merged within a file, so it
 * isn't Startup's). */
extern "C" const char D_8014C38C[] = "\\MR3.DAT;1";

/* The file's data (0x8014D3F8-0x8019D480). The global CPair is defined as
 * plain storage: GCC 2.91.66 would write its fini (_GLOBAL_.D) before its
 * init (_GLOBAL_.I), the original has them the other way round, so the two
 * are spelled out at the end of the file (func_801354B0, func_801354D4). */
int D_8014D3F8_storage[2] asm("D_8014D3F8") = {0, 0};
MovieEntry D_8014D400[] = {
    {"intro.dps", 2, 0},   {"podium.dps", 2, 0}, {"Final.dps", 2, 0},
    {"logodsi.dps", 2, 1}, {"logoea.dps", 2, 1},
};
/* PsyQ's startup (__SN_ENTRY_POINT) reads the RAM's size and the stack's
 * from these names; the program defines them. */
unsigned long _ramsize = 0x200000;
unsigned long _stacksize = 0x1000;
/* The movies' VLC buffers (D_8014D0C0, D_8014D0C4); before the intro, the
 * pictures' work area together (D_8014D3F8). Without an initialiser GCC
 * writes them at the end of the file's data, which is where they are. */
u8 D_8014D480[0x28000];
u8 D_80175480[0x28000];

void func_80135024(int *key, Options *opt) {
    if (*key == 0xFF) {
        if (++opt->unk8 >= 2) {
            opt->unk8 = 0;
        }
        SsUtKeyOn(D_8019D990, 0, 1, 0x71, 0, 0x7F, 0x7F);
    }
}

void func_80135090(int *key, Options *opt) {
    if (*key == 0xFF) {
        if (--opt->unk8 < 0) {
            opt->unk8 = 1;
        }
        SsUtKeyOn(D_8019D990, 0, 1, 0x71, 0, 0x7F, 0x7F);
    }
}

void func_801350FC(int *key, Options *opt) {
    if (*key == 0xFF) {
        if (++opt->unk4 >= 3) {
            opt->unk4 = 0;
        }
        SsUtKeyOn(D_8019D990, 0, 1, 0x71, 0, 0x7F, 0x7F);
    }
}

void func_80135168(int *key, Options *opt) {
    if (*key == 0xFF) {
        if (--opt->unk4 < 0) {
            opt->unk4 = 2;
        }
        SsUtKeyOn(D_8019D990, 0, 1, 0x71, 0, 0x7F, 0x7F);
    }
}

void func_801351D4(int *key, int *done) {
    if (*key == 0xFF) {
        *done = 1;
        SsUtKeyOn(D_8019D990, 0, 0, 0x71, 0, 0x7F, 0x7F);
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
    func_80135F84();
    func_80136130(0, 14, 640, 256, 1, 0x2800, 1, 1);
    func_80136450();
    VSync(20);
    func_80136450();
    func_8013F188(0, 1);
    func_8013EB24(1);
    func_8013F908(20);
    func_801360CC();
    func_80136090();
    func_8013604C();
    VSync(0);
    func_80136028();
    SsSetSerialAttr(0, 0, 1);
    D_8014D3F8.Set((int)D_8014D480, 0x50000);
    func_80134948(&D_8014D3F8, gPresentsBs + 4, 1, 0, 0);
    VSync(250);
    func_80136450();
    func_801364D4();
    D_8014D0C0 = (u_long *)D_8014D480;
    D_8014D0C4 = (u_long *)D_80175480;
    if (func_80133334(3, D_8014D400, 5, 0) == 0) {
        VSync(3);
        func_80133334(0, D_8014D400, 5, 0);
        VSync(3);
    }
    func_80136130(0, 14, 640, 256, 1, 0x2800, 1, 1);
    Startup();
    func_801364D4();
    func_80136130(0, 14, 512, 256, 1, 0x2800, 1, 1);
    func_80136450();
    SetDispMask(0);
    func_80134948(&D_8014D3F8, gTitleBs + 4, 1, 0, 0);
    func_80134948(&D_8014D3F8, gTitleBs + 4, 1, 0, 256);
    func_80136450();
    SetDispMask(1);
    func_801364D4();
    func_80135F10();
    SsQuit();
    func_8013F1D0();
    func_8013B35C();
    GAME_ENTRY();
    return 0;
}

inline void *operator new(unsigned int, void *p) {
    return p;
}

/* Construction and destruction of the global CPair: GCC's _GLOBAL_.I and
 * _GLOBAL_.D, the end of the file, spelled out (the order, above). */
void func_801354B0(void) {
    new (&D_8014D3F8) CPair;
}

void func_801354D4(void) {
    D_8014D3F8.~CPair();
}
