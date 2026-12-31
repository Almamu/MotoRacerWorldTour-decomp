#include "langimg/script.h"
#include "langimg/loading.h"

/* The script's evaluator (Script::Eval): its values, variables and
 * operators on a stack, and the game's empty init hook (Game::InitHook);
 * GCC 2.91.66, -G1024, split addresses, -fmove-all-movables
 * -fwritable-strings (the math's flags): the first of the old chunk_67's
 * files, then the matrices' (matrix.cpp) (docs/source_files.md,
 * docs/matching/issue-68-langimg-chunk67.md). */

int Script::Eval() {
  int values[SCRIPT_STACK_SIZE];
  int depth = 0;
  ScriptOp operands[SCRIPT_STACK_SIZE];
  int i;
  int value;
  u16 shortKind;
  int kind;

  for (i = 0; i < m_opCount; i++) {
    if (m_ops[i].m_op != ScriptOp::OP_PUSH &&
        m_ops[i].m_op != ScriptOp::OP_ASSIGN) {
      if (operands[depth - 1].m_kind == ScriptOp::KIND_VARIABLE) {
        ScriptSlot *slot = m_vars->SlotOf(operands[depth - 1].m_address);

        if (slot && !slot->m_set) {
          goto unset;
        }
      }
      if (m_ops[i].m_op != ScriptOp::OP_NEGATE &&
          m_ops[i].m_op != ScriptOp::OP_NOT &&
          operands[depth - 2].m_kind == ScriptOp::KIND_VARIABLE) {
        ScriptSlot *slot = m_vars->SlotOf(operands[depth - 2].m_address);

        if (slot && !slot->m_set) {
          goto unset;
        }
      }
    }
    switch (m_ops[i].m_op) {
    case ScriptOp::OP_PUSH:
      switch (m_ops[i].m_kind) {
      case ScriptOp::KIND_VARIABLE:
        value = *m_ops[i].m_address;
        break;
      case ScriptOp::KIND_POINTER:
      case ScriptOp::KIND_CONSTANT:
        value = m_ops[i].m_value;
        break;
      }
      values[depth] = value;
      operands[depth] = m_ops[i];
      depth++;
      break;
    case ScriptOp::OP_DEREF:
      values[depth - 1] = *(int *)values[depth - 1];
      break;
    case ScriptOp::OP_CALL:
      if (m_ops[i].m_kind == ScriptOp::KIND_FUNCTION) {
        ScriptFn *fn = m_ops[i].m_fn;
        // &values[depth] as an integer sum: the original adds the offset to the
        // array's address in this order (&values[depth] differs; workaround)
        int result = fn->m_fn(fn->m_ctx, (int *)((depth << 2) + (int)values),
                              fn->m_argc);
        int top;

        values[depth - m_ops[i].m_fn->m_argc] = result;
        top = depth + 1;
        depth = top - m_ops[i].m_fn->m_argc;
      }
      break;
    case ScriptOp::OP_ASSIGN:
      kind = operands[0].m_kind;
      if (kind == ScriptOp::KIND_POINTER) {
        operands[0].m_value = values[depth - 2];
      }
      shortKind = kind;
      if (shortKind == ScriptOp::KIND_VARIABLE) {
        goto set;
      }
      if (shortKind == ScriptOp::KIND_POINTER) {
      set:
        int assigned = values[depth - 1];
        ScriptSlot *slot;

        operands[0].m_op = ScriptOp::OP_PUSH;
        switch (operands[0].m_kind) {
        case ScriptOp::KIND_VARIABLE:
        case ScriptOp::KIND_POINTER:
          *operands[0].m_address = assigned;
          break;
        case ScriptOp::KIND_CONSTANT:
          operands[0].m_value = assigned;
          break;
        }
        slot = m_vars->SlotOf(operands[0].m_address);
        if (slot) {
          slot->m_set = 1;
        }
        return *operands[0].m_address;
      }
      m_error = ERROR_BAD_ASSIGN;
      return 0;
    case ScriptOp::OP_ADD:
      values[depth - 2] = values[depth - 2] + values[depth - 1];
      depth--;
      break;
    case ScriptOp::OP_SUB:
      values[depth - 2] = values[depth - 2] - values[depth - 1];
      depth--;
      break;
    case ScriptOp::OP_MUL:
      values[depth - 2] = values[depth - 2] * values[depth - 1];
      depth--;
      break;
    case ScriptOp::OP_DIV:
      if (!values[depth - 1]) {
        values[depth - 2] = 0;
      } else {
        values[depth - 2] = values[depth - 2] / values[depth - 1];
      }
      depth--;
      break;
    case ScriptOp::OP_MOD:
      values[depth - 2] = values[depth - 2] % values[depth - 1];
      depth--;
      break;
    case ScriptOp::OP_EQUAL:
      values[depth - 2] = values[depth - 2] == values[depth - 1];
      depth--;
      break;
    case ScriptOp::OP_NOT_EQUAL:
      values[depth - 2] = values[depth - 2] != values[depth - 1];
      depth--;
      break;
    case ScriptOp::OP_AND:
      values[depth - 2] = values[depth - 2] && values[depth - 1];
      depth--;
      break;
    case ScriptOp::OP_OR:
      values[depth - 2] = values[depth - 2] || values[depth - 1];
      depth--;
      break;
    case ScriptOp::OP_NOT:
      if (values[depth - 1]) {
        values[depth - 1] = 0;
      } else {
        values[depth - 1] = 1;
      }
      break;
    case ScriptOp::OP_NEGATE:
      values[depth - 1] = -values[depth - 1];
      break;
    case ScriptOp::OP_LESS:
      values[depth - 2] = values[depth - 2] < values[depth - 1];
      depth--;
      break;
    case ScriptOp::OP_GREATER:
      values[depth - 2] = values[depth - 2] > values[depth - 1];
      depth--;
      break;
    case ScriptOp::OP_LESS_EQ:
      values[depth - 2] = values[depth - 2] <= values[depth - 1];
      depth--;
      break;
    case ScriptOp::OP_GREATER_EQ:
      values[depth - 2] = values[depth - 2] >= values[depth - 1];
      depth--;
      break;
    }
  }
  return values[0];
unset:
  m_error = ERROR_UNSET;
  return 0;
}

void Game::InitHook(void) {}
