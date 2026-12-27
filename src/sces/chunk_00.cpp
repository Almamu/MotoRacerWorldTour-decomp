#include "common.h"
#include "sces/boot.h"
#include "sces/movie.h"
#include "gte.h"

/* The file's data (0x8014D0C0-0x8014D3F8), in the original's order. Every
 * global here has an initialiser: GCC writes one without it at the end of
 * the file's data, and the handlers' tables, which have callbacks, come
 * between them. The words nothing reads are named by their address. */
u_long *D_8014D0C0 = 0;
u_long *D_8014D0C4 = 0;
int D_8014D0C8 = 0;
int D_8014D0CC = 0;
int D_8014D0D0 = 0;
u_long D_8014D0D4 = 0;
int D_8014D0D8 = 1500;
int D_8014D0DC = 0;
int D_8014D0E0 = 0;
u_long D_8014D0E4 = 0;
int D_8014D0E8 = 0;
int D_8014D0EC = 0;
int D_8014D0F0 = 0;
int D_8014D0F4 = 0;
/* The movie's handlers: two buttons (digital and analog 5 and 12) end it,
 * through func_80134424 and func_80134404. The second port has none. */
PadHandler D_8014D0F8[2] = {
    {0,
     0,
     {0, 0, 0, 0, 0, (PadCallback)func_80134424, 0, 0, 0, 0, 0, 0, (PadCallback)func_80134404},
     {0, 0, 0, 0, 0, (PadCallback)func_80134424, 0, 0, 0, 0, 0, 0, (PadCallback)func_80134404}},
};
u_long *D_8014D228 = 0;
DECENV D_8014D22C = {0};
CdlLOC D_8014D25C = {0};
DISPENV D_8014D260[2] = {0};
DRAWENV D_8014D288[2] = {0};
int D_8014D340 = 0;
int D_8014D344 = 0;
int D_8014D348 = 0;
int D_8014D34C = 0;
MovieEntry *D_8014D350 = 0;
u_long D_8014D354 = 0;
int D_8014D358 = 0;
/* The language choice's handler: four buttons move (func_80135024...),
 * one takes the language (func_801351D4). */
PadHandler D_8014D35C = {
    0,
    0,
    {(PadCallback)func_80135090, (PadCallback)func_80135024, (PadCallback)func_80135168,
     (PadCallback)func_801350FC, 0, (PadCallback)func_801351D4},
    {(PadCallback)func_80135090, (PadCallback)func_80135024, (PadCallback)func_80135168,
     (PadCallback)func_801350FC, 0, (PadCallback)func_801351D4},
};
u32 *D_8014D3F4 = 0;

/* The decoded slice buffer (strSetDefDecEnv; 16 pixels by 480 lines of
 * 24-bit), the file's .bss: a file static (.lcomm), the first of .bss
 * (0x801C0A60), after SNMAIN's .sbss. SNMAIN's table of the sections reads
 * its address as the start of .bss, so its name is made global. */
static u_short sliceBuf[0x2D00] asm("D_801C0A60");
asm(".globl D_801C0A60");

/* Stops feeding the decoder: no more MDEC or CD callbacks. */
static inline void StopCallbacks(void) {
    DecDCToutCallback(0);
    CdDataCallback(0);
    CdReadyCallback(0);
}

/* Fades the music out, as many steps as the CD audio's volume. */
static inline void FadeOut(void) {
    int v;

    for (v = D_8014D34C >> 15; v >= 0; v--) {
        SsSetMVol(v, v);
    }
}

/* The retry message: the original's .rodata has it after the DPS check's
 * two strings, though the retry code comes before the check (GCC 2.91
 * writes a literal out when it expands it). A for (;;) loop with the retry
 * code at its end gives that order by loop rotation but weighs the loop's
 * references double (id takes a saved register), so this is a workaround:
 * the retry code reads it through this name, and a block-scope static of
 * that assembler name, declared after the check, is written out there. */
extern const char retryMsg[];

/* Plays movie id of the table movies (CINE\<name>.DPS). Returns 1 when the
 * pad cut it short or the stream says so, 0 when it ran to its end and -1
 * when it couldn't be played. It starts over when a frame doesn't come.
 * Unless keepScreen, it sets up the movie screen first. */
