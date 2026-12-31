#include "common.h"
#include "langimg/camera.h"
#include "langimg/display.h"
#include "langimg/frame.h"
#include "langimg/mr3.h"
#include "langimg/screen.h"
#include "langimg/vecmath.h"
#include <inline_c.h>
#include <libetc.h>
#include <libgpu.h>
#include <memory.h>
#include <stdlib.h>

/* The views: chunk_60's tail (from PiecePool::PiecePool), the old chunk_60b and
 * chunk_60c. The first object of a file that chunk_61 and chunk_61b (to its
 * static initializer) end, which need flags of their own
 * (docs/source_files.md); its data, the colours first, starts the file's
 * (docs/matching/issue-61-langimg-chunk60.md). */

// Four colours nothing reads, and the author's name
int gUnreadColours[4] = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};
char *gAuthorName = "C.LOISEL";

// The view's load (WorldView::Draw): the lines a frame may take (the frames it
// takes, 3, by the race's mode: Race::MODE_RACE_2P's own, less a quarter of
// one)
int gWorldViewFrameLines =
    3 * DISPLAY_LINES_PER_FRAME - DISPLAY_LINES_PER_FRAME / 4;
s8 gWorldViewFrames = 3;
s8 gWorldViewFramesRace2P = 3;
PiecePool::PiecePool() { memset(this, 0, sizeof(PiecePool)); }

// Free, then GCC's test of the delete flag
PiecePool::~PiecePool() { PiecePool::Free(); }

/* count items of size bytes (up to WORLD_VIEW_POOL_MAX_ITEMS). */
void PiecePool::Alloc(int count, int size) {
  if (count > WORLD_VIEW_POOL_MAX_ITEMS) {
    count = WORLD_VIEW_POOL_MAX_ITEMS;
  }
  if (count < 0) {
    count = 0;
  }
  m_size = size;
  m_n = count;
  m_items = (u8 *)calloc(count, size);
  m_free = (u8 **)calloc(count, sizeof(u8 *));
  PiecePool::Reset();
}

void PiecePool::Free() {
  PiecePool *pool = this;

  if (pool->m_items) {
    free(pool->m_items);
    pool->m_items = 0;
  }
  if (pool->m_free) {
    free(pool->m_free);
    pool->m_free = 0;
  }
  memset(pool, 0, sizeof(PiecePool));
}

/* Every item free. */
void PiecePool::Reset() {
  u8 *item = m_items;
  int i;

  m_nfree = m_n;
  for (i = 0; i < m_n; i++) {
    m_free[i] = item;
    item += m_size;
  }
}

IdTable::IdTable() { memset(this, 0, sizeof(IdTable)); }

// Free, then GCC's test of the delete flag
IdTable::~IdTable() { IdTable::Free(); }

void IdTable::Alloc(int itemCount, int blockCount, WorldBlock *blocks,
                    SVector *points) {
  m_blocks = blocks;
  m_n = itemCount;
  m_blockCount = blockCount;
  m_points = points;
  m_refs = new IdRef[blockCount];
  m_free = new short[itemCount];
  m_items = new WorldViewBlock[itemCount];
  IdTable::Reset();
}

void IdTable::Free() {
  IdTable *table = this;

  if (table->m_refs) {
    delete[] table->m_refs;
    table->m_refs = 0;
  }
  if (table->m_free) {
    delete[] table->m_free;
    table->m_free = 0;
  }
  if (table->m_items) {
    delete[] table->m_items;
    table->m_items = 0;
  }
  memset(table, 0, sizeof(IdTable));
}

void IdTable::Reset() {
  int i;

  m_last = 0;
  for (i = 0; i < m_n; i++) {
    m_free[i] = i;
  }
  for (i = 0; i < m_blockCount; i++) {
    *(int *)&m_refs[i] = 0;
  }
  m_nfree = m_n;
}

/* A reference to an id: its item, made the first time. The reference's
 * address is summed as an int, the index first (as a pointer sum the
 * array's address came first), and the item's address is summed again
 * for the return, after the stores. */
