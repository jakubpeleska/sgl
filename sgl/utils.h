#pragma once
//---------------------------------------------------------------------------
// Static data
//---------------------------------------------------------------------------

/// Identity matrix 4x4
static const float identity4x4[] = {1, 0, 0, 0, 0, 1, 0, 0,
                                    0, 0, 1, 0, 0, 0, 0, 1};

//---------------------------------------------------------------------------
// Structures
//---------------------------------------------------------------------------

struct Color {
  float r, g, b, a;
};

struct Vertex {
  float x, y, z, w;
};

struct Viewport {
  int x, y, widthHalf, heightHalf;
};

//---------------------------------------------------------------------------
// Matrix operations
//---------------------------------------------------------------------------
void loadIdentity(float *target);
void matrixMult(float *target, const float *A, const float *B);
Vertex transformVertex(const float *mat, const Vertex v);
void matrixTranslate(float *target, Vertex t);
void matrixScale(float *target, Vertex s);
void matrixRotate(float *target, float angle, float cx, float cy);
