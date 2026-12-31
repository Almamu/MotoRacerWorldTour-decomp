#include "langimg/trackvis.h"
#include "langimg/seq.h"
#include "langimg/world.h"

/* The track's visibility (trackvis.h): each player's sections by the track's
 * progress and their grids of cells, GCC 2.91.66 with the game's flags: its
 * own file after the cockpit's and before the crash body's (crashbody.cpp),
 * linked where it was; it has no data (docs/source_files.md,
 * docs/matching/issue-18-langimg-chunk17.md). */

/* A map's cell at a world cell's place; its row is unpacked into the
 * scratchpad (TrackVisScratch). */
int TrackVisSection::Cell(WorldCell *cell) {
  int cellShift = 4;
  u8 *cells;
  int x;
  int y;

  if (m_cellSize == 8) {
    cellShift = 3;
  }
  cells = gTrackVisScratch->m_cells;
  x = cell->m_x >> cellShift;
  y = cell->m_z >> cellShift;
  // the row's number read off the cells' pointer, as the original's (lbu -4;
  // as m_row, its address is a register of its own)
  if (cells[-4] != y) {
    m_grid.UnpackRow(y, gTrackVisScratch->m_cells);
    gTrackVisScratch->m_row = y;
  }
  return cells[x];
}

void TrackVis::SetPlayer(int player) { m_player = player; }

/* The current list moved to the map whose range holds a position. */
void TrackVis::Follow(int progress) {
  m_progress[m_player] = progress;
  if (m_on && m_sections[m_player]) {
    while (m_sections[m_player]->m_to < progress) {
      TrackVisSection *next = m_sections[m_player]->m_next;

      if (!next) {
        m_sections[m_player]->m_to = progress;
        break;
      }
      m_sections[m_player] = next;
    }
    while (progress < m_sections[m_player]->m_from) {
      TrackVisSection *prev = m_sections[m_player]->m_prev;

      if (!prev) {
        m_sections[m_player]->m_from = progress;
        return;
      }
      m_sections[m_player] = prev;
    }
  }
}

int TrackVis::Cell(WorldCell *cell) {
  TrackVisSection *section = m_sections[m_player];

  if (section) {
    return section->Cell(cell);
  }
  return 1;
}

/* A row unpacked: runs of 0 or 0xFF, or all 0. */
void TrackVisGrid::UnpackRow(int row, u8 *out) {
  int runs = m_rows[row];

  if (runs < 0) {
    unsigned int blocks = m_width >> 4;
    unsigned int rest = m_width & 0xF;

    while (blocks) {
      blocks--;
      ((int *)out)[0] = 0;
      ((int *)out)[1] = 0;
      ((int *)out)[2] = 0;
      ((int *)out)[3] = 0;
      out += 16;
    }
    while (rest) {
      *out++ = 0;
      rest--;
    }
  } else {
    u8 *run = m_runs + runs;

    runs = *run++;

    do {
      int runByte = *run++;
      int len = runByte & TRACK_VIS_RUN_LENGTH;
      int value = (runByte << 24) >> 31;

      do {
        *out++ = value;
      } while (--len);
    } while (--runs);
  }
}
