#include "sces/movie.h"
#include "common.h"
#include "sces/boot.h"
#include <inline_c.h>
#include <libcd.h>
#include <libetc.h>
#include <libgpu.h>
#include <libpress.h>
#include <libsnd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The file's data (0x8014D0C0-0x8014D3F8), in the original's order. Every
 * global here has an initialiser: GCC writes one without it at the end of
 * the file's data, and the handlers' tables, which have callbacks, come
 * between them. The words nothing reads are named by their address. */
u_long *Movie::s_vlcBuf0 = 0;
u_long *Movie::s_vlcBuf1 = 0;
int Movie::s_width = 0;
int Movie::s_height = 0;
int Movie::s_framesShown = 0;
u_long Movie::s_frame = 0;
int D_8014D0D8 = 1500;
int D_8014D0DC = 0;
int D_8014D0E0 = 0;
u_long Movie::s_maxFrame = 0;
int D_8014D0E8 = 0;
int D_8014D0EC = 0;
int Movie::s_stopped = 0;
int Movie::s_skipped = 0;
/* The movie's handlers: two buttons (digital and analog 5 and 12) end it,
 * through Movie::KeyStop and Movie::KeySkip. The second port has none. */
InputHandler Movie::s_pads[2] = {
    {0,
     0,
     {0, 0, 0, 0, 0, (InputCallback)Movie::KeyStop, 0, 0, 0, 0, 0, 0,
      (InputCallback)Movie::KeySkip},
     {0, 0, 0, 0, 0, (InputCallback)Movie::KeyStop, 0, 0, 0, 0, 0, 0,
      (InputCallback)Movie::KeySkip}},
};
u_long *Movie::s_ring = 0;
DECENV Movie::s_dec = {};
CdlLOC Movie::s_loc = {0};
DISPENV Movie::s_disp[2] = {};
DRAWENV Movie::s_draw[2] = {};
int Movie::s_ending = 0;
int D_8014D344 = 0;
int Movie::s_shown = 0;
int Movie::s_volume = 0;
MovieEntry *Movie::s_table = 0;
u_long Movie::s_lastFrame = 0;
int Movie::s_id = 0;
/* The language choice's handler: four buttons move (LanguageChoice::Down...),
 * one takes the language (LanguageChoice::Select). */
InputHandler LanguageChoice::s_pad = {
    0,
    0,
    {(InputCallback)LanguageChoice::Up, (InputCallback)LanguageChoice::Down,
     (InputCallback)LanguageChoice::Left, (InputCallback)LanguageChoice::Right,
     0, (InputCallback)LanguageChoice::Select},
    {(InputCallback)LanguageChoice::Up, (InputCallback)LanguageChoice::Down,
     (InputCallback)LanguageChoice::Left, (InputCallback)LanguageChoice::Right,
     0, (InputCallback)LanguageChoice::Select},
};
u32 *LanguageChoice::s_out = 0;

/* The decoded slice buffer (strSetDefDecEnv; 16 pixels by 480 lines of
 * 24-bit), the file's .bss: a file static (.lcomm), the first of .bss
 * (0x801C0A60), after SNMAIN's .sbss (a C++ global without an initialiser
 * would be .data). */
static u_short gSliceBuf[16 * 480 * 3 / 2];

/* Stops feeding the decoder: no more MDEC or CD callbacks. */
inline void Movie::StopCallbacks(void) {
  DecDCToutCallback(0);
  CdDataCallback(0);
  CdReadyCallback(0);
}

