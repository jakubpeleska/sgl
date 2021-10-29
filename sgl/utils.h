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

struct Line {
  int y_min, y_max;
  float x, deltaX, z, deltaZ, z0, z1, z_step;  // slope = (By - Ay) / (Bx - Ax) == 1 / deltaX
  Line* next;
};

bool compareLines(Line left, Line right);
void lineInsert(Line** head, Line* insert);
void lineRemove(Line** head, Line* remove);
void lineSort(Line** head, int count);
//---------------------------------------------------------------------------
// Matrix operations
//---------------------------------------------------------------------------
void loadIdentity(float *target);
void matrixMult(float *target, const float *A, const float *B);
void multVertex(const float *mat, Vertex* v);
void matrixTranslate(float *target, Vertex* t);
void matrixScale(float *target, Vertex* s);
void matrixRotate(float *target, float angle, float cx, float cy);
/// <summary>
/// Use the Thales's theorem to indicate whether a point lies on the arc or not.
/// </summary>
/// <param name="fi">Angle that indicates the maximum angle of the arc.</param>
/// <param name="r">Radius of the arc</param>
/// <param name="x">X coordinate of the checked point</param>
/// <param name="y">Y coordinate of the checked pint</param>
/// <returns></returns>
bool checkFidelityToArc(float fi, float r, int x, int y);