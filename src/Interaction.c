#include "Interaction.h"
#include <float.h>
#include <math.h>

static float DistToSegmentSquared(float px, float py, float x1, float y1,
                                  float x2, float y2) {
  float l2 = (x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1);
  if (l2 == 0)
    return (px - x1) * (px - x1) + (py - y1) * (py - y1);

  float t = ((px - x1) * (x2 - x1) + (py - y1) * (y2 - y1)) / l2;
  if (t < 0)
    t = 0;
  if (t > 1)
    t = 1;

  float qx = x1 + t * (x2 - x1);
  float qy = y1 + t * (y2 - y1);

  return (px - qx) * (px - qx) + (py - qy) * (py - qy);
}

int Skeleton_GetBoneAt(Skeleton *skel, float mx, float my, float threshold) {
  if (!skel)
    return -1;

  int closest_idx = -1;
  float min_dist_sq = threshold * threshold;

  for (int i = 0; i < skel->count; i++) {
    Bone *b = &skel->bones[i];

    // Start point is origin transformed by global matrix
    float sx = 0, sy = 0;
    Mat2D_TransformPoint(b->global_matrix, &sx, &sy);

    // End point is (length, 0) transformed by global matrix
    float ex = b->local_transform.length, ey = 0;
    Mat2D_TransformPoint(b->global_matrix, &ex, &ey);

    float dist_sq = DistToSegmentSquared(mx, my, sx, sy, ex, ey);

    if (dist_sq < min_dist_sq) {
      min_dist_sq = dist_sq;
      closest_idx = i;
    }
  }

  return closest_idx;
}
