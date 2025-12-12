#ifndef INTERACTION_H
#define INTERACTION_H

#include "Skeleton.h"

// Returns the index of the bone closest to the point (mx, my) within threshold.
// Returns -1 if none found within threshold.
int Skeleton_GetBoneAt(Skeleton *skel, float mx, float my, float threshold);

#endif // INTERACTION_H
