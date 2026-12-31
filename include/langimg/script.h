#ifndef LANGIMG_SCRIPT_H
#define LANGIMG_SCRIPT_H

#include "common.h"
#include "langimg/strutil.h"

// The scripts' expressions (chunk_67's evaluator, Script::Eval): a list of
// values and operations run on a stack, with their variables. The scenes
// (chunks 20-21) run them for their conditions and values. No class is
// known, so the names are plain.

struct ScriptFn;

// A script's value or operation (8 bytes): the value or its address, the
// operation and the value's kind
struct ScriptOp {
  // The operations, run on the value stack (binary ones pop two and push one)
  enum {
    OP_PUSH,       // push the value (m_kind says how to read it)
    OP_CALL,       // call the function (m_fn) on the top values
    OP_NEGATE,     // -a
    OP_NOT,        // !a
    OP_MUL,        // a * b
    OP_DIV,        // a / b, 0 when b is 0
    OP_MOD,        // a % b
    OP_SUB,        // a - b
    OP_ADD,        // a + b
    OP_LESS,       // a < b
    OP_GREATER,    // a > b
    OP_LESS_EQ,    // a <= b
    OP_GREATER_EQ, // a >= b
    OP_NOT_EQUAL,  // a != b
    OP_EQUAL,      // a == b
    OP_AND,        // a && b
    OP_OR,         // a || b
    OP_DEREF,      // *a
    OP_ASSIGN      // store the top value in the first operand and end
  };
  // What a pushed value is
  enum {
    KIND_FUNCTION = 1, // m_fn is the function
    KIND_VARIABLE,     // m_address is a variable's, pushed by value
    KIND_POINTER,      // m_address is an address, pushed as it is
    KIND_CONSTANT      // m_value is the value
  };

  union {
    int m_value;    // the value
    int *m_address; // or the address
    ScriptFn *m_fn; // or the function
  };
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
  u8 m_pad0C[8]; // nothing reads them
  int m_count;   // 0x14: how many variables
  int m_fnCount; // 0x18: how many functions

  // The value of the variable named name, or 0
  int *Find(const char *name) {
    int *r = 0;
    int i;

    for (i = 0; i < m_count; i++) {
      if (m_slots[i].m_name && !stricmp(name, m_slots[i].m_name)) {
        r = &m_values[i];
        break;
      }
    }
    return r;
  }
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
// Script::Eval's stack of values (not checked)
#define SCRIPT_STACK_SIZE 256

// A script: its operations and variables
struct Script {
  // Why Eval stopped (m_error)
  enum {
    ERROR_NONE,
    ERROR_BAD_ASSIGN = 3, // OP_ASSIGN's target can't be written
    ERROR_UNSET = 4       // an operand is a variable not yet written
  };

  ScriptOp *m_ops;
  int m_error;   // the error
  int m_opCount; // how many operations
  ScriptVars *m_vars;

  // The value its operations leave (m_error set on an error; script.cpp)
  int Eval();
};

#endif
