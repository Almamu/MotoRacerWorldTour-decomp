#ifndef LANGIMG_KEYSEQ_H
#define LANGIMG_KEYSEQ_H

// The button sequences (the cheats, chunk_74's KeySeq::Feed): each key fed to
// every sequence, the longest one completed giving its value.

#include "common.h"

struct KeySeq {
  enum {
    MAX_KEYS = 8,    // m_keys' size
    KEY_TIMEOUT = 60 // the frames before a sequence started over
  };

  int m_pos;            // how many keys matched
  int m_held;           // the key matched is still held
  int m_time;           // frames since the last key matched (to KEY_TIMEOUT)
  int m_value;          // what it gives when completed
  u16 m_keys[MAX_KEYS]; // its keys, 0 at the end

  // Feeds key to count sequences from seqs; the longest one completed's value,
  // or -1 (the last argument is unused). Static: the sequences are its second
  // argument, $a1
  static int Feed(int key, KeySeq *seqs, int count, int unused);
};

extern KeySeq gCheatSeqs[11]; // the cheats' sequences (menupages.cpp's)
extern int gCheatSeqCount;    // and their count

#endif
