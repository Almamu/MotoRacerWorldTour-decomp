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

// before m_entries
#define ARCHIVE_HEADER_SIZE 0x10

#define ARCHIVE_FLAG_SORTED 8           // m_flags: the entries sorted by hash
#define ARCHIVE_ENTRY_SIZE_DEFAULT 0x30 // when m_entrySize is 0

// An archive's header, then its entries
struct Archive {
  u32 m_count;
  u16 m_flags;       // ARCHIVE_FLAG_SORTED
  u16 m_entrySize;   // 0: ARCHIVE_ENTRY_SIZE_DEFAULT
  int m_reserved[2]; // 0 in the file; [0] cleared again once opened
  // 0x10: the entries, EntrySize bytes apart (0x30 by default, of which
  // ArchiveEntry is the start)
  ArchiveEntry m_entries[1];

  // The entries' size (0x30 when the header gives none)
  int EntrySize();
  // The entry with this name (any case), by its hash
  ArchiveEntry *FindEntry(const char *name);
  // An entry read into buf (allocated if none is given), read again once if
  // its CRC is wrong; its size to *size
  void *LoadEntryData(ArchiveEntry *entry, void *buf, int *size);
  // The same, by name
  void *LoadEntry(const char *name, void *buf, int *size);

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

// The CD reader's sizes and tries
#define CD_SECTOR_SIZE 0x800
// a size's sectors: (size + CD_SECTOR_SIZE - 1) >> CD_SECTOR_SHIFT
#define CD_SECTOR_SHIFT 11
#define CD_SECTOR_WORDS 0x200 // a sector's bytes, as CdGetSector's words
#define CD_VOLUME_SECTOR 16   // ISO 9660's first volume descriptor
#define CD_VOLUME_SECTORS 2   // what ReadVolume reads from it
// A directory record's: its name's length, and its size before the name
#define CD_RECORD_NAME_LENGTH 0x20
#define CD_RECORD_HEADER_SIZE 0x21
#define CD_FIND_TRIES 2     // FindFile's
#define CD_SECTOR_RETRIES 2 // ReadSectors' reads again after an error
#define CD_READ_TRIES 20    // ReadRawRetry's
#define CD_RESTART_TRIES 10 // the last tries, each after the drive's restart

// The CD reader
class Cd {
public:
  enum { READ_DATA, READ_ARCHIVE = 2 }; // ReadSectors' mode

  // Read as arrays of unknown size, used as [0] (their addresses taken apart)
  static int s_reading[];           // a CD read is going on
  static CdReadHook *s_readHook[1]; // called on what ReadSectors read

  // The CD started: CdInit, then CdAudio::Start and CdAudio::ReadToc, and
  // ReadVolume; -1 if one fails
  static int Start(int errorCallback);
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
  // sectorCount sectors read from sector at double speed; 0 on a disk error
  static int ReadRaw(int sector, u32 *buf, int sectorCount);
  // The same, tried CD_READ_TRIES times: the drive started again when its shell
  // was opened, and for the last CD_RESTART_TRIES tries
  static int ReadRawRetry(int sector, u32 *buf, int sectorCount);

  // The game's wrappers of cdaudio.cpp's player (chunk_72d):
  // count tracks of a list played (mode: CdAudio::PLAY_*, cdaudio.h); 1
  static int MusicPlay(int *tracks, int count, int mode);
  // Stops playing, waiting for the drive if wait; 1 when it was playing
  static int MusicStop(int wait);
  // Called with 2 before each play or stop: returns 1, the argument unread
  // (the game's version does nothing)
  static int MusicPrepare(int unused);
  // The player's states run, once a frame
  static void MusicUpdate(void);
};

// LZSS data unpacked (from after its header: LZSS_MAGIC, the unpacked size)
#define LZSS_MAGIC 0x53535A4C // "LZSS"
// Its codes: a byte of 8 flags (1 a literal byte, 0 a copy) before each 8
// codes; a copy is a 16-bit word, the distance back in its low 12 bits (0 the
// end), the length less LZSS_MIN_LENGTH in its high 4
#define LZSS_FLAGS_PER_BYTE 8
#define LZSS_DISTANCE_MASK 0xFFF
#define LZSS_LENGTH_SHIFT 12
#define LZSS_MIN_LENGTH 3
// Archive::LoadFile's margins: the bytes left free of the largest heap block,
// and how far above the unpacked data's end packed data is moved to unpack in
// place (the unpacking may write past its source's start by up to it)
#define ARCHIVE_HEAP_SLACK 16
#define LZSS_IN_PLACE_SLACK 0x1400
void LzssDecompress(u8 *src, u8 *dst);
// count bytes copied backwards (the packed data moved up to unpack in place)
void MemCopyBack(u8 *dst, u8 *src, int count);

#endif