int func_80133334(int id, void *movies, int unused, int keepScreen) {
    CdlFILE file;
    u_long buf[0x200];
    DPSHEADER *hdr;
    u_char param[8];
    char path[0x88];
    int skipped = 0;
    int r;
    int v;

    D_8014D0F0 = 0;
    D_8014D0F4 = 0;
    D_8014D358 = id;
    D_8014D350 = (MovieEntry *)movies;
    D_8014D228 = (u_long *)func_8014A454(0x10000);
    if (D_8014D228 == 0) {
        printf("No Memory to play movie %s \n", D_8014D350[id].name);
        return -1;
    }
    goto start;
retry:
    StopCallbacks();
    SsSetSerialVol(0, 0, 0);
    param[0] = 0x80;
    CdControlB(0x0E, param, 0);
    CdControlB(0x09, 0, 0);
    printf(retryMsg);
start:
    D_8014D34C = 0x4D0000;
    SsSetSerialVol(0, 0x9A, 0x9A);
    D_8014D0E4 = 0;
    sprintf(path, "\\CINE\\%s", D_8014D350[id].name);
    StrUpper(path);
    strcat(path, ";1");
    if (CdSearchFile(&file, path) == 0) {
        printf("Error to open a file %s on CD \n", D_8014D350[id].name);
        free(D_8014D228);
        return -1;
    }
    CdControlB(0x15, (u_char *)&file, 0);
    CdRead(1, buf, 0x80);
    while (CdReadSync(1, 0) > 0) {
    }
    hdr = (DPSHEADER *)buf;
    if (hdr->id != 0x5044 && hdr->type != 0x53) {
        printf("%s is not Dps File\n", path);
        printf("ID %04x Type %04x\n", hdr->id, hdr->type);
        free(D_8014D228);
        return -1;
    }
    {
        /* the retry message's place in .rodata (retryMsg above) */
        static const char m[] asm("retryMsg") = "Retry \n";
    }
    CdIntToPos(CdPosToInt(&file.pos) + 5, &file.pos);
    VSync(0);
    D_8014D354 = hdr->frames;
    D_8014D25C.minute = file.pos.minute;
    D_8014D25C.second = file.pos.second;
    D_8014D25C.sector = file.pos.sector;
    if (keepScreen == 0) {
        func_80133AE4(320, 256);
    }
    strSetDefDecEnv(&D_8014D22C,
                    (D_8014D288[0].clip.w >> 1) + D_8014D288[0].ofs[0] - hdr->width / 2,
                    (D_8014D288[0].clip.h >> 1) + D_8014D288[0].ofs[1] - hdr->height / 2,
                    (D_8014D288[1].clip.w >> 1) + D_8014D288[1].ofs[0] - hdr->width / 2,
                    (D_8014D288[1].clip.h >> 1) + D_8014D288[1].ofs[1] - hdr->height / 2,
                    hdr->width, hdr->height);
    strInit(&D_8014D25C, D_8014D354, strCallback, D_8014D350[id].unk10);
    D_8014D0D0 = 0;
    D_8014D0D4 = 0;
    r = strNextVlc(&D_8014D22C);
    if (r == -2) {
        skipped = 1;
    }
    if (r == -1) {
        goto retry;
    }
    SetDispMask(1);
    if (r == 0) {
        for (;;) {
            DecDCTin(D_8014D22C.vlcbuf[D_8014D22C.vlcid], 3);
            DecDCTout((u_long *)D_8014D22C.imgbuf, D_8014D22C.slice.w * D_8014D22C.slice.h / 2);
            r = strNextVlc(&D_8014D22C);
            if (r == -1) {
                goto retry;
            }
            if (r == -2) {
                skipped = 1;
                break;
            }
            if (r == -3) {
                break;
            }
            strSync(&D_8014D22C, 0);
            VSync(0);
            D_8014D348 = D_8014D22C.rectid ^ 1;
            func_801343A0(D_8014D348);
            func_8013FA3C(D_8014D0F8, 0);
            if (D_8014D350[id].unk14) {
                if ((int)D_8014D0D4 > 60) {
                    if (D_8014D0F4) {
                        StopCallbacks();
                        FadeOut();
                        printf("Out by Keyh\n");
                        skipped = 1;
                        break;
                    }
                    if (D_8014D0F0) {
                        StopCallbacks();
                        FadeOut();
                        printf("Out by KeyRdown");
                        break;
                    }
                }
            } else {
                func_8013ED84();
                if (D_8014D0F4) {
                    StopCallbacks();
                    FadeOut();
                    printf("Out by Keyh\n");
                    skipped = 1;
                    break;
                }
                if (D_8014D0F0) {
                    StopCallbacks();
                    FadeOut();
                    printf("Out by KeyRdown");
                    break;
                }
            }
            if (D_8014D340 == 1) {
                StopCallbacks();
                param[0] = 0x48;
                CdControlB(0x0E, param, 0);
                printf("Wait END\n");
                if (D_8014D350[id].unk10 == 1) {
                    do {
                        CdReady(0, 0);
                        CdGetSector(D_8014D228, 0x200);
                        hdr = (DPSHEADER *)D_8014D228;
                    } while (hdr->width != 0x4E45 || hdr->height != 0x44);
                }
                printf("Out cine sound\n");
                SsSetMVol(0, 0);
                for (v = D_8014D34C >> 15; v >= 0; v--) {
                    SsSetSerialVol(0, v, v);
                }
                printf("Out end scene\n");
                break;
            }
            D_8014D0D0++;
        }
    }
    SsSetSerialVol(0, 0, 0);
    param[0] = 0x80;
    CdControlB(0x0E, param, 0);
    CdControlB(0x09, 0, 0);
    SsSetMVol(127, 127);
    free(D_8014D228);
    return skipped;
}

