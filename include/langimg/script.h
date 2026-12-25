#ifndef LANGIMG_SCRIPT_H
#define LANGIMG_SCRIPT_H

#include "common.h"

// The scripts' expressions (chunk_67's evaluator, ScriptEval): a list of
// values and operations run on a stack, with their variables. The scenes
// (chunks 20-21) run them for their conditions and values. No class is
// known, so the names are plain.

extern "C" {
// A script's value or operation (8 bytes): the value or its address, the
// operation, the value's kind (1 a function, 2 a variable's address, 3 and
// 4 a constant)
struct ScriptOp {
    int m_00;
    u16 m_04;
    u16 m_06;
    ScriptOp() {
        m_00 = 0;
        m_04 = 0;
        m_06 = 0;
    }
    ~ScriptOp() {
    }
};
// A variable's slot (8 bytes): set once written
struct ScriptSlot {
    int m_00;
    int m_04;
};
// The script's variables: their values and slots
struct ScriptVars {
    int *m_00;
    ScriptSlot *m_04;
    u8 m_08[0xC];
    int m_14; // how many
};
// A function called by a script
struct ScriptFn {
    u8 m_00[0x20];
    int (*m_20)(int a, int *args, int n);
    int m_24;
    int m_28; // its arguments
};
// A script: its operations and variables
struct Script {
    ScriptOp *m_00;
    int m_04; // the error
    int m_08; // how many operations
    ScriptVars *m_0C;
};

// The value s's operations leave (s->m_04 set on an error)
int ScriptEval(Script *s);
}

#endif
