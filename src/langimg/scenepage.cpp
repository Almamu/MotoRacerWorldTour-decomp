#include "langimg/font.h"
#include "langimg/menu.h"
#include "langimg/vrm.h"
#include <stdlib.h>

/* The scene's pages (ScenePage): their steppers, texts, rules, widgets,
 * lists, groups and events, GCC 2.91.66, -G1024, split addresses,
 * -fmove-all-movables -fwritable-strings (the scene's flags): between the
 * widgets' file (widget.cpp) and the scene's (scene.cpp)
 * (docs/source_files.md, docs/matching/issue-21-langimg-chunk20.md). */

void ScenePage::ShowSteppers(Scene *scene) {
  int i;
  int j;

  for (i = 0; i < (((int)(this->Bits() << 2) >> 30) + 1) * 3; i++) {
    for (j = 0; j < m_groups[i].m_count; j++) {
      if (m_groups[i].m_lists) {
        m_groups[i].m_lists[j].WidgetList::ShowSteppers(scene);
      }
    }
  }
}

CobjetText *ScenePage::ObjectText(const char *name) {
  CobjetText *text = 0;

  if (name) {
    Cobjet *object = m_objects->Find(name, -1);

    if (object->m_flags & 0x40) {
      if (object->m_flags & 1) {
        text = ((Cobjet2dVFonts *)object)->m_text;
      } else {
        text = ((CobjetVFonts *)object)->m_text;
      }
    }
  }
  return text;
}

void ScenePage::RuleRotate(PageRule *rule, Cobjet *x) {
  int v;

  if (this) {
    SceneList *names = FindList((char *)rule->m_arg);
    int k = rule->m_value->Eval();

    if (!(names->m_word & 0x3000000)) {
      v = names->m_words[k];
    } else {
      v = atoi(names->m_names[k]);
    }
  } else if (rule->m_arg[0]) {
    v = atoi((char *)rule->m_arg);
  } else {
    v = rule->m_value->Eval();
  }
  v = (v << 12) / 360;
  if (rule->m_sub == 9) {
    x->RotateX(v);
  } else if (rule->m_sub == 10) {
    x->RotateY(v);
  } else {
    x->RotateZ(v);
  }
}

// An entry's picture: by the scene's bits 24-25, the one at 0x10 (flags f &
// 0x41) or at 0x58 (g, its flag 0x40), else unset. The caller takes both from
// the flags before its switch (the original's andi before the first case test;
// tested here as f & 0x40, it's four instructions short).
inline CobjetText *ScenePage::TextOf(Cobjet *object, u32 f, u32 g) {
  CobjetText *text;

  if ((int)(Bits() << 6) >> 30) {
    if (f & 0x41) {
      text = ((Cobjet2dVFonts *)object)->m_text;
    }
  } else if (g) {
    text = ((CobjetVFonts *)object)->m_text;
  }
  return text;
}

