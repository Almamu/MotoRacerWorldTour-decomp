/* libgpu SYS.OBJ (lib/psyq/src/libgpu/sys.c), 4.4's, as the boot executable has
 * it: without the functions nothing calls (the linker left them out). */

#define VERSION 44
#define SYS_TEXT_PAD 4

#define NO_SetGraphQueue
#define NO_GetGraphDebug
#define NO_ClearImage2
#define NO_ClearOTag
#define NO_ClearOTagR
#define NO_DrawOTag
#define NO_DrawOTagEnv
#define NO_GetDrawEnv
#define NO_GetDispEnv
#define NO_GetODE
#define NO_SetDrawArea
#define NO_SetDrawOffset
#define NO_LoadImage2
#define NO_StoreImage2
#define NO_MoveImage2
#define NO_DrawOTag2

#include "../../src/libgpu/sys.c"
