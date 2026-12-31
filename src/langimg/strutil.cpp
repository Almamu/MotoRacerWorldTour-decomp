#include "langimg/strutil.h"
#include "common.h"
#include "input.h"
#include "langimg/archive.h"
#include "langimg/cdaudio.h"
#include "langimg/display.h"
#include "langimg/gamestate.h"
#include "langimg/keyseq.h"
#include "langimg/music.h"
#include "langimg/sdf.h"
#include "langimg/sfx.h"
#include "mulshift.h"
#include <libapi.h>
#include <libcd.h>
#include <libetc.h>
#include <libgpu.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

// Divisions with HI and LO driven by hand: the divide in one asm statement,
// each result moved out in its own, so GCC schedules other work between them
// and loads a constant divisor into a register for each (TimeSplit,
// IntToStr). A C division by a variable compiles to one insn, its
// quotient and remainder moved out together; by a constant, to a multiply
// (mulshift.h's DIV, DIVU, MFLO, MFHI).

/* What follows the timer's file (docs/source_files.md): the game's printf,
 * strings, CRC-32, overlays and key sequences; maybe several original files
 * (nothing marks where), all -G0 like the timer's. The hand-written helpers at
 * the end of the game's code, and their data, are src/langimg/vlc.s and
 * helpers.s. (docs/matching/issue-75-langimg-chunk74.md) */

extern "C" {
// libgcc's exception handling, empty: display.cpp's constructor (the one
// function built with -fexceptions) calls these by GCC's names
void __throw(void);
}
void terminate(void);

// The game's printf, empty: the libraries' messages and the game's own go
// nowhere. No return statement, as the original's (its file is built with
// -Wno-return-type): with one, GCC sets $v0 and fills the return's delay slot
// with the last argument's store.
int printf(const char *fmt, ...) {}

/* A time as "mm : ss : cc", leaving out the parts flags (TIME_SKIP_*) name
 * when they're 0. */
char *TimeToStr(char *out, u32 ms, int flags) {
  int minutes;
  int seconds;
  int hundredths;

  if (!TimeSplit(ms, &minutes, &seconds, &hundredths)) {
    return out;
  }
  if (minutes > 0 || !(flags & TIME_SKIP_MINUTES)) {
    out = IntToStrPad(out, minutes, 2, '0');
    *out++ = ' ';
    *out++ = ':';
    *out++ = ' ';
  }
  if (seconds > 0 || !(flags & TIME_SKIP_SECONDS)) {
    out = IntToStrPad(out, seconds, 2, '0');
    *out++ = ' ';
    *out++ = ':';
    *out++ = ' ';
  }
  if (hundredths > 0 || !(flags & TIME_SKIP_HUNDREDTHS)) {
    out = IntToStrPad(out, hundredths, 2, '0');
  }
  return out;
}

/* A time as "m : ss", leaving out the parts flags (MINSEC_SKIP_*) name when
 * they're 0. */
char *TimeToStrMinSec(char *out, u32 ms, int flags) {
  int minutes;
  int seconds;
  int hundredths;

  if (!TimeSplit(ms, &minutes, &seconds, &hundredths)) {
    return out;
  }
  if (minutes > 0 || !(flags & MINSEC_SKIP_MINUTES)) {
    out = IntToStr(out, minutes);
    *out++ = ' ';
    *out++ = ':';
    *out++ = ' ';
  }
  if (seconds > 0 || !(flags & MINSEC_SKIP_SECONDS)) {
    out = IntToStrPad(out, seconds, 2, '0');
  }
  return out;
}

/* The number's digits, then a 0; returns the 0's address. */
char *IntToStr(char *out, int value) {
  char digits[16];
  int i = sizeof(digits) - 1;
  char *digit = &digits[sizeof(digits) - 1];
  int quotient;

  do {
    int remainder;

    DIV(value, 10);
    MFLO(quotient);
    value = quotient;
    MFHI(remainder);
    *digit-- = remainder + '0';
  } while (--i && quotient);
  i = sizeof(digits) - 1 - i;
  do {
    *out++ = *++digit;
  } while (--i);
  *out = 0;
  return out;
}

