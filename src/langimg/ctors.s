/* The constructor and destructor lists, at the start of .rodata (written
 * by hand: no linker script of ours, and ld's own can't make them; docs/
 * decomp.md, "The constructor lists").
 *
 * psylink built them in the original from each file's static initializer
 * and finalizer, in link order: __CTOR_LIST__ is the 19 initializers, which
 * SNMAIN's __main calls in order (their count, 19, is a number in its code,
 * psylink's (.ctors end - .ctors start) / 4), then __DTOR_LIST__, the 8
 * finalizers, which nothing calls (SNMAIN has no __do_global_dtors). No
 * count word and no terminator. */

.include "macro.inc"

.section .rodata, "a"

dlabel __CTOR_LIST__
    .word _GLOBAL_.I.__6Cobjet
    .word _GLOBAL_.I.__7Frustum
    .word _GLOBAL_.I.Reset__9Particles
    .word _GLOBAL_.I.__12ModuleRunner
    .word _GLOBAL_.I.__10CModuleMr3
    .word _GLOBAL_.I.LevelFileName__10CModuleMr3iii
    .word _GLOBAL_.I.StartIdle__10CModuleMr3
    .word _GLOBAL_.I.LoadSounds__4Race
    .word _GLOBAL_.I.ResetBike__10CModuleMr3i
    .word _GLOBAL_.I.__7HudItem
    .word _GLOBAL_.I.__9BikeSound
    .word _GLOBAL_.I.__13DisplayHolderiiiii
    .word _GLOBAL_.I.ApplyColour__5ModelPUcUi
    .word DashboardStaticInit
    .word _GLOBAL_.I.AtPoint__11TrackCamSetP10CModuleMr3iP9RaceEntryP13TrackSections
    .word PoseInitDefaults
    .word _GLOBAL_.I.gMenuBdVitesseName
    .word _GLOBAL_.I.__13ChampProgress
    .word _GLOBAL_.I.__5Timer
enddlabel __CTOR_LIST__

dlabel __DTOR_LIST__
    .word _GLOBAL_.D.__7Frustum
    .word _GLOBAL_.D.__12ModuleRunner
    .word _GLOBAL_.D.__10CModuleMr3
    .word _GLOBAL_.D.LoadSounds__4Race
    .word _GLOBAL_.D.__7HudItem
    .word _GLOBAL_.D.__9BikeSound
    .word _GLOBAL_.D.__13DisplayHolderiiiii
    .word _GLOBAL_.D.__5Timer
enddlabel __DTOR_LIST__
