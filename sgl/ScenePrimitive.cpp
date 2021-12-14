#include "ScenePrimitive.h"
#include <stdio.h>
#include <cmath>
#include <typeinfo>

Material::Material(vec3 _color, float _kd, float _ks, float _shine, float _T, float _ior)
{
  color = _color;
  diffuse = _color * _kd;
  specular = vec3(_ks, _ks, _ks);
  shininess = _shine;
  tr = _T;
  ks = _ks;
  ior = _ior;
}


Sphere::Sphere(float x, float y, float z, float radius, Material* m) {
	this->position = { x, y, z };
	this->radius = radius;
	this->material = m;
}

bool Sphere::FindIntersection(const Ray& ray, HitInfo& h) {
  const vec3 dst = ray.origin - position;
  float a = dot(ray.direction, ray.direction);
  float b = 2.0f * dot(dst, ray.direction);
  float c = dot(dst, dst) - radius * radius;
  float discriminant = b * b - 4 * a * c;

  if (discriminant > 0) {
    float t = (-b - std::sqrt(discriminant)) / (2.0f * a);
    if (t > INTERSECTION_ERROR && t < h.t) {
      h.t = t;
      return true;
    }
    t = (-b + std::sqrt(discriminant)) / (2.0f * a);
    if (t > INTERSECTION_ERROR && t < h.t) {
      h.t = t;
      return true;
    }
  }
  return false;
}

vec3 Sphere::GetNormal(vec3 &p)
{
  vec3 n = p - position;
  normalize(&n);
  return n;
}

void Sphere::Transform(float* mat)
{
  multVertex(mat, position);
}

float Triangle::computeAttenuation(float d, vec3& dir)
{
    EmissiveMaterial* e = (EmissiveMaterial*)material;
    vec3 e1 = v1 - v0, e2 = v2 - v0, normal = cross(e1, e2);
    float area = length(normal) / 2.0f;
    normalize(&normal);
    return (area * dot(normal, normalize(dir) * (-1.0f) )) / 
                ( LIGHT_SAMPLES_COUNT *
                    ( ((EmissiveMaterial*)material)->attenuation.x + ((EmissiveMaterial*)material)->attenuation.y * d + ((EmissiveMaterial*)material)->attenuation.z * d * d) );
}

Triangle::Triangle(vec3 _v0, vec3 _v1, vec3 _v2, Material* m) {
  v0 = _v0;
  v1 = _v1;
  v2 = _v2;
  this->_normal = cross(v1 - v0, v2 - v0);
  this->material = m;
}

Triangle::Triangle(vec4 _v0, vec4 _v1, vec4 _v2, Material* m) {
  v0 = vec3(_v0);
  v1 = vec3(_v1);
  v2 = vec3(_v2);
  _normal = cross(v1 - v0, v2 - v0);
  normalize(&_normal);
  material = m;
}

vec3 Triangle::randomPoint()
{
    vec3 e1 = v1 - v0, e2 = v2 - v0;
    float r1 = sqrt((float)rand() / (float)RAND_MAX), r2 = (float)rand() / (float)RAND_MAX;
    float u = 1 - r1, v = (1 - r2) * r1;
    return v0 + e1 * u + e2 * v;
}


bool Triangle::FindIntersection(const Ray& ray, HitInfo& h) {
  vec3 e1, e2, p, q, r;

  e1 = v1 - v0;
  e2 = v2 - v0;
  p = cross(ray.direction, e2);

  float det = dot(p, e1);

  if (det < -INTERSECTION_ERROR)
  {
    return false;
  }
  float invDet = 1.0f / det;
  r = ray.origin - v0;

  float u = invDet * dot(r, p);
  if (u < 0.0f || u > 1.0f)
  {
    return false;
  }
  q = cross(r, e1);

  float v = invDet * dot(q, ray.direction);
  if (v < 0.0f || u + v > 1.0f)
  {
    return false;
  }
  float t = invDet * dot(e2,q);
  if (t > 0.0 && t < h.t) {
    h.t = t;
    return true;
  }
  return false;
}

vec3 Triangle::GetNormal(vec3 &p)
{
  return _normal;
}

void Triangle::Transform(float* mat)
{
  multVertex(mat, v0);
  multVertex(mat, v1);
  multVertex(mat, v2);
}