/* The number's digits, padded on the left to width with pad. */
char *IntToStrPad(char *out, int value, int width, int pad) {
  char digits[32];
  int i = sizeof(digits) - 1;
  char *digit = &digits[sizeof(digits) - 1];
  int quotient;

  if (width > i) {
    width = i;
  }
  do {
    int remainder;

    DIV(value, 10);
    MFLO(quotient);
    value = quotient;
    MFHI(remainder);
    *digit-- = remainder + '0';
    width--;
  } while (--i && quotient);
  if (width > 0) {
    do {
      *digit-- = pad;
      if (!--i) {
        break;
      }
    } while (--width);
  }
  i = sizeof(digits) - 1 - i;
  do {
    *out++ = *++digit;
  } while (--i);
  *out = 0;
  return out;
}

/* stricmp */
/* stricmp */
int stricmp(const char *left, const char *right) {
  const u8 *leftChars = (const u8 *)left;
  const u8 *leftFolded;
  const u8 *rightFolded;
  u32 letter;

  do {
    letter = *leftChars++;
    leftFolded = &gCaseFold[letter];
    rightFolded = &gCaseFold[*(const u8 *)right++];
    if (*leftFolded != *rightFolded) {
      return *leftFolded - *rightFolded;
    }
  } while (letter);
  return 0;
}

/* strnicmp */
/* strnicmp */
/* strnicmp */
/* strnicmp */
/* strnicmp */
int strnicmp(const char *left, const char *right, int count) {
  const u8 *leftChars = (const u8 *)left;
  const u8 *leftFolded;
  const u8 *rightFolded;
  short letter;

  if (count)
    do {
      letter = *leftChars++;
      leftFolded = &gCaseFold[letter];
      rightFolded = &gCaseFold[*(const u8 *)right++];
      if (*leftFolded != *rightFolded) {
        return *leftFolded - *rightFolded;
      }
      if (!letter) {
        return 0;
      }
    } while (--count);
  return 0;
}

/* A small vsprintf: %d and %s, with a width (digits or *) and 0 to pad
 * with zeroes. Returns the length. The digits go through DIV (a constant
 * divisor, reloaded into $s0 each time). */
int StrFormatV(char *dst, const char *format, va_list ap) {
  s8 *out = (s8 *)dst;
  s8 *fmt = (s8 *)format;
  s8 *start = out;
  s8 digits[16];
  s8 *digit;
  s8 *str;
  s8 fmtChar;
  int pad;
  int skip;
  int width;
  int number;
  int i;

  fmtChar = *fmt++;
  while (fmtChar) {
    pad = ' ';
    if (fmtChar == '%') {
      skip = 1;
      if (*fmt == '0') {
        pad = '0';
      } else {
        skip = 0;
      }
      fmt += skip;
      fmtChar = *fmt;
      width = 0;
      if (fmtChar == '*') {
        width = va_arg(ap, int);
        skip = 1;
      } else {
        while (fmtChar >= '0' && fmtChar <= '9') {
          fmt++;
          width = width * 10 + fmtChar - '0';
          fmtChar = *fmt;
        }
        skip = 1;
      }
      switch (fmtChar) {
      case 'd':
        i = 0;
        number = va_arg(ap, int);
        if (number < 0) {
          *out++ = '-';
          number = -number;
        }
        digits[0] = 0;
        digit = &digits[1];
        do {
          int remainder;

          DIV(number, 10);
          MFHI(remainder);
          *digit++ = remainder + '0';
          MFLO(number);
          i++;
        } while (number);
        for (number = width - i; number > 0; number--) {
          *out++ = pad;
        }
        for (digit--; *digit; digit--) {
          *out++ = *digit;
        }
        break;
      case 's':
        str = va_arg(ap, s8 *);
        while (*str) {
          *out++ = *str++;
        }
        break;
      default:
        skip = 0;
        break;
      }
      fmt += skip;
    } else {
      *out++ = fmtChar;
    }
    fmtChar = *fmt++;
  }
  *out = 0;
  return out - start;
}

