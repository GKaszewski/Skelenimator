#include "Interaction.h"
#include "Loader.h"
#include "Renderer.h"
#include "Skeleton.h"
#include "Skinning.h" // Added for skinning functions
#include <raylib.h>   // Needed for Input key codes
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
  if (argc < 2) {
    printf("Usage: %s <bones.txt>\n", argv[0]);
    return 1;
  }

  Renderer_Init(800, 600, "Skelenimator C99");

  Skeleton *skel = Skeleton_LoadFromFile(argv[1]);
  if (!skel) {
    printf("Failed to load skeleton from %s\n", argv[1]);
    Renderer_Close();
    return 1;
  }

  // Skinning Setup
  // 1. Create Mesh (Grid) coverage 800x600? Or just centered on skeleton?
  // Let's make a grid that covers the screen for now to verify.
  // 20x20 grid
  SkinMesh *bind_mesh = Mesh_CreateGrid(800, 600, 20, 20);
  SkinMesh *pose_mesh = Mesh_CreateGrid(800, 600, 20, 20);

  // 2. Bind Pose
  // Skeleton should be in rest pose when loaded.
  SkinBindings *bindings = Skin_CreateBindings(skel);

  // 3. Auto Weight
  Skin_AutoWeight(bind_mesh, skel);

  int selected_bone_idx = -1;
  int show_wireframe = 1; // Default to wireframe to see the grid better

  while (!WindowShouldClose()) {
    // Update Input
    if (IsKeyPressed(KEY_W)) {
      show_wireframe = !show_wireframe;
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
      Vector2 m = GetMousePosition();
      selected_bone_idx = Skeleton_GetBoneAt(skel, m.x, m.y, 10.0f);
    }

    if (selected_bone_idx != -1) {
      float rot_speed = 0.05f;
      if (IsKeyDown(KEY_RIGHT)) {
        skel->bones[selected_bone_idx].local_transform.rotation += rot_speed;
      }
      if (IsKeyDown(KEY_LEFT)) {
        skel->bones[selected_bone_idx].local_transform.rotation -= rot_speed;
      }
    }

    // Update Skeleton
    Skeleton_Update(skel);

    // Update Skinning
    Skin_UpdateMesh(bind_mesh, pose_mesh, skel, bindings);

    // Draw
    Renderer_BeginFrame();

    // Draw Mesh
    // Using Texture ID 0 (None)
    Renderer_DrawMesh((float *)pose_mesh->vertices, pose_mesh->vertex_count,
                      pose_mesh->indices, pose_mesh->index_count, 0,
                      show_wireframe);

    // Draw Bones on top for debug
    for (int i = 0; i < skel->count; i++) {
      Bone *b = &skel->bones[i];

      float sx = 0, sy = 0;
      Mat2D_TransformPoint(b->global_matrix, &sx, &sy);

      float ex = b->local_transform.length, ey = 0;
      Mat2D_TransformPoint(b->global_matrix, &ex, &ey);

      uint32_t color = 0xFF0000FF; // Red
      if (i == selected_bone_idx) {
        color = 0x00FF00FF; // Green
      }

      Renderer_DrawLine(sx, sy, ex, ey, color);

      // Draw joint
      Renderer_DrawLine(sx - 2, sy - 2, sx + 2, sy + 2, 0x0000FFFF);
    }

    DrawText("Click: Select. Arrows: Rotate. W: Toggle Wireframe", 10, 10, 20,
             DARKGRAY);
    DrawText(TextFormat("Wireframe: %s", show_wireframe ? "ON" : "OFF"), 10, 30,
             20, show_wireframe ? GREEN : RED);

    if (selected_bone_idx != -1) {
      DrawText(TextFormat("Selected: %s", skel->bones[selected_bone_idx].name),
               10, 50, 20, BLACK);
    }

    Renderer_EndFrame();
  }

  Skin_DestroyBindings(bindings);
  Mesh_Destroy(bind_mesh);
  Mesh_Destroy(pose_mesh);
  Skeleton_Destroy(skel);
  Renderer_Close();

  return 0;
}
