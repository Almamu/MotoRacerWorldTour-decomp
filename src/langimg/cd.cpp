#include "common.h"
#include "langimg/archive.h"
#include <libcd.h>
#include <memory.h>

/* The CD volume: its descriptor read and kept, the path from its root, and
 * the raw sector reads (was render_world.cpp's, the middle of chunk_66). A
 * file of its own, built at -G8, after render_world.cpp's -G1024 (where the
 * 131-byte gCdPath would be small data); its .rodata and .bss follow the one
 * file's (docs/source_files.md). */

// A two-byte string (gCdRootPath's "\\"), copied as a block; a helper of this
// file's, not a layout
struct RootPath {
  char m_text[2]; // the backslash and its terminator
};

// A sector, read as an ISO 9660 volume descriptor (alignment unknown, so
// copied as bytes). Only the root's record is read; the rest is kept as the
// standard lays it out.
struct CdSector {
  u8 m_type;                  // 1: the primary volume descriptor
  u8 m_id[5];                 // "CD001"
  u8 m_version;               // 1
  u8 m_unused07;              // 0
  u8 m_systemId[0x20];        // 0x08
  u8 m_volumeId[0x20];        // 0x28
  u8 m_unused48[8];           // 0
  u8 m_volumeSize[8];         // 0x50: in sectors (both byte orders)
  u8 m_unused58[0x20];        // 0
  u8 m_setSize[4];            // 0x78: both byte orders, as each below
  u8 m_sequence[4];           // 0x7C
  u8 m_sectorSize[4];         // 0x80
  u8 m_pathTableSize[8];      // 0x84
  u8 m_pathTables[0x10];      // 0x8C: little-endian, then big-endian
  s8 m_root[0x22];            // 0x9C: the root directory record
  u8 m_volumeSetId[0x80];     // 0xBE
  u8 m_publisherId[0x80];     // 0x13E
  u8 m_preparerId[0x80];      // 0x1BE
  u8 m_applicationId[0x80];   // 0x23E
  u8 m_fileIds[3][0x25];      // 0x2BE: copyright, abstract, bibliography
  u8 m_dates[4][0x11];        // 0x32D: created, modified, expires, effective
  u8 m_structureVersion;      // 0x371: 1
  u8 m_unused372;             // 0
  u8 m_applicationUse[0x200]; // 0x373
  u8 m_reserved[0x28D];       // 0x573
};
// What Cd::ReadVolume reads: sectors 16 and 17, then the root's directory
// record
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
int Cd::ReadVolume(void) {
  if (!ReadRawRetry(CD_VOLUME_SECTOR, (u32 *)&gCdVolumeSectors,
                    CD_VOLUME_SECTORS)) {
    return 0;
  }
  gCdVolume = gCdVolumeSectors.m_sectors[0];
  *(RootPath *)gCdPath = *(RootPath *)gCdRootPath;
  memcpy(gCdPath - sizeof(gCdVolumeSectors.m_root), gCdVolume.m_root,
         gCdVolume.m_root[CD_RECORD_NAME_LENGTH] + CD_RECORD_HEADER_SIZE);
  return 1;
}

// The root's path, "\\": what Cd::ReadVolume copies (an inlined strcpy), after
// it in .rodata. Defined after the function so that it isn't folded into a
// copy.
extern const char gCdRootPath[4] __attribute__((section(".rodata"))) = "\\";

/* The CD's shell open bit. */
int Cd::ShellOpen(void) {
  u32 result[8];

  CdControlB(CdlNop, 0, (u_char *)result);
  return (result[0] >> 4) & 1; // the status's CdlStatShellOpen bit (0x10)
}

/* sectorCount sectors read from sector: at double speed, until a disk error. */
int Cd::ReadRaw(int sector, u32 *buf, int sectorCount) {
  u_char param[8];
  u_char res[8];
  CdlLOC loc;
  int i = 0;
  int status;

  param[0] = CdlModeSpeed;
  if (!CdControlB(CdlSetmode, param, res)) {
    return 0;
  }
  CdIntToPos(sector, &loc);
  if (!CdControlB(CdlReadN, (u_char *)&loc, res)) {
    return 0;
  }
  do {
    status = CdReady(0, res);
    if (status == CdlDiskError) {
      return 0;
    }
    if (status == CdlDataReady) {
      if (!CdGetSector(buf, CD_SECTOR_WORDS)) {
        return 0;
      }
      buf += CD_SECTOR_WORDS;
      i++;
    }
  } while (i < sectorCount);
  return CdControlB(CdlPause, 0, res) != 0;
}

/* A CD read, tried CD_READ_TRIES times: the drive started again when its shell
 * was opened, and for the last CD_RESTART_TRIES tries. */
int Cd::ReadRawRetry(int sector, u32 *buf, int sectorCount) {
  int tries = CD_READ_TRIES;
  int opened = 0;
  int succeeded;

  for (;;) {
    while (ShellOpen()) {
      opened = 1;
    }
    if (opened || tries < CD_RESTART_TRIES) {
      CdInit();
      opened = 0;
    }
    succeeded = ReadRaw(sector, buf, sectorCount);
    if (--tries < 0) {
      return 0;
    }
    if (succeeded) {
      return 1;
    }
  }
}
