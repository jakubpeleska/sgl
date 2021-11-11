#include "utils.h"

#include <cstring>
#include <cmath>
#include <iostream>


#define MATRIX_LINE_SIZE 4

bool compareLines(Line left, Line right) {
  return left.y_min == right.y_min ? left.y_max < right.y_max : left.y_min < right.y_min;
}

void lineInsert(Line** head, Line* insert)
{
  Line* current;
  if (*head == nullptr || (*head)->x >= insert->x) {
    insert->next = *head;
    *head = insert;
  }
  else {
    current = *head;
    while (current->next != nullptr && current->next->x < insert->x) {
      current = current->next;
    }
    insert->next = current->next;
    current->next = insert;
  }
}

void lineRemove(Line** head, Line* remove)
{
  Line* current;
  if (*head == nullptr) {
    return;
  }
  else if (*head == remove) {
    *head = (*head)->next;
  }
  else {
    current = *head;
    while (current->next != remove) {
      current = current->next;
      if (current == nullptr) return;
    }
    current->next = remove->next;
    remove->next = nullptr;
  }
}

void lineSort(Line** head, int count)
{
  if (head == nullptr || count <= 0) return;
  Line* current, * t, * next, *previous;
  int i, j;
  bool swapped;
  for (i = 0; i < count - 1; i++) {
    current = *head;
    previous = nullptr;
    swapped = false;
    for (j = 0; j < count - i - 1; j++) {
      next = current->next;
      if (current->x > next->x) {
        t = next->next;
        next->next = current;
        current->next = t;
        if (previous == nullptr) {
          *head = next;
        }
        else {
          previous->next = next;
        }
        swapped = true;
        previous = next;
      }
      else {
        previous = current;
        current = current->next;
      }
    }
    if (!swapped) break;
  }
}

void loadIdentity(float *target) {
  memcpy(target, identity4x4, 16 * sizeof(float));
}

void matrixMult(float *target, const float *C, const float *M) {
  float sum;
  for (int col = 0; col < MATRIX_LINE_SIZE; col += 1) {
      for (int row = 0; row < MATRIX_LINE_SIZE; row += 1) {
          sum = 0;
          for (int i = 0; i < MATRIX_LINE_SIZE; i += 1) {
              sum += C[row + i * MATRIX_LINE_SIZE] * M[i + col * MATRIX_LINE_SIZE];
          }
          target[row + MATRIX_LINE_SIZE * col] = sum;
      }
  }
}

void multVertex(const float *mat, Vertex& v) {
  Vertex tmp = {mat[0] * v.x + mat[4] * v.y + mat[8] * v.z + mat[12] * v.w,
                mat[1] * v.x + mat[5] * v.y + mat[9] * v.z + mat[13] * v.w,
                mat[2] * v.x + mat[6] * v.y + mat[10] * v.z + mat[14] * v.w,
                mat[3] * v.x + mat[7] * v.y + mat[11] * v.z + mat[15] * v.w};
  v.x = tmp.x;
  v.y = tmp.y;
  v.z = tmp.z;
  v.w = tmp.w;
}

void matrixTranslate(float *target, Vertex& t) {
    target[12] += target[0] * t.x + target[4] * t.y + target[8] * t.z;
    target[13] += target[1] * t.x + target[5] * t.y + target[9] * t.z;
    target[14] += target[2] * t.x + target[6] * t.y + target[10] * t.z;
}

void matrixScale(float *target, Vertex* s) {

  for (int i = 0; i < 3; i += 1) {
    target[i] *= s->x;
    target[i + 4] *= s->y;
    target[i + 8] *= s->z;
  }
}

void matrixRotate(float *target, float angle, float cx, float cy) {}

float dot(const Vertex& v1, const Vertex& v2) 
{
    return (v1.x * v2.x + v1.y * v2.y + v1.z * v2.z) / (sqrt(v1.x * v1.x + v1.y * v1.y + v1.z * v1.z) * sqrt(v2.x * v2.x + v2.y * v2.y + v2.z * v2.z));
}