/* The screen for movies: 24-bit display, two w x h buffers one above the
 * other, both cleared. */
void func_80133AE4(int w, int h) {
    RECT rect;
    DRAWENV *draw;

    ResetGraph(3);
    SetGraphDebug(0);
    SetDefDispEnv(&D_8014D260[0], 0, 0, w, h);
    SetDefDispEnv(&D_8014D260[1], 0, 256, w, h);
    SetVideoMode(1);
    D_8014D260[0].screen.x = D_8014D260[1].screen.x = 0;
    D_8014D260[0].screen.y = D_8014D260[1].screen.y = 14;
    SetDefDrawEnv(&D_8014D288[0], 0, 0, w, h);
    draw = &D_8014D288[1];
    SetDefDrawEnv(draw, 0, 256, w, h);
    D_8014D260[0].screen.w = D_8014D260[1].screen.w = 256;
    D_8014D260[0].screen.h = D_8014D260[1].screen.h = 256;
    D_8014D288[0].isbg = D_8014D288[1].isbg = 0;
    D_8014D288[0].dtd = D_8014D288[1].dtd = 0;
    D_8014D288[0].r0 = 0;
    D_8014D288[0].g0 = 0;
    D_8014D288[0].b0 = 0;
    draw->r0 = 0;
    draw->g0 = 0;
    draw->b0 = 0;
    D_8014D260[0].isrgb24 = 1;
    D_8014D260[1].isrgb24 = 1;
    rect.x = 0;
    rect.y = 0;
    rect.w = 480;
    rect.h = 256;
    DrawSync(0);
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    rect.x = 0;
    rect.y = 256;
    rect.w = 480;
    rect.h = 256;
    DrawSync(0);
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
    PutDispEnv(&D_8014D260[D_8014D348]);
    PutDrawEnv(&D_8014D288[D_8014D348 ^ 1]);
    VSync(0);
}

/* DecDCTout's callback: sends the decoded slice to VRAM and starts the next
 * one, or flips the frame buffers when the frame is done. */
void strCallback(void) {
    if (D_801C646C) {
        StCdInterrupt();
        D_801C646C = 0;
    }
    DrawSync(0);
    LoadImage(&D_8014D22C.slice, (u_long *)D_8014D22C.imgbuf);
    DrawSync(0);
    D_8014D22C.slice.x += D_8014D22C.slice.w;
    if (D_8014D22C.slice.x <
        D_8014D22C.rect[D_8014D22C.rectid].x + D_8014D22C.rect[D_8014D22C.rectid].w) {
        DecDCTout((u_long *)D_8014D22C.imgbuf, D_8014D22C.slice.w * D_8014D22C.slice.h / 2);
    } else {
        D_8014D22C.isdone = 1;
        D_8014D22C.rectid ^= 1;
        D_8014D22C.slice.x = D_8014D22C.rect[D_8014D22C.rectid].x;
        D_8014D22C.slice.y = D_8014D22C.rect[D_8014D22C.rectid].y;
    }
}

