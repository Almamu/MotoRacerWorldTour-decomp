#ifndef LANGIMG_TRACK_H
#define LANGIMG_TRACK_H

// The track's sections and their points (race.h's TrackSections, TrackSection
// and TrackPathPoint): a point's edges, how far a place is ahead of it and its
// direction (chunk_46b), a section's points, whether a section is behind
// another, a walk along a section's points to a place, and whether a place
// lies between two points, a walk across sections to the point a place is level
// with and the point behind a place (chunk_48). Plain names: no class is known.
// chunk_31 still declares these its own way (on its own types).

#include "common.h"
#include "langimg/race.h"

extern "C" {

// Point p's edges, at its half width to either side (f at its angle + 0x400, b
// the other way); either may be 0
void TrackPointEdges(TrackPathPoint *p, Vector3 *f, Vector3 *b);
// How far pos is ahead of point p, along its direction
int TrackPointAhead(TrackPathPoint *p, Vector3 *pos);
// Point p's direction: (sin, 0, cos) of its angle (4.12)
void TrackPointDir(TrackPathPoint *p, Vector3 *out);
TrackPathPoint *TrackSectionPoint(TrackSection *s, int i); // its point i
TrackPathPoint *TrackSectionFirst(TrackSection *s);
TrackPathPoint *TrackSectionLast(TrackSection *s);
// Whether sec is one of the links' sections, from link n on
int TrackLinkFind(TrackSection *s, TrackSection *sec,
                  TrackSection::TrackSectionLink *n);
// Whether sec is one of the sections behind s (its m_60)
int TrackSectionIsBehind(TrackSection *s, TrackSection *sec);
// A walk from point pt of section s to the point pos is level with (chunk_46b's
// comment)
int TrackSectionWalk(TrackSection *s, int pt, Vector3 *pos, int *dist, int step,
                     int f, TrackPathPoint *end, int hi, int lo);
// Section i of the track (0 for -1 or no sections)
TrackSection *TrackSectionAt(TrackSections *l, int i);
// Whether pos lies between points a and b
int TrackPointsAround(Vector3 pos, TrackPathPoint *a, TrackPathPoint *b);
// The point pos is level with, walked to from point *pt of section *sec (step
// points at a time, x: the sections' bounds, or -1) into the sections after or
// before when it runs off one end (TrackWalkToNext, dir 1: after); *sec, *pt
// and *dist updated, 0 when it ends nowhere
int TrackWalkTo(TrackSections *l, short *sec, short *pt, Vector3 *pos,
                int *dist, s8 step, int x, int f, TrackPathPoint *end);
int TrackWalkToNext(TrackSections *l, short *sec, short *pt, Vector3 *pos,
                    int *dist, int dir, int x);
// The last point of *pe at or behind x, from *pi on (deep: into the next or
// previous section); *pr how far x is ahead of it, *pflag set past the end
int TrackFindPointBehind(void *o, int deep, TrackSection **pe, int *pi,
                         Vector3 *x, int *pr, int *pflag);
}

#endif
