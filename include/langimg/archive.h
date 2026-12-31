#ifndef LANGIMG_ARCHIVE_H
#define LANGIMG_ARCHIVE_H

// The CD reader and MR3.DAT, the archive the game's files are read from
// (chunks 71-72; docs/formats/mr3dat.md). The names follow the boot
// executable's copy of the same code (include/sces/boot.h).

#include "common.h"
#include <libcd.h>

// An archive's entry
struct ArchiveEntry {
  u32 m_crc;  // CRC-32 of the stored data
  int m_size; // the stored size
  union {
    u32 m_offset; // its offset in the archive
    CdlLOC m_loc; // once opened (Archive::Open), its place on the CD
  };
  u32 m_hash; // its upper-cased name's CRC-32
};

// An archive's header, then its entries
struct Archive {
  enum { FLAG_SORTED = 8 };           // m_flags: the entries sorted by hash
  enum { ENTRY_SIZE_DEFAULT = 0x30 }; // when m_entrySize is 0

  u32 m_count;
  u16 m_flags;       // FLAG_*
  u16 m_entrySize;   // 0: ENTRY_SIZE_DEFAULT
  int m_reserved[2]; // 0 in the file; [0] cleared again once opened
  // 0x10: the entries, EntrySize bytes apart (0x30 by default, of which
  // ArchiveEntry is the start)
  ArchiveEntry m_entries[1];

  // The entries' size (0x30 when the header gives none)
  int EntrySize();
  // The entry with this name (any case), by its hash
  ArchiveEntry *FindEntry(const char *name);
  // An entry read into buf (allocated if none is given), read again once if
  // its CRC is wrong; its size to *out
  void *LoadEntryData(ArchiveEntry *e, void *buf, int *out);
  // The same, by name
  void *LoadEntry(const char *name, void *buf, int *out);

  // Read as an array of unknown size, used as [0] (its address taken apart)
  static Archive *s_main[]; // MR3.DAT
  // An archive's header read, its entries' offsets made places on the CD
  static Archive *Open(char *name, void *buf);
  // MR3.DAT opened (s_main)
  static void OpenMain(void);
  // A file of MR3.DAT read and unpacked (LZSS), into buf or a new allocation;
  // its size to *size
  static void *LoadFile(const char *name, void *buf, int *size);
};

typedef void (*CdReadHook)(void *buf);

extern const char gCdRootPath[]; // "\\"

// The CD reader
class Cd {
public:
  enum { READ_DATA, READ_ARCHIVE = 2 }; // ReadSectors' mode

  // Read as arrays of unknown size, used as [0] (their addresses taken apart)
  static int s_reading[];           // a CD read is going on
  static CdReadHook *s_readHook[1]; // called on what ReadSectors read

  // The CD started: CdInit, then lib/cdaudio's CdDaStart and CdDaReadToc, and
  // ReadVolume; -1 if one fails
  static int Start(int a);
  static void ReadingBegin(void);
  static void ReadingEnd(void);
  // name looked for on the CD, twice
  static CdlFILE *FindFile(CdlFILE *fp, char *name);
  // size bytes read from loc into buf (allocated if none is given), retried
  // twice on an error; READ_ARCHIVE reads an archive's header, sized by its
  // first sector
  static void *ReadSectors(int mode, CdlLOC *loc, int size, void *buf);

  // chunk_65's direct reads of the CD's sectors (CdControlB), and its volume
  // descriptor (ISO 9660: sector 16), read once at start-up (chunk_72), kept
  // in chunk_65's file statics
  // The volume descriptor read and kept; the path reset to the root's
  static int ReadVolume(void);
  static int ShellOpen(void); // the drive's shell is open
  // n sectors read from pos at double speed; 0 on a disk error
  static int ReadRaw(int pos, u32 *buf, int n);
  // The same, tried 20 times: the drive started again when its shell was
  // opened, and for the last ten tries
  static int ReadRawRetry(int pos, u32 *buf, int n);

  // The game's wrappers of lib/cdaudio's player (chunk_72d):
  // count tracks of a list played (mode: 0x100 to loop them); 1
  static int MusicPlay(int *tracks, int count, int mode);
  // Stops playing, waiting for the drive if wait; 1 when it was playing
  static int MusicStop(int wait);
  // Called with 2 before each play or stop: returns 1, the argument unread
  // (the game's version does nothing)
  static int MusicPrepare(int a);
  // The player's states run, once a frame
  static void MusicUpdate(void);
};

// LZSS data unpacked (from after its header: LZSS_MAGIC, the unpacked size)
enum { LZSS_MAGIC = 0x53535A4C }; // "LZSS"
void LzssDecompress(u8 *src, u8 *dst);
// n bytes copied backwards (the packed data moved up to unpack in place)
void MemCopyBack(u8 *d, u8 *s, int n);

#endif
