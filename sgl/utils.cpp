#include "utils.h"

#define _USE_MATH_DEFINES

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

void multVertex(const float *mat, vec4& v) {
  vec4 tmp = {mat[0] * v.x + mat[4] * v.y + mat[8] * v.z + mat[12] * v.w,
                mat[1] * v.x + mat[5] * v.y + mat[9] * v.z + mat[13] * v.w,
                mat[2] * v.x + mat[6] * v.y + mat[10] * v.z + mat[14] * v.w,
                mat[3] * v.x + mat[7] * v.y + mat[11] * v.z + mat[15] * v.w};
  v.x = tmp.x;
  v.y = tmp.y;
  v.z = tmp.z;
  v.w = tmp.w;
}

void multVertex(const float* mat, vec3& _v) {
  vec4 v = vec4(_v.x, _v.y, _v.z, 1);
  _v = { mat[0] * v.x + mat[4] * v.y + mat[8] * v.z + mat[12] * v.w,
                mat[1] * v.x + mat[5] * v.y + mat[9] * v.z + mat[13] * v.w,
                mat[2] * v.x + mat[6] * v.y + mat[10] * v.z + mat[14] * v.w};
}

void matrixTranslate(float *target, vec4& t) {
    target[12] += target[0] * t.x + target[4] * t.y + target[8] * t.z;
    target[13] += target[1] * t.x + target[5] * t.y + target[9] * t.z;
    target[14] += target[2] * t.x + target[6] * t.y + target[10] * t.z;
}

void matrixScale(float *target, vec4* s) {

  for (int i = 0; i < 3; i += 1) {
    target[i] *= s->x;
    target[i + 4] *= s->y;
    target[i + 8] *= s->z;
  }
}

void matrixRotate(float *target, float angle, float cx, float cy) {}

float dot(const vec4& v1, const vec4& v2) 
{
    return (v1.x * v2.x + v1.y * v2.y + v1.z * v2.z);
}

float dot(const vec3& v1, const vec3& v2)
{
    return (v1.x * v2.x + v1.y * v2.y + v1.z * v2.z);
}

vec3 cross(const vec3& v1, const vec3& v2)
{
  return { v1.y * v2.z - v1.z * v2.y, v1.z * v2.x - v1.x * v2.z, v1.x * v2.y - v1.y * v2.x };
}

vec3 reflect(const vec3& normal, const vec3& in)
{
  return in - normal * (2.0 * dot(normal, in));
}

vec3 refract(const vec3& normal, const vec3& in, float ior)
{
  vec3 i = normalize(in);
  vec3 n = normal;
  float thetaL = dot(normal, i);
  float invIor = ior;
  if (thetaL < 0) {
    thetaL *= -1;
    invIor = 1 / ior;
  }
  else {
    n = normal * (-1);
  }
  float k = 1.0 - invIor * invIor * (1.0 - thetaL * thetaL);
  if (k < 0.0)
    return (in * invIor) + (n * (invIor * thetaL));
  else
    return (in * invIor) + (n * (invIor * thetaL - std::sqrt(k)));
}

float length(const vec3& v)
{
  return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

float distance(const vec3& a, const vec3& b)
{
  return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z));
}

vec3 refractedDirection(const vec3& normal, const vec3& in, float ior)
{
    vec3 n = normalize(normal);
    vec3 i = normalize(in);
    float cosTheta = dot(n, i);
    float scalar = std::sqrt(1 - ior * ior * (1 - cosTheta * cosTheta)) + ior * cosTheta;
    return i * ior - n * scalar;
}

float reflectivity(float cosTheta, float ior)
{
    float sinTheta = std::sin(std::acos(cosTheta)),
          iorCosTheta = ior * cosTheta,
          var = std::sqrt(1 - ior * ior * sinTheta * sinTheta);
    return powf((iorCosTheta - var)/(iorCosTheta + var), 2);
}

float transmissivity(float cosTheta, float ior)
{
    return 1 - reflectivity(cosTheta, ior);
}

// inverse matrix computation using gauss_jacobi method 
 // source: N.R. in C
 // if matrix is regular = computatation successfull = returns 0
 // in case of singular matrix returns 1