/* strupr */
char *strupr(char *str) {
  s8 *cursor;

  for (cursor = (s8 *)str; *cursor; cursor++) {
    u8 letter = *cursor;

    if (letter >= 'a' && letter <= 'z') {
      *cursor = letter - ('a' - 'A');
    }
  }
  return str;
}

/* strlwr */
char *strlwr(char *str) {
  s8 *cursor;

  for (cursor = (s8 *)str; *cursor; cursor++) {
    u8 letter = *cursor;

    if (letter >= 'A' && letter <= 'Z') {
      *cursor = letter + ('a' - 'A');
    }
  }
  return str;
}

extern "C" void __throw(void) {}

void terminate(void) {}

u16 Swap16(u16 value) { return (value >> 8) | (value << 8); }

/* The CRC table copied to the scratchpad (0x1F800000), which gCrcTable then
 * points at, unless the stack (a local's address) is at 0x1800xxxx. */
void CrcTableToScratchpad(void) {
  int here;

  if (((int)&here >> 16) != 0x1800) {
    u32 *src = gCrcTableData;
    u32 *dst = (u32 *)0x1F800000;
    int i;

    gCrcTable[0] = dst;
    for (i = 255; i != -1; i--) { // the table's 256 words
      *dst++ = *src++;
    }
  }
}

void CrcTableReset(void) { gCrcTable[0] = gCrcTableData; }

/* CRC-32 of n bytes, through the table gCrcTable points at. */
u32 Crc32(const void *src, int size, u32 crc) {
  u8 *bytes = (u8 *)src;
  u32 *table = gCrcTable[0];
  int misalign = (u32)bytes & 3;
  int bytesLeft;
  int word;

  if (misalign) {
    bytesLeft = 4 - misalign;
    while (size) {
      if (!bytesLeft) {
        break;
      }
      bytesLeft--;
      crc = table[(*bytes++ ^ crc) & 0xFF] ^ (crc >> 8);
      size--;
    }
  }
  bytesLeft = size & 3;
  size >>= 2;
  while (size) {
    word = *(int *)bytes;
    bytes += 4;
    size--;
    crc = table[(crc ^ word) & 0xFF] ^ (crc >> 8);
    word >>= 8;
    crc = table[(crc ^ word) & 0xFF] ^ (crc >> 8);
    word >>= 8;
    crc = table[(crc ^ word) & 0xFF] ^ (crc >> 8);
    word >>= 8;
    crc = table[(crc ^ word) & 0xFF] ^ (crc >> 8);
  }
  if (bytesLeft) {
    word = *(int *)bytes;
    do {
      crc = table[(crc ^ word) & 0xFF] ^ (crc >> 8);
      word >>= 8;
    } while (--bytesLeft);
  }
  return crc;
}

/* Relocates code: each entry an offset and its kind (DXR_RELOC_*), up to
 * DXR_RELOC_END. */
void Dxr::Relocate(u8 *base, u32 *relocs) {
  u32 entry = *relocs;
  u32 next;

  if (entry == (u32)DXR_RELOC_END) {
    return;
  }
  do {
    u8 *target = base + (entry & ~DXR_RELOC_KIND_MASK);

    relocs++;
    switch (entry & DXR_RELOC_KIND_MASK) {
    case RELOC_WORD:
      *(u32 *)target += (u32)base;
      break;
    case RELOC_HI16:
      // the address' high half, rounded for the lo16's sign
      *(u16 *)target = ((u32)base + *relocs++ + 0x8000) >> 16;
      break;
    case RELOC_LO16:
      *(u16 *)target += (u32)base;
      break;
    case RELOC_JUMP:
      *(u32 *)target += ((u32)base << 4) >> 6; // base's word index, 26 bits
      break;
    }
    next = *relocs;
    entry = next;
  } while (next != (u32)DXR_RELOC_END);
}

