#ifndef SKELETON_H
#define SKELETON_H

#include "Math2D.h"
#include <stdint.h>

#define MAX_BONE_NAME 32

typedef struct {
  int parent_index; // -1 for root
  char name[MAX_BONE_NAME];
  Transform2D local_transform;
  Matrix2D global_matrix;
} Bone;

typedef struct {
  Bone *bones;
  int count;
  int capacity;
} Skeleton;

// Create a new skeleton logic instance
Skeleton *Skeleton_Create(int initial_capacity);

// Destroy and free memory
void Skeleton_Destroy(Skeleton *skel);

// Add a bone, returns its index.
// Constraint: parent_index must be < current bone index (added previously) or
// -1
int Skeleton_AddBone(Skeleton *skel, const char *name, int parent_index,
                     Transform2D transform);

// Update global matrices from local transforms
// Iterative, NO recursion
void Skeleton_Update(Skeleton *skel);

// Find a bone index by name, returns -1 if not found
int Skeleton_FindBone(Skeleton *skel, const char *name);

#endif // SKELETON_H