/* The next frame from the ring buffer, or 0. Also tracks the frame number,
 * flags the end of the movie, fades the CD audio out near it, and centres
 * the picture when its size changes. */
u_long *strNext(DECENV *dec) {
    u_long *addr;
    StHEADER *sector;
    int cnt = 100000;
    u_long max;

    while (StGetNext(&addr, (u_long **)&sector)) {
        if (--cnt == 0) {
            return 0;
        }
    }
    max = D_8014D0E4;
    if (max < sector->frameCount) {
        max = sector->frameCount;
    }
    D_8014D0E4 = max;
    D_8014D0D4 = sector->frameCount;
    if (D_8014D350[D_8014D358].unk10 == 1) {
        if (sector->frameCount >= D_8014D354 - 5) {
            D_8014D340 = 1;
        }
    } else {
        if (sector->frameCount >= D_8014D354 - 5) {
            D_8014D340 = 1;
        }
        if (sector->frameCount >= D_8014D354 - 11) {
            D_8014D34C -= 0xCC000;
            SsSetSerialVol(0, (D_8014D34C * 2) >> 16, (D_8014D34C * 2) >> 16);
        }
    }
    if (sector->type != 0x8001) {
        printf("Not Str Header %04x %04x\n", sector->id, sector->type);
        StFreeRing(addr);
        return 0;
    }
    if (addr[0] != sector->headm || addr[1] != sector->headv) {
        printf("header is wrong!\n");
        return 0;
    }
    if (D_8014D0C8 != sector->width || D_8014D0CC != sector->height) {
        D_8014D0C8 = sector->width;
        D_8014D0CC = sector->height;
        dec->rect[0].x =
            D_8014D288[0].ofs[0] + (D_8014D288[0].clip.w * 3 / 2 >> 1) - (D_8014D0C8 * 3 / 2 >> 1);
        dec->rect[0].y = D_8014D288[0].ofs[1] + (D_8014D288[0].clip.h >> 1) - (D_8014D0CC >> 1);
        dec->rect[1].x =
            D_8014D288[1].ofs[0] + (D_8014D288[1].clip.w * 3 / 2 >> 1) - (D_8014D0C8 * 3 / 2 >> 1);
        dec->rect[1].y = D_8014D288[1].ofs[1] + (D_8014D288[1].clip.h >> 1) - (D_8014D0CC >> 1);
    }
    dec->rect[0].w = dec->rect[1].w = D_8014D0C8 * 3 / 2;
    dec->rect[0].h = dec->rect[1].h = D_8014D0CC;
    dec->slice.h = D_8014D0CC;
    return addr;
}

/* Starts streaming: XA filter on file 1 channel 1, seek, then read at
 * double speed (mode 1: 0x168) or with the ADPCM bit too (0x1E8). */
void strKickCD(CdlLOC *loc, int mode) {
    CdlFILTER filter;
    u_char result[8];

    filter.file = 1;
    filter.chan = 1;
    CdControlB(0x0D, (u_char *)&filter, result);
    CdControlB(0x15, (u_char *)loc, 0);
    if (mode == 1) {
        while (CdRead2(0x168) == 0) {
        }
    } else {
        while (CdRead2(0x1E8) == 0) {
        }
    }
}

/* Waits for the frame to finish decoding, giving up after a while. */
void strSync(DECENV *dec, int mode) {
    volatile u_long cnt = 100000;

    while (dec->isdone == 0) {
        if (--cnt == 0) {
            printf("time out in decoding !\n");
            dec->isdone = 1;
            dec->rectid = dec->rectid ^ 1;
            dec->slice.x = dec->rect[dec->rectid].x;
            dec->slice.y = dec->rect[dec->rectid].y;
        }
    }
    dec->isdone = 0;
}

/* Decodes the VLC of the next frame into the other VLC buffer; -1 when no
 * frame came. */