// The scene's rules for event a: each whose condition holds sets an entry's
// flags, picture or value, an object's fields, a variable, or starts a sequence
void ScenePage::RunRules(int a) {
  int i;

  if (m_rules) {
    for (i = 0; i < m_ruleCount; i++) {
      PageRule *rule = &m_rules[i];

      if (rule->m_phase != a || (rule->m_cond && !rule->m_cond->Eval())) {
        continue;
      }
      switch (rule->m_kind) {
      case PageRule::KIND_VISIBILITY: {
        Cobjet *object =
            m_objects->Find(rule->m_object, strlen(rule->m_object));

        switch (rule->m_sub) {
        case 0:
          object->m_lods[0] = -1;
          object->m_flags =
              (object->m_flags | Cobjet::FLAG_SHOWN) & ~Cobjet::FLAG_NO_MODEL;
          break;
        case 3:
          object->m_flags &= ~Cobjet::FLAG_SHOWN;
          break;
        case 4:
          object->m_flags |= Cobjet::FLAG_SHOWN;
          break;
        case 5:
          if (m_rules[i].m_value->Eval()) {
            object->m_flags |= Cobjet::FLAG_SHOWN;
          } else {
            object->m_flags &= ~Cobjet::FLAG_SHOWN;
          }
          break;
        case 9:
          ((ScenePage *)0)->RuleRotate(rule, object); // no page: its own value
          break;
        case 10:
          ((ScenePage *)0)->RuleRotate(rule, object); // no page: its own value
          break;
        case 11:
          ((ScenePage *)0)->RuleRotate(rule, object); // no page: its own value
          break;
        }
        break;
      }
      case PageRule::KIND_VISIBILITY_LIST: {
        Cobjet *object =
            m_objects->Find(rule->m_object, strlen(rule->m_object));

        switch (rule->m_sub) {
        case 0:
          FindList((char *)rule->m_arg);
          rule->m_value->Eval();
          object->m_lods[0] = -1;
          object->m_flags =
              (object->m_flags | Cobjet::FLAG_SHOWN) & ~Cobjet::FLAG_NO_MODEL;
          break;
        case 3:
          object->m_flags &= ~Cobjet::FLAG_SHOWN;
          break;
        case 4:
          object->m_flags |= Cobjet::FLAG_SHOWN;
          break;
        case 9:
        case 10:
        case 11:
          RuleRotate(rule, object);
          break;
        }
        break;
      }
      case PageRule::KIND_SEQUENCE:
        if (rule->m_sub == 1) {
          PageEvent *event = FindEventSeq((char *)rule->m_arg);

          if (event) {
            event->m_seq->Start(event->m_cont, event->m_back, -1);
          }
        }
        break;
      case PageRule::KIND_SEQUENCE_LIST:
        if (rule->m_sub == 1) {
          SceneList *names = FindList((char *)rule->m_arg);
          PageEvent *event =
              FindEventSeq(names->m_names[rule->m_value->Eval()]);

          if (event) {
            event->m_seq->Start(event->m_cont, event->m_back, -1);
          }
        }
        break;
      case PageRule::KIND_WIDGET_STATE: {
        Widget *widget = FindWidget(rule->m_object);

        switch (rule->m_sub) {
        case 0:
          break;
        case 2: {
          int *p = m_scene->m_vars.Find((char *)rule->m_arg);

          m_scene->m_vars.SlotOf(p)->m_set = 1;
          *p = widget->Selected();
          break;
        }
        case 3:
          ((WidgetWord *)widget)->m_state = 0;
          break;
        case 4:
          ((WidgetWord *)widget)->m_state = WIDGET_STATE_PRESSABLE;
          break;
        case 6:
          ((WidgetWord *)widget)->m_greyed = 1;
          break;
        case 7:
          ((WidgetWord *)widget)->m_greyed = 0;
          break;
        case 8: {
          u32 w = (*(u32 *)widget & 0xFFCFFFFF) |
                  ((m_rules[i].m_value->Eval() & 3) << 20);

          *(u32 *)widget = w;
          if ((int)(this->Bits() << 6) >> 30) {
            if (widget->m_object->m_flags & 0x41) {
              if ((int)(w << 10) >> 30) {
                ((Cobjet2dVFonts *)widget->m_object)->m_colour = widget->m_grey;
              } else {
                ((Cobjet2dVFonts *)widget->m_object)->m_colour =
                    RGB(0xFF, 0xFF, 0xFF);
              }
            }
          } else if (widget->m_object->m_flags & 0x40) {
            if ((int)(w << 10) >> 30) {
              ((CobjetVFonts *)widget->m_object)->m_colour = widget->m_grey;
            } else {
              ((CobjetVFonts *)widget->m_object)->m_colour =
                  RGB(0xFF, 0xFF, 0xFF);
            }
          }
          break;
        }
        }
        break;
      }
      case PageRule::KIND_SCRIPT:
        rule->m_value->Eval();
        break;
      case PageRule::KIND_MODEL: {
        Cobjet *object =
            m_objects->Find(rule->m_object, strlen(rule->m_object));
        u32 f = object->m_flags;
        u32 g = f & 0x40;

        switch (rule->m_sub) {
        case 0:
          TextOf(object, f, g)->m_model = rule->m_argi;
          break;
        case 3:
          object->m_flags = f & ~2;
          break;
        case 4:
          object->m_flags = f | 2;
          break;
        }
        break;
      }
      case PageRule::KIND_MODEL_LIST: {
        Cobjet *object =
            m_objects->Find(rule->m_object, strlen(rule->m_object));
        u32 f = object->m_flags;
        u32 g = f & 0x40;

        switch (rule->m_sub) {
        case 0: {
          CobjetText *text = TextOf(object, f, g);
          SceneList *names = FindList((char *)rule->m_arg);

          text->m_model = names->m_words[rule->m_value->Eval()];
          break;
        }
        case 3:
          object->m_flags = f & ~2;
          break;
        case 4:
          object->m_flags = f | 2;
          break;
        }
        break;
      }
      case PageRule::KIND_TEXT: {
        Cobjet *object =
            m_objects->Find(rule->m_object, strlen(rule->m_object));
        u32 f = object->m_flags;
        u32 g = f & 0x40;

        switch (rule->m_sub) {
        case 0:
          TextOf(object, f, g)->m_letters = (char *)rule->m_arg;
          break;
        case 3:
          object->m_flags = f & ~2;
          break;
        case 4:
          object->m_flags = f | 2;
          break;
        }
        break;
      }
      case PageRule::KIND_TEXT_LIST: {
        Cobjet *object =
            m_objects->Find(rule->m_object, strlen(rule->m_object));
        u32 f = object->m_flags;
        u32 g = f & 0x40;

        switch (rule->m_sub) {
        case 0: {
          CobjetText *text = TextOf(object, f, g);
          SceneList *names = FindList((char *)rule->m_arg);

          text->m_letters = names->m_names[rule->m_value->Eval()];
          break;
        }
        case 3:
          object->m_flags = f & ~2;
          break;
        case 4:
          object->m_flags = f | 2;
          break;
        }
        break;
      }
      case PageRule::KIND_VALUE: {
        Cobjet *object =
            m_objects->Find(rule->m_object, strlen(rule->m_object));

        if (rule->m_sub == 0) {
          ((CobjetVFonts *)object)->m_colour = rule->m_value->Eval();
        }
        break;
      }
      case PageRule::KIND_VALUE_LIST: {
        Cobjet *object =
            m_objects->Find(rule->m_object, strlen(rule->m_object));

        if (rule->m_sub == 0) {
          SceneList *names = FindList((char *)rule->m_arg);

          ((CobjetVFonts *)object)->m_colour =
              names->m_words[rule->m_value->Eval()];
        }
        break;
      }
      case PageRule::KIND_SPRITE:
        if (rule->m_sub == 0) {
          SetSpriteNamed(rule->m_object, rule->m_argi);
        }
        break;
      case PageRule::KIND_SPRITE_LIST:
        if (rule->m_sub == 0) {
          SceneList *names = FindList((char *)rule->m_arg);

          SetSpriteNamed(rule->m_object, names->m_words[rule->m_value->Eval()]);
        }
        break;
      }
    }
  }
}

