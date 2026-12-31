#include "langimg/font.h"
#include "langimg/menu.h"
#include <stdio.h>

/* The scene's widgets: the controls' steps (WidgetControl), a widget's
 * presses, focus and selection (Widget), its texts and sliders (WidgetText,
 * WidgetStepper) and the lists of them (WidgetList), GCC 2.91.66, -G1024,
 * split addresses, -fmove-all-movables -fwritable-strings (the scene's flags):
 * the first of the scene's files, after Matrix::Rotation (0x800372E8), which
 * ends the file before; then the pages' (scenepage.cpp) and the scene's
 * (scene.cpp) (docs/source_files.md,
 * docs/matching/issue-19-langimg-chunk18.md).
 */

void WidgetControl::ListStep(ScenePage *page, int dir, Widget *widget) {
  int wrapped = 0;
  int back = 0;

  if (dir) {
    SceneList *names = page->FindList(m_name);

    if (names) {
      if (m_own) {
        m_index = widget->m_index;
      } else if (dir > 0) {
        int last;

        m_index++;
        m_scroll++;
        switch (m_listWrap) {
        case WidgetList::WRAP_ROUND:
          if (m_scroll >= names->m_n.m_count) {
            m_scroll = 0;
          }
          break;
        case WidgetList::WRAP_STOP:
        case WidgetList::WRAP_HOLD:
          if (names->m_n.m_count < m_scroll) {
            m_scroll = names->m_n.m_count;
          }
          break;
        }
        if (m_scrollIsIndex) {
          int prevIndex = m_prevIndex;

          if (prevIndex != -1 && m_backwards) {
            m_index = prevIndex;
          }
        }
        m_backwards = 0;
        last = names->m_n.m_count - 1;
        if (last < m_index) {
          if (m_listWrap != WidgetList::WRAP_ROUND) {
            if (m_listWrap > 0) {
              switch (m_listWrap) {
              case WidgetList::WRAP_STOP:
                m_index = last;
                wrapped = 1;
                break;
              case WidgetList::WRAP_HOLD:
                m_index = last;
                break;
              }
            }
          } else {
            m_index = 0;
          }
        }
      } else if (dir < 0) {
        m_index--;
        m_scroll--;
        if (m_scroll < 0) {
          switch (m_listWrap) {
          case WidgetList::WRAP_ROUND:
            m_scroll = names->m_n.m_count - 1;
            break;
          case WidgetList::WRAP_STOP:
          case WidgetList::WRAP_HOLD:
            m_scroll = 0;
            break;
          }
        }
        if (m_scrollIsIndex) {
          int prevIndex = m_prevIndex;

          back = 1;
          if (prevIndex != -1 && !m_backwards) {
            m_index = prevIndex;
          }
        }
        m_backwards = 1;
        if (m_index < 0) {
          switch (m_listWrap) {
          // An empty case for the compare tree: WRAP_ROUND first, then
          // WRAP_STOP and WRAP_HOLD
          case WidgetList::WRAP_FIXED:
            break;
          case WidgetList::WRAP_ROUND:
            m_index = names->m_n.m_count - 1;
            break;
          case WidgetList::WRAP_STOP:
            m_index = 0;
            wrapped = 1;
            break;
          case WidgetList::WRAP_HOLD:
            m_index = 0;
            break;
          }
        }
      }
      if (!wrapped) {
        PageEvent *event = page->FindEventSeq(names->m_names[m_index]);
        int reverse;

        if (!back) {
          reverse = event->m_back;
        } else {
          reverse = !event->m_back;
        }
        if (event) {
          event->m_seq->Start(event->m_cont, reverse, -1);
        }
      }
    }
  }
  m_prevIndex = m_index;
}

/* The old chunk_19, from Widget::ControlsPress: the widgets
 * (docs/matching/issue-20-langimg- chunk19.md). */

