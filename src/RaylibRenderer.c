#include "Renderer.h"
#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>
#include <stdlib.h>

// Helper to convert Matrix2D to Raylib Matrix
// Raylib Matrix is 4x4 (column-major in memory like OpenGL, but struct members
// are m0, m4, m8...) Math2D is row-major logic in our multiply?, let's check
// Math2D.c. My Math2D.c multiply is standard row-vector * matrix or matrix *
// column-vector? Mat2D_FromTransform: [ c -s x ] [ s  c y ] [ 0  0 1 ] This is
// standard 2D affine. Raylib Matrix struct: float m0, m4, m8, m12;  // Matrix
// first column (m0, m4, m8, m12) float m1, m5, m9, m13;  // Matrix second
// column (m1, m5, m9, m13)
// ...
// Actually raylib uses OpenGL style 4x4 matrix storage.

static Matrix ConvertMatrix(Matrix2D m2d) {
  Matrix m = {0};

  // Mapping 3x3 affine to 4x4
  // m2d:
  // 00 01 02
  // 10 11 12
  // 20 21 22 (usually 0 0 1)

  // Raylib (OpenGL style, column-major storage):
  // m0  m4  m8  m12
  // m1  m5  m9  m13
  // m2  m6  m10 m14
  // m3  m7  m11 m15

  // We map x->x, y->y, z->z (identity)

  m.m0 = m2d.m00;
  m.m4 = m2d.m01;
  m.m8 = 0.0f;
  m.m12 = m2d.m02; // x translation
  m.m1 = m2d.m10;
  m.m5 = m2d.m11;
  m.m9 = 0.0f;
  m.m13 = m2d.m12; // y translation
  m.m2 = 0.0f;
  m.m6 = 0.0f;
  m.m10 = 1.0f;
  m.m14 = 0.0f;
  m.m3 = 0.0f;
  m.m7 = 0.0f;
  m.m11 = 0.0f;
  m.m15 = 1.0f;

  return m;
}

void Renderer_Init(int width, int height, const char *title) {
  InitWindow(width, height, title);
  SetTargetFPS(60);
}

void Renderer_BeginFrame(void) {
  BeginDrawing();
  ClearBackground(RAYWHITE);
}

void Renderer_EndFrame(void) { EndDrawing(); }

void Renderer_DrawLine(float x1, float y1, float x2, float y2,
                       uint32_t color_hex) {
  // Hex to Color
  // 0xRRGGBBAA
  unsigned char r = (color_hex >> 24) & 0xFF;
  unsigned char g = (color_hex >> 16) & 0xFF;
  unsigned char b = (color_hex >> 8) & 0xFF;
  unsigned char a = (color_hex) & 0xFF;

  DrawLine((int)x1, (int)y1, (int)x2, (int)y2, (Color){r, g, b, a});
}

void Renderer_DrawSprite(int texture_id, Matrix2D transform) {
  // For this simple implementation, we might not have actual textures loaded
  // yet. If texture_id is just a placeholder, we can draw a rectangle or use a
  // default texture. Assuming texture_id 0 is nothing or default.

  // Using rlgl directly for matrix transform is cleaner than DrawTexturePro if
  // we have a full matrix. Or we can use DrawTexturePro but we have to
  // decompose the matrix. Easier: rlPushMatrix, rlMultMatrixf, DrawTexture,
  // rlPopMatrix.

  Matrix mat = ConvertMatrix(transform);

  rlPushMatrix();
  rlMultMatrixf((float *)&mat); // Matrix is float[16] in struct

  // Draw a placeholder quad if no texture system yet
  // Centered at 0,0 locally
  DrawRectangle(-5, -5, 10, 10, RED);

  rlPopMatrix();
}

void Renderer_DrawMesh(float *vertices, int v_count, unsigned short *indices,
                       int i_count, int texture_id, int wireframe) {
  // Raylib's rlgl module is suitable for immediate mode style drawing of
  // indexed meshes. vertices format from Skinning.h is {x, y, u, v, ...} But
  // here we receive raw float buffer. Wait, Skinning.h defines Vertex struct.
  // The interface in Renderer.h asked for float*.
  // Let's assume the caller passes Vertex* packed as float*.
  // Vertex struct layout: x, y, u, v, bone_ids[4], weights[4].
  // Stride is sizeof(Vertex).

  // We only need pos and texcoord for drawing.
  // Stride = 2 float (POS) + 2 float (UV) + 4 int (B) + 4 float (W)
  // sizeof(float)*2 + sizeof(float)*2 + sizeof(int)*4 + sizeof(float)*4 =
  // 8+8+16+16 = 48 bytes. Wait, let's verify alignment. struct Vertex { float
  // x,y; float u,v; int b[4]; float w[4]; } standard packing usually 4-byte
  // aligned. 4+4+4+4 + 16 + 16 = 48 bytes.

  int stride = 48; // Estimate based on struct.

  // Enable Texture?
  // If texture_id is provided, bind it. Otherwise unbind (0).
  rlSetTexture(texture_id);

  if (wireframe) {
    rlEnableWireMode();
  }

  rlBegin(RL_TRIANGLES);
  rlColor4ub(100, 100, 100, 255); // Darker Gray for contrast

  for (int i = 0; i < i_count; i++) {
    int idx = indices[i];

    // Pointer arithmetic on byte level
    unsigned char *ptr = (unsigned char *)vertices + (idx * stride);
    float *fptr = (float *)ptr;

    float x = fptr[0];
    float y = fptr[1];
    float u = fptr[2];
    float v = fptr[3];

    rlTexCoord2f(u, v);
    rlVertex2f(x, y);
  }
  rlEnd();
}

void Renderer_Close(void) { CloseWindow(); }
