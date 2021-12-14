#pragma once
//---------------------------------------------------------------------------
// Static data
//---------------------------------------------------------------------------

#define MAX_RAY_RECURSION_DEPTH 8
#define INTERSECTION_ERROR 0.1
#define LIGHT_ERROR 0.999

/// Identity matrix 4x4
static const float identity4x4[] = {1, 0, 0, 0, 0, 1, 0, 0,
                                    0, 0, 1, 0, 0, 0, 0, 1};

//---------------------------------------------------------------------------
// Structures
//---------------------------------------------------------------------------

struct Color {
  float r, g, b;
};

struct vec4 {
  float x, y, z, w;
  vec4() : x(0.0), y(0.0), z(0.0), w(1) {}
  vec4(float x, float y, float z, float w) : x(x), y(y), z(z), w(w) {}
  vec4(const vec4& v) : x(v.x), y(v.y), z(v.z), w(v.w) {}
  vec4 operator +(const vec4& v) const;
  vec4 operator -(const vec4& v) const;
  vec4 operator *(const float s) const;
  vec4 operator /(const float s) const;
};

struct vec3 {
    float x, y, z;
    vec3() : x(0.0), y(0.0), z(0.0) {}
    vec3(float x, float y, float z) : x(x), y(y), z(z) {}
    vec3(const vec3& v) : x(v.x), y(v.y), z(v.z) {}
    vec3(const vec4& v) : x(v.x), y(v.y), z(v.z) {}
    vec3 operator +(const vec3& v) const;
    void operator +=(const vec3& v);
    vec3 operator -(const vec3& v) const;
    vec3 operator *(const float s) const;
    vec3 operator *(const vec3& v) const;
    vec3 operator /(const float s) const;
};

struct vec2 {
  float x, y;
  vec2() : x(0.0), y(0.0) {}
  vec2(float x, float y) : x(x), y(y) {}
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
void multVertex(const float* mat, vec3& _v);
void matrixTranslate(float *target, vec4& t);
void matrixScale(float *target, vec4* s);
void matrixRotate(float *target, float angle, float cx, float cy);
float dot(const vec4& v1, const vec4&v2);
float dot(const vec3& v1, const vec3& v2);
vec3 cross(const vec3& v1, const vec3& v2);
vec3 reflect(const vec3& normal, const vec3& in);
vec3 refract(const vec3& normal, const vec3& in, float ior);
float length(const vec3& v);
float distance(const vec3& a, const vec3& b);
vec3 refractedDirection(const vec3& normal, const vec3& in, float ior);
float reflectivity(float cosTheta, float ior);
float transmissivity(float cosTheta, float ior);
int inverse(float* x);
void fromHomogeneous(vec4* v);
void normalize(vec4* v);
void normalize(vec3* v);
vec4 normalize(vec4& v);
vec3 normalize(const vec3& v);
vec2 directionToUV(const vec3& normDir);
//---------------------------------------------------------------------------
// Other
//---------------------------------------------------------------------------

float clamp(float v, float l, float h);
vec3 randomPoint(const vec3& p, const vec3& vec1, const vec3& vec2);
float attenuationWithDistance(float d, const vec3& attenuation);


//---------------------------------------------------------------------------
// Debug
//---------------------------------------------------------------------------
void printMatrix(float* mat);
void printVec4(vec4 v);
void printVec3(vec3 v); 
void printVec2(vec2 v);