// A menu's items for the player: a kind 5 item steps into the group it names,
// passing the group itself on as the reference (as Widget::ControlsFocus does).
void Widget::ControlsPress(ScenePage *page, WidgetList *list, int dir) {
  WidgetControl *control;

  for (control = m_controls; control; control = control->m_next) {
    if (control->m_trigger != WidgetControl::TRIGGER_PRESS) {
      continue;
    }
    switch (control->m_type) {
    case WidgetControl::TYPE_COLOUR:
      if (m_object->m_flags & 0x40) {
        ((CobjetVFonts *)m_object)->m_colour = control->m_col.m_value;
      }
      break;
    case WidgetControl::TYPE_CURSOR: {
      Cobjet *object =
          page->m_objects->Find(control->m_name, strlen(control->m_name));

      page->m_objects->RemoveInterface((CobjetInterface *)object);
      page->m_objects->InsertInterface((CobjetInterface *)object, m_object);
      object->RestartAnims(-1);
      break;
    }
    case WidgetControl::TYPE_LIST:
      control->ListStep(page, dir, this);
      break;
    case WidgetControl::TYPE_FORWARD: {
      WidgetList *lists = page->m_groups[control->m_forward[1]].m_lists;

      if (lists) {
        WidgetList *forwardList = &lists[control->m_forward[0]];

        forwardList->m_widgets[list->m_focus]->ControlsPress(page, forwardList,
                                                             dir);
      }
      break;
    }
    default:
      if (m_object->m_flags & 0x40) {
        ((CobjetVFonts *)m_object)->m_colour = RGB(0, 0, 0xFF);
      }
      break;
    }
  }
}

int Widget::ControlsFocus(ScenePage *page, WidgetList *list, int dir,
                          int probe) {
  int found = 0;
  WidgetControl *control = m_controls;

  if (!probe && dir) {
    page->m_scene->PlaySound(Widget::SOUND_FOCUS,
                             m_sounds[Widget::SOUND_FOCUS]);
  }
  for (; control; control = control->m_next) {
    if (control->m_trigger != WidgetControl::TRIGGER_FOCUS) {
      continue;
    }
    switch (control->m_type) {
    case WidgetControl::TYPE_COLOUR: {
      int greyed;
      int flat;
      int colour;
      Cobjet *object;

      if (probe) {
        found = 1;
        break;
      }
      greyed = ((WidgetWord *)this)->m_greyed;
      colour = control->m_col.m_value;
      if (greyed) {
        colour = m_grey;
      }
      flat = page->m_flat;
      object = m_object;
      if (flat) {
        if (!(object->m_flags & 0x41)) {
          break;
        }
        ((Cobjet2dVFonts *)object)->m_colour = colour;
        ((Cobjet2dVFonts *)object)->m_text->m_bits.m_page =
            control->m_col.m_page;
      } else {
        if (!(object->m_flags & 0x40)) {
          break;
        }
        ((CobjetVFonts *)object)->m_colour = colour;
        ((CobjetVFonts *)m_object)->m_text->m_bits.m_page =
            control->m_col.m_page;
      }
      break;
    }
    case WidgetControl::TYPE_CURSOR: {
      Cobjet *cursor;

      if (probe) {
        found = 1;
        break;
      }
      cursor = page->m_objects->Find(control->m_name, strlen(control->m_name));
      page->m_objects->RemoveInterface((CobjetInterface *)cursor);
      page->m_objects->InsertInterface((CobjetInterface *)cursor, m_object);
      cursor->RestartAnims(-1);
      break;
    }
    case WidgetControl::TYPE_LIST:
      if (probe) {
        found = 1;
        break;
      }
      control->ListStep(page, dir, this);
      if (dir) {
        page->m_scene->PlaySound(Widget::SOUND_LIST,
                                 m_sounds[Widget::SOUND_LIST]);
      }
      break;
    case WidgetControl::TYPE_VALUE:
      if (probe) {
        found = 1;
        break;
      }
      if (!dir) {
        if (control->m_num.m_script) {
          page->GroupShow(control->m_num.m_row, WidgetList::SHOW_UNFOCUSED, 0,
                          1, -1, 1);
          page->m_groups[control->m_num.m_row].m_value =
              control->m_num.m_script->Eval();
          page->GroupShow(control->m_num.m_row, WidgetList::SHOW_FOCUSED, 0, 1,
                          -1, 1);
        }
      } else {
        int value = page->m_groups[control->m_num.m_row].m_value;
        WidgetList *shownList;

        if (control->m_num.m_lo == control->m_num.m_hi) {
          value = control->m_num.m_lo;
        } else if (dir > 0) {
          value++;
          if (control->m_num.m_hi < value) {
            switch (control->m_num.m_wrap) {
            case WidgetList::WRAP_ROUND:
              value = control->m_num.m_lo;
              break;
            case WidgetList::WRAP_STOP:
            case WidgetList::WRAP_HOLD:
              value = control->m_num.m_hi;
              break;
            }
          }
        } else {
          value--;
          if (value < control->m_num.m_lo) {
            switch (control->m_num.m_wrap) {
            case WidgetList::WRAP_ROUND:
              value = control->m_num.m_hi;
              break;
            case WidgetList::WRAP_STOP:
            case WidgetList::WRAP_HOLD:
              value = control->m_num.m_lo;
              break;
            }
          }
        }
        shownList =
            page->GroupShow(control->m_num.m_row, WidgetList::SHOW_UNFOCUSED,
                            control->m_num.m_keepFocused, 0, -1, 1);
        page->m_groups[control->m_num.m_row].m_value = value;
        page->RunRules(PageRule::PHASE_LIST_CHANGED);
        page->GroupShow(control->m_num.m_row, WidgetList::SHOW_FOCUSED, 0,
                        !control->m_num.m_carryFocus, shownList->m_focus, 1);
        page->m_scene->PlaySound(Widget::SOUND_SET,
                                 m_sounds[Widget::SOUND_SET]);
      }
      break;
    case WidgetControl::TYPE_FORWARD:
      if (probe) {
        found = 1;
        break;
      } else {
        WidgetList *lists = page->m_groups[control->m_num.m_row].m_lists;

        if (lists) {
          WidgetList *shownList = &lists[control->m_col.m_value];

          shownList->m_focus = list->m_focus;
          shownList->m_widgets[list->m_focus]->ControlsFocus(page, shownList,
                                                             dir, 0);
        }
      }
      break;
    }
  }
  return found;
}

