#include "common.h"
#include "langimg/archive.h"
#include <libcd.h>
#include <memory.h>

/* The CD volume: its descriptor read and kept, the path from its root, and
 * the raw sector reads (was render_world.cpp's, the middle of chunk_66). A
 * file of its own, built at -G8, after render_world.cpp's -G1024 (where the
 * 131-byte gCdPath would be small data); its .rodata and .bss follow the one
 * file's (docs/source_files.md). */

extern "C" {

// A two-byte string (gCdRootPath's "\\"), copied as a block; a helper of this
// file's, not a layout
struct RootPath {
  char m_00[2]; // no use as a field (only its place in the struct)
};
}

// A sector (alignment unknown, so copied as bytes)
struct CdSector {
  u8 m_00[0x9C];   // no use as a field (only its place in the struct)
  s8 m_root[0x22]; // 0x9C: a volume descriptor's root directory record
  u8 m_BE[0x742];  // no use as a field (only its place in the struct)
};
// What CdReadVolume reads: sectors 16 and 17, then the root's directory record
struct CdVolumeRead {
  CdSector m_sectors[2];
  s8 m_root[0x35];
};

// The volume (0x800D2ED0-0x800D4788): file statics over 8 bytes, which GCC
// writes as .lcomm, so this file's .bss (docs/data_map.md, ".bss")
static CdSector gCdVolume;            // the volume descriptor kept
static CdVolumeRead gCdVolumeSectors; // the sectors read
static char gCdPath[0x83]; // the path, after the directory record read

/* The disc's sector 16 read and kept; the path reset to its root, after the
 * volume's name. */
int CdReadVolume(void) {
  if (!CdReadRawRetry(0x10, (u32 *)&gCdVolumeSectors, 2)) {
    return 0;
  }
  gCdVolume = gCdVolumeSectors.m_sectors[0];
  *(RootPath *)gCdPath = *(RootPath *)gCdRootPath;
  memcpy(gCdPath - 0x35, gCdVolume.m_root, gCdVolume.m_root[0x20] + 0x21);
  return 1;
}

// The root's path, "\\": what CdReadVolume copies (an inlined strcpy), after it
// in .rodata. Defined after the function so that it isn't folded into a copy.
extern "C" const char gCdRootPath[4] __attribute__((section(".rodata"))) = "\\";

/* The CD's shell open bit. */
int CdShellOpen(void) {
  u32 res[8];

  CdControlB(1, 0, (u_char *)res); // CdlNop
  return (res[0] >> 4) & 1;
}

/* n sectors read from pos: at double speed, until a disk error. */
int CdReadRaw(int pos, u32 *buf, int n) {
  u_char param[8];
  u_char res[8];
  CdlLOC loc;
  int i = 0;
  int r;

  param[0] = 0x80;                    // CdlModeSpeed
  if (!CdControlB(0xE, param, res)) { // CdlSetmode
    return 0;
  }
  CdIntToPos(pos, &loc);
  if (!CdControlB(6, (u_char *)&loc, res)) { // CdlReadN
    return 0;
  }
  do {
    r = CdReady(0, res);
    if (r == 5) { // CdlDiskError
      return 0;
    }
    if (r == 1) { // CdlDataReady
      if (!CdGetSector(buf, 0x200)) {
        return 0;
      }
      buf += 0x200;
      i++;
    }
  } while (i < n);
  return CdControlB(9, 0, res) != 0; // CdlPause
}

/* A CD read, tried 20 times: the drive started again when its shell was
 * opened, and for the last ten tries. */
int CdReadRawRetry(int pos, u32 *buf, int n) {
  int tries = 20;
  int opened = 0;
  int ok;

  for (;;) {
    while (CdShellOpen()) {
      opened = 1;
    }
    if (opened || tries < 10) {
      CdInit();
      opened = 0;
    }
    ok = CdReadRaw(pos, buf, n);
    if (--tries < 0) {
      return 0;
    }
    if (ok) {
      return 1;
    }
  }
}
