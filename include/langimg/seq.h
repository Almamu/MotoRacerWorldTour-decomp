#ifndef LANGIMG_SEQ_H
#define LANGIMG_SEQ_H

// The sequences (chunks 03-04): a named list of a scene's objects and their
// linked entries, started forwards or backwards and stepped each frame, and
// the set of them a scene keeps (Scene::m_seqs; a module's m_seqs, module.h).
// Seq builds on CName (cobjet.h); Seq and SeqSet are placeholder names.

#include "langimg/cobjet.h"
#include "langimg/strutil.h"

// An entry of a sequence: an object, its linked entry, and its sound
// (Cobjet::m_sound)
// SeqEntry::m_link's bits in the entry's word: all set, -1 (none)
#define SEQ_ENTRY_LINK_BITS 0xFFF000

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

  // Started: its objects' flags and sounds set, its linked entries restarted,
  // forwards or (back) backwards, snapped to their keys or not and late ms into
  // their run; whether it has entries
  int Start(int snap, int back, int late);
  // A frame: each entry's linked object applied; its objects reset once it
  // stops. Its state
  int Step();
  int FlagObjects(int set, int clear); // on its objects' m_flags
  void ResetLinks(int id);             // m_nextKey cleared, for id (-1: all)
  void TurnLinks(int dir, int id);     // their direction set
};

// The sequences (a list along Seq::m_next)
struct SeqSet {
  int m_pad00; // nothing reads it
  Seq *m_first;
  int m_results;     // this frame's Seq::Step results, or'ed
  int m_lastResults; // last frame's

  Seq *Find(const char *name);
  int Start(Seq *seq, int snap, int back, int late); // seq's count
  int StartNamed(const char *name, int snap, int back, int late);
  void Reset(int mode); // the flags of those of mode (0: all)
  int Step();           // a frame of the running ones
};

#endif
