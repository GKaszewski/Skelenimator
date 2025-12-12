#ifndef RENDERER_H
#define RENDERER_H

#include "Math2D.h"
#include <stdint.h>

// Initialize the renderer window
void Renderer_Init(int width, int height, const char *title);

// Begin frame drawing
void Renderer_BeginFrame(void);

// End frame drawing
void Renderer_EndFrame(void);

// Draw a line
void Renderer_DrawLine(float x1, float y1, float x2, float y2,
                       uint32_t color_hex);

// Draw a sprite/texture
// texture_id: Internal ID managed by the renderer
// transform: 2D transform matrix
void Renderer_DrawSprite(int texture_id, Matrix2D transform);

// Draw a deformed mesh
// vertices: Array of float {x,y,u,v}
// indices: Array of unsigned short
void Renderer_DrawMesh(float *vertices, int v_count, unsigned short *indices,
                       int i_count, int texture_id, int wireframe);

// Clean up renderer resources
void Renderer_Close(void);

#endif // RENDERER_H
