#include "langimg/motobase.h"
#include "langimg/mr3.h"

/* The static models (Mr3Static: a buffer and a mesh) and the models' table's
 * Z scales (ModelTable), between the work buffer's and the screens' list's
 * code in the original object. The table, gModels, is its data. */

Mr3Static::Mr3Static() {
  m_flags.m_unused0 = 1;
  m_buffer = 0;
  m_mesh = 0;
  m_unused08 = 0;
  m_flags.m_unused12 = 0;
  m_flags.m_unused14 = 0;
}

Mr3Static::~Mr3Static() {
  if (m_buffer) {
    operator delete(m_buffer);
    m_buffer = 0;
  }
  if (m_mesh) {
    delete m_mesh;
    m_mesh = 0;
  }
}

/* Each model's Z averages' scale factors, for its triangles (0x8000000 / 3k)
 * and quads (0x8000000 / 4k), k its m_scale (in 256ths) times the distance:
 * far, or farCells for a mesh drawn by cells. */
// Each arm divides on its own: GCC's cross-jumping makes one tail of the two,
// whose references (counted in both arms) give the constant, the index and the
// quotient the original's registers.
void ModelTable::SetZScales(int far, int farCells) {
  int i;

  if (m_items && m_count > 0) {
    i = 0;
    do {
      Model *model = m_items[i];

      if (model && model->m_mesh) {
        int scale = model->m_scale >> 8;
        int depth;

        if (model->m_mesh->m_flags & ModelMesh::FLAG_CELLS) {
          depth = scale * farCells;
          model->m_zsf3 = 0x8000000 / (depth * 3);
          m_items[i]->m_zsf4 = 0x8000000 / (depth * 4);
        } else {
          depth = scale * far;
          model->m_zsf3 = 0x8000000 / (depth * 3);
          m_items[i]->m_zsf4 = 0x8000000 / (depth * 4);
        }
      }
    } while (++i < m_count);
  }
}

/* The models' table (cobjet.h), after the file's data (0x800C8C68) */
ModelTable *gModels = 0;
