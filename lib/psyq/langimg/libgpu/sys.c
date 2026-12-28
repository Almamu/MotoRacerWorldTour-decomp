/* libgpu SYS.OBJ (lib/psyq/src/libgpu/sys.c), 4.3's, as the game has it:
 * without the functions nothing calls (the linker left them out). */

#define VERSION 43
#define SYS_TEXT_PAD 8

#define NO_SetGraphQueue
#define NO_GetGraphDebug
#define NO_ClearImage2
#define NO_StoreImage
#define NO_ClearOTag
#define NO_DrawOTagEnv
#define NO_GetDrawEnv
#define NO_GetDispEnv
#define NO_GetODE
#define NO_SetTexWindow
#define NO_SetDrawArea
#define NO_SetPriority
#define NO_SetDrawStp
#define NO_SetDrawMode
#define NO_LoadImage2
#define NO_StoreImage2
#define NO_MoveImage2

#include "../../src/libgpu/sys.c"