int strNextVlc(DECENV *dec) {
    int cnt = 100000;
    u_long *next;

    while ((next = strNext(dec)) == 0) {
        if (--cnt == 0) {
            return -1;
        }
    }
    dec->vlcid ^= 1;
    func_80136644(next, dec->vlcbuf[dec->vlcid]);
    StFreeRing(next);
    return 0;
}

void strInit(CdlLOC *loc, int unused, StrCallback callback, int mode) {
    DecDCTReset(0); /* DecDCTReset(0) in the sample */
    func_801365F8();
    D_8014D340 = 0;
    DecDCToutCallback(callback);
    StSetRing(D_8014D228, 32);
    StSetStream(1, 1, 0xFFFFFFFF, 0, 0);
    strKickCD(loc, mode);
}

// The statement order is what gives the original's scheduling.
void strSetDefDecEnv(DECENV *dec, int x0, int y0, int x1, int y1, int w, int h) {
    dec->vlcid = 0;
    dec->rectid = 0;
    dec->isdone = 0;
    dec->rect[0].x = x0;
    dec->rect[0].y = y0;
    dec->imgbuf = D_801C0A60;
    dec->rect[1].x = x1;
    dec->slice.x = x0;
    dec->vlcbuf[0] = D_8014D0C0;
    dec->vlcbuf[1] = D_8014D0C4;
    dec->slice.y = y0;
    dec->rect[0].w = w * 3;
    dec->rect[0].h = h;
    dec->rect[1].w = w * 3;
    dec->rect[1].h = h;
    dec->rect[1].y = y1;
    dec->slice.h = h;
    dec->slice.w = 24;
}

/* Shows buffer id and draws into the other one. */
void func_801343A0(int id) {
    PutDispEnv(&D_8014D260[id]);
    PutDrawEnv(&D_8014D288[id ^ 1]);
}

void func_80134404(int *key) {
    if (*key == 0xFF) {
        D_8014D0F4 = 1;
    }
}

void func_80134424(int *key) {
    if (*key == 0xFF) {
        D_8014D0F0 = 1;
    }
}

/* A 24-bit pixel's channels, offset by d (the dither), into IR1-IR3: one
 * mtc2 per channel, so each channel's live range is the same length and
 * the three take $v1, $a0, $a1 in order (with one GTE_SET_IR the first
 * loaded lives longest and comes last) */
#define DITHER_IR(d) \
    r += (d); \
    g += (d); \
    bl += (d); \
    r <<= 4; \
    g <<= 4; \
    bl <<= 4; \
    GTE_MTC2(r, 9); \
    GTE_MTC2(g, 10); \
    GTE_MTC2(bl, 11);
#define DITHER_LOAD(o) \
    r = p[o]; \
    g = p[(o) + 1]; \
    bl = p[(o) + 2];
/* One row of 4-pixel groups, each pixel's channels loaded before the
 * previous pixel's colour is read back */
#define DITHER_ROW(a, b, cc, d) \
    n = w; \
    do { \
        DITHER_LOAD(0); \
        DITHER_IR(a); \
        DITHER_LOAD(3); \
        GTE_MFC2(c, 29); \
        q[0] = c; \
        DITHER_IR(b); \
        DITHER_LOAD(6); \
        GTE_MFC2(c, 29); \
        q[1] = c; \
        DITHER_IR(cc); \
        DITHER_LOAD(9); \
        GTE_MFC2(c, 29); \
        q[2] = c; \
        DITHER_IR(d); \
        n--; \
        p += 12; \
        GTE_MFC2(c, 29); \
        q[3] = c; \
        q += 4; \
    } while (n);

/* Turns the MDEC's 24-bit output at out (w by h pixels) into 15-bit in
 * place, 4 rows at a time: copied to the scratchpad, then each pixel
 * through the GTE's IR-to-ORGB conversion with a 4x4 ordered dither. */