WorldViewBlock *IdTable::Ref(int block) {
  IdTable *table = this;

  IdRef *ref = (IdRef *)(block * 4 + (int)table->m_refs);
  WorldViewBlock *item;
  int itemIndex;

  if (ref->m_n > 0) {
    ref->m_n++;
    return &table->m_items[table->m_refs[block].m_item];
  }
  if (table->m_nfree) {
    itemIndex = table->m_free[--table->m_nfree];
    ref->m_n = 1;
    table->m_refs[block].m_item = itemIndex;
    item = &table->m_items[itemIndex];
    item->m_points = table->m_points + table->m_blocks[block].m_idx;
    item->m_pos.vx = table->m_blocks[block].m_x << 12;
    item->m_pos.vy = 0;
    item->m_pos.vz = table->m_blocks[block].m_z << 12;
    item->m_next = 0;
    item->m_prev = table->m_last;
    table->m_last->m_next = item;
    table->m_last = item;
    return &table->m_items[itemIndex];
  }
  return 0;
}

/* An id released: its item unlinked and its index free again. */
void IdTable::Release(int block) {
  m_refs[block].m_n--;
  if (!m_refs[block].m_n) {
    WorldViewBlock *item = &m_items[m_refs[block].m_item];

    if (item->m_prev) {
      item->m_prev->m_next = item->m_next;
    }
    if (item->m_next) {
      item->m_next->m_prev = item->m_prev;
    } else {
      m_last = item->m_prev;
    }
    m_free[m_nfree++] = m_refs[block].m_item;
  }
}

NodePool::NodePool() { memset(this, 0, sizeof(NodePool)); }

// Free, then GCC's test of the delete flag
NodePool::~NodePool() { NodePool::Free(); }

void NodePool::Alloc(int count) {
  m_count = count;
  m_items = (WorldViewSector *)calloc(count, sizeof(WorldViewSector));
  m_free = (WorldViewSector **)calloc(count, sizeof(WorldViewSector *));
  NodePool::Reset();
}

void NodePool::Free() {
  NodePool *pool = this;

  if (pool->m_items) {
    free(pool->m_items);
    pool->m_items = 0;
  }
  if (pool->m_free) {
    free(pool->m_free);
    pool->m_free = 0;
  }
  memset(pool, 0, sizeof(NodePool));
}

/* Every item free. */
void NodePool::Reset() {
  WorldViewSector *item = m_items;
  int i;

  m_used = 0;
  m_freeCount = m_count;
  for (i = 0; i < m_count; i++) {
    m_free[i] = item;
    item++;
  }
}

/* The constructor: the members' (the blocks' table, the sectors' pool, the
 * flat and shaded pieces' pools), then the view zeroed. */
WorldView::WorldView() { memset(this, 0, sizeof(WorldView)); }

/* The destructor: freed, then the members' destructors (GCC's, in reverse). */
WorldView::~WorldView() { WorldView::Free(); }

void WorldView::Setup(int blockCount, int sectorCount, int flatCount,
                      int shadedCount, int spareCount, WorldMesh *mesh,
                      WorldBlock *blocks, int index) {
  m_index = index;
  m_mesh = mesh;
  m_blocks.IdTable::Alloc(sectorCount < blockCount ? sectorCount : blockCount,
                          blockCount, blocks, mesh->m_points);
  m_sectors.NodePool::Alloc(sectorCount);
  m_flat.PiecePool::Alloc(flatCount, WORLD_VIEW_FLAT_NODE_SIZE);
  m_shaded.PiecePool::Alloc(shadedCount, WORLD_VIEW_SHADED_NODE_SIZE);
}

void WorldView::Free() {
  m_blocks.IdTable::Free();
  m_sectors.NodePool::Free();
  m_flat.PiecePool::Free();
  m_shaded.PiecePool::Free();
  memset(this, 0, sizeof(WorldView));
}

