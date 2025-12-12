#include "Skinning.h"
#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

SkinMesh *Mesh_Create(int v_count, int i_count) {
  SkinMesh *m = (SkinMesh *)malloc(sizeof(SkinMesh));
  if (!m)
    return NULL;

  m->vertices = (Vertex *)malloc(sizeof(Vertex) * v_count);
  m->indices = (unsigned short *)malloc(sizeof(unsigned short) * i_count);
  m->vertex_count = v_count;
  m->index_count = i_count;

  if (!m->vertices || !m->indices) {
    if (m->vertices)
      free(m->vertices);
    if (m->indices)
      free(m->indices);
    free(m);
    return NULL;
  }
  return m;
}

void Mesh_Destroy(SkinMesh *mesh) {
  if (mesh) {
    if (mesh->vertices)
      free(mesh->vertices);
    if (mesh->indices)
      free(mesh->indices);
    free(mesh);
  }
}

// Generate a simple grid mesh
SkinMesh *Mesh_CreateGrid(int width, int height, int cols, int rows) {
  int v_count = (cols + 1) * (rows + 1);
  int i_count = cols * rows * 6;

  SkinMesh *m = Mesh_Create(v_count, i_count);
  if (!m)
    return NULL;

  float dx = (float)width / cols;
  float dy = (float)height / rows;
  float du = 1.0f / cols;
  float dv = 1.0f / rows;

  for (int y = 0; y <= rows; y++) {
    for (int x = 0; x <= cols; x++) {
      int idx = y * (cols + 1) + x;
      m->vertices[idx].x = x * dx;
      m->vertices[idx].y = y * dy;
      m->vertices[idx].u = x * du;
      m->vertices[idx].v = y * dv;

      // Init weights
      for (int k = 0; k < MAX_BONE_WEIGHTS; k++) {
        m->vertices[idx].bone_ids[k] = -1;
        m->vertices[idx].weights[k] = 0.0f;
      }
    }
  }

  int idx = 0;
  for (int y = 0; y < rows; y++) {
    for (int x = 0; x < cols; x++) {
      int tl = y * (cols + 1) + x;
      int tr = tl + 1;
      int bl = (y + 1) * (cols + 1) + x;
      int br = bl + 1;

      m->indices[idx++] = tl;
      m->indices[idx++] = bl;
      m->indices[idx++] = tr;

      m->indices[idx++] = tr;
      m->indices[idx++] = bl;
      m->indices[idx++] = br;
    }
  }

  return m;
}

SkinBindings *Skin_CreateBindings(Skeleton *skel) {
  SkinBindings *sb = (SkinBindings *)malloc(sizeof(SkinBindings));
  sb->bone_count = skel->count;
  sb->inverse_bind_matrices =
      (Matrix2D *)malloc(sizeof(Matrix2D) * skel->count);

  // Calculate Inverse Bind Matrices (Inverse of current Global Matrices)
  // We assume the skeleton is currently in Bind Pose when this is called.
  for (int i = 0; i < skel->count; i++) {
    // Invert global matrix
    // 2D Affine Inverse:
    // [ R  T ]^-1 = [ R^T  -R^T * T ]
    // Our Matrix2D struct is general 3x3 but we only use affine 2D.
    // Let's implement general 3x3 inverse or specialized? specialized is
    // safer/faster. Wait, standard Matrix2D_Inverse? Let's add it locally or to
    // Math2D? For now, let's implement the specialized affine inverse here.

    Matrix2D m = skel->bones[i].global_matrix;

    // Determinant of upper-left 2x2
    float det = m.m00 * m.m11 - m.m01 * m.m10;
    if (fabs(det) < 0.0001f)
      det = 1.0f; // Safety
    float invDet = 1.0f / det;

    Matrix2D inv;
    inv.m00 = m.m11 * invDet;
    inv.m01 = -m.m01 * invDet;
    inv.m02 = (m.m01 * m.m12 - m.m11 * m.m02) * invDet;

    inv.m10 = -m.m10 * invDet;
    inv.m11 = m.m00 * invDet;
    inv.m12 = (m.m10 * m.m02 - m.m00 * m.m12) * invDet;

    inv.m20 = 0;
    inv.m21 = 0;
    inv.m22 = 1;

    sb->inverse_bind_matrices[i] = inv;
  }

  return sb;
}

