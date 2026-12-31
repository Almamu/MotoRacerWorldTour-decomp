#include "langimg/seq.h"
#include "langimg/mr3.h"

/* The sequences (Seq, SeqSet): started, stepped, their objects flagged and
 * their links reset and turned, found by name; GCC 2.91.66, -G5956,
 * -fconserve-space, split addresses, -fmove-all-movables -fwritable-strings,
 * after the objects' texts (cobjettext.cpp) (docs/source_files.md,
 * docs/matching/issue-4-langimg-chunk03.md). */

/* Starts a sequence: its objects' flags and m_3F set, and their linked
 * entries restarted, forwards or (back) backwards. Returns whether it has
 * entries. */
int Seq::Start(int snap, int back, int late) {
  SeqEntry *entry;

  m_state = 1;
  for (entry = m_entries; entry; entry = entry->m_next) {
    int shownFlags = Cobjet::FLAG_ALWAYS_DRAWN | Cobjet::FLAG_SHOWN;
    // two flags of unknown meaning (cobjet.h's CNamed), the second cleared
    int both = 0x180000;
    int keep = ~0x100000;
    int noLink = SEQ_ENTRY_LINK_BITS;
    CobjetList *objs;
    Cobjet *obj = 0;
    CanimMove *move;
    CobjetLink *link;
    int dir;

    objs = m_objs;
    if (entry->m_obj >= 0) {
      obj = objs->m_items[entry->m_obj];
    }
    if (!obj || (obj->m_flags & Cobjet::FLAG_FLAT)) {
      continue;
    }
    if (m_mode >= 5 && m_mode <= 7) { // modes of unknown meaning (the scripts')
      obj->m_flags |= shownFlags;
    }
    if ((obj->m_flags & both) == both) {
      obj->m_flags &= keep;
    }
    obj->SetSound(entry->m_sound);
    if ((*(int *)entry & noLink) == noLink) {
      continue;
    }
    move = (CanimMove *)m_links->m_items[entry->m_link];
    move->m_flags &= ~CANIM_BASE_HOLD_MASK;
    link = obj->m_links;
    if (link) {
      CanimBase *other = m_links->m_items[link->m_index];

      if (other && other != move && other->m_id == move->m_id) {
        other->m_nextKey = 0;
      }
    }
    // The original only walks the rest of the list: its first entry is
    // the only one tested (the loop's branch goes back to the m_next load)
    do {
      link = link->m_next;
    } while (link);
    // a move (its kinds 3 to 5)
    if (!snap && (u32)(move->m_id - CanimBase::KIND_MOVE) < 3) {
      obj->GetPosition(&move->m_pos);
      obj->GetAngles(&move->m_ang);
    }
    dir = back ? -1 : 1;
    if (move->m_play == CanimBase::PLAY_ALWAYS && move->m_nextKey && !snap &&
        dir == ((move->m_flags << 28) >> 28)) {
      continue;
    }
    move->Seek(back ? -1 : 1, &late, 0);
    move->Start(SECONDS(1), dir, snap, late);
  }
  return m_entries != 0;
}

/* The old chunk_04, from Seq::Step: the sequences, the dashboard, the
 * collisions and the track's first functions.
 * (docs/matching/issue-5-langimg-chunk04.md)
 */

/* A sequence's frame: each entry's linked object applied
 * (Cobjet::ApplyAnim), the state set while any is running, the object
 * types seen flagged in gRace; and when it has stopped, its objects
 * reset. Returns its state. */
int Seq::Step() {
  SeqEntry *entry;
  SeqEntry *stopped;
  int *seen;
  int prev;
  int state;

  m_state = 0;
  if ((entry = m_entries)) {
    seen = 0;
    if (gRace) {
      seen = gRace->m_kindSeen; // a flag per object kind
    }
    for (; entry; entry = entry->m_next) {
      Cobjet *obj = 0;
      int index = entry->m_obj;
      CobjetList *objs = m_objs;
      CanimMove *move;
      int state;
      int running;

      if (index >= 0) {
        obj = objs->m_items[index];
      }
      if (!obj || (obj->m_flags & 0x100000) ||
          (*(int *)entry & SEQ_ENTRY_LINK_BITS) == SEQ_ENTRY_LINK_BITS) {
        continue;
      }
      move = (CanimMove *)m_links->m_items[entry->m_link];
      state = m_state;
      running = 0;
      if ((move->m_flags & CANIM_BASE_HOLD_MASK) || obj->ApplyAnim(move)) {
        running = 1;
      }
      m_state = state | running;
      if (seen) {
        int kind = ((u32)(obj->m_flags & (3u << Cobjet::KIND_SHIFT)) >>
                    Cobjet::KIND_SHIFT) -
                   1;

        if (kind >= 0) {
          int *kindSeen = &seen[kind];

          if (!*kindSeen) {
            *kindSeen = 1;
          }
        }
      }
    }
  }
  if ((prev = m_prev) && !(state = m_state)) {
    if ((state = m_reset)) {
      FlagObjects(0x180000, 0); // Seq::Start's two unknown flags
    }
    for (stopped = m_entries; stopped; stopped = stopped->m_next) {
      Cobjet *obj = 0;
      int index = stopped->m_obj;
      CobjetList *objs = m_objs;

      if (index >= 0) {
        obj = objs->m_items[index];
      }
      if (obj && !(obj->m_flags & Cobjet::FLAG_FLAT)) {
        obj->StartSound();
      }
    }
  }
  return m_state;
}