/* Loads an overlay, relocates it and runs it, then resets the system. */
void Dxr::Run(const char *name) {
  u32 *overlay;
  u8 *code;
  Display *display;

  Cd::MusicStop(1);
  overlay = (u32 *)Archive::LoadFile(name, 0, 0);
  // after two words: the code's size, then the relocations'; the code's first
  // word its entry point
  code = (u8 *)(overlay + 2);
  display = gDisplay;
  Relocate(code, (u32 *)(code + (overlay[0] >> 2 << 2)));
  CdAudio::End();
  Sfx::Quit();
  Input::Stop();
  display->ClearCallbacks();
  StopCallback();
  FlushCache();
  ((void (*)(void))overlay[2])();
  ResetCallback();
  ResetGraph(3); // the drawing reset, the display kept
  display->SetCallbacks();
  if (overlay) {
    free(overlay);
  }
  Input::Init(0, 2);
  CdInit();
  CdAudio::Start(0);
  SetDispMask(0);
  display->Flip();
  display->Clear(0);
  SetDispMask(1);
  Sfx::Init();
}

void Music::Play(int track, int loop) {
  Cd::MusicPrepare(2);
  Cd::MusicStop(0);
  s_tracks[0] = track + 1;
  Cd::MusicPlay(s_tracks, 1,
                loop ? CdAudio::PLAY_FADE | CdAudio::PLAY_LOOP : 0);
}

void Music::Stop(int wait) {
  Cd::MusicPrepare(2);
  Cd::MusicStop(wait);
}

int Music::Ended(void) {
  int ended = CdAudio::Ended();

  if (ended) {
    CdAudio::SetEnded(0);
  }
  return ended;
}

int SpeedInUnits(int speed) {
  if (gGameState.m_settings.m_speedUnits) {
    return speed * 36 / 0xA000;
  }
  return speed * 85 / 0x26000;
}

/* Feeds a key to count sequences; returns the longest one completed's value, or
 * -1. */
// (seqs[i] indexed: the loop pass keeps a pointer to each field, as the
// original; seqKey reused for the advanced step)
int KeySeq::Feed(int key, KeySeq *seqs, int count, int unused) {
  int value = -1;
  int best = 0;
  int i;
  int pos;
  int seqKey;

  if (!seqs) {
    return -1;
  }
  if (count <= 0) {
    return -1;
  }
  for (i = 0; i < count; i++) {
    pos = seqs[i].m_pos;
    if (pos > KEY_SEQ_MAX_KEYS) {
      seqs[i].m_pos = 0;
      pos = 0;
    }
    if (pos < 0) {
      seqs[i].m_pos = 0;
      pos = 0;
    }
    seqKey = seqs[i].m_keys[pos];
    if (!seqKey) {
      continue;
    }
    if (pos) {
      seqs[i].m_time++;
    }
    if (key) {
      if (seqKey == key) {
        if (!seqs[i].m_held) {
          seqKey = seqs[i].m_pos + 1;
          seqs[i].m_pos = seqKey;
          seqs[i].m_time = 0;
          seqs[i].m_held = 1;
          if (!seqs[i].m_keys[seqKey]) {
            if (best < seqKey) {
              value = seqs[i].m_value;
              best = seqKey;
            }
            seqs[i].m_pos = 0;
          }
        }
      } else if (seqs[i].m_pos <= 0 ||
                 seqs[i].m_keys[seqs[i].m_pos - 1] != key) {
        seqs[i].m_pos = 0;
        seqs[i].m_held = 0;
        seqs[i].m_time = 0;
      }
    } else {
      seqs[i].m_held = 0;
    }
    if (seqs[i].m_pos && seqs[i].m_time > KEY_SEQ_KEY_TIMEOUT) {
      seqs[i].m_pos = 0;
      seqs[i].m_time = 0;
      seqs[i].m_held = 0;
    }
  }
  return value;
}

