#include "langimg/menupages.h"
#include "langimg/ui.h"

/* The world pages: the card screen's pointer, the world's sprites and the
 * pages' openings by game mode. WorldPage::s_instance and the pages' names
 * are defined with the original object's data, at database.cpp's end
 * (docs/source_files.md). */

extern char gWorldSelWorldName[], gWorldSelWorld2Name[];
extern char gWorldPagePrefix[], gWorldBlk2Item[], gWorldT0Item[],
    gWorldTabInt03Name[], gWorldMotoItem[];

/* The pointer on the card screen: the line from the selected slot's object
 * to the cursor's, and the cursor's colour by whether the slot is used. */
// The link not in a do { } while (0): in one, the link word and
// the shifted pointer took $a0 and $v1 where the original has $a1 and $a0.
void WorldPage::EndDraw(Scene *scene) {
  ScenePage *page;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  if (!strnicmp(page->m_name, gWorldPagePrefix, 5)) {
    WorldPage *world = (WorldPage *)page->m_data;
    Cobjet *from = page->m_objects->Find(gWorldBlk2Item, 6);
    Cobjet *target = page->m_objects->Find(gWorldT0Item, 4);
    SceneList *list = page->FindList(gWorldTabInt03Name);
    Cobjet *bike = page->m_objects->Find(gWorldMotoItem, 6);
    WidgetList *k = page->GroupList(1, 0);
    Cobjet *marker;
    DVECTOR ends[2];
    u_long *p;

    if (world) {
      world->m_next = k->m_focus;
    }
    marker = k->m_widgets[k->m_focus]->m_object;
    ((CobjetVFonts *)target)->m_text->m_model =
        ((CobjetVFonts *)marker)->m_text->m_model;
    if (((int *)list->m_data)[k->m_focus]) {
      page->SetSprite(bike, 0x442FD9B);
    } else {
      page->SetSprite(bike, 0x2F6FAE58);
    }
    {
      DVECTOR *start = &ends[0];
      DVECTOR *end;

      Cobjet::ScreenPosition(&gCamera->m_view, from, (long *)start);
      end = &ends[1];
      Cobjet::ScreenPosition(&gCamera->m_view, marker, (long *)end);
      p = (u_long *)gPacketNext;
      p[0] = 6 << GPU_TAG_LEN_SHIFT;
      p[6] = GPU_POLYLINE_END;
      p[1] = (GPU_LINE_F4 << GPU_CODE_SHIFT | RGB(255, 255, 255));
      p[2] = ((ends[1].vx - 2) & 0xFFFF) | ((end->vy - 1) << 16);
      p[3] = ((end->vy - 1) << 16) | 0x118;
      p[4] = (start->vy << 16) | 0x118;
      p[5] = ((ends[0].vx + 12) & 0xFFFF) | (start->vy << 16);
    }
    ADD_PRIM(gOt + 1, gPacketNext);
    gPacketNext += 0x1C;
  }
}

/* The sprite's frame drawn, if it changed. */
void WorldPage::Disp(Scene *scene) {
  ScenePage *page;
  WorldPage *world;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  world = (WorldPage *)page->m_data;
  if (world) {
    int i = world->m_next;

    if (i != world->m_shown) {
      world->m_work.DecodePicture(world->m_pics[i], 0, world->m_x, world->m_y,
                                  world->m_masks[i]);
      world->m_shown = i;
    }
  }
}

/* The sprite's frame drawn from its second half, if it changed. */
void WorldPage::SrDisp(Scene *scene) {
  ScenePage *page;
  WorldPage *world;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  world = (WorldPage *)page->m_data;
  if (world) {
    int i = world->m_next;

    if (i != world->m_shown) {
      world->m_work.DecodePicture(world->m_pics2[i], 0, world->m_x, world->m_y,
                                  world->m_masks2[i]);
      world->m_shown = i;
    }
  }
}

void WorldPage::Open(Scene *scene, int) {
  ScenePage *page = scene->m_page;
  GameSettings *settings = (GameSettings *)scene->m_shared;
  WorldPage *world = (WorldPage *)page->m_data;
  SceneList *list;
  PageEvent *y;
  int k;

  page->FindList(gWorldSelWorldName);
  world->m_shown = -1;
  if (!settings->m_twoPlayers) {
    k = settings->m_pageButton[6]; // nBPTrack1
    list = page->FindList(gWorldSelWorldName);
  } else {
    k = settings->m_pageButton[7]; // nBPTrack2
    list = page->FindList(gWorldSelWorld2Name);
  }
  if (k) {
    y = page->FindEventSeq(((char (*)[32])list->m_data)[k - 1]);
    y->m_seq->Start(1, 0, -1);
  } else {
    y = page->FindEventSeq((char *)list->m_data);
    y->m_seq->Start(1, 1, -1);
  }
}

void WorldPage::DragsterOpen(Scene *scene, int) {
  WorldPage *world = (WorldPage *)scene->m_page->m_data;

  DrawSync(0);
  world->m_work.DecodePicture(world->m_pics2[17], 1, world->m_x, world->m_y,
                              world->m_masks2[17]);
  world->m_work.DecodePicture(world->m_pics2[16], 1, world->m_x2, world->m_y2,
                              world->m_masks2[16]);
}

void WorldPage::TrialOpen(Scene *scene, int) {
  WorldPage *world = (WorldPage *)scene->m_page->m_data;

  DrawSync(0);
  world->m_work.DecodePicture(world->m_pics2[12], 1, world->m_x, world->m_y,
                              world->m_masks2[12]);
  world->m_work.DecodePicture(world->m_pics2[11], 1, world->m_x2, world->m_y2,
                              world->m_masks2[11]);
}

void WorldPage::TrafficOpen(Scene *scene, int) {
  WorldPage *world = (WorldPage *)scene->m_page->m_data;

  DrawSync(0);
  world->m_work.DecodePicture(world->m_pics2[15], 1, world->m_x, world->m_y,
                              world->m_masks2[15]);
  world->m_work.DecodePicture(world->m_pics2[14], 1, world->m_x2, world->m_y2,
                              world->m_masks2[14]);
}