// A zero word after the jump tables above, which ends this part's .rodata on
// 8 (nothing reads it)
extern const int gScenePagesRodataPad __attribute__((section(".rodata"))) = 0;

void ScenePage::SetSprite(Cobjet *object, int id) {
  CobjetText *text;
  VrmChunk *b;

  if (object) {
    text = 0;
    if ((int)(this->Bits() << 6) >> 30) {
      if (object->m_flags & 0x41) {
        text = ((Cobjet2dVFonts *)object)->m_text;
      }
    } else if (object->m_flags & 0x40) {
      text = ((CobjetVFonts *)object)->m_text;
    }
    b = Vrm::FindChunk(id);
    if (b && b->m_tag == VRM_TAG_BLKS) {
      text->m_sprite = (int)(gVrmData + b->m_offset);
    }
  }
}

void ScenePage::SetSpriteNamed(const char *name, int id) {
  SetSprite(m_objects->Find(name, strlen(name)), id);
}

Widget *ScenePage::FindWidget(const char *name) {
  int i;
  int j;
  int k;
  Widget *widget = 0;

  for (i = 0; i < (((int)(this->Bits() << 2) >> 30) + 1) * 3; i++) {
    if (widget) {
      break;
    }
    for (j = 0; j < m_groups[i].m_count; j++) {
      if (m_groups[i].m_lists) {
        WidgetList *list = &m_groups[i].m_lists[j];

        for (k = 0; k < list->m_count; k++) {
          if (!stricmp(list->m_widgets[k]->m_name, name)) {
            widget = list->m_widgets[k];
            break;
          }
        }
      }
    }
  }
  return widget;
}

int ScenePage::WidgetTextSelect(const char *name, int select, int save) {
  int found = 0;
  Widget *widget = FindWidget(name);

  if (widget && widget->m_action == Widget::ACTION_TEXT) {
    int selected = 0;

    if (!select) {
      selected = -1;
    }
    ((WidgetText *)widget)->Select(selected, m_scene, this);
    if (save) {
      ((WidgetText *)widget)->m_saved = selected;
    }
    found = 1;
  }
  return found;
}

SceneList *ScenePage::FindList(const char *name) {
  SceneList *names = 0;
  SceneList *l;

  for (l = m_lists; l; l = l->m_next) {
    if (!stricmp(l->m_name, name)) {
      names = l;
      break;
    }
  }
  if (!names) {
    names = m_scene->FindList(name);
  }
  return names;
}

WidgetList *ScenePage::GroupShow(int group, int mode, int keepFocused,
                                 int initFocus, int focus, int force) {
  WidgetList *list = GroupList(group, 0);
  int j;

  for (j = 0; j < m_groups[group].m_count; j++) {
    if (initFocus) {
      m_groups[group].m_lists[j].m_focus =
          m_groups[group].m_lists[j].m_init.Eval();
    }
    if (m_groups[group].m_lists && list == &m_groups[group].m_lists[j]) {
      list->Show(this, mode, keepFocused, initFocus, focus, force);
    }
  }
  return list;
}