int inverse(float* x) {
	int indxc[4], indxr[4], ipiv[4];
	int i, icol, irow, j, k, l, ll, n;
	float big, dum, pivinv, temp;
	// satisfy the compiler
	icol = irow = 0;

	// the size of the matrix
	n = 4;

	for (j = 0; j < n; j++) /* zero pivots */
		ipiv[j] = 0;

	for (i = 0; i < n; i++)
	{
		big = 0.0;
		for (j = 0; j < n; j++)
			if (ipiv[j] != 1)
				for (k = 0; k < n; k++)
				{
					if (ipiv[k] == 0)
					{
						if (std::fabs(x[k + n * j]) >= big)
						{
							big = std::fabs(x[k + n * j]);
							irow = j;
							icol = k;
						}
					}
					else
						if (ipiv[k] > 1)
							return 1; /* singular matrix */
				}
		++(ipiv[icol]);
		if (irow != icol)
		{
			for (l = 0; l < n; l++)
			{
				temp = x[l + n * icol];
				x[l + n * icol] = x[l + n * irow];
				x[l + n * irow] = temp;
			}
		}
		indxr[i] = irow;
		indxc[i] = icol;
		if (x[icol+ n * icol] == 0.0)
			return 1; /* singular matrix */

		pivinv = 1.0 / x[icol + n *icol];
		x[icol + n * icol] = 1.0;
		for (l = 0; l < n; l++)
			x[l + n * icol] = x[l + n * icol] * pivinv;

		for (ll = 0; ll < n; ll++)
			if (ll != icol)
			{
				dum = x[icol + n * ll];
				x[icol + n * ll] = 0.0;
				for (l = 0; l < n; l++)
					x[l + n * ll] = x[l + n * ll] - x[l + n * icol] * dum;
			}
	}
	for (l = n; l--; )
	{
		if (indxr[l] != indxc[l])
			for (k = 0; k < n; k++)
			{
				temp = x[indxr[l] + n * k];
				x[indxr[l] + n * k] = x[indxc[l] + n * k];
				x[indxc[l] + n * k] = temp;
			}
	}

	return 0; // matrix is regular .. inversion has been succesfull
}

void fromHomogeneous(vec4* v) {
  if (v->w == 0 || v->w == 1)
    return;
  v->x /= v->w;
  v->y /= v->w;
  v->z /= v->w;
  v->w = 1;
}

void normalize(vec4* v) {
  float size = std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
  if (size == 1.0 || size == 0.0)
    return;
  v->x /= size;
  v->y /= size;
  v->z /= size;
}

void normalize(vec3* v) {
  float size = std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
  if (size == 1.0 || size == 0.0)
    return;
  *v = *v / size;
}

vec4 normalize(vec4& v) {
  float size = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
  if (size == 1.0 || size == 0.0)
    return v;
  v.x /= size;
  v.y /= size;
  v.z /= size;
  return v;
}

vec3 normalize(const vec3& v) {
  float size = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
  if (size == 1.0 || size == 0.0)
    return v;
  return v / size;
}

vec2 directionToUV(const vec3& normDir)
{
  float c = std::sqrt(normDir.x * normDir.x + normDir.y * normDir.y);
  float r = 0;
  if (c > 0) {
    r = std::acos(normDir.z) / (2 * M_PI * c);
  }
  return vec2(0.5f + r*normDir.x, -(-0.5f + r*normDir.y));
}

vec3 vec3::operator +(const vec3& v) const
{
    return vec3(x + v.x, y + v.y, z + v.z);
}

void vec3::operator +=(const vec3& v)
{
    this->x += v.x;
    this->y += v.y;
    this->z += v.z;
}

vec3 vec3::operator -(const vec3& v) const
{
    return vec3(x - v.x, y - v.y, z - v.z);
}

vec3 vec3::operator *(const float s) const
{
  return vec3(x * s, y * s, z * s);
}

vec3 vec3::operator*(const vec3& v) const
{
  return vec3(x * v.x, y * v.y, z * v.z);
}

vec3 vec3::operator /(const float s) const
{
  return vec3(x / s, y / s, z / s);
}

vec4 vec4::operator+(const vec4& v) const
{
  return vec4(x + v.x, y + v.y, z + v.z, w + v.w);
}

vec4 vec4::operator-(const vec4& v) const
{
  return vec4(x - v.x, y - v.y, z - v.z, w - v.w);
}

vec4 vec4::operator*(const float s) const
{
  return vec4(x * s, y * s, z * s, w * s);
}

vec4 vec4::operator/(const float s) const
{
  return vec4(x / s, y / s, z / s, w / s);
}

//---------------------------------------------------------------------------
// Other
//---------------------------------------------------------------------------

float clamp(float v, float l, float h)
{
    return v < l ? l : (h < v ? h : v);
}

vec3 randomPoint(const vec3& p, const vec3& vec1, const vec3& vec2)
{
    float r1 = sqrt(rand() / RAND_MAX), r2 = rand() / RAND_MAX;
    float u = 1 - r1, v = (1 - r2) * r1;
    return p + vec1 * u + vec2 * v;
}

//---------------------------------------------------------------------------
// Debug
//---------------------------------------------------------------------------
void printMatrix(float* mat) {
  for (int i = 0; i < 4; i++)
    printf("[ %f %f %f %f ]\n", mat[i], mat[4 + i], mat[8 + i], mat[12 + i]);
}

void printVec4(vec4 v) {
  printf("[ %f %f %f %f ]\n", v.x, v.y, v.z, v.w);
}

void printVec3(vec3 v) {
  printf("[ %f %f %f ]\n", v.x, v.y, v.z);
}

void printVec2(vec2 v) {
  printf("[ %f %f ]\n", v.x, v.y);
}
