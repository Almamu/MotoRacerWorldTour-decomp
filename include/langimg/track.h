#ifndef LANGIMG_TRACK_H
#define LANGIMG_TRACK_H

// The track's sections and their points (race.h's TrackSections, TrackSection
// and TrackPathPoint): a point's edges, how far a place is ahead of it and its
// direction (chunk_46b), a section's points, whether a section is behind
// another, a walk along a section's points to a place, and whether a place
// lies between two points (chunk_48). Plain names: no class is known.
// chunk_48 and chunk_31 still declare these their own way (on their own types).

#include "common.h"
#include "langimg/race.h"

extern "C" {

// Point p's edges, at its half width to either side (f at its angle + 0x400, b the other way);
// either may be 0
void TrackPointEdges(TrackPathPoint *p, Vector3 *f, Vector3 *b);
// How far pos is ahead of point p, along its direction
int TrackPointAhead(TrackPathPoint *p, Vector3 *pos);
// Point p's direction: (sin, 0, cos) of its angle (4.12)
void TrackPointDir(TrackPathPoint *p, Vector3 *out);
TrackPathPoint *TrackSectionPoint(TrackSection *s, int i); // its point i
TrackPathPoint *TrackSectionFirst(TrackSection *s);
TrackPathPoint *TrackSectionLast(TrackSection *s);
// Whether sec is one of the links' sections, from link n on
int TrackLinkFind(TrackSection *s, TrackSection *sec, TrackSection::TrackSectionLink *n);
// Whether sec is one of the sections behind s (its m_60)
int TrackSectionIsBehind(TrackSection *s, TrackSection *sec);
// A walk from point pt of section s to the point pos is level with (chunk_46b's comment)
int TrackSectionWalk(TrackSection *s, int pt, Vector3 *pos, int *dist, int step, int f,
                     TrackPathPoint *end, int hi, int lo);
// Section i of the track (0 for -1 or no sections)
TrackSection *TrackSectionAt(TrackSections *l, int i);
// Whether pos lies between points a and b
int TrackPointsAround(Vector3 pos, TrackPathPoint *a, TrackPathPoint *b);
}

#endif
