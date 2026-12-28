/* libpad PADCMD (lib/psyq/src/libpad/padcmd.c) as the game has it: 4.3's,
 * without _padSetCmd, its .bss word in the disassembly. The blocks' receive
 * function is still asm, so the parts around it are objects of their own
 * (padcmd.c, padcmd_e.c), with the module's own functions under the game's
 * names. */

#define VERSION 43
#define PADCMD_NO_SETCMD
#define PADCMD_PTR D_800DE440
#define PADCMD_SPLIT
#define padSendLoad func_800B1694
#define padRecvLoad func_800B173C
#define padSendAlign func_800B1A18
#define padRecvAlign func_800B1A34
#define padSendMode func_800B1B94
#define padRecvMode func_800B1BE8
#define padCmdQueryModel func_800B1C68
#define padCmdQueryMode func_800B1C7C
#define padCmdQueryAct func_800B1C9C
#define padCmdQueryComb func_800B1CBC
#define padCmdQueryBlock func_800B1CDC