int Widget::Selected() {
  int r = 0;
  WidgetControl *control;

  for (control = m_controls; control; control = control->m_next) {
    if (control->m_trigger == WidgetControl::TRIGGER_FOCUS &&
        control->m_type == WidgetControl::TYPE_LIST) {
      if (control->m_scrollIsIndex) {
        r = control->m_scroll;
      } else {
        r = control->m_index;
      }
      break;
    }
  }
  return r;
}

int Widget::Unselected() {
  int r = 0;
  WidgetControl *control;

  for (control = m_controls; control; control = control->m_next) {
    if (control->m_trigger == WidgetControl::TRIGGER_LEAVE &&
        control->m_type == WidgetControl::TYPE_LIST) {
      r = control->m_index;
      break;
    }
  }
  return r;
}

int Widget::SetSelected(int index) {
  WidgetControl *control = m_controls;
  int found = 0;

  for (; control; control = control->m_next) {
    if (control->m_trigger == WidgetControl::TRIGGER_FOCUS &&
        control->m_type == WidgetControl::TYPE_LIST) {
      if (control->m_scrollIsIndex) {
        control->m_scroll = index;
      } else {
        control->m_index = index;
      }
      found = 1;
      break;
    }
  }
  return found;
}

char *Widget::SelectedName(ScenePage *page) {
  char *name = 0;
  WidgetControl *control;

  for (control = m_controls; control; control = control->m_next) {
    if (control->m_trigger == WidgetControl::TRIGGER_FOCUS &&
        control->m_type == WidgetControl::TYPE_LIST) {
      SceneList *x = page->FindList(control->m_name);

      if (x) {
        name = x->m_names[control->m_index];
        break;
      }
    }
  }
  return name;
}

