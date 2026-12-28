/* libgpu SYS.OBJ (lib/psyq/src/libgpu/sys.c), 4.4's, as the boot executable has it:
 * without the functions nothing calls (the linker left them out). PutDispEnv
 * is still asm, so the parts around it are objects of their own (sys.c,
 * sys_b.c), with what one uses of the other's under the boot executable's names. */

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

#define SYS_SPLIT
#define _addque func_8013DC2C
#define _addque2 func_8013DC50
#define _clr func_8013D450
#define _ctl func_8013DB3C
#define _cwb func_8013DB74
#define _cwc func_8013DBB4
#define _drs func_8013D8BC
#define _dws func_8013D680
#define _exeque func_8013DF00
#define _getctl func_8013DB60
#define _otc func_8013D370
#define _param func_8013DBFC
#define _reset func_8013E160
#define _status func_8013D358
#define _sync func_8013E2B0
#define checkRECT func_8013C3CC
#define SetDrawEnv2 func_8013CEFC
#define memset func_8013E62C
#define jtbp D_801BFC30
#define com D_801BFCD0
#define SYS_STR_StoreImage D_8014CBB8
#define SYS_STR_MoveImage D_8014CBC4
#define SYS_STR_DrawOTag D_8014CC00
