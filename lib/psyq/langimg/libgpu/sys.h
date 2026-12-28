/* libgpu SYS.OBJ (lib/psyq/src/libgpu/sys.c), 4.3's, as the game has it:
 * without the functions nothing calls (the linker left them out). PutDispEnv
 * is still asm, so the parts around it are objects of their own (sys.c,
 * sys_b.c), with what one uses of the other's under the game's names. */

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

#define SYS_SPLIT
#define _addque func_800AD860
#define _addque2 func_800AD884
#define _clr func_800AD084
#define _ctl func_800AD770
#define _cwb func_800AD7A8
#define _cwc func_800AD7E8
#define _drs func_800AD4F0
#define _dws func_800AD2B4
#define _exeque func_800ADB34
#define _getctl func_800AD794
#define _otc func_800ACFA4
#define _param func_800AD830
#define _reset func_800ADD94
#define _status func_800ACF8C
#define _sync func_800ADEE4
#define checkRECT func_800ABF04
#define SetDrawEnv2 func_800ACB30
#define memset func_800AE35C
#define jtbp D_800BF238
#define com D_800BF2D8
#define SYS_STR_StoreImage D_800B84AC
#define SYS_STR_MoveImage D_800B84B8
#define SYS_STR_DrawOTag D_800B84F4
