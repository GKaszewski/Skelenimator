#include "Skeleton.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Skeleton *Skeleton_Create(int initial_capacity) {
  if (initial_capacity <= 0)
    initial_capacity = 8;

  Skeleton *skel = (Skeleton *)malloc(sizeof(Skeleton));
  if (!skel)
    return NULL;

  skel->bones = (Bone *)malloc(sizeof(Bone) * initial_capacity);
  if (!skel->bones) {
    free(skel);
    return NULL;
  }

  skel->count = 0;
  skel->capacity = initial_capacity;
  return skel;
}

void Skeleton_Destroy(Skeleton *skel) {
  if (skel) {
    if (skel->bones) {
      free(skel->bones);
    }
    free(skel);
  }
}

int Skeleton_AddBone(Skeleton *skel, const char *name, int parent_index,
                     Transform2D transform) {
  if (!skel)
    return -1;

  // Resize if full
  if (skel->count >= skel->capacity) {
    int new_cap = skel->capacity * 2;
    Bone *new_bones = (Bone *)realloc(skel->bones, sizeof(Bone) * new_cap);
    if (!new_bones)
      return -1;
    skel->bones = new_bones;
    skel->capacity = new_cap;
  }

  int idx = skel->count;
  Bone *b = &skel->bones[idx];

  b->parent_index = parent_index;

  // Safer string copy
  strncpy(b->name, name, MAX_BONE_NAME - 1);
  b->name[MAX_BONE_NAME - 1] = '\0';

  b->local_transform = transform;
  b->global_matrix = Mat2D_Identity(); // Initial state

  skel->count++;
  return idx;
}

void Skeleton_Update(Skeleton *skel) {
  if (!skel)
    return;

  for (int i = 0; i < skel->count; i++) {
    Bone *b = &skel->bones[i];

    Matrix2D local_mat = Mat2D_FromTransform(b->local_transform);

    if (b->parent_index == -1) {
      // Root bone
      b->global_matrix = local_mat;
    } else {
      // Child bone: Parent Global * Local
      // Warning: This assumes parent_index < i.
      // If parents are added before children, this topological sort is
      // implicit.
      if (b->parent_index >= 0 && b->parent_index < i) {
        b->global_matrix = Mat2D_Multiply(
            skel->bones[b->parent_index].global_matrix, local_mat);
      } else {
        // Fallback if parent is invalid or defined after (should not happen in
        // this design)
        b->global_matrix = local_mat;
      }
    }
  }
}

int Skeleton_FindBone(Skeleton *skel, const char *name) {
  if (!skel)
    return -1;
  for (int i = 0; i < skel->count; i++) {
    if (strcmp(skel->bones[i].name, name) == 0) {
      return i;
    }
  }
  return -1;
}