void reflectedDirection(const Vertex& normal, const Vertex& in, Vertex& out)
{
    float scalar = 2 * dot(in, normal);
    out.x = in.x - scalar * normal.x;
    out.y = in.y - scalar * normal.y;
    out.z = in.z - scalar * normal.z;
}

void refractedDirection(const Vertex& normal, const Vertex& in, Vertex& out, float ior)
{
    float cosTheta = dot(normal, in);
    float scalar = sqrt(1 - ior * ior * (1 - cosTheta * cosTheta)) + ior * cosTheta;
    out.x = ior * in.x - scalar * normal.x;
    out.y = ior * in.y - scalar * normal.y;
    out.z = ior * in.z - scalar * normal.z;
}

float reflectivity(float cosTheta, float ior)
{
    float sinTheta = sin(acos(cosTheta)),
          iorCosTheta = ior * cosTheta,
          var = sqrt(1 - ior * ior * sinTheta * sinTheta);
    return powf((iorCosTheta - var)/(iorCosTheta + var), 2);
}

float transmissivity(float cosTheta, float ior)
{
    return 1 - reflectivity(cosTheta, ior);
}

void inverse(float* matrix, float * invMat)
{
    float det = determinant(matrix, 4);
    float adjMat[16];
    adj(matrix, adjMat);
    transposeMatrix(adjMat);
    for (int i = 0; i < 16; i+=1) {
        invMat[i] = adjMat[i] / det;
    }
}

float findCofactor(float* matrix, int row, int col)
{
    float cofactor;
    // prepare values for computing the determinant of 3x3 matrix with the diagonal rule
    float vals[6] = { 1.0, 1.0, 1.0, -1.0, -1.0, -1.0 };
    // get determinant of the remaining 3x3 matrix
    for (int c = 0; c < 4; c += 1) {
        int idx = 0;
        if (c == col) continue;
        for (int r = 0; r < 4; r += 1) {
            if (r == row) continue;
            vals[(idx - c) % 3] *= matrix[4 * (c + 1) + r];
            vals[(c + idx + 1) % 3] *= matrix[4 * (c + 1) + r];
            idx += 1;
        }
    }
    for (int i = 0; i < 6; i += 1) {
        cofactor += vals[i];
    }

    return cofactor;
}

void adj(float* matrix, float* adjMat)
{
    for (int c = 0; c < 4; c += 1) {
        int sign = pow(-1, c);
        for (int r = 0; r < 4; r += 1) {
            adjMat[4 * c + r] = sign * findCofactor(matrix, r, c);
            sign *= -1;
        }
    }
}

float determinant(float* matrix, int deg)
{
    float ret = 0, int sign = 1;
    for (int i = 0; i < 4; i += 1) { // go through the first column | indices 0,1,2,3
        float multiplier = matrix[i] * sign;
        sign *= -1;
        if (multiplier == 0.0)
            continue;
        // prepare values for computing the determinant of 3x3 matrix with the diagonal rule
        float vals[6] = {1.0, 1.0, 1.0, -1.0, -1.0, -1.0};
        // get determinant of the remaining 3x3 matrix
        for (int c = 0; c < 3; c += 1) {
            int idx = 0;
            for (int r = 0; r < 4; r += 1) {
                if (r == i) continue;
                vals[(idx - c) % 3] *= matrix[4 * (c + 1) + r];
                vals[(c + idx + 1) % 3] *= matrix[4 * (c + 1) + r];
                idx += 1;
            }
        }
        for (int i = 0; i < 6; i += 1) {
            ret += vals[i];
        }
    }
    return ret;
}

void transposeMatrix(float* matrix)
{
    for (int i = 0; i < 3; i+=1) {          // we do not need to do the last row, it is already switched when we get there
        for (int j = i + 1; j < 4; j += 1) {
            int idx1 = 4 * i + j, idx2 = 4 * j +i;
            float tmp = matrix[idx1];
            matrix[idx1] = matrix[idx2];
            matrix[idx2] = tmp;
        }
    }
}
