#include "Loader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE_LEN 256
#define MAX_BONES_TEMP 128

typedef struct {
  char name[MAX_BONE_NAME];
  char parent_name[MAX_BONE_NAME];
  float x, y, rot, len;
  int flags;
  int original_line;
} TempBone;

static int FindTempBoneIndex(TempBone *bones, int count, const char *name) {
  for (int i = 0; i < count; i++) {
    if (strcmp(bones[i].name, name) == 0) {
      return i;
    }
  }
  return -1;
}

// Topological Sort helper
// returns 1 if success, 0 if cycle detected or error
static int TopoSort(TempBone *input, int count, int *sorted_indices) {
  int visited[MAX_BONES_TEMP] = {0}; // 0: unvisited, 1: visiting, 2: visited
  int sort_idx = 0;

  // Simple stackless implementation or separate recursive helper?
  // Constraints said "Skeleton_Update" iterative, but for loading we can use
  // recursion if safe, but let's stick to iterative to be safe against deep
  // recursion stack overflow if manageable. Actually, simple iterative Kahn's
  // algorithm or just standard DFS post-order.

  // Given the constraints and likely small skeleton size,
  // let's just do a multi-pass approach which is technically O(N^2) but robust
  // and simple for C. Order: Parents must be added before children.

  int added[MAX_BONES_TEMP] = {0};
  int added_count = 0;

  // Loop until all added or stuck
  while (added_count < count) {
    int progress = 0;

    for (int i = 0; i < count; i++) {
      if (added[i])
        continue;

      TempBone *tb = &input[i];

      // If No Parent (Root) OR Parent is already added
      int parent_idx = -1;
      if (strcmp(tb->parent_name, "None") != 0 &&
          strcmp(tb->parent_name, "NULL") != 0) {
        parent_idx = FindTempBoneIndex(input, count, tb->parent_name);
        if (parent_idx == -1) {
          fprintf(stderr, "Error: Parent '%s' not found for bone '%s'\n",
                  tb->parent_name, tb->name);
          return 0; // Missing parent
        }
      }

      if (parent_idx == -1 || added[parent_idx]) {
        sorted_indices[added_count++] = i;
        added[i] = 1;
        progress = 1;
      }
    }

    if (!progress) {
      fprintf(stderr, "Error: Cycle detected or disconnected graph.\n");
      return 0;
    }
  }

  return 1;
}

Skeleton *Skeleton_LoadFromFile(const char *filename) {
  FILE *f = fopen(filename, "r");
  if (!f)
    return NULL;

  TempBone temp_bones[MAX_BONES_TEMP];
  int count = 0;
  char line[MAX_LINE_LEN];
  int line_num = 0;

  while (fgets(line, sizeof(line), f)) {
    line_num++;

    // Skip comments and empty lines
    if (line[0] == '#' || line[0] == '\n' || line[0] == '\r')
      continue;

    TempBone *tb = &temp_bones[count];
    // Format: Name ParentName X Y Rot Len Flags
    // Using sscanf safely with width limits
    int n = sscanf(line, "%31s %31s %f %f %f %f %d", tb->name, tb->parent_name,
                   &tb->x, &tb->y, &tb->rot, &tb->len, &tb->flags);

    if (n == 7) {
      tb->original_line = line_num;
      count++;
      if (count >= MAX_BONES_TEMP)
        break;
    } else {
      // Try to be lenient or strict? Strict for now.
      if (strlen(line) > 5) // Ignore short garbage lines
        fprintf(stderr, "Warning: Malformed line %d: %s", line_num, line);
    }
  }
  fclose(f);

  if (count == 0)
    return NULL;

  // Sort
  int sorted_indices[MAX_BONES_TEMP];
  if (!TopoSort(temp_bones, count, sorted_indices)) {
    return NULL;
  }

  // Create Skeleton
  Skeleton *skel = Skeleton_Create(count);

  // Add in sorted order
  for (int i = 0; i < count; i++) {
    int original_idx = sorted_indices[i];
    TempBone *tb = &temp_bones[original_idx];

    Transform2D t;
    t.x = tb->x;
    t.y = tb->y;
    t.rotation = tb->rot;
    t.length = tb->len;

    int parent_id = -1;
    // If not root, find the new index of the parent in the ALREADY ADDED bones
    if (strcmp(tb->parent_name, "None") != 0 &&
        strcmp(tb->parent_name, "NULL") != 0) {
      parent_id = Skeleton_FindBone(skel, tb->parent_name);
      // Should be guaranteed to find it by TopoSort logic
    }

    Skeleton_AddBone(skel, tb->name, parent_id, t);
  }

  return skel;
}
