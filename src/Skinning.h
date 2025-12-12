#ifndef SKINNING_H
#define SKINNING_H

#include "Skeleton.h"

#define MAX_BONE_WEIGHTS 4

typedef struct {
  float x, y;                      // Position
  float u, v;                      // Texture coordinates
  int bone_ids[MAX_BONE_WEIGHTS];  // Indices into Skeleton->bones
  float weights[MAX_BONE_WEIGHTS]; // Normalized 0..1
} Vertex;

typedef struct {
  Vertex *vertices;
  int vertex_count;
  unsigned short *indices; // Triangle indices
  int index_count;
} SkinMesh;

typedef struct {
  Matrix2D *inverse_bind_matrices; // One per bone in skeleton
  int bone_count;
} SkinBindings;

// Mesh Management
SkinMesh *Mesh_Create(int v_count, int i_count);
void Mesh_Destroy(SkinMesh *mesh);

// procedural generation
SkinMesh *Mesh_CreateGrid(int width, int height, int cols, int rows);

// Skinning Setup
SkinBindings *Skin_CreateBindings(Skeleton *skel);
void Skin_DestroyBindings(SkinBindings *bind);
void Skin_AutoWeightBlur(
    SkinMesh *mesh,
    Skeleton *skel); // Helper to smooth weights? Or simple distance? Let's
                     // stick to simple distance first.
void Skin_AutoWeight(SkinMesh *mesh, Skeleton *skel);

// Per-frame Update
// source: Bind pose mesh data (positions relative to bind space? No, usually
// model space, and we inverse transform). Actually: Vertex is in Model Space.
// v' = Sum(w_i * GlobalBone_i * InverseBind_i) * v
void Skin_UpdateMesh(SkinMesh *source, SkinMesh *target, Skeleton *skel,
                     SkinBindings *bind);

#endif // SKINNING_H