void Widget::ControlsLeave(ScenePage *page, WidgetList *list, int dir) {
  WidgetControl *control = m_controls;

  if (control) {
    WidgetControl *head = control;
    WidgetControl *first = 0;

    for (; control; control = control->m_next) {
      if (control->m_trigger == WidgetControl::TRIGGER_FOCUS &&
          control->m_type == WidgetControl::TYPE_LIST) {
        first = control;
        break;
      }
    }
    for (control = head; control; control = control->m_next) {
      if (control->m_trigger != WidgetControl::TRIGGER_LEAVE) {
        continue;
      }
      switch (control->m_type) {
      case WidgetControl::TYPE_COLOUR: {
        int greyed;
        int flat;
        int colour;
        Cobjet *object;

        greyed = ((WidgetWord *)this)->m_greyed;
        colour = control->m_col.m_value;
        if (greyed) {
          colour = m_grey;
        }
        flat = page->m_flat;
        object = m_object;
        if (flat) {
          if (!(object->m_flags & 0x41)) {
            break;
          }
          ((Cobjet2dVFonts *)object)->m_colour = colour;
          ((Cobjet2dVFonts *)object)->m_text->m_bits.m_page =
              control->m_col.m_page;
        } else {
          if (!(object->m_flags & 0x40)) {
            break;
          }
          ((CobjetVFonts *)object)->m_colour = colour;
          ((CobjetVFonts *)m_object)->m_text->m_bits.m_page =
              control->m_col.m_page;
        }
        break;
      }
      case WidgetControl::TYPE_CURSOR:
        if (dir) {
          Cobjet *cursor =
              page->m_objects->Find(control->m_name, strlen(control->m_name));

          page->m_objects->RemoveInterface((CobjetInterface *)cursor);
        }
        break;
      case WidgetControl::TYPE_LIST:
        if (!first) {
          break;
        }
        if (control->m_own) {
          control->ListStep(page, dir, this);
        } else {
          SceneList *names = page->FindList(control->m_name);

          if (names && first->m_index != -1) {
            PageEvent *event =
                page->FindEventSeq(names->m_names[first->m_index]);

            if (event) {
              page->m_seqs.Start(event->m_seq, event->m_cont, event->m_back,
                                 -1);
            }
          }
        }
        break;
      case WidgetControl::TYPE_FORWARD: {
        WidgetList *lists = page->m_groups[control->m_num.m_row].m_lists;

        if (lists) {
          WidgetList *event = &lists[control->m_col.m_value];

          event->m_widgets[list->m_focus]->ControlsLeave(page, event, dir);
        }
        break;
      }
      }
    }
  }
}

void Widget::SelectInit(int k) {
  WidgetControl *control;

  for (control = m_controls; control; control = control->m_next) {
    if (control->m_trigger == k &&
        control->m_type == WidgetControl::TYPE_LIST) {
      if (!control->m_init) {
        return;
      }
      if (control->m_scrollIsIndex) {
        int v = control->m_init->Eval();

        control->m_scroll = v;
        control->m_index = v;
        control->m_backwards = 1;
      } else {
        control->m_index = control->m_init->Eval();
      }
      return;
    }
  }
}

/* The letter stepped up, from 'A' to 'g'. */
void Widget::LetterUp() {
  Cobjet *object = m_object;
  CobjetText *text;

  if (object->m_flags & 1) {
    text = ((Cobjet2dVFonts *)object)->m_text;
  } else {
    text = ((CobjetVFonts *)object)->m_text;
  }
  if ((text->m_flags & (CobjetText::FLAG_FROM_TEXTS | COBJET_TEXT_KIND_MASK)) ==
      CobjetText::KIND_LETTERS) {
    if (++text->m_letter >= 0x68) {
      text->m_letter = 0x41;
    }
  }
}

/* The letter stepped down. */
void Widget::LetterDown() {
  Cobjet *object = m_object;
  CobjetText *text;

  if (object->m_flags & 1) {
    text = ((Cobjet2dVFonts *)object)->m_text;
  } else {
    text = ((CobjetVFonts *)object)->m_text;
  }
  if ((text->m_flags & (CobjetText::FLAG_FROM_TEXTS | COBJET_TEXT_KIND_MASK)) ==
      CobjetText::KIND_LETTERS) {
    if (--text->m_letter < 0x41) {
      text->m_letter = 0x67;
    }
  }
}

void WidgetText::Next(Scene *scene) {
  m_which++;
  scene->PlaySound(Widget::SOUND_PRESS, m_sounds[Widget::SOUND_PRESS]);
  {
    int i = m_which;

    if (i >= m_count) {
      i = -1;
    }
    Select(i, scene, 0);
  }
}

void WidgetText::Prev(Scene *scene) {
  if (--m_which >= 0) {
    Select(m_which, scene, 0);
    scene->PlaySound(Widget::SOUND_BACK, m_sounds[Widget::SOUND_BACK]);
  } else {
    m_which = 0;
  }
}

