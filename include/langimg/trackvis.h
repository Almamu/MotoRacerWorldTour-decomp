#ifndef LANGIMG_TRACKVIS_H
#define LANGIMG_TRACKVIS_H

// chunk_17's track visibility (the level's root 48 in docs/formats/sdf.md, on
// some road tracks): for each of two players, a list of sections by the
// track's progress, the current one followed as the bike goes. Each section
// is a grid of cells read from run-length rows, and a cell of 0 hides the
// course's zones there (chunk_33). A row is unpacked into the scratchpad.
// Plain names: no class is known.

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

// A section's grid: each row a run-length list, or (negative) empty
struct TrackVisGrid {
    u16 m_width; // a row's length
    u8 m_02[2];
    short *m_rows; // each row's offset in the runs
    u8 *m_runs;    // the runs: a count, then each a length and 0 or 0xFF
};

// A section, one of a list: its range of the track's progress
struct TrackVisSection {
    TrackVisSection *m_prev;
    TrackVisSection *m_next;
    int m_cellSize; // 8: cells of 8 units, else of 16
    short m_from;   // the range
    short m_to;
    TrackVisGrid m_grid;
};

// Two players' lists of sections, one player's current
struct TrackVis {
    int m_00;
    TrackVisSection *m_sections[2]; // each player's current section
    int m_progress[2];              // and its progress
    int m_player;
};

int TrackVisSectionCell(TrackVisSection *m, short *pos);
void TrackVisSetPlayer(TrackVis *m, int i);
void TrackVisFollow(TrackVis *m, int v);
int TrackVisCell(TrackVis *m, short *pos);
void TrackVisUnpackRow(TrackVisGrid *r, int row, u8 *out);

extern TrackVis *gTrackVis;

#ifdef __cplusplus
}
#endif

#endif
