#ifndef LANGIMG_STRUTIL_H
#define LANGIMG_STRUTIL_H

// The game's small library (chunk_74, and chunk_72's MemFill): strings
// compared through a case-folding table, numbers and times as text, a small
// vsprintf, CRC-32, and the speeds in the units chosen. The game's printf
// (chunk_74, empty) is psyq.h's.

#include "common.h"
#include "stdarg.h"

#ifdef __cplusplus
extern "C" {
#endif

extern u8 gCaseFold[];      // 256 bytes: each character's folded case
extern u32 gCrcTableData[]; // the CRC-32 table (256 words)
extern u32 *gCrcTable[]; // the table in use: gCrcTableData, or its copy in the
                         // scratchpad
extern int gSpeedUnits;  // the units speeds are shown in (the settings' option)

// Compared through gCaseFold: 0 when equal
int stricmp(const char *a, const char *b);
int strnicmp(const char *a, const char *b, int n);
// In place; returns s
char *strupr(char *s);
char *strlwr(char *s);

// A list of named items: an SDF's objects with their name at 4 (font.h's
// KernTables)
struct NameItem {
  int m_00; // no use as a field (only its place in the struct)
  char m_name[1];
};
struct NameList {
  NameItem **m_items;
  int m_count;
};
// The index of the item named name (any case), or -1 (chunk_65)
int NameListFind(NameList *l, const char *name);

// A number's digits, then a 0; returns the 0's address
char *IntToStr(char *d, int v);
// The same, padded on the left to width with pad
char *IntToStrPad(char *d, int v, int width, int pad);
// Milliseconds as minutes, seconds and hundredths; 0 for -1
int TimeSplit(u32 ms, int *m, int *sec, int *cs);
// A time as "mm : ss : cc", leaving out the minutes (flag 4), the seconds
// (flag 2) or the hundredths (flag 1) when they're 0; returns the end
char *TimeToStr(char *d, u32 ms, int flags);
// A time as "m : ss", leaving out the minutes (flag 2) or the seconds
// (flag 1) when they're 0
char *TimeToStrMinSec(char *d, u32 ms, int flags);
// A small vsprintf: %d and %s, with a width (digits or *) and 0 to pad with
// zeroes; returns the length
int StrFormatV(char *d, const char *fmt, va_list ap);

// A halfword's bytes swapped
u16 Swap16(u16 x);
// n bytes of d set to c, by words where it can
void MemFill(void *d, u32 c, int n);

// The CRC table copied to the scratchpad and used from there (unless the
// stack is there); back to gCrcTableData
void CrcTableToScratchpad(void);
void CrcTableReset(void);
// CRC-32 of n bytes, from crc
u32 Crc32(const void *p, int n, u32 crc);

// A speed in the units shown (gSpeedUnits)
int SpeedInUnits(int x);

#ifdef __cplusplus
}
#endif

#endif
