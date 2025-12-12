#ifndef LOADER_H
#define LOADER_H

#include "Skeleton.h"

// Loads a skeleton from a file.
// Format per line: Name ParentName X Y Rotation Length Flags
// Returns NULL on failure.
Skeleton *Skeleton_LoadFromFile(const char *filename);

#endif // LOADER_H