/* Sets and clears flags on the sequence's objects. Returns whether it has
 * entries. */
int Seq::FlagObjects(int set, int clear) {
  SeqEntry *entry;

  if (m_objs && (entry = m_entries)) {
    do {
      if (entry->m_obj != -1) {
        Cobjet *obj = 0;
        int index = entry->m_obj;
        CobjetList *objs = m_objs;

        if (index >= 0) {
          obj = objs->m_items[index];
        }
        if (obj) {
          obj->m_flags = (obj->m_flags | set) & ~clear;
        }
      }
    } while ((entry = entry->m_next));
  }
  return m_entries != 0;
}

/* Clears m_2C on the sequence's linked entries with that id (-1: all). */
void Seq::ResetLinks(int id) {
  SeqEntry *entry;

  if (m_links && (entry = m_entries)) {
    do {
      if (entry->m_link != -1) {
        CanimBase *link = m_links->m_items[entry->m_link];

        if (link && (id == -1 || link->m_id == id)) {
          link->m_nextKey = 0;
        }
      }
    } while ((entry = entry->m_next));
  }
}

/* Sets the direction of the sequence's linked entries with that id. */
void Seq::TurnLinks(int dir, int id) {
  SeqEntry *entry;

  if (m_links && (entry = m_entries)) {
    do {
      if (entry->m_link != -1) {
        CanimBase *link = m_links->m_items[entry->m_link];

        if (link && (id == -1 || link->m_id == id)) {
          int hold = (dir & 0xF) << CANIM_BASE_HOLD_SHIFT;

          link->m_flags = (link->m_flags & ~CANIM_BASE_HOLD_MASK) | hold;
        }
      }
    } while ((entry = entry->m_next));
  }
}

/* The set's sequence of that name, or 0. */
Seq *SeqSet::Find(const char *name) {
  Seq *seq = m_first;
  Seq *found = 0;

  if (name && *(s8 *)name && seq) {
    do {
      if (!stricmp(name, seq->Get())) {
        found = seq;
      } else {
        seq = seq->m_next;
      }
    } while (seq && !found);
  }
  return found;
}

/* Starts a sequence (Seq::Start) if it has entries; returns its count. */
int SeqSet::Start(Seq *seq, int snap, int back, int late) {
  int count = 0;

  if (seq) {
    count = seq->m_count;
    if (count > 0) {
      seq->Start(snap, back, late);
    }
  }
  return count;
}

/* Starts the set's sequence of that name. */
int SeqSet::StartNamed(const char *name, int snap, int back, int late) {
  return Start(Find(name), snap, back, late);
}

/* Resets the flags of the set's sequences of a mode (0: all). */
void SeqSet::Reset(int mode) {
  Seq *seq;

  for (seq = m_first; seq; seq = seq->m_next) {
    if (!mode || (int)seq->m_mode == mode) {
      seq->FlagObjects(0x180000, 0); // Seq::Start's two unknown flags
    }
  }
}

/* A frame of the set's sequences: the stopped ones' flags cleared, the
 * running ones stepped (Seq::Step). Returns their results, or'ed. */
int SeqSet::Step() {
  Seq *seq;

  for (seq = m_first; seq; seq = seq->m_next) {
    int state = seq->m_state;

    if (state) {
      seq->FlagObjects(0, Cobjet::FLAG_MOVED);
    }
  }
  m_lastResults = m_results;
  m_results = 0;
  for (seq = m_first; seq; seq = seq->m_next) {
    int state;

    seq->m_prev = seq->m_state;
    if ((state = seq->m_state)) {
      m_results |= seq->Step();
    }
  }
  return m_results;
}