void WorldView::BeginFrame() {
  m_load = 0;
  m_flatHalf = 0;
  m_shadedHalf = 0;
  m_unused62[0] = 0;
  m_unused62[1] = 0;
  m_unused62[2] = 0;
  m_unused62[3] = 0;
  m_unused62[4] = 0;
  m_frame++;
}

/* A view drawn: the GTE's far colour and depth cueing cleared around its
 * parts (chunk_61's WorldView::DrawSectors last), then its pools' use brought
 * up to date (half of each in use, the most) and its load, the most of their
 * shares and the frame's two times' (WORLD_VIEW_LOAD_ALL: all). The last
 * maximum is taken in the quotient's variable (drawLoad) against a copy of the
 * first (loadCopy = vsyncLoad), and the copy kept with a dead loadCopy = 0 at
 * the end: loadCopy then lives past the end of the CSE block, longer than
 * vsyncLoad, so its register is the one the test and the move use (without it
 * the copy is propagated away, 20 off; the maximum in loadCopy: 4 off, the
 * quotient in $a1). The zeros for the GTE are constant operands: the
 * reload register, set after the argument's copy as the original's (with
 * a register variable set to 0 it came first). */
void WorldView::Draw() {
  int inUse;
  int flatLoad, shadedLoad, sectorLoad;
  int loadCopy, vsyncLoad, poolLoad;
  u16 sectorCount, shadedCount;
  int shadedDivisor, count;

  GTE_CTC2(0, 21); // the far colour (RFC, GFC, BFC)
  GTE_CTC2(0, 22);
  GTE_CTC2(0, 23);
  ReleaseOld();
  BuildPending();
  PlacePoints();
  DrawSectors();
  GTE_CTC2(0, 27); // the depth cueing (DQA, DQB)
  GTE_CTC2(0, 28);
  m_flatHalf = (m_flat.m_n - m_flat.m_nfree) / 2;
  inUse = m_flat.m_n - m_flat.m_nfree;
  m_shadedHalf = (m_shaded.m_n - m_shaded.m_nfree) / 2;
  if (m_flatMost < inUse) {
    m_flatMost = inUse;
  }
  inUse = m_shaded.m_n - m_shaded.m_nfree;
  if (m_shadedMost < inUse) {
    m_shadedMost = inUse;
  }
  inUse = m_sectors.m_count - m_sectors.m_freeCount;
  sectorCount = m_sectors.m_count;
  if (m_sectorsMost < inUse) {
    m_sectorsMost = inUse;
  }
  shadedCount = m_shaded.m_n;
  flatLoad =
      m_flat.m_n ? m_flatHalf * (2 * WORLD_VIEW_LOAD_ALL) / m_flat.m_n : 0;
  shadedDivisor = (short)shadedCount;
  shadedLoad = shadedDivisor
                   ? m_shadedHalf * (2 * WORLD_VIEW_LOAD_ALL) / shadedDivisor
                   : 0;
  count = (short)sectorCount;
  sectorLoad = count ? inUse * WORLD_VIEW_LOAD_ALL / count : 0;
  if (shadedLoad < flatLoad) {
    shadedLoad = flatLoad;
  }
  poolLoad = sectorLoad;
  if (poolLoad < shadedLoad) {
    poolLoad = shadedLoad;
  }
  if (gRace->m_race->m_mode == Race::MODE_RACE_2P) {
    count = gWorldViewFramesRace2P;
  } else {
    count = gWorldViewFrames;
  }
  gWorldViewFrameLines =
      count * DISPLAY_LINES_PER_FRAME - DISPLAY_LINES_PER_FRAME / 4;
  vsyncLoad = gDisplay->m_vsync * WORLD_VIEW_LOAD_ALL / gWorldViewFrameLines;
  if (vsyncLoad < poolLoad) {
    vsyncLoad = poolLoad;
  }
  {
    int drawLoad =
        gDisplay->m_drawTime * WORLD_VIEW_LOAD_ALL / gWorldViewFrameLines;

    loadCopy = vsyncLoad;
    if (drawLoad < loadCopy) {
      drawLoad = loadCopy;
    }
    m_load = drawLoad;
    loadCopy = 0;
  }
}

