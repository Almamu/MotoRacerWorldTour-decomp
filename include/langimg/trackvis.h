#ifndef LANGIMG_TRACKVIS_H
#define LANGIMG_TRACKVIS_H

// chunk_17's track visibility (the level's root 48 in docs/formats/sdf.md, on
// some road tracks): for each of two players, a list of sections by the
// track's progress, the current one followed as the bike goes. Each section
// is a grid of cells read from run-length rows, and a cell of 0 hides the
// course's zones there (chunk_33). A row is unpacked into the scratchpad.
// TrackVis is a placeholder name.

#include "common.h"
#include "langimg/singleton.h"
#include <libetc.h>
#include <sys/types.h>

struct WorldCell;

// A section's grid: each row a run-length list, or (negative) empty
// A run's byte: its length in the low bits, its value (0 or 0xFF) the top
// bit's
#define TRACK_VIS_RUN_LENGTH 0x7F

struct TrackVisGrid {
  u16 m_width;   // a row's length
  short *m_rows; // each row's offset in the runs
  u8 *m_runs;    // the runs: a count, then each a length and 0 or 0xFF

  // A row unpacked into out (crashbody.cpp): runs of 0 or 0xFF, or all 0
  void UnpackRow(int row, u8 *out);
};

// A section, one of a list: its range of the track's progress
// The scratchpad (getScratchAddr(0)) as TrackVisSection::Cell uses it: the
// unpacked row's number, then its cells
struct TrackVisScratch {
  u8 m_row;
  u8 m_unused01[3];
  u8 m_cells[0x3FC];
};
// (a constant: its fields' addresses fold)
TrackVisScratch *const gTrackVisScratch = (TrackVisScratch *)getScratchAddr(0);

struct TrackVisSection {
  TrackVisSection *m_prev;
  TrackVisSection *m_next;
  int m_cellSize; // 8: cells of 8 units, else of 16
  short m_from;   // the range
  short m_to;
  TrackVisGrid m_grid;

  // The grid's cell at a world cell's place, its row unpacked into the
  // scratchpad when not there yet (crashbody.cpp)
  int Cell(WorldCell *cell);
};

// Two players' lists of sections, one player's current
struct TrackVis {
  int m_on;
  TrackVisSection *m_sections[2]; // each player's current section
  int m_progress[2];              // and its progress
  int m_player;

  void SetPlayer(int i);
  void Follow(int v);
  int Cell(WorldCell *c); // the map's cell at a world cell's place

private:
  friend struct RaceSlots;
  friend struct Singleton<TrackVis>;
  // The level's (an SDF variable, bound by RaceSlots::Load)
  static TrackVis *s_instance;
};

#endif