void func_80134444(CPair *buf, u_long *out, int w, int h) {
    u16 *q = (u16 *)out;
    u_long *s = (u_long *)q;
    u_long *sp;
    u8 *p;
    int n;
    int k;
    int c;
    int r;
    int g;
    int bl;
    u_long w0;
    u_long w1;
    u_long w2;
    u_long w3;

    h = (h + 3) >> 2;
    w = (w + 3) >> 2;
    do {
        p = (u8 *)0x1F800200;
        sp = (u_long *)0x1F800200;
        k = w * 3;
        do {
            w0 = s[0];
            w1 = s[1];
            w2 = s[2];
            w3 = s[3];
            sp[0] = w0;
            sp[1] = w1;
            sp[2] = w2;
            sp[3] = w3;
            s += 4;
            sp += 4;
        } while (--k);
        DITHER_ROW(-4, 0, -3, 1);
        DITHER_ROW(2, -2, 3, -1);
        DITHER_ROW(-3, 1, -4, 0);
        DITHER_ROW(3, -1, 2, -2);
    } while (--h);
}

/* The column loop is a goto loop: as a C loop, the loop pass hoists
 * (mode + 2) * 4 and strength-reduces x + i * 16, which the original doesn't.
 * But the original's saved registers (i, buf, image in $s3-$s5) are those of
 * references weighted as a loop's: the do { } while (0) around the body gives
 * that weight (loop notes, nothing for the loop pass to move). The column's
 * start and the table index are written as integer and shift arithmetic for
 * the original's operand order; i = 0 after DecDCTReset(0) leaves the call's
 * argument first for the delay slot after bcmp. */
/* Decodes a BS picture with the MDEC into VRAM at x, y, using buf (base,
 * size) as scratch: 16 pixels wide strips; an "MCOL" picture is a table of
 * separately coded strips. In 16-bit mode near-black pixels become 0
 * (transparent). Returns 1 if anything was shown. */
int func_80134948(CPair *buf, void *image_, int mode, int x, int y) {
    u8 *image = (u8 *)image_;
    RECT rect;
    int ok = 0;
    u8 *data = image + 8;
    int size;
    int words;
    u_long *out;

    if (bcmp(data, "MCOL", 4) == 0) {
        int cols;
        int i;
        u8 *col;
        int sz;
        int nw;
        u_long *o;
        short *p;
        int k;
        short c;
        int j;
        int n;
        int r;
        int g;
        int b;

        cols = *(u16 *)(image + 4) >> 4;
        col = (u8 *)(cols * 4 + (u32)image + 0xC);
        DecDCTReset(0);
        i = 0;
        func_801365F8();
        if (cols != 0) {
        next:
            do { /* a loop's weights for the register allocator (above) */
                sz = DecDCTBufSize((u_long *)col) * 4;
                nw = (mode + 2) * (*(u16 *)(image + 6) << 2);
                o = (u_long *)(buf->m_00 + sz + 4);
                if (sz + nw * 4 < buf->m_04) {
                    func_80136644((u_long *)col, (u_long *)buf->m_00);
                    DecDCTin((u_long *)buf->m_00, mode);
                    rect.w = 16;
                    rect.y = y;
                    rect.x = x + i * 16;
                    rect.h = *(u16 *)(image + 6);
                    DecDCTout(o, nw);
                    DecDCToutSync(0);
                    if (mode) {
                        func_80134444(buf, o, 16, *(u16 *)(image + 6));
                    } else {
                        p = (short *)o;
                        n = nw * 2;
                        for (k = 0; k < n; k++) {
                            c = *p;
                            r = c & 0x1F;
                            g = c & 0x3E0;
                            b = c & 0x7C00;
                            if (r < 3 || g < 0x41 || b < 0x801) {
                                *p = 0;
                            }
                            p++;
                        }
                    }
                    LoadImage(&rect, o);
                    ok = 1;
                } else {
                    printf("MDEC Tmp Buffer size is more lower ");
                }
                j = i + 1;
            } while (0);
            col += (*(u32 *)(data + (j << 2)) >> 2) << 2;
            i = j;
            if (i < cols) {
                goto next;
            }
        }
    } else {
        size = DecDCTBufSize((u_long *)data);
        out = (u_long *)(buf->m_00 + size * 4 + 4);
        words = *(u16 *)(image + 6) * 8;
        if (size * 4 + *(u16 *)(image + 6) * 32 < buf->m_04) {
            DecDCTReset(0);
            func_801365F8();
            func_80136644((u_long *)data, (u_long *)buf->m_00);
            DecDCTin((u_long *)buf->m_00, 0);
            rect.w = 16;
            rect.y = y;
            rect.h = *(u16 *)(image + 6);
            for (rect.x = x; rect.x < x + *(u16 *)(image + 4); rect.x += 16) {
                DecDCTout(out, words);
                DecDCToutSync(0);
                LoadImage(&rect, out);
                DrawSync(0);
            }
            ok = 1;
        } else {
            printf("MDEC Tmp Buffer size is more lower ");
        }
    }
    return ok;
}