/* Fades the music out, as many steps as the CD audio's volume. */
inline void Movie::FadeOut(void) {
  int volume;

  for (volume = s_volume >> 15; volume >= 0; volume--) {
    SsSetMVol(volume, volume);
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
int Movie::Play(int id, MovieEntry *movies, int unused, int keepScreen) {
  CdlFILE file;
  u_long sector[CD_SECTOR_SIZE / sizeof(u_long)];
  DPSHEADER *header;
  u_char param[8];
  char path[0x88];
  int skipped = 0;
  int status;
  int volume;

  s_stopped = 0;
  s_skipped = 0;
  s_id = id;
  s_table = movies;
  s_ring = (u_long *)malloc(MOVIE_RING_SECTORS * CD_SECTOR_SIZE);
  if (s_ring == 0) {
    printf("No Memory to play movie %s \n", s_table[id].name);
    return -1;
  }
  goto start;
retry:
  StopCallbacks();
  SsSetSerialVol(0, 0, 0);
  param[0] = CdlModeSpeed;
  CdControlB(CdlSetmode, param, 0);
  CdControlB(CdlPause, 0, 0);
  printf(retryMsg);
start:
  s_volume = 0x4D0000;
  SsSetSerialVol(0, 0x9A, 0x9A);
  s_maxFrame = 0;
  sprintf(path, "\\CINE\\%s", s_table[id].name);
  StrUpper(path);
  strcat(path, ";1");
  if (CdSearchFile(&file, path) == 0) {
    printf("Error to open a file %s on CD \n", s_table[id].name);
    free(s_ring);
    return -1;
  }
  CdControlB(CdlSeekL, (u_char *)&file, 0);
  CdRead(1, sector, CdlModeSpeed);
  while (CdReadSync(1, 0) > 0) {
  }
  header = (DPSHEADER *)sector;
  if (header->id != DPS_HEADER_ID && header->type != DPS_HEADER_TYPE) {
    printf("%s is not Dps File\n", path);
    printf("ID %04x Type %04x\n", header->id, header->type);
    free(s_ring);
    return -1;
  }
  {
    /* the retry message's place in .rodata (retryMsg above) */
    static const char retryText[] asm("retryMsg") UNUSED = "Retry \n";
  }
  CdIntToPos(CdPosToInt(&file.pos) + 5, &file.pos);
  VSync(0);
  s_lastFrame = header->frames;
  s_loc.minute = file.pos.minute;
  s_loc.second = file.pos.second;
  s_loc.sector = file.pos.sector;
  if (keepScreen == 0) {
    ScreenInit(320, 256);
  }
  strSetDefDecEnv(
      &s_dec, (s_draw[0].clip.w >> 1) + s_draw[0].ofs[0] - header->width / 2,
      (s_draw[0].clip.h >> 1) + s_draw[0].ofs[1] - header->height / 2,
      (s_draw[1].clip.w >> 1) + s_draw[1].ofs[0] - header->width / 2,
      (s_draw[1].clip.h >> 1) + s_draw[1].ofs[1] - header->height / 2,
      header->width, header->height);
  strInit(&s_loc, s_lastFrame, strCallback, s_table[id].unk10);
  s_framesShown = 0;
  s_frame = 0;
  status = strNextVlc(&s_dec);
  if (status == STR_SKIP) {
    skipped = 1;
  }
  if (status == STR_NO_FRAME) {
    goto retry;
  }
  SetDispMask(1);
  if (status == STR_OK) {
    for (;;) {
      DecDCTin(s_dec.vlcbuf[s_dec.vlcid], 3); // 24-bit (libpress's mode 3)
      DecDCTout((u_long *)s_dec.imgbuf, s_dec.slice.w * s_dec.slice.h / 2);
      status = strNextVlc(&s_dec);
      if (status == STR_NO_FRAME) {
        goto retry;
      }
      if (status == STR_SKIP) {
        skipped = 1;
        break;
      }
      if (status == STR_STOP) {
        break;
      }
      strSync(&s_dec, 0);
      VSync(0);
      s_shown = s_dec.rectid ^ 1;
      ShowBuffer(s_shown);
      InputEvents::Poll(s_pads, 0);
      if (s_table[id].unk14) {
        if ((int)s_frame > MOVIE_SKIP_AFTER_FRAMES) {
          if (s_skipped) {
            StopCallbacks();
            FadeOut();
            printf("Out by Keyh\n");
            skipped = 1;
            break;
          }
          if (s_stopped) {
            StopCallbacks();
            FadeOut();
            printf("Out by KeyRdown");
            break;
          }
        }
      } else {
        InputButtons::ReadBoth();
        if (s_skipped) {
          StopCallbacks();
          FadeOut();
          printf("Out by Keyh\n");
          skipped = 1;
          break;
        }
        if (s_stopped) {
          StopCallbacks();
          FadeOut();
          printf("Out by KeyRdown");
          break;
        }
      }
      if (s_ending == 1) {
        StopCallbacks();
        param[0] = CdlModeRT | CdlModeSF;
        CdControlB(CdlSetmode, param, 0);
        printf("Wait END\n");
        if (s_table[id].unk10 == 1) {
          do {
            CdReady(0, 0);
            CdGetSector(s_ring, CD_SECTOR_SIZE / 4);
            header = (DPSHEADER *)s_ring;
          } while (header->width != DPS_HEADER_END_WIDTH ||
                   header->height != DPS_HEADER_END_HEIGHT);
        }
        printf("Out cine sound\n");
        SsSetMVol(0, 0);
        for (volume = s_volume >> 15; volume >= 0; volume--) {
          SsSetSerialVol(0, volume, volume);
        }
        printf("Out end scene\n");
        break;
      }
      s_framesShown++;
    }
  }
  SsSetSerialVol(0, 0, 0);
  param[0] = CdlModeSpeed;
  CdControlB(CdlSetmode, param, 0);
  CdControlB(CdlPause, 0, 0);
  SsSetMVol(SOUND_VOLUME_MAX, SOUND_VOLUME_MAX);
  free(s_ring);
  return skipped;
}

/* The screen for movies: 24-bit display, two w x h buffers one above the
 * other, both cleared. */
void Movie::ScreenInit(int w, int h) {
  RECT rect;
  DRAWENV *draw;

  ResetGraph(3);
  SetGraphDebug(0);
  SetDefDispEnv(&s_disp[0], 0, 0, w, h);
  SetDefDispEnv(&s_disp[1], 0, 256, w, h);
  SetVideoMode(MODE_PAL);
  s_disp[0].screen.x = s_disp[1].screen.x = 0;
  s_disp[0].screen.y = s_disp[1].screen.y = 14;
  SetDefDrawEnv(&s_draw[0], 0, 0, w, h);
  draw = &s_draw[1];
  SetDefDrawEnv(draw, 0, 256, w, h);
  s_disp[0].screen.w = s_disp[1].screen.w = 256;
  s_disp[0].screen.h = s_disp[1].screen.h = 256;
  s_draw[0].isbg = s_draw[1].isbg = 0;
  s_draw[0].dtd = s_draw[1].dtd = 0;
  s_draw[0].r0 = 0;
  s_draw[0].g0 = 0;
  s_draw[0].b0 = 0;
  draw->r0 = 0;
  draw->g0 = 0;
  draw->b0 = 0;
  s_disp[0].isrgb24 = 1;
  s_disp[1].isrgb24 = 1;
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
  PutDispEnv(&s_disp[s_shown]);
  PutDrawEnv(&s_draw[s_shown ^ 1]);
  VSync(0);
}

/* DecDCTout's callback: sends the decoded slice to VRAM and starts the next
 * one, or flips the frame buffers when the frame is done. */
void strCallback(void) {
  if (StCdIntrFlag) {
    StCdInterrupt();
    StCdIntrFlag = 0;
  }
  DrawSync(0);
  LoadImage(&Movie::s_dec.slice, (u_long *)Movie::s_dec.imgbuf);
  DrawSync(0);
  Movie::s_dec.slice.x += Movie::s_dec.slice.w;
  if (Movie::s_dec.slice.x < Movie::s_dec.rect[Movie::s_dec.rectid].x +
                                 Movie::s_dec.rect[Movie::s_dec.rectid].w) {
    DecDCTout((u_long *)Movie::s_dec.imgbuf,
              Movie::s_dec.slice.w * Movie::s_dec.slice.h / 2);
  } else {
    Movie::s_dec.isdone = 1;
    Movie::s_dec.rectid ^= 1;
    Movie::s_dec.slice.x = Movie::s_dec.rect[Movie::s_dec.rectid].x;
    Movie::s_dec.slice.y = Movie::s_dec.rect[Movie::s_dec.rectid].y;
  }
}

/* The next frame from the ring buffer, or 0. Also tracks the frame number,
 * flags the end of the movie, fades the CD audio out near it, and centres
 * the picture when its size changes. */
u_long *strNext(DECENV *dec) {
  u_long *addr;
  StHEADER *sector;
  int tries = 100000;
  u_long maxFrame;

  while (StGetNext(&addr, (u_long **)&sector)) {
    if (--tries == 0) {
      return 0;
    }
  }
  maxFrame = Movie::s_maxFrame;
  if (maxFrame < sector->frameCount) {
    maxFrame = sector->frameCount;
  }
  Movie::s_maxFrame = maxFrame;
  Movie::s_frame = sector->frameCount;
  if (Movie::s_table[Movie::s_id].unk10 == 1) {
    if (sector->frameCount >= Movie::s_lastFrame - 5) {
      Movie::s_ending = 1;
    }
  } else {
    if (sector->frameCount >= Movie::s_lastFrame - 5) {
      Movie::s_ending = 1;
    }
    if (sector->frameCount >= Movie::s_lastFrame - 11) {
      Movie::s_volume -= 0xCC000;
      SsSetSerialVol(0, (Movie::s_volume * 2) >> 16,
                     (Movie::s_volume * 2) >> 16);
    }
  }
  if (sector->type != ST_HEADER_TYPE_MDEC) {
    printf("Not Str Header %04x %04x\n", sector->id, sector->type);
    StFreeRing(addr);
    return 0;
  }
  if (addr[0] != sector->headm || addr[1] != sector->headv) {
    printf("header is wrong!\n");
    return 0;
  }
  if (Movie::s_width != sector->width || Movie::s_height != sector->height) {
    Movie::s_width = sector->width;
    Movie::s_height = sector->height;
    dec->rect[0].x = Movie::s_draw[0].ofs[0] +
                     (Movie::s_draw[0].clip.w * 3 / 2 >> 1) -
                     (Movie::s_width * 3 / 2 >> 1);
    dec->rect[0].y = Movie::s_draw[0].ofs[1] + (Movie::s_draw[0].clip.h >> 1) -
                     (Movie::s_height >> 1);
    dec->rect[1].x = Movie::s_draw[1].ofs[0] +
                     (Movie::s_draw[1].clip.w * 3 / 2 >> 1) -
                     (Movie::s_width * 3 / 2 >> 1);
    dec->rect[1].y = Movie::s_draw[1].ofs[1] + (Movie::s_draw[1].clip.h >> 1) -
                     (Movie::s_height >> 1);
  }
  dec->rect[0].w = dec->rect[1].w = Movie::s_width * 3 / 2;
  dec->rect[0].h = dec->rect[1].h = Movie::s_height;
  dec->slice.h = Movie::s_height;
  return addr;
}

/* Starts streaming: XA filter on file 1 channel 1, seek, then read at
 * double speed (mode 1: 0x168) or with the ADPCM bit too (0x1E8). */
void strKickCD(CdlLOC *loc, int mode) {
  CdlFILTER filter;
  u_char result[8];

  filter.file = 1;
  filter.chan = 1;
  CdControlB(CdlSetfilter, (u_char *)&filter, result);
  CdControlB(CdlSeekL, (u_char *)loc, 0);
  if (mode == 1) {
    while (CdRead2(CdlModeStream | CdlModeRT | CdlModeSize1 | CdlModeSF) == 0) {
    }
  } else {
    while (CdRead2(CdlModeStream | CdlModeSpeed | CdlModeRT | CdlModeSize1 |
                   CdlModeSF) == 0) {
    }
  }
}

/* Waits for the frame to finish decoding, giving up after a while. */
void strSync(DECENV *dec, int mode) {
  volatile u_long tries = 100000;

  while (dec->isdone == 0) {
    if (--tries == 0) {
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
  int tries = 100000;
  u_long *next;

  while ((next = strNext(dec)) == 0) {
    if (--tries == 0) {
      return STR_NO_FRAME;
    }
  }
  dec->vlcid ^= 1;
  VlcDecode(next, dec->vlcbuf[dec->vlcid]);
  StFreeRing(next);
  return STR_OK;
}

void strInit(CdlLOC *loc, int unused, StrCallback callback, int mode) {
  DecDCTReset(0); /* DecDCTReset(0) in the sample */
  VlcInit();
  Movie::s_ending = 0;
  DecDCToutCallback(callback);
  StSetRing(Movie::s_ring, MOVIE_RING_SECTORS);
  StSetStream(1, 1, 0xFFFFFFFF, 0, 0);
  strKickCD(loc, mode);
}

// The statement order is what gives the original's scheduling.
void strSetDefDecEnv(DECENV *dec, int x0, int y0, int x1, int y1, int width,
                     int height) {
  dec->vlcid = 0;
  dec->rectid = 0;
  dec->isdone = 0;
  dec->rect[0].x = x0;
  dec->rect[0].y = y0;
  dec->imgbuf = gSliceBuf;
  dec->rect[1].x = x1;
  dec->slice.x = x0;
  dec->vlcbuf[0] = Movie::s_vlcBuf0;
  dec->vlcbuf[1] = Movie::s_vlcBuf1;
  dec->slice.y = y0;
  dec->rect[0].w = width * 3;
  dec->rect[0].h = height;
  dec->rect[1].w = width * 3;
  dec->rect[1].h = height;
  dec->rect[1].y = y1;
  dec->slice.h = height;
  dec->slice.w = 24; // 16 pixels of 24 bits, in VRAM's 16-bit units
}

/* Shows buffer id and draws into the other one. */
void Movie::ShowBuffer(int id) {
  PutDispEnv(&s_disp[id]);
  PutDrawEnv(&s_draw[id ^ 1]);
}

void Movie::KeySkip(Ev *event) {
  if (event->value == INPUT_PRESSED) {
    s_skipped = 1;
  }
}

void Movie::KeyStop(Ev *event) {
  if (event->value == INPUT_PRESSED) {
    s_stopped = 1;
  }
}

/* A 24-bit pixel's channels, offset by the dither, into IR1-IR3: one
 * mtc2 per channel, so each channel's live range is the same length and
 * the three take $v1, $a0, $a1 in order (with one GTE_SET_IR the first
 * loaded lives longest and comes last) */
#define DITHER_IR(dither)                                                      \
  red += (dither);                                                             \
  green += (dither);                                                           \
  blue += (dither);                                                            \
  red <<= 4;                                                                   \
  green <<= 4;                                                                 \
  blue <<= 4;                                                                  \
  GTE_MTC2(red, 9);                                                            \
  GTE_MTC2(green, 10);                                                         \
  GTE_MTC2(blue, 11);
#define DITHER_LOAD(offset)                                                    \
  red = scratch[offset];                                                       \
  green = scratch[(offset) + 1];                                               \
  blue = scratch[(offset) + 2];
/* One row of 4-pixel groups, each pixel's channels loaded before the
 * previous pixel's colour is read back */
#define DITHER_ROW(dither0, dither1, dither2, dither3)                         \
  count = width;                                                               \
  do {                                                                         \
    DITHER_LOAD(0);                                                            \
    DITHER_IR(dither0);                                                        \
    DITHER_LOAD(3);                                                            \
    GTE_MFC2(colour, 29);                                                      \
    out[0] = colour;                                                           \
    DITHER_IR(dither1);                                                        \
    DITHER_LOAD(6);                                                            \
    GTE_MFC2(colour, 29);                                                      \
    out[1] = colour;                                                           \
    DITHER_IR(dither2);                                                        \
    DITHER_LOAD(9);                                                            \
    GTE_MFC2(colour, 29);                                                      \
    out[2] = colour;                                                           \
    DITHER_IR(dither3);                                                        \
    count--;                                                                   \
    scratch += 12;                                                             \
    GTE_MFC2(colour, 29);                                                      \
    out[3] = colour;                                                           \
    out += 4;                                                                  \
  } while (count);

/* Turns the MDEC's 24-bit output at pixels (width by height pixels) into 15-bit
 * in place, 4 rows at a time: copied to the scratchpad, then each pixel through
 * the GTE's IR-to-ORGB conversion with a 4x4 ordered dither. */
void WorkBuf::Rgb24To15(u_long *pixels, int width, int height) {
  u16 *out = (u16 *)pixels;
  u_long *in = (u_long *)out;
  u_long *copy;
  u8 *scratch;
  int count;
  int k;
  int colour;
  int red;
  int green;
  int blue;
  u_long word0;
  u_long word1;
  u_long word2;
  u_long word3;

  height = (height + 3) >> 2;
  width = (width + 3) >> 2;
  do {
    // the scratchpad, past its first 0x200 bytes
    scratch = (u8 *)getScratchAddr(0x80);
    copy = (u_long *)getScratchAddr(0x80);
    k = width * 3;
    do {
      word0 = in[0];
      word1 = in[1];
      word2 = in[2];
      word3 = in[3];
      copy[0] = word0;
      copy[1] = word1;
      copy[2] = word2;
      copy[3] = word3;
      in += 4;
      copy += 4;
    } while (--k);
    DITHER_ROW(-4, 0, -3, 1);
    DITHER_ROW(2, -2, 3, -1);
    DITHER_ROW(-3, 1, -4, 0);
    DITHER_ROW(3, -1, 2, -2);
  } while (--height);
}

/* The column loop: a while loop stepping i through j, the next column (which
 * also indexes the strips' table). As a for loop, or one with i++, the loop
 * pass hoists (mode + 2) * 4 and strength-reduces x + i * 16, which the
 * original doesn't. The column's start and the table index are written as
 * integer and shift arithmetic for the original's operand order; i = 0 after
 * DecDCTReset(0) leaves the call's argument first for the delay slot after
 * bcmp. */
/* Decodes a BS picture with the MDEC into VRAM at x, y, using the area
 * as scratch: 16 pixels wide strips; an "MCOL" picture is a table of
 * separately coded strips. In 16-bit mode near-black pixels become 0
 * (transparent). Returns 1 if anything was shown. */
int WorkBuf::DecodePicture(BsPicture *pic, int mode, int x, int y) {
  RECT rect;
  int ok = 0;
  u8 *data = (u8 *)pic->data;
  int size;
  int words;
  u_long *out;

  if (bcmp(data, "MCOL", 4) == 0) {
    int strips;
    int i;
    u8 *bitstream;
    int runLevelBytes;
    int stripWords;
    u_long *stripOut;
    short *pixel;
    int k;
    short colour;
    int next; // the next column
    int count;
    int red;
    int green;
    int blue;

    strips = pic->width >> 4; // WORK_BUF_STRIP_WIDTH's
    bitstream =
        (u8 *)(&pic->data[strips] + 1); // past MCOL and the strips' sizes
    DecDCTReset(0);
    i = 0;
    VlcInit();
    while (i < strips) {
      runLevelBytes = DecDCTBufSize((u_long *)bitstream) * 4;
      stripWords = (mode + 2) * (pic->height << 2);
      stripOut = (u_long *)(m_base + runLevelBytes + 4);
      if (runLevelBytes + stripWords * 4 < m_size) {
        VlcDecode((u_long *)bitstream, (u_long *)m_base);
        DecDCTin((u_long *)m_base, mode);
        rect.w = WORK_BUF_STRIP_WIDTH;
        rect.y = y;
        rect.x = x + i * WORK_BUF_STRIP_WIDTH;
        rect.h = pic->height;
        DecDCTout(stripOut, stripWords);
        DecDCToutSync(0);
        if (mode) {
          Rgb24To15(stripOut, WORK_BUF_STRIP_WIDTH, pic->height);
        } else {
          pixel = (short *)stripOut;
          count = stripWords * 2;
          for (k = 0; k < count; k++) {
            colour = *pixel;
            red = colour & 0x1F;
            green = colour & 0x3E0;
            blue = colour & 0x7C00;
            // near black (a channel at 2 or less) made transparent
            if (red < 3 || green < 0x41 || blue < 0x801) {
              *pixel = 0;
            }
            pixel++;
          }
        }
        LoadImage(&rect, stripOut);
        ok = 1;
      } else {
        printf("MDEC Tmp Buffer size is more lower ");
      }
      next = i + 1;
      bitstream += (pic->data[next] >> 2) << 2;
      i = next;
    }
  } else {
    size = DecDCTBufSize((u_long *)data);
    out = (u_long *)(m_base + size * 4 + 4);
    words = pic->height * 8;
    if (size * 4 + pic->height * 32 < m_size) {
      DecDCTReset(0);
      VlcInit();
      VlcDecode((u_long *)data, (u_long *)m_base);
      DecDCTin((u_long *)m_base, DECODE_15BIT);
      rect.w = WORK_BUF_STRIP_WIDTH;
      rect.y = y;
      rect.h = pic->height;
      for (rect.x = x; rect.x < x + pic->width;
           rect.x += WORK_BUF_STRIP_WIDTH) {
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

void WorkBuf::Set(u8 *base, int size) {
  m_base = base;
  m_size = size;
}

WorkBuf::~WorkBuf() {}

WorkBuf::WorkBuf() {
  m_base = 0;
  m_size = 0;
}

/* A bevelled frame, 3 pixels wide, around the 128x43 box at x, y: four
 * flat quads drawn at once. */
void LanguageChoice::DrawFrame(int x, int y, int color) {
  POLY_F4 quad;
  char grey = color;

  ((u_char *)&quad.tag)[3] = 5; // the tag's word count
  quad.code = GPU_POLY_F4;
  quad.r0 = grey;
  quad.g0 = grey;
  quad.b0 = grey;
  quad.x0 = x;
  quad.y0 = y;
  quad.x1 = x - 3;
  quad.y1 = y - 3;
  quad.x2 = x + 128;
  quad.y2 = y;
  quad.x3 = x + 131;
  quad.y3 = y - 3;
  DrawPrim(&quad);
  ((u_char *)&quad.tag)[3] = 5; // the tag's word count
  quad.code = GPU_POLY_F4;
  quad.r0 = grey;
  quad.g0 = grey;
  quad.b0 = grey;
  quad.x0 = x + 128;
  quad.y0 = y;
  quad.x1 = x + 131;
  quad.y1 = y - 3;
  quad.x2 = x + 128;
  quad.y2 = y + 43;
  quad.x3 = x + 131;
  quad.y3 = y + 46;
  DrawPrim(&quad);
  ((u_char *)&quad.tag)[3] = 5; // the tag's word count
  quad.code = GPU_POLY_F4;
  quad.r0 = grey;
  quad.g0 = grey;
  quad.b0 = grey;
  quad.x0 = x;
  quad.y0 = y;
  quad.x1 = x - 3;
  quad.y1 = y - 3;
  quad.x2 = x;
  quad.y2 = y + 43;
  quad.x3 = x - 3;
  quad.y3 = y + 46;
  DrawPrim(&quad);
  ((u_char *)&quad.tag)[3] = 5; // the tag's word count
  quad.code = GPU_POLY_F4;
  quad.r0 = grey;
  quad.g0 = grey;
  quad.b0 = grey;
  quad.x0 = x;
  quad.y0 = y + 43;
  quad.x1 = x - 3;
  quad.y1 = y + 46;
  quad.x2 = x + 128;
  quad.y2 = y + 43;
  quad.x3 = x + 131;
  quad.y3 = y + 46;
  DrawPrim(&quad);
}

/* The language choice: shows the picture, then moves a frame over a 3x2
 * grid until a choice is made or about 500 frames pass. The game reads the
 * choice (column + 3 * row) at 0x80010004. Also opens MR3.DAT and loads the
 * game (data\\LANGIMG.DAT) first. */
void LanguageChoice::Run(void) {
  LanguageChoice choice;
  RECT rect;
  u32 size;
  int count = 1000;

  Cd::Start(0);
  Archive::s_main = Archive::Open("\\MR3.DAT;1", (void *)RAM_MAIN_ARCHIVE);
  Archive::LoadFile("data\\LANGIMG.DAT", (u8 *)RAM_GAME_LOAD, &size);
  gPictureBuf.DecodePicture((BsPicture *)(gLanguageBs + 4),
                            WorkBuf::DECODE_24BIT, 0, 0);
  rect.x = 0;
  rect.y = 0;
  rect.w = 640;
  rect.h = 256;
  StoreImage(&rect, (u_long *)gWorkBuf0);
  *(u32 *)RAM_BOOT_INFO = BOOT_INFO_MAGIC;
  s_out = (u32 *)RAM_BOOT_LANGUAGE;
  do {
    InputEvents::Poll(&s_pad, &choice);
    DrawSync(0);
    rect.y = (Graphics::s_bufferId ^ 1) << 8;
    LoadImage(&rect, (u_long *)gWorkBuf0);
    DrawSync(0);
    count -= 2;
    DrawFrame(choice.col * 160 + 96, choice.row * 77 + 68,
              (Graphics::s_bufferId << 7) | 0x40);
    VSync(2);
    Graphics::Flip();
    if (count < 0) {
      SsUtKeyOn(Sound::s_menuVab, 0, TONE_SELECT, LANGUAGE_NOTE, 0,
                SOUND_VOLUME_MAX, SOUND_VOLUME_MAX);
      break;
    }
  } while (choice.done == 0);
  Graphics::ClearVram();
  *s_out = choice.col + choice.row * LANGUAGE_COLUMNS;
}
