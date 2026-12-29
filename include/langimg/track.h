#ifndef LANGIMG_TRACK_H
#define LANGIMG_TRACK_H

// The track's sections and their points (race.h's TrackSections, TrackSection
// and TrackPathPoint): a point's edges, how far a place is ahead of it and its
// direction (chunk_46b), a section's points, whether a section is behind
// another, a walk along a section's points to a place, and whether a place
// lies between two points, a walk across sections to the point a place is level
// with and the point behind a place (chunk_48). Most are the three structs'
// methods (placeholder class names); the two below stay plain: the first
// takes the position by value first, the second its object as a void *.

#include "common.h"
#include "langimg/race.h"

extern "C" {

// Whether pos lies between points a and b
int TrackPointsAround(Vector3 pos, TrackPathPoint *a, TrackPathPoint *b);
// The last point of *pe at or behind x, from *pi on (deep: into the next or
// previous section); *pr how far x is ahead of it, *pflag set past the end
int TrackFindPointBehind(void *o, int deep, TrackSection **pe, int *pi,
                         Vector3 *x, int *pr, int *pflag);
}

#endif
