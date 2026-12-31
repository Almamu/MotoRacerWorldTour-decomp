#ifndef LANGIMG_UNITS_H
#define LANGIMG_UNITS_H

#include <libgte.h>

// The game's units: conversions from the unit a person thinks in to the
// game's internal scales. Each is a constant expression (it folds to the same
// constant, so it works in initialisers and case labels and the bytes don't
// change). Use one only where it gives the original's value exactly; where
// the value isn't a whole number of the unit, keep the number and say why.

// 12-bit fixed point: the SDK's 4.12 (libgte's ONE is 1.0), FIXED(0.7) ==
// 0xB33. The game's tuning values are these truncated decimals (0x599, 0x666,
// 0xB33, 0x1E66, 0x2999 are 0.35, 0.4, 0.7, 1.9, 2.6: bikesound.cpp's pitches),
// so the cast truncates as theirs did.
#define FIXED(x) ((int)((x) * ONE))

// 4.12 rounded to the nearest: some of the game's constants are the rounded
// value, not FIXED()'s truncated one (2 pi is 25735.93 in 4.12: the game's
// 0x6488, FIXED(2 * PI) would be 0x6487). For values >= 0.
#define FIXED_ROUND(x) ((int)((x) * ONE + 0.5))

// The mathematical constants the game uses, and their 4.12 forms. The game
// has both kinds: FIXED_TWO_PI, FIXED_PI and FIXED_HALF_PI are the rounded
// ones (0x6488, 0x3244, 0x1922: bike.cpp's turns to radians, crashbody.cpp's
// half turn); where it truncates (bike.cpp's 0x3243, Motor's 0x1921) the code
// says FIXED(PI), FIXED(PI / 2).
#define PI 3.14159265358979323846
#define FIXED_TWO_PI FIXED_ROUND(2 * PI)  // 0x6488 (25735.93 rounded)
#define FIXED_PI FIXED_ROUND(PI)          // 0x3244 (12867.96 rounded)
#define FIXED_HALF_PI FIXED_ROUND(PI / 2) // 0x1922 (6433.98 rounded)

// 16-bit fixed point (16.16, 0x10000 = 1.0): the timer's rates (Timer::m_fps,
// m_avgFps).
#define FIXED16(x) ((int)((x) * 65536))

// Colours: the GPU's 24-bit colour words, red in the low byte, then green and
// blue (a primitive's colour word below its code; libgpu's setRGB0 order).
#define RGB(r, g, b) ((r) | (g) << 8 | (b) << 16)

// Angles: the SDK's, ONE to the turn (rsin/rcos and rcossin_tbl's index,
// a & 0xFFF), 0x400 a right angle: DEGREES(90) == 0x400. Exact for multiples
// of 45 / 32 degrees; an int constant, so DEGREES(11.25) == 0x80 is one too.
#define DEGREES(d) ((int)((d) * ONE / 360))

// The engine's revs (MotoBase::m_revs, m_revsShown, m_idleRevs): 4.12, a
// fraction of the rev counter's full scale (Dashboard::SetRevs: 4096 puts the
// needle at its end); the game has no rpm in real units. REVS(1.0) == 0x1000.
#define REVS(fraction) FIXED(fraction)

// Speeds (MotoBase::m_forwardSpeed, m_hudSpeed): 4.12 metres per second, as
// SpeedInUnits (strutil.cpp) shows them: x * 36 / 0xA000 km/h (x * 3.6 / 4096)
// and x * 85 / 0x26000 mph. KMH(72) == 0x14000 (exact for multiples of 9 km/h).
#define KMH(kmh) ((kmh) * 0xA000 / 36)
#define MPH(mph) ((mph) * 0x26000 / 85)
#define METRES_PER_SECOND(mps) FIXED(mps)

// Distances and the world's positions: 4.12 metres (ONE to the metre).
// MotoBase::m_pos, the camera's m_pos, the particles' and the traffic's
// (Traffic's m_dist along the track) are in them: the AI moves m_pos by
// m_velocity * m_dt / ONE each frame (MotoAi: 4.12 metres per second by the
// frame's 4.12 seconds), the human bike's m_pos is its physics state's >> 5
// (CobjetMotoHumain, below), and the dragster's 400 m timer (CobjetMotoHumain::
// SpeedTimers) adds up the state's steps >> 5 to METRES(400) == 0x190000.
#define METRES(m) FIXED(m)

// The human bike's physics state in 1/32 units: 32 to the 4.12 metre
// (CobjetMotoHumain's m_state / m_nextState m_pos, its wheels and m_velocity;
// Place sets m_state->m_pos to MotoBase::m_pos << 5, SetHitVelocity m_pos to
// m_state->m_pos >> 5 and m_velocity to the 4.12 velocity << 5, GroundContacts
// shifts the wheels' contacts up by 5, UpdateSpeed m_velocity's length down by
// 5 to the speed). Not MotoBase::m_pos: that one is METRES(). POSITION(0.5) ==
// 0x10000, VELOCITY(5) == 0xA0000.
#define POSITION(m) FIXED((m) * 32)
#define VELOCITY(mps) FIXED((mps) * 32)

// Times: gTimer's clock (m_now, m_gameTime) and the frames' lengths
// (m_frameMs) are in milliseconds (timer.h; the dragster's 400 m message,
// bike.cpp, prints a time as t / 1000 seconds and t % 1000 / 10 hundredths).
// An int constant, so a time under a second (SECONDS(0.5) == 500) is one too.
#define SECONDS(s) ((int)((s) * 1000))

// Volumes (Sfx::Play's, SndWorld::SetVolume's): 0 to 0x7F at full, as the
// sound library's. VOLUME(100) == 0x7F (exact only for 0 and 100).
#define VOLUME(percent) ((percent) * 0x7F / 100)

#endif
