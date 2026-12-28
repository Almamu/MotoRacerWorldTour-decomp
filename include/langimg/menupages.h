#ifndef LANGIMG_MENUPAGES_H
#define LANGIMG_MENUPAGES_H

#include "common.h"
#include "langimg/cobjet.h"
#include "langimg/scene.h"
#include "langimg/menu.h"
#include "langimg/gamestate.h"

// The menus' own pages (chunks 69-71): the code the menus' scene binds by name
// (scene.h's SceneBindings: the main menus' table, gMenuBindings, and the in-game
// options', gOptionBindings), and the memory card pages' task, a page's data
// (ScenePage::m_data) on the load, save and start-up load pages.

extern "C" {
// A message of the card pages: its text id
struct CardText {
    u16 m_text;
    u16 m_02;
};

// The memory card pages' task (a page's data): a save or a load stepped each
// frame by the card's results, with its messages, its gauge and two buttons
struct CardTask {
    int m_state;           // its step (by the task: 0 idle, 1 the card checked, ...)
    int m_retries;         // 0x04: the request sent again, up to 6 times
    int m_result;          // 0x08: CardUpdate's last
    int m_progress;        // 0x0C: CardUpdate's out, in thousandths (the gauge)
    int m_timer;           // 0x10: frames, for the messages shown
    short m_done;          // 0x14: the save or load done
    short m_failed;        // 0x16
    CobjetText *m_message; // 0x18: its text id the message's
    u8 m_1C[8];
    Cobjet *m_box;        // 0x24: the message's box, shown with its flag 2
    Widget *m_buttons[2]; // 0x28: the two answers (m_answer 1 and 2)
    int *m_30;            // a widget's first word: its state cleared
    u8 *m_buffer;         // 0x34: the save's data at 0x400 (a GameState)
    int m_size;           // 0x38
    char *m_name;         // 0x3C: the file's
    int m_title;          // 0x40: the save's title (CardRequestSave's)
    Scene *m_scene;       // 0x44
    u8 m_48[4];
    int *m_answer;      // 0x4C: 1 or 2 when a button's pressed
    CardText *m_texts;  // 0x50: by message
    int m_running;      // 0x54: the start-up load runs
    ScenePage *m_after; // 0x58: the page shown after the start-up load
    CobjetText *m_5C;   // its text id set too (the start-up load's)
};

extern SceneBindings *gMenuBindings;   // the main menus' (made by MenuBindingsInit)
extern SceneBindings *gOptionBindings; // the in-game options' (OptionBindingsInit)

// chunk_70
// The menu's music started at the options' volume, or stopped (each frame)
void SndPreviewUpdate(void);
void MenuBindingsInit(void);
void OptionBindingsInit(void);
void MenuBindingsFree(void);
void OptionBindingsFree(void);
void CardStartupBegin(CardTask *t);
void CardStartupEnd(CardTask *t);
void *CardTaskInit(CardTask *t, char *name, int title, void *data, int size);
GameState *CardTaskData(CardTask *t);
void CardTaskFree(CardTask *t);
void CardTaskReset(CardTask *t);
void CardTaskDrawGauge(CardTask *t);
void CardSaveUpdate(CardTask *t);
}

#endif