/* Choice i of the menu shown (or none, for -1). */
void WidgetText::Select(int i, Scene *scene, ScenePage *page) {
  Cobjet *object = m_object;
  CobjetText *text;

  if (object->m_flags & 1) {
    text = ((Cobjet2dVFonts *)object)->m_text;
  } else {
    text = ((CobjetVFonts *)object)->m_text;
  }
  if (i != -1) {
    if (!scene) {
      return;
    }
    if (scene->m_state != Scene::STATE_SHOWN &&
        scene->m_state != Scene::STATE_OPENING &&
        scene->m_state != Scene::STATE_TYPING) {
      return;
    }
    m_which = i;
    if (page) {
      page->m_state = Scene::STATE_TYPING;
    } else {
      scene->m_page->m_state = Scene::STATE_TYPING;
    }
    text->m_flags |= CobjetText::FLAG_TYPING;
    text->m_which = i;
    text->m_typingFontMode = m_firstLetter;
    text->m_letter = Font::ToSymbol(text->m_letters[i]);
  } else if (text->m_flags & CobjetText::FLAG_TYPING) {
    if (page) {
      page->m_state = Scene::STATE_SHOWN;
    } else if (scene) {
      scene->m_page->m_state = Scene::STATE_SHOWN;
    }
    text->m_flags &= ~CobjetText::FLAG_TYPING;
    text->m_which = 0;
    text->m_lastWhich = 0;
    m_which = -1;
  }
}

/* The slider's value written into its character's letters, and its
 * view's sequence (its name and the slider's suffix) started at the
 * value's place along it. */
void WidgetStepper::Show(Scene *scene) {
  ScenePage *page;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  if (scene->m_state != Scene::STATE_SHOWN) {
    return;
  }
  if (m_object->m_flags & 0x40) {
    Cobjet *object = m_object;
    CobjetText *text;

    if ((int)(page->Bits() << 6) >> 30) {
      if (object->m_flags & 0x41) {
        text = ((Cobjet2dVFonts *)object)->m_text;
      }
    } else {
      text = ((CobjetVFonts *)object)->m_text;
    }
    if (!(text->m_flags & CobjetText::FLAG_FROM_TEXTS) && text->m_letters) {
      sprintf(text->m_letters, "%d", *m_var);
    }
  }
  if (m_seq[0]) {
    char buf[0x100];
    PageEvent *event;

    page = scene->View();
    sprintf(buf, "%s_%s", page->m_name, (char *)m_seq);
    event = page->FindEventSeq(buf);
    if (event) {
      Seq *seq = event->m_seq;

      page->m_seqs.Start(event->m_seq, 1, event->m_back,
                         seq->m_duration * (*m_var - m_min) /
                             (m_max + 1 - m_min));
      seq->Step();
      seq->ResetLinks(-1);
    }
  }
}

/* The slider stepped up: past its highest, back to its lowest (mode 0),
 * stopped there (1, nothing else done) or held (2); then the sound and the
 * entry's handler called with 3. */
void WidgetStepper::Up(Scene *scene, int mode) {
  int stop = 0;
  int *var = m_var;

  if (var) {
    int x = *var + m_step;
    int max = m_max;

    if (max < x) {
      switch (mode) {
      case WidgetList::WRAP_ROUND:
        x = m_min;
        break;
      case WidgetList::WRAP_STOP:
        stop = 1;
      case WidgetList::WRAP_HOLD:
        x = max;
        break;
      }
    }
    *var = x;
    if (!stop) {
      SceneAction *action;

      scene->PlaySound(Widget::SOUND_FOCUS, m_sounds[Widget::SOUND_FOCUS]);
      action = 0;
      scene->m_bindings->FindAction(m_fn, &action);
      if (action && action->m_fn) {
        action->m_fn(scene, SceneAction::WHY_STEPPED, this);
      }
    }
  }
}

/* The slider stepped down, as WidgetStepper::Up. */
void WidgetStepper::Down(Scene *scene, int mode) {
  int stop = 0;
  int *var = m_var;

  if (var) {
    int x = *var - m_step;
    int min = m_min;

    if (x < min) {
      switch (mode) {
      case WidgetList::WRAP_ROUND:
        x = m_max;
        break;
      case WidgetList::WRAP_STOP:
        stop = 1;
      case WidgetList::WRAP_HOLD:
        x = min;
        break;
      }
    }
    *var = x;
    if (!stop) {
      SceneAction *action;

      scene->PlaySound(Widget::SOUND_FOCUS, m_sounds[Widget::SOUND_FOCUS]);
      action = 0;
      scene->m_bindings->FindAction(m_fn, &action);
      if (action && action->m_fn) {
        action->m_fn(scene, SceneAction::WHY_STEPPED, this);
      }
    }
  }
}