/* A chain of nodes added, unlinked. */
void PiecePool::NodeListAddChain(WorldPiece *piece) {
  int freeCount = m_nfree;

  do {
    WorldPiece *next;

    m_free[freeCount] = (u8 *)piece;
    next = piece->m_next;
    piece->m_next = 0;
    piece = next;
    freeCount++;
  } while (piece);
  m_nfree = freeCount;
}

/* The entries past their frame released: their nodes given back for this
 * parity, and those not seen in either parity's frame freed. */
void WorldView::ReleaseOld() {
  int frame = m_frame;
  WorldViewSector *entry = m_sectors.m_used;
  int parity = frame & 1;

  if (entry) {
    int stale = frame - WORLD_VIEW_PARITIES;

    do {
      int release = 0;
      int failed = (s8)entry->m_failed;
      WorldViewSector *next;

      if (parity) {
        failed >>= 1;
      }
      next = entry->m_next;
      failed &= 1;
      if (entry->m_frame != frame || failed) {
        if (entry->m_ft3[parity]) {
          m_flat.NodeListAddChain(entry->m_ft3[parity]);
          entry->m_ft3[parity] = 0;
        }
        if (entry->m_ft4[parity]) {
          m_flat.NodeListAddChain(entry->m_ft4[parity]);
          entry->m_ft4[parity] = 0;
        }
        if (entry->m_gt3[parity]) {
          m_shaded.NodeListAddChain(entry->m_gt3[parity]);
          entry->m_gt3[parity] = 0;
        }
        if (entry->m_gt4[parity]) {
          m_shaded.NodeListAddChain(entry->m_gt4[parity]);
          entry->m_gt4[parity] = 0;
        }
        entry->m_done[parity] = 0;
        if (frame - entry->m_frame >= WORLD_VIEW_PARITIES) {
          entry->m_frame = stale;
          release = 1;
        }
      }
      if (release == 1) {
        NodePool *pool;

        *entry->m_owner = 0;
        m_blocks.Release(entry->m_id);
        pool = &m_sectors;
        if (entry->m_next) {
          entry->m_next->m_prev = entry->m_prev;
        }
        if (entry->m_prev) {
          entry->m_prev->m_next = entry->m_next;
        } else {
          m_sectors.m_used = entry->m_next;
        }
        pool->m_free[pool->m_freeCount++] = entry;
      }
      entry = next;
    } while (entry);
  }
}

/* chunk_60's WorldView::AddSector (docs/matching/issue-61-langimg-chunk60.md).
 */

// An item taken from the pool and put at the head of its list, or 0
inline WorldViewSector *NodePool::Take() {
  WorldViewSector *entry;

  if (!m_freeCount) {
    return 0;
  }
  entry = m_free[--m_freeCount];
  entry->m_prev = 0;
  entry->m_next = m_used;
  if (m_used) {
    m_used->m_prev = entry;
  }
  m_used = entry;
  return entry;
}

