#ifndef LANGIMG_KEYSEQ_H
#define LANGIMG_KEYSEQ_H

// The button sequences (the cheats, chunk_74's KeySeqFeed): each key fed to
// every sequence, the longest one completed giving its value.

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

struct KeySeq {
    int m_pos;     // how many keys matched
    int m_held;    // the key matched is still held
    int m_time;    // frames since the last key matched (reset after 60)
    int m_value;   // what it gives when completed
    u16 m_keys[8]; // its keys, 0 at the end
};

extern int gCheatSeqs;     // the cheats' sequences (declared small: its address is one la)
extern int gCheatSeqCount; // and their count

// Feeds key to n sequences; the longest one completed's value, or -1 (the
// last argument is unused)
int KeySeqFeed(int key, KeySeq *s, int n, int unused);

#ifdef __cplusplus
}
#endif

#endif
