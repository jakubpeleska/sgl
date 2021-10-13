#include "utils.h"

#include <cstring>

void loadIdentity(float *target) {
  memcpy(target, identity4x4, 16 * sizeof(float));
}

void matrixMult(float *target, const float *A, const float *B) {
  int lineSize = 4;
  float sum;
  for (int col = 0; col < lineSize; col += 1) {
    for (int row = 0; row < lineSize; row += 1) {
      sum = 0;
      for (int c = 0; c < lineSize; c += 1) {
        sum += A[row + c * lineSize] * B[col * lineSize + c];
      }
      target[row * lineSize + col] = sum;
    }
  }
}

Vertex transformVertex(const float *mat, const Vertex v) {
  return {mat[0] * v.x + mat[4] * v.y + mat[8] * v.z + mat[12] * v.w,
          mat[1] * v.x + mat[5] * v.y + mat[9] * v.z + mat[13] * v.w,
          mat[2] * v.x + mat[6] * v.y + mat[10] * v.z + mat[14] * v.w,
          mat[3] * v.x + mat[7] * v.y + mat[11] * v.z + mat[15] * v.w};
}

void matrixTranslate(float *target, Vertex t) {
  target[12] += target[0] * t.x + target[4] * t.y + target[8] * t.z;
  target[13] += target[1] * t.x + target[5] * t.y + target[9] * t.z;
  target[14] += target[2] * t.x + target[6] * t.y + target[10] * t.z;
}

void matrixScale(float *target, Vertex s) {
  for (int i = 0; i < 3; i += 1) {
    target[i] *= s.x;
    target[i + 4] *= s.y;
    target[i + 7] *= s.z;
  }
}

void matrixRotate(float *target, float angle, float cx, float cy) {}