void Skin_DestroyBindings(SkinBindings *bind) {
  if (bind) {
    if (bind->inverse_bind_matrices)
      free(bind->inverse_bind_matrices);
    free(bind);
  }
}

// Distance from point to line segment
static float DistSqSegment(float px, float py, float x1, float y1, float x2,
                           float y2) {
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

void Skin_AutoWeight(SkinMesh *mesh, Skeleton *skel) {
  for (int v = 0; v < mesh->vertex_count; v++) {
    float vx = mesh->vertices[v].x;
    float vy = mesh->vertices[v].y;

    // Find closest bone(s)
    // Simple strategy: Closest bone gets 1.0 weight (Rigid binding)
    // Or 2 closest bones blend? Let's do a simple 1/distance^2 blend for "Soft"
    // skinning.

    float weights[128]; // Max bones temp?
    int indices[128];
    int count = skel->count;
    if (count > 128)
      count = 128; // safe clamp

    float total_weight = 0;

    for (int b = 0; b < count; b++) {
      Bone *bone = &skel->bones[b];

      // Bone Segment in Global Space (Bind Pose)
      float sx = 0, sy = 0;
      Mat2D_TransformPoint(bone->global_matrix, &sx, &sy);
      float ex = bone->local_transform.length, ey = 0;
      Mat2D_TransformPoint(bone->global_matrix, &ex, &ey);

      float d2 = DistSqSegment(vx, vy, sx, sy, ex, ey);

      // Weight = 1 / (d^2 + epsilon)
      // Power of 4 for sharper falloff?
      float w = 1.0f / (d2 * d2 + 1.0f);
      weights[b] = w;
      indices[b] = b;
      total_weight += w;
    }

    // Pick top 4? Or just normalize all? For structure we only have 4 slots.
    // Let's sort to find top 4.
    // Bubble sort 4 times is enough.

    int best_bones[4] = {-1, -1, -1, -1};
    float best_weights[4] = {0, 0, 0, 0};

    for (int k = 0; k < 4; k++) {
      float max_w = -1.0f;
      int max_idx = -1;

      for (int b = 0; b < count; b++) {
        if (weights[b] > max_w) {
          max_w = weights[b];
          max_idx = b;
        }
      }

      if (max_idx != -1) {
        best_bones[k] = max_idx;
        best_weights[k] = max_w;
        weights[max_idx] = -1.0f; // Already picked
      }
    }

    // Normalize top 4
    float sum = 0;
    for (int k = 0; k < 4; k++)
      sum += best_weights[k];
    if (sum > 0) {
      for (int k = 0; k < 4; k++)
        best_weights[k] /= sum;
    }

    for (int k = 0; k < 4; k++) {
      mesh->vertices[v].bone_ids[k] = best_bones[k];
      mesh->vertices[v].weights[k] = best_weights[k];
    }
  }
}

void Skin_UpdateMesh(SkinMesh *source, SkinMesh *target, Skeleton *skel,
                     SkinBindings *bind) {
  if (source->vertex_count != target->vertex_count)
    return;

  // Precompute combined matrices for each bone: (Global * InvBind)
  // Max bones is not defined in header but system usually small.
  // Let's alloc temp array.
  Matrix2D *skin_matrices = (Matrix2D *)malloc(sizeof(Matrix2D) * skel->count);

  for (int i = 0; i < skel->count; i++) {
    skin_matrices[i] = Mat2D_Multiply(skel->bones[i].global_matrix,
                                      bind->inverse_bind_matrices[i]);
  }

  for (int v = 0; v < source->vertex_count; v++) {
    Vertex *src = &source->vertices[v];
    Vertex *dst = &target->vertices[v];

    float res_x = 0, res_y = 0;

    for (int k = 0; k < MAX_BONE_WEIGHTS; k++) {
      int b_idx = src->bone_ids[k];
      float w = src->weights[k];

      if (b_idx != -1 && w > 0.0001f) {
        float vx = src->x;
        float vy = src->y;

        Mat2D_TransformPoint(skin_matrices[b_idx], &vx, &vy);

        res_x += vx * w;
        res_y += vy * w;
      }
    }

    dst->x = res_x;
    dst->y = res_y;
    // UVs stay same
    dst->u = src->u;
    dst->v = src->v;
  }

  free(skin_matrices);
}