/* Their data, .data after the timer's (0x800BC93C), and .bss (0x800D6148), in
 * this order (docs/data_map.md, ".bss"). */
/* strutil.h (chunk_74): each character's folded case */
u8 gCaseFold[256] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B,
    0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
    0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23,
    0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B,
    0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67,
    0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F, 0x70, 0x71, 0x72, 0x73,
    0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
    0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B,
    0x6C, 0x6D, 0x6E, 0x6F, 0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77,
    0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F, 0x80, 0x81, 0x82, 0x83,
    0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F,
    0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B,
    0x9C, 0x9D, 0x9E, 0x9F, 0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7,
    0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF, 0xB0, 0xB1, 0xB2, 0xB3,
    0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
    0xC0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB,
    0xEC, 0xED, 0xEE, 0xEF, 0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7,
    0xF8, 0xF9, 0xFA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF, 0xE0, 0xE1, 0xE2, 0xE3,
    0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF,
    0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB,
    0xFC, 0xFD, 0xFE, 0xFF,
};
/* The CRC-32 table */
u32 gCrcTableData[256] = {
    0x00000000, 0x77073096, 0xEE0E612C, 0x990951BA, 0x076DC419, 0x706AF48F,
    0xE963A535, 0x9E6495A3, 0x0EDB8832, 0x79DCB8A4, 0xE0D5E91E, 0x97D2D988,
    0x09B64C2B, 0x7EB17CBD, 0xE7B82D07, 0x90BF1D91, 0x1DB71064, 0x6AB020F2,
    0xF3B97148, 0x84BE41DE, 0x1ADAD47D, 0x6DDDE4EB, 0xF4D4B551, 0x83D385C7,
    0x136C9856, 0x646BA8C0, 0xFD62F97A, 0x8A65C9EC, 0x14015C4F, 0x63066CD9,
    0xFA0F3D63, 0x8D080DF5, 0x3B6E20C8, 0x4C69105E, 0xD56041E4, 0xA2677172,
    0x3C03E4D1, 0x4B04D447, 0xD20D85FD, 0xA50AB56B, 0x35B5A8FA, 0x42B2986C,
    0xDBBBC9D6, 0xACBCF940, 0x32D86CE3, 0x45DF5C75, 0xDCD60DCF, 0xABD13D59,
    0x26D930AC, 0x51DE003A, 0xC8D75180, 0xBFD06116, 0x21B4F4B5, 0x56B3C423,
    0xCFBA9599, 0xB8BDA50F, 0x2802B89E, 0x5F058808, 0xC60CD9B2, 0xB10BE924,
    0x2F6F7C87, 0x58684C11, 0xC1611DAB, 0xB6662D3D, 0x76DC4190, 0x01DB7106,
    0x98D220BC, 0xEFD5102A, 0x71B18589, 0x06B6B51F, 0x9FBFE4A5, 0xE8B8D433,
    0x7807C9A2, 0x0F00F934, 0x9609A88E, 0xE10E9818, 0x7F6A0DBB, 0x086D3D2D,
    0x91646C97, 0xE6635C01, 0x6B6B51F4, 0x1C6C6162, 0x856530D8, 0xF262004E,
    0x6C0695ED, 0x1B01A57B, 0x8208F4C1, 0xF50FC457, 0x65B0D9C6, 0x12B7E950,
    0x8BBEB8EA, 0xFCB9887C, 0x62DD1DDF, 0x15DA2D49, 0x8CD37CF3, 0xFBD44C65,
    0x4DB26158, 0x3AB551CE, 0xA3BC0074, 0xD4BB30E2, 0x4ADFA541, 0x3DD895D7,
    0xA4D1C46D, 0xD3D6F4FB, 0x4369E96A, 0x346ED9FC, 0xAD678846, 0xDA60B8D0,
    0x44042D73, 0x33031DE5, 0xAA0A4C5F, 0xDD0D7CC9, 0x5005713C, 0x270241AA,
    0xBE0B1010, 0xC90C2086, 0x5768B525, 0x206F85B3, 0xB966D409, 0xCE61E49F,
    0x5EDEF90E, 0x29D9C998, 0xB0D09822, 0xC7D7A8B4, 0x59B33D17, 0x2EB40D81,
    0xB7BD5C3B, 0xC0BA6CAD, 0xEDB88320, 0x9ABFB3B6, 0x03B6E20C, 0x74B1D29A,
    0xEAD54739, 0x9DD277AF, 0x04DB2615, 0x73DC1683, 0xE3630B12, 0x94643B84,
    0x0D6D6A3E, 0x7A6A5AA8, 0xE40ECF0B, 0x9309FF9D, 0x0A00AE27, 0x7D079EB1,
    0xF00F9344, 0x8708A3D2, 0x1E01F268, 0x6906C2FE, 0xF762575D, 0x806567CB,
    0x196C3671, 0x6E6B06E7, 0xFED41B76, 0x89D32BE0, 0x10DA7A5A, 0x67DD4ACC,
    0xF9B9DF6F, 0x8EBEEFF9, 0x17B7BE43, 0x60B08ED5, 0xD6D6A3E8, 0xA1D1937E,
    0x38D8C2C4, 0x4FDFF252, 0xD1BB67F1, 0xA6BC5767, 0x3FB506DD, 0x48B2364B,
    0xD80D2BDA, 0xAF0A1B4C, 0x36034AF6, 0x41047A60, 0xDF60EFC3, 0xA867DF55,
    0x316E8EEF, 0x4669BE79, 0xCB61B38C, 0xBC66831A, 0x256FD2A0, 0x5268E236,
    0xCC0C7795, 0xBB0B4703, 0x220216B9, 0x5505262F, 0xC5BA3BBE, 0xB2BD0B28,
    0x2BB45A92, 0x5CB36A04, 0xC2D7FFA7, 0xB5D0CF31, 0x2CD99E8B, 0x5BDEAE1D,
    0x9B64C2B0, 0xEC63F226, 0x756AA39C, 0x026D930A, 0x9C0906A9, 0xEB0E363F,
    0x72076785, 0x05005713, 0x95BF4A82, 0xE2B87A14, 0x7BB12BAE, 0x0CB61B38,
    0x92D28E9B, 0xE5D5BE0D, 0x7CDCEFB7, 0x0BDBDF21, 0x86D3D2D4, 0xF1D4E242,
    0x68DDB3F8, 0x1FDA836E, 0x81BE16CD, 0xF6B9265B, 0x6FB077E1, 0x18B74777,
    0x88085AE6, 0xFF0F6A70, 0x66063BCA, 0x11010B5C, 0x8F659EFF, 0xF862AE69,
    0x616BFFD3, 0x166CCF45, 0xA00AE278, 0xD70DD2EE, 0x4E048354, 0x3903B3C2,
    0xA7672661, 0xD06016F7, 0x4969474D, 0x3E6E77DB, 0xAED16A4A, 0xD9D65ADC,
    0x40DF0B66, 0x37D83BF0, 0xA9BCAE53, 0xDEBB9EC5, 0x47B2CF7F, 0x30B5FFE9,
    0xBDBDF21C, 0xCABAC28A, 0x53B39330, 0x24B4A3A6, 0xBAD03605, 0xCDD70693,
    0x54DE5729, 0x23D967BF, 0xB3667A2E, 0xC4614AB8, 0x5D681B02, 0x2A6F2B94,
    0xB40BBE37, 0xC30C8EA1, 0x5A05DF1B, 0x2D02EF8D,
};
/* The table in use: gCrcTableData, or its copy in the scratchpad */
u32 *gCrcTable[1] = {gCrcTableData};
unsigned int gUnreadCrcWord = 0xEF5E4084;

int Music::s_tracks[2];
