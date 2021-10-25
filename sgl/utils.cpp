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

void transformVertex(const float *mat, Vertex* v) {
  Vertex tmp = {mat[0] * v->x + mat[4] * v->y + mat[8] * v->z + mat[12] * v->w,
                mat[1] * v->x + mat[5] * v->y + mat[9] * v->z + mat[13] * v->w,
                mat[2] * v->x + mat[6] * v->y + mat[10] * v->z + mat[14] * v->w,
                mat[3] * v->x + mat[7] * v->y + mat[11] * v->z + mat[15] * v->w};
  v->x = tmp.x;
  v->y = tmp.y;
  v->z = tmp.z;
  v->w = tmp.w;
}

void matrixTranslate(float *target, Vertex* t) {
    target[12] += target[0] * t->x + target[4] * t->y + target[8] * t->z;
    target[13] += target[1] * t->x + target[5] * t->y + target[9] * t->z;
    target[14] += target[2] * t->x + target[6] * t->y + target[10] * t->z;
}

void matrixScale(float *target, Vertex* s) {

  for (int i = 0; i < 3; i += 1) {
    target[i] *= s->x;
    target[i + 4] *= s->y;
    target[i + 8] *= s->z;
  }
}

void matrixRotate(float *target, float angle, float cx, float cy) {}


bool checkFidelityToArc(float fi, float r, int x, int y) {
    // use thales's theorem to compute an angle from the x axis to the point on the circle
    float b = sqrt(pow(2, x - r) + y * y);
    //std::cout << b << ", r " << r << ", b/2r " << b / (2 * r) << std::endl;
    float alpha = acos(b / (2 * r));
    float pi = acos(0.0) * 2;
    // by using the properties of the isosceles triangle, the seocnd angle equals to alpha and the angle we are looking for is 
    // pi - alpha - alpha by the properties of an triangle
    float theta = pi - 2 * alpha;
    //std::cout << "x " << x << ", y " << y << ", r " << r << std::endl;
    if (y < 0)
        theta = 2 * pi - theta;

    std::cout << "theta " << theta / pi * 180 << ", fi " << fi/pi*180 << ", alpha " << alpha / pi * 180 << std::endl;
    if (theta <= fi)
        return true;
    return false;
}
