#include "langimg/font.h"

/* The kerning tables' lookup (KernTable, font.h): the binary search of a
 * pair's spans, GCC 2.91.66, -G5956, split addresses, -fmove-all-movables
 * -fwritable-strings (the race panel's flags), after the fonts' table
 * (keytable.cpp) and before the models' meshes (mesh.cpp); it has no data
 * (docs/source_files.md, docs/matching/issue-57-langimg-chunk56.md). */

/* The value at (x, y): a binary search of x's spans for y. */
int KernTable::Get(short first, short second) {
  KernSpan *spans;
  int kerning = 0;
  int low;
  int high;
  int mid;
  int spanChar;

  if (first >= KERN_FIRST_CHAR && second >= KERN_FIRST_CHAR) {
    spans = m_spans[first - KERN_FIRST_CHAR];
    if (spans) {
      if (first > KERN_LAST_CHAR) {
        return KERN_OUTSIDE;
      }
      if (second > KERN_LAST_CHAR) {
        return KERN_OUTSIDE;
      }
      low = 0;
      high = m_counts[first - KERN_FIRST_CHAR] - 1;
      if (second >= spans[0].m_char && spans[high].m_char >= second) {
        do {
          mid = (low + high) >> 1;
          spanChar = spans[mid].m_char;
          if (second < spanChar) {
            high = mid - 1;
          } else if (spanChar < second) {
            low = mid + 1;
          } else {
            kerning = spans[mid].m_kern * 125 >> 5; // 125 / 32ths
            break;
          }
        } while (low <= high);
      }
    }
  }
  return kerning;
}