/* How many of the table's enabled entries are active: those
 * Widget::ControlsFocus says are, of kind 4, or letter entries (kind 5, only
 * with flag) whose character has bit 22 and a value at 0x50. */
int WidgetList::Active(int flag) {
  int i;
  int count = 0;

  for (i = 0; i < m_count; i++) {
    Widget *widget = m_widgets[i];

    if (widget->m_flags & WIDGET_STATE_BITS &&
        widget->m_object->m_flags & Cobjet::FLAG_SHOWN) {
      int active = 1;
      CobjetText *text;

      if (widget->m_action == Widget::ACTION_TEXT) {
        if (widget->m_object->m_flags & Cobjet::FLAG_FLAT) {
          text = ((Cobjet2dVFonts *)widget->m_object)->m_text;
        } else {
          text = ((CobjetVFonts *)widget->m_object)->m_text;
        }
        if (!flag) {
          active = 0;
        }
      }
      if (widget->ControlsFocus(0, 0, 0, 1) ||
          widget->m_action == Widget::ACTION_STEP ||
          (widget->m_action == Widget::ACTION_TEXT &&
           text->m_flags & CobjetText::FLAG_TYPED &&
           ((WidgetText *)widget)->m_which != -1)) {
        if (active) {
          count++;
        }
      }
    }
  }
  return count;
}

void WidgetList::ShowSteppers(Scene *scene) {
  int i;

  for (i = 0; i < m_count; i++) {
    Widget *widget = m_widgets[i];

    if (widget->m_action == Widget::ACTION_STEP) {
      ((WidgetStepper *)widget)->Show(scene);
    }
  }
}

void WidgetList::TextNext(Scene *scene) {
  int i;

  for (i = 0; i < m_count; i++) {
    Widget *widget = m_widgets[i];

    if (widget->m_flags & WIDGET_STATE_BITS &&
        widget->m_action == Widget::ACTION_TEXT) {
      Cobjet *object = widget->m_object;
      CobjetText *text;

      if (object->m_flags & 1) {
        text = ((Cobjet2dVFonts *)object)->m_text;
      } else {
        text = ((CobjetVFonts *)object)->m_text;
      }
      if (widget->m_object->m_flags & Cobjet::FLAG_SHOWN &&
          text->m_flags & CobjetText::FLAG_TYPED &&
          ((WidgetText *)widget)->m_which != -1) {
        ((WidgetText *)widget)->Next(scene);
      }
    }
  }
}

void WidgetList::TextPrev(Scene *scene) {
  int i;

  for (i = 0; i < m_count; i++) {
    Widget *widget = m_widgets[i];

    if (widget->m_flags & WIDGET_STATE_BITS &&
        widget->m_action == Widget::ACTION_TEXT) {
      Cobjet *object = widget->m_object;
      CobjetText *text;

      if (object->m_flags & 1) {
        text = ((Cobjet2dVFonts *)object)->m_text;
      } else {
        text = ((CobjetVFonts *)object)->m_text;
      }
      if (widget->m_object->m_flags & Cobjet::FLAG_SHOWN &&
          text->m_flags & CobjetText::FLAG_TYPED &&
          ((WidgetText *)widget)->m_which != -1) {
        ((WidgetText *)widget)->Prev(scene);
      }
    }
  }
}

/* The table's letter entries (kind 5, flagged): each one's letter stepped
 * up, then the sound Scene::PlaySound(g, -1, 8). */
void WidgetList::LetterUp(Scene *scene) {
  int i;

  for (i = 0; i < m_count; i++) {
    Widget *widget = m_widgets[i];

    if (widget->m_flags & WIDGET_STATE_BITS &&
        widget->m_action == Widget::ACTION_TEXT) {
      Cobjet *object = widget->m_object;
      CobjetText *text;

      if (object->m_flags & 1) {
        text = ((Cobjet2dVFonts *)object)->m_text;
      } else {
        text = ((CobjetVFonts *)object)->m_text;
      }
      if (widget->m_object->m_flags & Cobjet::FLAG_SHOWN &&
          text->m_flags & CobjetText::FLAG_TYPED &&
          ((WidgetText *)widget)->m_which != -1) {
        widget->Widget::LetterUp();
        scene->PlaySound(-1, 8);
      }
    }
  }
}

