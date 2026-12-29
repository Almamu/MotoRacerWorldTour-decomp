#ifndef LANGIMG_SEQ_H
#define LANGIMG_SEQ_H

#include "langimg/cobjet.h"
#include "langimg/strutil.h"

// An entry of a sequence: an object, its linked entry, and its m_3F
struct SeqEntry {
  int m_obj : 12;
  int m_link : 12; // -1: none
  int m_sound : 8;
  SeqEntry *m_next;
};

// A sequence of objects and their linked entries, named
class Seq : public CName {
public:
  CobjetList *m_objs;
  CanimTable *m_links;
  Seq *m_next; // 0x0C
  SeqEntry *m_entries;
  int m_duration;
  int m_state : 2; // 0x18
  int m_prev : 2;  // the state last frame
  int m_reset : 2; // reset its objects' flags when it stops
  unsigned m_mode : 6;
  int m_count : 20;
};

// The sequences (a list along Seq::m_0C)
struct SeqSet {
  int m_00; // no use as a field (only its place in the struct)
  Seq *m_first;
  int m_results;     // this frame's SeqStep results, or'ed
  int m_lastResults; // last frame's
};

extern "C" {
// Started: its objects' flags and m_3F set, its linked entries restarted,
// forwards or (back) backwards; whether it has entries
int SeqStart(Seq *s, int a, int back, int c);
// A frame: each entry's linked object applied; its objects reset once it
// stops. Its state
int SeqStep(Seq *s);
int SeqFlagObjects(Seq *s, int set, int clear); // on its objects' m_04
void SeqResetLinks(Seq *s, int id);         // m_2C cleared, for id (-1: all)
void SeqTurnLinks(Seq *s, int dir, int id); // their direction set
Seq *SeqSetFind(SeqSet *set, const char *name);
int SeqSetStart(SeqSet *set, Seq *s, int a, int back, int c); // s's count
int SeqSetStartNamed(SeqSet *set, const char *name, int a, int back, int c);
void SeqSetReset(SeqSet *set, int mode); // the flags of those of mode (0: all)
int SeqSetStep(SeqSet *set);             // a frame of the running ones
}

#endif
