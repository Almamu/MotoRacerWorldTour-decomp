#ifndef LANGIMG_SCRIPT_H
#define LANGIMG_SCRIPT_H

#include "common.h"

// The scripts' expressions (chunk_67's evaluator, Script::Eval): a list of
// values and operations run on a stack, with their variables. The scenes
// (chunks 20-21) run them for their conditions and values. No class is
// known, so the names are plain.

extern "C" {
// A script's value or operation (8 bytes): the value or its address, the
// operation, the value's kind (1 a function, 2 a variable's address, 3 and
// 4 a constant)
struct ScriptOp {
  int m_value;
  u16 m_op;
  u16 m_kind;
  ScriptOp() {
    m_value = 0;
    m_op = 0;
    m_kind = 0;
  }
  ~ScriptOp() {}
};
// A variable's slot (8 bytes): its name, and set once written
struct ScriptSlot {
  char *m_name;
  int m_set;
};
// A function called by a script (0x2C bytes), bound by its name (chunk_23):
// called with its context, the stack's top and how many arguments it takes
struct ScriptFn {
  char m_name[0x20];
  int (*m_fn)(void *ctx, int *sp, int n);
  void *m_ctx;
  int m_argc; // 0x28
};
// The script's variables (their values and slots) and functions
struct ScriptVars {
  int *m_values;
  ScriptSlot *m_slots;
  ScriptFn *m_fns;
  u8 m_0C[8];
  int m_count;   // 0x14: how many variables
  int m_fnCount; // 0x18: how many functions

  // The value of the variable named name, or 0
  int *Find(const char *name);
  // The function named so (the name starting with its), or 0 (scene_module.cpp)
  ScriptFn *FindFn(const char *name);

  // The slot of the variable whose value is at p, or 0
  ScriptSlot *SlotOf(int *p) {
    ScriptSlot *r = 0;

    if (p >= m_values && p < m_values + m_count) {
      r = &m_slots[p - m_values];
    }
    return r;
  }
};
// A script: its operations and variables
struct Script {
  ScriptOp *m_ops;
  int m_error;   // the error
  int m_opCount; // how many operations
  ScriptVars *m_vars;

  // The value its operations leave (m_error set on an error; vecmath.cpp)
  int Eval();
};
}

#endif
