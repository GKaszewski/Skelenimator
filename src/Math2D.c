#include "Math2D.h"
#include <math.h>

Matrix2D Mat2D_Identity(void) {
  Matrix2D m = {1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f};
  return m;
}

Matrix2D Mat2D_FromTransform(Transform2D t) {
  float c = cosf(t.rotation);
  float s = sinf(t.rotation);

  // Rotation * Translation (Standard 2D affine)
  // [ cos  -sin   x ]
  // [ sin   cos   y ]
  // [  0     0    1 ]

  Matrix2D m;
  m.m00 = c;
  m.m01 = -s;
  m.m02 = t.x;
  m.m10 = s;
  m.m11 = c;
  m.m12 = t.y;
  m.m20 = 0.0f;
  m.m21 = 0.0f;
  m.m22 = 1.0f;

  return m;
}

Matrix2D Mat2D_Multiply(Matrix2D a, Matrix2D b) {
  Matrix2D r;

  r.m00 = a.m00 * b.m00 + a.m01 * b.m10 + a.m02 * b.m20;
  r.m01 = a.m00 * b.m01 + a.m01 * b.m11 + a.m02 * b.m21;
  r.m02 = a.m00 * b.m02 + a.m01 * b.m12 + a.m02 * b.m22;

  r.m10 = a.m10 * b.m00 + a.m11 * b.m10 + a.m12 * b.m20;
  r.m11 = a.m10 * b.m01 + a.m11 * b.m11 + a.m12 * b.m21;
  r.m12 = a.m10 * b.m02 + a.m11 * b.m12 + a.m12 * b.m22;

  r.m20 = a.m20 * b.m00 + a.m21 * b.m10 + a.m22 * b.m20;
  r.m21 = a.m20 * b.m01 + a.m21 * b.m11 + a.m22 * b.m21;
  r.m22 = a.m20 * b.m02 + a.m21 * b.m12 + a.m22 * b.m22;

  return r;
}

void Mat2D_TransformPoint(Matrix2D m, float *x, float *y) {
  float nx = m.m00 * (*x) + m.m01 * (*y) + m.m02;
  float ny = m.m10 * (*x) + m.m11 * (*y) + m.m12;
  *x = nx;
  *y = ny;
}
