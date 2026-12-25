#include "common.h"
#include "langimg/cobjet.h"
#include "langimg/strutil.h"

CName::CName() {
    m_str = 0;
}

CName::~CName() {
    if (m_str) {
        delete m_str;
        m_str = 0;
    }
}

void CName::Set(const char *str) {
    if (str) {
        if (m_str) {
            delete m_str;
            m_str = 0;
        }
        int len = strlen(str) + 1;
        m_str = new char[len];
        strncpy(m_str, str, len);
        m_str[len - 1] = 0;
    }
}

char *CName::Get() {
    return m_str;
}

int CName::Equals(const char *str, int n, int x) {
    return strnicmp(str, m_str, n) == 0;
}

CNamed::CNamed() {
    m_flags = 0;
}

Cobjet::Cobjet() {
    Init();
}

Cobjet::~Cobjet() {
    if (m_lods) {
        delete[] m_lods;
        m_lods = 0;
    }
    if (m_links) {
        delete m_links;
        m_links = 0;
    }
}

static inline void ClearVector(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

static inline void Identity(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->t[0] = 0;
    m->m[0][1] = m->m[0][2] = 0;
    m->m[1][1] = 0x1000;
    m->t[1] = 0;
    m->m[1][0] = m->m[1][2] = 0;
    m->m[2][2] = 0x1000;
    m->t[2] = 0;
    m->m[2][0] = m->m[2][1] = 0;
}

static inline void ClearParts(Cobjet *o) {
    o->m_lods = 0;
    o->m_lodCount = 0;
}

/* The object reset: position, its own identity matrix (row by row: the
 * diagonal, the translation, then the other two, the later first), its
 * parts and links cleared, colour 0x808080. */
void Cobjet::Init() {
    ClearVector(&m_pos);
    m_matp = 0;
    Identity(&m_mat);
    // the original stores m_38 and m_3C twice; as plain stores flow's dead
    // store elimination drops this first pair (nothing reads them between)
    *(short *volatile *)&m_lods = 0;
    *(volatile s8 *)&m_lodCount = 0;
    m_lod = -1;
    m_sound = -1;
    m_startSound = -1;
    m_links = 0;
    m_45 = 0;
    m_drawn = 0;
    m_top = 0;
    ClearParts(this);
    m_palette = 0;
    m_color = 0x808080;
    m_tree = 0;
}