void CPair::Set(int a, int b) {
    m_00 = a;
    m_04 = b;
}

CPair::~CPair() {
}

CPair::CPair() {
    m_00 = 0;
    m_04 = 0;
}

/* A bevelled frame, 3 pixels wide, around the 128x43 box at x, y: four
 * flat quads drawn at once. */
void func_80134CA0(int x, int y, int color) {
    POLY_F4 p;
    char c = color;

    ((u_char *)&p.tag)[3] = 5;
    p.code = 0x28;
    p.r0 = c;
    p.g0 = c;
    p.b0 = c;
    p.x0 = x;
    p.y0 = y;
    p.x1 = x - 3;
    p.y1 = y - 3;
    p.x2 = x + 128;
    p.y2 = y;
    p.x3 = x + 131;
    p.y3 = y - 3;
    func_8013C6F0(&p);
    ((u_char *)&p.tag)[3] = 5;
    p.code = 0x28;
    p.r0 = c;
    p.g0 = c;
    p.b0 = c;
    p.x0 = x + 128;
    p.y0 = y;
    p.x1 = x + 131;
    p.y1 = y - 3;
    p.x2 = x + 128;
    p.y2 = y + 43;
    p.x3 = x + 131;
    p.y3 = y + 46;
    func_8013C6F0(&p);
    ((u_char *)&p.tag)[3] = 5;
    p.code = 0x28;
    p.r0 = c;
    p.g0 = c;
    p.b0 = c;
    p.x0 = x;
    p.y0 = y;
    p.x1 = x - 3;
    p.y1 = y - 3;
    p.x2 = x;
    p.y2 = y + 43;
    p.x3 = x - 3;
    p.y3 = y + 46;
    func_8013C6F0(&p);
    ((u_char *)&p.tag)[3] = 5;
    p.code = 0x28;
    p.r0 = c;
    p.g0 = c;
    p.b0 = c;
    p.x0 = x;
    p.y0 = y + 43;
    p.x1 = x - 3;
    p.y1 = y + 46;
    p.x2 = x + 128;
    p.y2 = y + 43;
    p.x3 = x + 131;
    p.y3 = y + 46;
    func_8013C6F0(&p);
}

/* The language choice: shows the picture, then moves a frame over a 3x2
 * grid until a choice is made or about 500 frames pass. The game reads the
 * choice (column + 3 * row) at 0x80010004. Also opens MR3.DAT and loads the
 * game (data\\LANGIMG.DAT) first. */
void Startup(void) {
    Choice choice;
    RECT rect;
    u32 size;
    int count = 1000;

    func_80135D34(0);
    D_8019D480 = OpenArchive("\\MR3.DAT;1", (void *)0x80010008);
    LoadFile("data\\LANGIMG.DAT", (u8 *)0x800117F0, &size);
    func_80134948(&D_8014D3F8, gLanguageBs + 4, 1, 0, 0);
    rect.x = 0;
    rect.y = 0;
    rect.w = 640;
    rect.h = 256;
    StoreImage(&rect, (u_long *)D_8014D480);
    *(u32 *)0x80010000 = 0x12345670;
    D_8014D3F4 = (u32 *)0x80010004;
    do {
        func_8013FA3C(&D_8014D35C, &choice);
        DrawSync(0);
        rect.y = (D_8019DA5C ^ 1) << 8;
        LoadImage(&rect, (u_long *)D_8014D480);
        DrawSync(0);
        count -= 2;
        func_80134CA0(choice.col * 160 + 96, choice.row * 77 + 68, (D_8019DA5C << 7) | 0x40);
        VSync(2);
        func_80136450();
        if (count < 0) {
            SsUtKeyOn(D_8019D990, 0, 0, 0x71, 0, 0x7F, 0x7F);
            break;
        }
    } while (choice.done == 0);
    func_80136540();
    *D_8014D3F4 = choice.col + choice.row * 3;
}