void ScenePage::GroupsInit() {
  int i;
  int j;
  int k;

  for (i = 0; i < (((int)(this->Bits() << 2) >> 30) + 1) * 3; i++) {
    m_groups[i].m_value = 0;
    if (m_groups[i].m_lists) {
      for (j = 0; j < m_groups[i].m_count; j++) {
        WidgetList *list = &m_groups[i].m_lists[j];

        if (list) {
          for (k = 0; k < list->m_count; k++) {
            short cur = list->m_focus;

            list->m_focus = k;
            list->m_widgets[k]->ControlsLeave(this, list, 0);
            list->m_focus = cur;
          }
        }
      }
    }
  }
  for (i = 0; i < (((int)(this->Bits() << 2) >> 30) + 1) * 3; i++) {
    if (m_groups[i].m_lists) {
      for (j = 0; j < m_groups[i].m_count; j++) {
        WidgetList *list = &m_groups[i].m_lists[j];
        int one = 1;
        int none = -1;

        if (list && (list->m_flags & WidgetList::FLAG_INIT_FOCUS)) {
          m_groups[i].m_value = j;
          list->m_focus = list->m_init.Eval();
          list->Show(this, WidgetList::SHOW_FOCUSED, 0, one, none, 0);
        }
      }
    }
  }
  for (i = 0; i < (((int)(this->Bits() << 2) >> 30) + 1) * 3; i++) {
    GroupShow(i, WidgetList::SHOW_FOCUSED, 0, 1, -1, 0);
  }
  for (i = 0; i < (((int)(this->Bits() << 2) >> 30) + 1) * 3; i++) {
    if (m_groups[i].m_lists) {
      for (j = 0; j < m_groups[i].m_count; j++) {
        WidgetList *list = &m_groups[i].m_lists[j];

        if (list) {
          list->m_flags &= ~WidgetList::FLAG_SHOWN;
        }
      }
    }
  }
}

WidgetList *ScenePage::GroupList(int group, int player) {
  WidgetList *list = 0;
  int k = (int)(this->Bits() << 2) >> 30;
  int i;
  int j;

  player--;
  if (!k) {
    player = -1;
  }
  if (player >= 0) {
    group += player * 3;
  }
  if (m_groups[group].m_lists) {
    if (m_groups[group].m_value >= 0) {
      for (i = 0; i < (k + 1) * 3; i++) {
        int any;
        int same;

        if (i == group) {
          continue;
        }
        any = 0;
        same = 0;
        if (m_groups[i].m_lists && m_groups[i].m_value >= 0) {
          for (j = 0; j < m_groups[group].m_count; j++) {
            if (m_groups[group].m_lists[j].m_forFocus != -1 &&
                m_groups[group].m_lists[j].m_forValue == m_groups[i].m_value) {
              any = 1;
              if (m_groups[group].m_lists[j].m_forFocus ==
                  m_groups[i]
                      .m_lists[m_groups[group].m_lists[j].m_forValue]
                      .m_focus) {
                same = 1;
                break;
              }
            }
          }
        }
        if (!any) {
          list = &m_groups[group].m_lists[m_groups[group].m_value];
        } else if (same) {
          list = &m_groups[group].m_lists[j];
        }
      }
    }
  }
  return list;
}

PageEvent *ScenePage::FindEvent(int kind, const s8 *name) {
  PageEvent *event = 0;
  int i;

  if (name) {
    if (kind != PageEvent::TYPE_LIST) {
      if (!name[0]) {
        for (i = 0; i < m_eventCount; i++) {
          if (!m_events[i].m_name[0] && m_events[i].m_type == kind &&
              m_events[i].m_cond && m_events[i].m_cond->Eval()) {
            event = &m_events[i];
            break;
          }
        }
      }
      if (!event) {
        for (i = 0; i < m_eventCount; i++) {
          if (!stricmp((char *)m_events[i].m_name, (const char *)name) &&
              m_events[i].m_type == kind) {
            event = &m_events[i];
            break;
          }
        }
      }
    } else {
      event = FindEventSeq((const char *)name);
    }
  }
  return event;
}

PageEvent *ScenePage::FindEventSeq(const char *name) {
  int i;
  PageEvent *event = 0;

  for (i = 0; i < m_eventCount; i++) {
    if (m_events[i].m_seq && !stricmp(m_events[i].m_seq->Get(), name)) {
      event = &m_events[i];
      break;
    }
  }
  return event;
}
