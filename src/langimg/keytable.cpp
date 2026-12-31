#include "langimg/font.h"
#include <string.h>

/* The table of fonts and their values (KeyTable, font.h's gFontTable), GCC
 * 2.91.66 with the game's flags: made, freed, filled and searched. Its
 * functions ended the fonts' file and began the race panel's, so this file
 * is linked between them (font.cpp, racepanel.cpp); it has no data
 * (docs/source_files.md). */

KeyTable::KeyTable() {
  m_keys = 0;
  m_count = 0;
}

KeyTable::~KeyTable() { this->Free(); }

void KeyTable::Free() {
  int i;

  for (i = 0; i < m_count; i++) {
    RemoveAt(i);
  }
  if (m_keys) {
    delete[] m_keys;
    m_keys = 0;
  }
  if (m_values) {
    delete[] m_values;
    m_values = 0;
  }
  m_count = 0;
}

void KeyTable::Alloc(int count) {
  if (count > 0) {
    m_keys = new Font *[count];
    m_values = new int[count];
    if (m_keys) {
      memset(m_keys, 0, count * sizeof(Font *));
      m_count = count;
    }
  }
}

int KeyTable::Add(Font *key, int value) {
  int i;

  Find(key);
  i = FirstFree();
  if (i != -1) {
    m_keys[i] = key;
    m_values[i] = value;
  }
  return i;
}

void KeyTable::RemoveAt(int i) {
  if (i >= 0 && i < m_count) {
    m_keys[i] = 0;
  }
}

/* key's index in the list, or -1. */
int KeyTable::Find(Font *key) {
  int index = -1;
  int i;

  if (m_keys) {
    i = 0;
    while (index == -1) {
      if (i >= m_count) {
        break;
      }
      if (m_keys[i] == key) {
        index = i;
      }
      i++;
    }
  }
  return index;
}

/* The list's first empty place, or -1. */
int KeyTable::FirstFree() {
  int index = -1;
  int i;

  if (m_keys) {
    i = 0;
    while (index == -1) {
      if (i >= m_count) {
        break;
      }
      if (!m_keys[i]) {
        index = i;
      }
      i++;
    }
  }
  return index;
}

Font *KeyTable::Key(int i) { return m_keys[i]; }
