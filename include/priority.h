#ifndef PRIORITY_H
#define PRIORITY_H

#include "segment.h"

#define CONFLICT_KEEP_EXISTING 0
#define CONFLICT_REPLACE       1
#define CONFLICT_DUPLICATE     2
#define CONFLICT_CORRUPTED     3

/*
 * Resout un conflit entre deux segments ayant la meme heure.
 * Compare les priorites, puis les segment_num, puis les donnees.
 */
int resolve_conflict(const Segment *existant, const Segment *nouveau);

#endif
