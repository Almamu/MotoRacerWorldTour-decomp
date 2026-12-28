#ifndef LANGIMG_MOTOBASE_H
#define LANGIMG_MOTOBASE_H

#include "common.h"
#include "langimg/collision.h"
#include "langimg/race.h"
#include "langimg/vector.h"
#include "psyq.h"

/* A bike's base class (chunk_41, from its constructor MotoBaseInit to
 * MatRotationSV_41; docs/source_files.md), MotoBase being a placeholder name:
 * the game's class table names only CobjetMotoHumain (bike.h), one of the two
 * classes on it. The other is the AI's bike (chunk_42's class, kind 2 in
 * chunk_31's RaceMakeBike, 0x49C bytes). The object starts as a Cobjet (0x50
 * bytes, its vtable at 0x50), written here as its bytes, as bike.h always has;
 * the fields are those both classes share (0x54-0x234), generated from what the
 * code reads, so the padding has no meaning. Positions are in 1/32 units,
 * speeds m/s in 4.12. */

extern "C" {
struct MotoBase {
  u8 m_pad0[0x4];
  int m_flags;  // Cobjet's (cobjet.h's CNamed::m_flags)
  Vector3 m_08; // Cobjet's m_pos
  u8 m_pad14[0x20];
  MATRIX *m_34; // its model's matrix (Cobjet's m_matp)
  u8 m_pad38[0xB];
  s8 m_index; // its index in the race
  u8 m_44;
  u8 m_pad45[0xB];
  void *m_vtable;
  RaceEntry *m_entry; // its race entry
  s8 m_motorKind;     // the motor's kind
  s8 m_59;
  u8 m_5A;
  s8 m_landed; // landed (chunk_44)
  u8 m_5C;
  u8 m_5D;
  u8 m_5E;
  u8 m_5F;
  u8 m_60;
  s8 m_61; // put back on the track (chunk_38)
  u8 m_pad62[0x2];
  Vector3 m_pos;
  short m_rx;
  short m_ry;
  short m_rz; // its angles
  u8 m_pad76[0x2];
  Vector3 m_lastPos;
  Vector3 m_84;
  u8 m_pad90[0xC];
  Vector3 m_9C;
  Vector3 m_A8;
  Vector3 m_B4;
  Vector3 m_C0;
  int m_steerAngle; // the handlebar's angle (radians, 4.12): the motor's m_100
                    // at full lock
  int m_barAngle; // and as the model shows it, eased after it (its channel, the
                  // cockpit's bar)
  int m_frontWheelAngle; // the wheels' turns, the model's wheels spun by them
                         // (MotoPoseParts)
  int m_frontWheelRate;  // the forward speed over the front wheel's radius
  int m_rearWheelAngle;
  int m_rearWheelRate; // m_E4 over the back wheel's radius
  int m_E4; // the drive wheel's speed (MotoMatchEngineSpeed takes the engine's
            // from it)
  int m_sinceCrash; // ms since it crashed or was put back (no crash in the
                    // first 2-3 s)
  int m_sinceHit;   // ms since its last impact (MotoHitWall)
  short m_spinTime; // an impact's spin (MotoImpactSpin): the ms left, from 1000
  short m_spin;     // and the turn left, spent into m_yaw (MotoSpinStep)
  int m_accel;
  int m_F8;
  Vector3 m_FC;
  int m_108;
  int m_10C; // a speed (the pad's vibration, chunk_44)
  int m_110;
  int m_114;
  int m_topSpeed;         // the top speed (the motor's, higher in a mode)
  Vector3 m_baseVelocity; // its velocity
  int m_128;
  s8 m_gearShown; // its gear, as the dashboard shows it (chunk_57)
  u8 m_12D;
  short m_12E;
  short m_revsShown; // the revs on the dashboard and the cockpit's needle
                     // (4.12), eased
  short m_revs;      // the revs (4.12; the engine's sound)
  int m_134;
  Vector3 m_138;
  int m_144;
  u8 m_148;
  s8 m_throttleHeld; // the throttle held, without the brake (chunk_11)
  s8 m_braking;
  s8 m_14B;
  s8 m_14C;
  s8 m_14D; // set: the AI's lean pass skips it (chunk_42)
  s8 m_14E;
  s8 m_offRoad; // the ground under it by its grip (MotoSurfaceGrip): 0 the
                // road, 1-3 off it
  u8 m_150;
  u8 m_pad151[0x3];
  int m_154;
  s8 m_onGround; // on the ground (chunk_42)
  u8 m_159;
  short m_cockpitPitch; // the cockpit view's pitch, smoothed (cockpit.h's
                        // CockpitAngles)
  u32 m_15C;            // up to 16 (chunk_41's MotoBaseKeepGround)
  int m_160;            // two bits shifted in each time
  Vector3 m_164;
  int m_170;
  Vector3 m_174;
  Vector3 m_180;
  Vector3 m_18C;
  int m_198;
  Vector3 m_19C;
  Vector3 m_1A8;
  RacePos m_racePos;   // its place on the track
  CollPos *m_bodyColl; // where its body is on the collision surface (chunk_38)
  CollPos *m_224;
  CollPos *m_228;
  CollPos *m_frontColl; // where its wheels are
  CollPos *m_rearColl;
};

struct CModuleMr3;

// Its functions (chunk_41), plain names on the struct as the class isn't known:
// the constructor and destructor (the five collision positions freed),
// everything moving reset, its speeds, wheels, revs and gear reset, the current
// values kept as the last ones, its gear and revs from its speed (the speeds'
// tables by its motor's kind), m_84 (the last frame's move by the frame rate)
MotoBase *MotoBaseInit(MotoBase *o);
void MotoBaseDelete(MotoBase *o, int f);
void MotoBaseReset(MotoBase *o);
void MotoBaseResetDrive(MotoBase *o);
void MotoBaseKeepLast(MotoBase *o);
void MotoBaseRevsFromSpeed(MotoBase *o);
void MotoBaseUpdateVelocity(MotoBase *o);
int MotoBaseGetSteerAngle(MotoBase *o);
void MotoBaseSetSteerAngle(MotoBase *o, int v);
int MotoBaseGetBarAngle(MotoBase *o);
void MotoBaseSetBarAngle(MotoBase *o, int v);
int MotoBaseBarTurn(
    MotoBase *o); // m_barAngle in 4096ths of a turn (the cockpit's handlebar)
// Vtable entry 2, empty here: the AI's (MotoAiBounce) turns its velocity off a
// wall's normal
void MotoBaseBounce(MotoBase *o, Vector3 v);
void MotoBaseGetPlace(MotoBase *o, int *sec,
                      int *pt); // its place's section and point
// The faces under it and 0x147A ahead and behind, into its five collision
// positions
void MotoBasePlaceColl(MotoBase *o, CollSurface *s);
void MotoBaseCopyColl(MotoBase *d, MotoBase *s);
int MotoBaseFrontSurface(MotoBase *o); // the surface under the front wheel
int MotoBaseRearSurface(MotoBase *o);  // and the back
int MotoBaseSpeed(MotoBase *o);        // m_134, the speed the HUD shows
// Each AI bike from o in turn: the bikes close ahead and behind avoided
// (MotoBaseAvoid: its push away from one and its speed behind it)
void MotoBaseAvoidBikes(MotoBase *o, CModuleMr3 *g);
void MotoBaseAvoid(MotoBase *o, int *p, u8 *q, int a, int k, MotoBase *other,
                   int d);
void MotoBaseKeepGround(
    MotoBase *o); // m_158 shifted into m_160's history (m_15C counts)

// The AI's bike (chunk_42's class, 0x49C bytes; its vtable gMotoAiVtable): its
// model's motion along the track's racing lines, its wheels on the floor, its
// lean
struct MotoAi : MotoBase {
  Vector3 m_234; // the wheels' points
  Vector3 m_240;
  int m_24C; // and their floors' heights
  int m_250;
  u8 m_pad254[0x18];
  Vector3 m_26C;
  int m_278;     // its speed
  Vector3 m_27C; // its velocity
  Vector3 m_288;
  int m_294;
  int m_298; // the angles, as ints
  int m_29C;
  int m_2A0;
  MATRIX m_2A4;
  MATRIX m_2C4;
  Vector3 m_2E4; // its direction
  Vector3 m_2F0;
  Vector3 m_2FC;
  int m_308;
  Vector3 m_30C;
  Vector3 m_318;
  int m_324;     // the floor's height
  Vector3 m_328; // and its normal
  int m_334;
  int m_338;
  int m_33C;
  int m_340;
  int m_344;
  int m_348;
  int m_34C;
  int m_350;
  int m_354;
  int m_358;
  short m_35C;
  short m_35E;
  Vector3 m_360;
  int m_36C;
  int m_370;
  int m_374;
  int m_378;
  int m_37C;
  int m_380;
  int m_384;
  Vector3 m_388[8];
  int m_3E8;
  int m_3EC;
  int m_3F0; // its state
  int m_3F4; // three lean targets (MotoAiWheels)
  int m_3F8;
  int m_3FC;
  int m_400;
  Vector3 m_404;
  int m_410;
  u8 m_pad414[0xC];
  int m_420; // the third lean target
  int m_424;
  int m_428;
  int m_42C;
  int m_430;
  int m_434;
  int m_438;
  int m_43C;
  int m_440;
  int m_444;
  int m_448;
  int m_44C;
  int m_450; // its index
  int m_454;
  int m_458;
  int m_45C;
  int m_460;
  int m_464;
  int m_468;
  int m_46C;
  int m_470;
  int m_474;
  int m_478;
  int m_47C;
  int m_480;
  int m_484;
  int m_488;
  int m_48C;
  int m_490;
  int m_494;
  MotoAi *m_498;
};

// Its functions (chunk_42), plain names: the constructor and destructor, its
// matrix from its angles, its reset (its lane from the race's kind), its
// settings by the race's difficulty, a racing line's speed at a gate, the slope
// between its two gates; the passes over the ring of AI bikes from m
// (chunk_35's frame: their speeds, steering along the lanes, turn and matrix);
// its eight points cleared (m_388, which nothing reads), its velocity set by a
// hit, its motion reset, its crash asked for (its entry's m_crashStart), put
// back, its bounce off a normal (vtable entry 2), its state copied from
// another; the passes again (lean, the lane picked, the floor under it, the
// wheels' and lean's easing), its top speed by the section's length, and
// whether its line's gate is a stop
MotoAi *MotoAiInit(MotoAi *o);
void MotoAiDelete(MotoAi *o, int f);
void MotoAiUpdateMatrix(MotoAi *o);
void MotoAiReset(MotoAi *o, CModuleMr3 *g);
void MotoAiSetup(MotoAi *o, CModuleMr3 *g, RaceEntry *b, int k);
int MotoAiLineSpeed(MotoAi *o, int i, int j, int k, int s, int max, Track *t);
void MotoAiSlope(MotoAi *o, int *out, Track *t);
void MotoAiSpeeds(MotoAi *m, int mask, Track *t);
void MotoAiSteer(MotoAi *m, CModuleMr3 *g);
void MotoAiTurn(MotoAi *m, CModuleMr3 *g);
void MotoAiClearPoints(MotoAi *o);
void MotoAiSetHitVelocity(MotoAi *m, Vector3 *v, int f);
void MotoAiResetMotion(MotoAi *m);
void MotoAiCrash(MotoAi *m);
void MotoAiPutBack(MotoAi *m);
void MotoAiBounce(MotoAi *m, Vector3 n);
void MotoAiCopy(MotoAi *d, MotoAi *s, CModuleMr3 *g);
// Each AI bike from m round the ring of racers: its behaviour by the race's
// state (h's m_state) and the bikes around it
void MotoAiBehave(MotoAi *m, RaceEntry *b, CModuleMr3 *o, RaceSettings *h,
                  Track *c);
void MotoAiLean(MotoAi *m, Track *c);
void MotoAiTopSpeed(MotoAi *m, int len);
void MotoAiPickLane(MotoAi *m, Track *c);
void MotoAiGround(MotoAi *m, CollSurface *g, CModuleMr3 *o);
int MotoAiAtStop(MotoAi *m, Track *t);
void MotoAiWheels(MotoAi *b);
}

#endif