/* The same, stepped down. */
void WidgetList::LetterDown(Scene *scene) {
  int i;

  for (i = 0; i < m_count; i++) {
    Widget *widget = m_widgets[i];

    if (widget->m_flags & WIDGET_STATE_BITS &&
        widget->m_action == Widget::ACTION_TEXT) {
      Cobjet *object = widget->m_object;
      CobjetText *text;

      if (object->m_flags & 1) {
        text = ((Cobjet2dVFonts *)object)->m_text;
      } else {
        text = ((CobjetVFonts *)object)->m_text;
      }
      if (widget->m_object->m_flags & Cobjet::FLAG_SHOWN &&
          text->m_flags & CobjetText::FLAG_TYPED &&
          ((WidgetText *)widget)->m_which != -1) {
        widget->Widget::LetterDown();
        scene->PlaySound(-1, 8);
      }
    }
  }
}

/* The group's cursor moved on to the next menu that can be chosen (as its
 * mode says at the end); then the old menu's handler called with 1 and it
 * drawn unchosen, the new one's with 0 and it drawn chosen. A slider then
 * chosen is stepped up. */
void WidgetList::FocusNext(Scene *scene) {
  ScenePage *page = scene->View();
  int stop = 0;
  int tries = 0;
  short old = m_focus;
  SceneAction *action;

  if (!m_count) {
    return;
  }
  for (;;) {
    if (m_wrap != WRAP_FIXED) {
      m_focus++;
    }
    if (m_focus > m_count - 1) {
      switch (m_wrap) {
      case WRAP_ROUND:
        m_focus = 0;
        break;
      case WRAP_STOP:
        stop = 1;
        m_focus = m_count - 1;
        break;
      case WRAP_HOLD:
        m_focus = m_count - 1;
        break;
      }
    }
    if (m_count < tries) {
      stop = 1;
    }
    if (stop) {
      break;
    }
    Cobjet *object = m_widgets[m_focus]->m_object;
    int flags = object->m_flags;
    short model;

    if (flags & 1) {
      model = 0;
    } else {
      model = *object->m_lods;
    }
    tries++;
    if (m_widgets[m_focus]->m_flags & WIDGET_STATE_BITS &&
        (flags & 2 || model == -1)) {
      break;
    }
  }
  if (!stop) {
    Widget **items;
    short focus;

    scene->PlaySound(Widget::SOUND_FOCUS_MOVE,
                     m_widgets[m_focus]->m_sounds[Widget::SOUND_FOCUS_MOVE]);
    action = 0;
    scene->m_bindings->FindAction(m_widgets[old]->m_name, &action);
    if (action && action->m_fn) {
      action->m_fn(scene, SceneAction::WHY_LEFT, m_widgets[old]);
    }
    if (old != m_focus) {
      m_widgets[old]->SelectInit(0);
    }
    focus = m_focus;
    m_focus = old;
    m_widgets[old]->ControlsLeave(page, this, 1);
    m_focus = focus;
    items = m_widgets;
    action = 0;
    scene->m_bindings->FindAction(items[focus]->m_name, &action);
    if (action && action->m_fn) {
      action->m_fn(scene, SceneAction::WHY_FOCUSED, m_widgets[m_focus]);
    }
    if (old != m_focus) {
      m_widgets[m_focus]->SelectInit(0);
    }
    m_widgets[m_focus]->ControlsFocus(page, this, 1, 0);
  }
  if (m_widgets[m_focus]->m_action == Widget::ACTION_STEP) {
    ((WidgetStepper *)m_widgets[m_focus])->Up(scene, m_wrap);
  }
}

// A zero word after the jump tables above, which ends this part's .rodata on
// 8 (nothing reads it)
extern const int gWidgetsRodataPad __attribute__((section(".rodata"))) = 0;

/* The old chunk_20, from WidgetList::FocusPrev: the widget lists, the pages and
 * the scene's first functions. (docs/matching/issue-21-langimg-chunk20.md) */