// A cell's sector's entry taken from the pool (NodePool::Take) and filled from
// the world's sectors, then its frame set. Global CSE's PRE copies the test's
// load of the entry for the last read; the second CSE pass (after loop) takes
// that copy out again.
void WorldView::AddSector(WorldCell *cell, int visList) {
  if (gRace && cell) {
    WorldFaceSet *faceSet = m_mesh->m_faceSet;
    World *world = gRace->m_world;
    WorldSector *sectors = (WorldSector *)world->m_sectors;
    short *indices = world->m_indices;
    int wide = faceSet->m_wide == 1;
    u16 frame = m_frame;
    u8 *faces = faceSet->m_faces;
    WorldSector *sector;
    WorldViewSector *entry;

    if (cell->m_sector == WORLD_SECTOR_NONE) {
      return;
    }
    sector = &sectors[cell->m_sector];
    if (!sector->m_views[m_index]) {
      entry = m_sectors.Take();
      if (!entry) {
        return;
      }
      sector->m_views[m_index] = entry;
      entry->m_failed = 0;
      entry->m_done[0] = 0;
      entry->m_done[1] = 0;
      entry->m_frame = frame - WORLD_VIEW_PARITIES; // not seen
      entry->m_pointCount = sector->m_pointCount;
      entry->m_faceCount = sector->m_faceCount;
      entry->m_ft3[0] = 0;
      entry->m_ft4[0] = 0;
      entry->m_gt3[0] = 0;
      entry->m_gt4[0] = 0;
      entry->m_ft3[1] = 0;
      entry->m_ft4[1] = 0;
      entry->m_gt3[1] = 0;
      entry->m_gt4[1] = 0;
      entry->m_indices = &indices[sector->m_firstIndex];
      if (wide) {
        entry->m_faces = faces + sector->m_firstFace * WORLD_WIDE_FACE_SIZE;
      } else {
        entry->m_faces = faces + sector->m_firstFace * WORLD_FACE_SIZE;
      }
      entry->m_block = m_blocks.Ref(sector->m_block);
      entry->m_id = sector->m_block;
      entry->m_owner = &sector->m_views[m_index];
    }
    sector->m_views[m_index]->m_frame = frame;
  }
}

/* chunk_60 from WorldView::MakePackets on, cut after WorldView::AddSector
 * (chunk_60b) (docs/matching/issue-61-langimg-chunk60.md). */

inline WorldPiece *PiecePool::Take() {
  if (m_nfree == 0) {
    return 0;
  }
  return (WorldPiece *)m_free[--m_nfree];
}

/* An entry's count faces made into packets, one list of each kind (flat or
 * shaded, three or four points), each node from its kind's pool; the lists
 * kept for this frame's parity, with whether a pool ran out.
 * The lists' heads and tails are eight scalars, initialized where they're
 * declared (spilled: the original's reloads through $t9 are theirs, not an
 * array's); each case's values are declared in its own block, the packet's
 * address taken before the pool's test, the fail flag set in each case
 * before the jump out, and the mask computed right after the first colour
 * (or the colours' pointer), as the original orders it. In every case the
 * code is or-ed into the first colour as a statement of its own (colour0 |=
 * code << GPU_CODE_SHIFT), in the shaded ones right after colours[0]'s read
 * (Group 5ad). The tags' lengths are the packets' words, as libgpu's
 * setPolyFT3 and the others set them. */
