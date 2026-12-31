#include "langimg/script.h"
#include "langimg/loading.h"

/* The script's evaluator (Script::Eval): its values, variables and
 * operators on a stack, and the game's empty init hook (Game::InitHook);
 * GCC 2.91.66, -G1024, split addresses, -fmove-all-movables
 * -fwritable-strings (the math's flags): the first of the old chunk_67's
 * files, then the matrices' (matrix.cpp) (docs/source_files.md,
 * docs/matching/issue-68-langimg-chunk67.md). */

int Script::Eval() {
  int vals[256];
  int n = 0;
  ScriptOp ents[256];
  int i;
  int v;
  u16 t;
  int k;

  for (i = 0; i < m_opCount; i++) {
    if (m_ops[i].m_op != ScriptOp::OP_PUSH &&
        m_ops[i].m_op != ScriptOp::OP_ASSIGN) {
      if (ents[n - 1].m_kind == ScriptOp::KIND_VARIABLE) {
        ScriptSlot *sl = m_vars->SlotOf(ents[n - 1].m_address);

        if (sl && !sl->m_set) {
          goto unset;
        }
      }
      if (m_ops[i].m_op != ScriptOp::OP_NEGATE &&
          m_ops[i].m_op != ScriptOp::OP_NOT &&
          ents[n - 2].m_kind == ScriptOp::KIND_VARIABLE) {
        ScriptSlot *sl = m_vars->SlotOf(ents[n - 2].m_address);

        if (sl && !sl->m_set) {
          goto unset;
        }
      }
    }
    switch (m_ops[i].m_op) {
    case ScriptOp::OP_PUSH:
      switch (m_ops[i].m_kind) {
      case ScriptOp::KIND_VARIABLE:
        v = *m_ops[i].m_address;
        break;
      case ScriptOp::KIND_POINTER:
      case ScriptOp::KIND_CONSTANT:
        v = m_ops[i].m_value;
        break;
      }
      vals[n] = v;
      ents[n] = m_ops[i];
      n++;
      break;
    case ScriptOp::OP_DEREF:
      vals[n - 1] = *(int *)vals[n - 1];
      break;
    case ScriptOp::OP_CALL:
      if (m_ops[i].m_kind == ScriptOp::KIND_FUNCTION) {
        ScriptFn *f = m_ops[i].m_fn;
        // &vals[n] as an integer sum: the original adds the offset to the
        // array's address in this order (&vals[n] differs; workaround)
        int r = f->m_fn(f->m_ctx, (int *)((n << 2) + (int)vals), f->m_argc);
        int k;

        vals[n - m_ops[i].m_fn->m_argc] = r;
        k = n + 1;
        n = k - m_ops[i].m_fn->m_argc;
      }
      break;
    case ScriptOp::OP_ASSIGN:
      k = ents[0].m_kind;
      if (k == ScriptOp::KIND_POINTER) {
        ents[0].m_value = vals[n - 2];
      }
      t = k;
      if (t == ScriptOp::KIND_VARIABLE) {
        goto set;
      }
      if (t == ScriptOp::KIND_POINTER) {
      set:
        int x = vals[n - 1];
        ScriptSlot *sl;

        ents[0].m_op = ScriptOp::OP_PUSH;
        switch (ents[0].m_kind) {
        case ScriptOp::KIND_VARIABLE:
        case ScriptOp::KIND_POINTER:
          *ents[0].m_address = x;
          break;
        case ScriptOp::KIND_CONSTANT:
          ents[0].m_value = x;
          break;
        }
        sl = m_vars->SlotOf(ents[0].m_address);
        if (sl) {
          sl->m_set = 1;
        }
        return *ents[0].m_address;
      }
      m_error = ERROR_BAD_ASSIGN;
      return 0;
    case ScriptOp::OP_ADD:
      vals[n - 2] = vals[n - 2] + vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_SUB:
      vals[n - 2] = vals[n - 2] - vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_MUL:
      vals[n - 2] = vals[n - 2] * vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_DIV:
      if (!vals[n - 1]) {
        vals[n - 2] = 0;
      } else {
        vals[n - 2] = vals[n - 2] / vals[n - 1];
      }
      n--;
      break;
    case ScriptOp::OP_MOD:
      vals[n - 2] = vals[n - 2] % vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_EQUAL:
      vals[n - 2] = vals[n - 2] == vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_NOT_EQUAL:
      vals[n - 2] = vals[n - 2] != vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_AND:
      vals[n - 2] = vals[n - 2] && vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_OR:
      vals[n - 2] = vals[n - 2] || vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_NOT:
      if (vals[n - 1]) {
        vals[n - 1] = 0;
      } else {
        vals[n - 1] = 1;
      }
      break;
    case ScriptOp::OP_NEGATE:
      vals[n - 1] = -vals[n - 1];
      break;
    case ScriptOp::OP_LESS:
      vals[n - 2] = vals[n - 2] < vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_GREATER:
      vals[n - 2] = vals[n - 2] > vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_LESS_EQ:
      vals[n - 2] = vals[n - 2] <= vals[n - 1];
      n--;
      break;
    case ScriptOp::OP_GREATER_EQ:
      vals[n - 2] = vals[n - 2] >= vals[n - 1];
      n--;
      break;
    }
  }
  return vals[0];
unset:
  m_error = ERROR_UNSET;
  return 0;
}

void Game::InitHook(void) {}