/* The group's cursor moved back to the previous menu that can be chosen (as its
 * mode says at the start); the old menu's handler called with 1, the new one's
 * with 0. Matched in group 3ai by porting chunk_19's WidgetList::FocusNext (the
 * cursor moved on): the slot's flags read into a local, the state a short, the
 * old menu unchosen before the cursor's copy, the table read once for the new
 * menu's name. */

void WidgetList::FocusPrev(Scene *scene) {
  ScenePage *x = scene->View();
  int done = 0;
  int tries = 0;
  short start = m_focus;
  SceneAction *action;

  if (!m_count) {
    return;
  }
  for (;;) {
    if (m_wrap != WRAP_FIXED) {
      m_focus--;
    }
    if (m_focus < 0) {
      switch (m_wrap) {
      case WRAP_ROUND:
        m_focus = m_count - 1;
        break;
      case WRAP_STOP:
        m_focus = 0;
        done = 1;
        break;
      case WRAP_HOLD:
        m_focus = 0;
        break;
      }
    }
    if (m_count < tries) {
      done = 1;
    }
    if (done) {
      break;
    }
    Cobjet *object = m_widgets[m_focus]->m_object;
    int flags = object->m_flags;
    short model;

    if (flags & 1) {
      model = 0;
    } else {
      model = *object->m_lods;
    }
    tries++;
    if (m_widgets[m_focus]->m_flags & WIDGET_STATE_BITS &&
        (flags & 2 || model == -1)) {
      break;
    }
  }
  if (!done) {
    Widget **items;
    short focus;

    scene->PlaySound(Widget::SOUND_FOCUS_MOVE,
                     m_widgets[m_focus]->m_sounds[Widget::SOUND_FOCUS_MOVE]);
    action = 0;
    scene->m_bindings->FindAction(m_widgets[start]->m_name, &action);
    if (action && action->m_fn) {
      action->m_fn(scene, SceneAction::WHY_LEFT, m_widgets[start]);
    }
    if (start != m_focus) {
      m_widgets[start]->SelectInit(1);
    }
    focus = m_focus;
    m_focus = start;
    m_widgets[start]->ControlsLeave(x, this, -1);
    m_focus = focus;
    items = m_widgets;
    action = 0;
    scene->m_bindings->FindAction(items[focus]->m_name, &action);
    if (action && action->m_fn) {
      action->m_fn(scene, SceneAction::WHY_FOCUSED, m_widgets[m_focus]);
    }
    if (start != m_focus) {
      m_widgets[m_focus]->SelectInit(0);
    }
    m_widgets[m_focus]->ControlsFocus(x, this, -1, 0);
  }
  if (m_widgets[m_focus]->m_action == Widget::ACTION_STEP) {
    ((WidgetStepper *)m_widgets[m_focus])->Down(scene, m_wrap);
  }
}

void WidgetList::Show(ScenePage *page, int mode, int keepFocused, int initFocus,
                      int focus, int force) {
  int i;

  if ((m_flags & FLAG_SHOWN) && !force) {
    return;
  }
  if (!initFocus && focus != -1) {
    m_focus = focus;
  }
  for (i = 0; i < m_count; i++) {
    Widget *widget;

    if (m_widgets[i]->m_action == Widget::ACTION_TEXT) {
      ((WidgetText *)m_widgets[i])
          ->Select(((WidgetText *)m_widgets[i])->m_saved, page->m_scene, 0);
    }
    widget = m_widgets[i];
    if (widget->m_action == Widget::ACTION_STEP) {
      SceneAction *action = 0;

      page->m_scene->m_bindings->FindAction(((WidgetStepper *)widget)->m_fn,
                                            &action);
      if (action && action->m_fn) {
        action->m_fn(page->m_scene, SceneAction::WHY_STEPPED, widget);
      }
    }
    if (i == m_focus && !keepFocused) {
      if (mode == SHOW_FOCUSED || mode == SHOW_ALL) {
        m_widgets[i]->SelectInit(0);
        m_widgets[i]->ControlsFocus(page, this, 0, 0);
      }
    } else if (mode == SHOW_UNFOCUSED || mode == SHOW_ALL) {
      short focus = m_focus;

      m_focus = i;
      m_widgets[i]->SelectInit(1);
      m_widgets[i]->ControlsLeave(page, this, 0);
      m_focus = focus;
    }
  }
  if (!force) {
    m_flags |= FLAG_SHOWN;
  }
}