void WorldView::MakePackets(WorldViewSector *entry, WorldFace *face,
                            int count) {
  WorldPiece *ft3Head = 0, *ft4Head = 0, *gt3Head = 0, *gt4Head = 0;
  WorldPiece *ft3Tail = 0, *ft4Tail = 0, *gt3Tail = 0, *gt4Tail = 0;
  int wide;
  int faceSize;
  int failed = 0;
  int parity;

  wide = m_mesh->m_faceSet->m_wide == 1;
  faceSize = WORLD_FACE_SIZE;
  if (wide) {
    faceSize = WORLD_WIDE_FACE_SIZE;
  }
  do {
    u32 faceFlags = face->m_flags;
    u32 quad = faceFlags & WorldFace::FLAG_QUAD;
    int kind = quad == WorldFace::FLAG_QUAD;
    WorldFaceTex *tex;

    if (faceFlags & WorldFace::FLAG_SHADED) {
      kind |= WorldPiece::KIND_SHADED;
    }
    tex = (WorldFaceTex *)(m_mesh->m_faceSet->m_textures + face->m_texture);
    switch (kind) {
    case WorldPiece::KIND_FT3: {
      WorldPiece *piece;
      u32 *packet;
      int code;
      int pieceFlags;
      u32 points;
      u32 colour0;
      u32 uv0, uv1;
      u16 uv2;

      piece = m_flat.Take();
      packet = piece->m_packet;
      if (!piece) {
        failed = 1;
        goto done;
      }
      code = (faceFlags & WorldFace::FLAG_SEMI_TRANS)
                 ? GPU_POLY_FT3 | GPU_SEMI_TRANS
                 : GPU_POLY_FT3;
      points = face->m_points;
      if (wide) {
        colour0 = face->m_colour;
      } else {
        colour0 = tex->m_colors[0];
      }
      colour0 |= code << GPU_CODE_SHIFT;
      // the face's depth bias (its low two bits), signed, from bit 21
      pieceFlags = (int)((faceFlags << 30) & 0xC0000000) >> 9;
      uv0 = tex->m_uv0;
      uv1 = tex->m_uv1;
      uv2 = tex->m_uv23s[0];
      packet[1] = colour0;
      ((u8 *)packet)[3] = 7;
      packet[3] = uv0;
      packet[5] = uv1;
      ((u16 *)packet)[14] = uv2;
      if (faceFlags & WorldFace::FLAG_TWO_SIDED) {
        pieceFlags |= WORLD_PIECE_FLAG_TWO_SIDED;
      }
      if (faceFlags & 0x80) { // its meaning isn't known
        pieceFlags |= 0x20;
      }
      piece->m_flags = pieceFlags;
      piece->m_depth = points;
      piece->m_tex = tex;
      if (!ft3Head) {
        ft3Head = piece;
      } else {
        ft3Tail->m_next = piece;
      }
      ft3Tail = piece;
      break;
    }
    case WorldPiece::KIND_FT4: {
      WorldPiece *piece;
      u32 *packet;
      int code;
      int pieceFlags;
      u32 points;
      u32 colour0;
      u32 uv0, uv1;
      u16 uv2, uv3;

      piece = m_flat.Take();
      packet = piece->m_packet;
      if (!piece) {
        failed = 1;
        goto done;
      }
      code = (faceFlags & WorldFace::FLAG_SEMI_TRANS)
                 ? GPU_POLY_FT4 | GPU_SEMI_TRANS
                 : GPU_POLY_FT4;
      points = face->m_points;
      if (wide) {
        colour0 = face->m_colour;
      } else {
        colour0 = tex->m_colors[0];
      }
      colour0 |= code << GPU_CODE_SHIFT;
      // the face's depth bias (its low two bits), signed, from bit 21
      pieceFlags = (int)((faceFlags << 30) & 0xC0000000) >> 9;
      uv0 = tex->m_uv0;
      uv1 = tex->m_uv1;
      uv2 = tex->m_uv23s[0];
      uv3 = tex->m_uv23s[1];
      packet[1] = colour0;
      ((u8 *)packet)[3] = 9;
      packet[3] = uv0;
      packet[5] = uv1;
      ((u16 *)packet)[18] = uv2;
      ((u16 *)packet)[14] = uv3;
      if (faceFlags & WorldFace::FLAG_TWO_SIDED) {
        pieceFlags |= WORLD_PIECE_FLAG_TWO_SIDED;
      }
      if (faceFlags & 0x80) { // its meaning isn't known
        pieceFlags |= 0x20;
      }
      piece->m_flags = pieceFlags;
      piece->m_depth = points;
      piece->m_tex = tex;
      if (!ft4Head) {
        ft4Head = piece;
      } else {
        ft4Tail->m_next = piece;
      }
      ft4Tail = piece;
      break;
    }
    case WorldPiece::KIND_GT3: {
      WorldPiece *piece;
      u32 *packet;
      int code;
      int pieceFlags;
      u32 points;
      u32 *colours;
      u32 colour0, colour1, colour2;
      u32 uv0, uv1;
      u16 uv2;

      piece = m_shaded.Take();
      packet = piece->m_packet;
      if (!piece) {
        failed = 1;
        goto done;
      }
      code = (faceFlags & WorldFace::FLAG_SEMI_TRANS)
                 ? GPU_POLY_GT3 | GPU_SEMI_TRANS
                 : GPU_POLY_GT3;
      points = face->m_points;
      colours = tex->m_colors;
      if (wide) {
        colours = face->m_colours;
      }
      // the face's depth bias (its low two bits), signed, from bit 21
      pieceFlags = (int)((faceFlags << 30) & 0xC0000000) >> 9;
      colour0 = colours[0];
      colour0 |= code << GPU_CODE_SHIFT;
      colour1 = colours[1];
      colour2 = colours[2];
      uv0 = tex->m_uv0;
      uv1 = tex->m_uv1;
      uv2 = tex->m_uv23s[0];
      ((u8 *)packet)[3] = 9;
      packet[3] = uv0;
      packet[6] = uv1;
      ((u16 *)packet)[18] = uv2;
      packet[1] = colour0;
      packet[4] = colour1;
      packet[7] = colour2;
      if (faceFlags & WorldFace::FLAG_TWO_SIDED) {
        pieceFlags |= WORLD_PIECE_FLAG_TWO_SIDED;
      }
      if (faceFlags & 0x80) { // its meaning isn't known
        pieceFlags |= 0x20;
      }
      piece->m_flags = pieceFlags;
      piece->m_depth = points;
      piece->m_tex = tex;
      if (!gt3Head) {
        gt3Head = piece;
      } else {
        gt3Tail->m_next = piece;
      }
      gt3Tail = piece;
      break;
    }
    case WorldPiece::KIND_GT4: {
      WorldPiece *piece;
      u32 *packet;
      int code;
      int pieceFlags;
      u32 points;
      u32 *colours;
      u32 colour0, colour1, colour2, colour3;
      u32 uv0, uv1;
      u16 uv2, uv3;

      piece = m_shaded.Take();
      packet = piece->m_packet;
      if (!piece) {
        failed = 1;
        goto done;
      }
      code = (faceFlags & WorldFace::FLAG_SEMI_TRANS)
                 ? GPU_POLY_GT4 | GPU_SEMI_TRANS
                 : GPU_POLY_GT4;
      points = face->m_points;
      colours = tex->m_colors;
      if (wide) {
        colours = face->m_colours;
      }
      colour0 = colours[0];
      colour0 |= code << GPU_CODE_SHIFT;
      // the face's depth bias (its low two bits), signed, from bit 21
      pieceFlags = (int)((faceFlags << 30) & 0xC0000000) >> 9;
      colour1 = colours[1];
      colour2 = colours[2];
      colour3 = colours[3];
      uv0 = tex->m_uv0;
      uv1 = tex->m_uv1;
      uv2 = tex->m_uv23s[0];
      uv3 = tex->m_uv23s[1];
      ((u8 *)packet)[3] = 12;
      packet[3] = uv0;
      packet[6] = uv1;
      ((u16 *)packet)[24] = uv2;
      ((u16 *)packet)[18] = uv3;
      packet[1] = colour0;
      packet[4] = colour1;
      packet[10] = colour2;
      packet[7] = colour3;
      if (faceFlags & WorldFace::FLAG_TWO_SIDED) {
        pieceFlags |= WORLD_PIECE_FLAG_TWO_SIDED;
      }
      if (faceFlags & 0x80) { // its meaning isn't known
        pieceFlags |= 0x20;
      }
      piece->m_flags = pieceFlags;
      piece->m_depth = points;
      piece->m_tex = tex;
      if (!gt4Head) {
        gt4Head = piece;
      } else {
        gt4Tail->m_next = piece;
      }
      gt4Tail = piece;
      break;
    }
    }
    face = (WorldFace *)((u8 *)face + faceSize);
  } while (--count);
done:
  parity = m_frame & 1;
  entry->m_failed = (entry->m_failed & ~(1 << parity)) | (failed << parity);
  entry->m_ft3[parity] = ft3Head;
  entry->m_ft4[parity] = ft4Head;
  entry->m_gt3[parity] = gt3Head;
  entry->m_gt4[parity] = gt4Head;
  if (ft3Head) {
    ft3Tail->m_next = 0;
  }
  if (ft4Head) {
    ft4Tail->m_next = 0;
  }
  if (gt3Head) {
    gt3Tail->m_next = 0;
  }
  if (gt4Head) {
    gt4Tail->m_next = 0;
  }
}

