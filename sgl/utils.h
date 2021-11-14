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

struct vec4 {
  float x, y, z, w;
};

struct vec3 {
    float x, y, z;
    vec3() : x(0.0), y(0.0), z(0.0) {}
    vec3(float x, float y, float z) : x(x), y(y), z(z) {}
    vec3(const vec3& v) : x(v.x), y(v.y), z(v.z) {}
    vec3(const vec4& v) : x(v.x), y(v.y), z(v.z) {}
    vec3 operator +(const vec3& v) const;
    vec3 operator -(const vec3& v) const;
    vec3 operator *(const float s) const;
};

struct vec2 {
    float x, y;
    vec2() : x(0.0), y(0.0) {}
    vec2(float x, float y) : x(x), y(y) {}
    vec2(const vec2& v) : x(v.x), y(v.y) {}
    vec2(const vec3& v) : x(v.x), y(v.y) {}
    vec2(const vec4& v) : x(v.x), y(v.y) {}
    vec2 operator +(const vec2& v) const;
    vec2 operator -(const vec2& v) const;
    vec2 operator *(const float s) const;
};

struct Viewport {
  int x, y, widthHalf, heightHalf;
};

struct Line {
  int y_min, y_max;
  float x, deltaX, z, deltaZ;  // slope = (By - Ay) / (Bx - Ax) == 1 / deltaX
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
void multVertex(const float *mat, vec4& v);
void matrixTranslate(float *target, vec4& t);
void matrixScale(float *target, vec4* s);
void matrixRotate(float *target, float angle, float cx, float cy);
float dot(const vec4& v1, const vec4&v2);
float dot(const vec3& v1, const vec3& v2);
vec3 cross(const vec3& v1, const vec3& v2);
void reflectedDirection(const vec4& normal, const vec4& in, vec4 & out);
void refractedDirection(const vec4& normal, const vec4& in, vec4& out, float ior);
float reflectivity(float cosTheta, float ior);
float transmissivity(float cosTheta, float ior);
int inverse(float* x);
void adj(float* matrix, float* adjMat);
float determinant(float* matrix, int deg);