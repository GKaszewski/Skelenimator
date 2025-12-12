#ifndef MATH2D_H
#define MATH2D_H

#include <math.h>

typedef struct {
  float x;
  float y;
  float rotation; // Radians
  float length;
} Transform2D;

typedef struct {
  float m00, m01, m02;
  float m10, m11, m12;
  float m20, m21, m22;
} Matrix2D;

// Identity Matrix
Matrix2D Mat2D_Identity(void);

// Create Matrix from Transform2D
// Translation * Rotation
Matrix2D Mat2D_FromTransform(Transform2D t);

// Multiply two matrices (Result = A * B)
Matrix2D Mat2D_Multiply(Matrix2D a, Matrix2D b);

// Transform a point by a matrix
void Mat2D_TransformPoint(Matrix2D m, float *x, float *y);

#endif // MATH2D_H