/* The entries of this frame not done yet for its parity, done. */
void WorldView::BuildPending() {
  int parity = m_frame & 1;
  WorldViewSector *entry = m_sectors.m_used;

  while (entry) {
    if (entry->m_frame == m_frame && !entry->m_done[parity]) {
      MakePackets(entry, (WorldFace *)entry->m_faces, entry->m_faceCount);
      entry->m_done[parity] = 1;
    }
    entry = entry->m_next;
  }
}

// The vector rotated by the GTE's rotation into out, in two halves of 15 bits
// (the high one unscaled and shifted back by 3) for the precision
inline void Vector3::RotateGteSplit(Vector3 *out) {
  int x = vx;
  int y = vy;
  int z = vz;
  int xh, yh, zh;

  SPLIT_HALVES(x, xh);
  SPLIT_HALVES(y, yh);
  SPLIT_HALVES(z, zh);
  GTE_MTC2(xh, 9);
  GTE_MTC2(yh, 10);
  GTE_MTC2(zh, 11);
  GTE_MVMVA(0, 0, 3, 3, 0);
  GTE_MTC2((x & 0xFFFF) | (y << 16), 0);
  GTE_MTC2(z, 1);
  GTE_MFC2(xh, 25);
  GTE_MFC2(yh, 26);
  GTE_MFC2(zh, 27);
  GTE_MVMVA_B(1, 0, 0, 3, 0);
  xh <<= 3;
  yh <<= 3;
  zh <<= 3;
  GTE_MFC2(x, 25);
  GTE_MFC2(y, 26);
  GTE_MFC2(z, 27);
  x += xh;
  y += yh;
  z += zh;
  out->vx = x;
  out->vy = y;
  out->vz = z;
}

