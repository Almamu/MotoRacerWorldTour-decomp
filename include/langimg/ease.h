#ifndef LANGIMG_EASE_H
#define LANGIMG_EASE_H

// chunk_45b's eased value: a value moved each frame towards its target, at a
// rate, slowing as it nears it (Ease::Step). Each new target starts an ease
// from the value, or from a little behind it (m_lead) so it doesn't start at
// rest. The bike's steering, lean and wobble (bike.h), the rider's pose
// (chunk_08) and the race camera's swing (chunk_30) are eased. Ease is a
// placeholder name.

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

// An eased value (0x1C bytes); the values are in 4096ths
struct Ease {
  enum {
    ONE = 0x1000,         // 1.0: the value's limit either way
    DEFAULT_RATE = 0x3AE, // Reset's rate
    DEFAULT_LEAD = 0x333  // Reset's lead, 0.2 of the way
  };

  int m_value;  // within -0x1000..0x1000
  int m_target; // what it's moved towards
  int m_rate;   // how fast
  int m_lead;   // how far behind the value a new ease starts, of the way to go
                // (/4096)
  int m_lastTarget; // the target the ease was started for
  int m_from;       // the ease's start
  int m_to;         // its end

  Ease(); // the value at 0
  // The value, its target, at v; the default rate and lead
  void Reset(int v);
  // The value moved towards its target for dt ms; the new value
  int Step(int dt);
};

#ifdef __cplusplus
}
#endif

#endif