/* Each point of the group placed in the camera's view: its offset from the
 * camera, in 1/32, rotated by the GTE's rotation. */
void WorldView::PlacePoints() {
  WorldViewBlock *block;
  Vector3 offset;

  for (block = m_blocks.m_last; block != 0; block = block->m_prev) {
    Vector3 fromCamera = block->m_pos - gCamera->m_pos;
    offset.Set(fromCamera);
    offset >>= 5;
    offset.RotateGteSplit(&block->m_view);
  }
}

/* A strip's points projected into the scratchpad: for each index, the point's
 * screen position and depth, 8 bytes apart from the scratchpad's start. The
 * loop is entered at its projection (the goto): each pass stores the last
 * point's results and loads the next one while the GTE works, as the original
 * does. */
void WorldView::Project(SVector *points, short *indices, int count) {
  int *out;
  SVector *point;
  int i, vxy, vz;

  count -= 2;
  i = *indices++;
  point = &points[i];
  GTE_LWC2(0, 0, point);
  GTE_LWC2(1, 4, point);
  i = *indices++;
  out = (int *)getScratchAddr(0) - 2; // the loop steps on before each store
  goto start;
  do {
    GTE_SWC2(14, 0, out);
    GTE_SWC2(19, 0, out + 1);
    GTE_MTC2(vxy, 0);
    GTE_MTC2(vz, 1);
  start:
    point = &points[i];
    gte_rtps_b();
    i = *indices++;
    count--;
    vxy = *(int *)&point->vx; // vx and vy as one word, the GTE's VXY0
    vz = (u16)point->vz;
    out += 2;
  } while (count != -1);
  GTE_MTC2(vxy, 0);
  GTE_MTC2(vz, 1);
  GTE_SWC2(14, 0, out);
  GTE_SWC2(19, 0, out + 1);
  out += 2;
  gte_rtps_b();
  GTE_SWC2(14, 0, out);
  GTE_SWC2(19, 0, out + 1);
}
