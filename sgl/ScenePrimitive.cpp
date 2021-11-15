#include "ScenePrimitive.h"
#include <stdio.h>

Material::Material(vec3 _color, float _kd, float _ks, float _shine, float _T, float _ior)
{
  color = _color;
  diffuse = _color * _kd;
  specular = vec3(_ks, _ks, _ks);
  shininess = _shine;
  tr = _T;
  ior = _ior;
}

Sphere::Sphere(float x, float y, float z, float rad, Material* m) {
	this->position = { x, y, z };
	this->rad = rad;
	this->material = m;
}

// source: http://www.devmaster.net/wiki/Ray-sphere_intersection
bool Sphere::FindIntersection(const Ray& ray, float& t) {
  const vec3 dst = ray.origin - position;
  const float b = dot(dst, ray.direction);
  const float c = dot(dst, dst) - rad * rad;
  const float d = b * b - c;

  if (d > 0) {
    t = -b - sqrtf(d);
    if (t < 0.0f)
      t = -b + sqrtf(d);

    return true;
  }
  return false;
}

vec3 Sphere::GetNormal(vec3 &p)
{
  return normalize(p - position);
}

void Sphere::Transform(float* mat)
{
  multVertex(mat, position);
  printf("Sphere transform\n");
  printVec3(position);
}

Triangle::Triangle(vec3 _v0, vec3 _v1, vec3 _v2, Material* m) {
  v0 = _v0;
  v1 = _v1;
  v2 = _v2;
  vec3 e1 = v1 - v0, e2 = v2 - v0;
  _normal = cross(e1, e2);
  material = m;
}

Triangle::Triangle(vec4 _v0, vec4 _v1, vec4 _v2, Material* m) {
  v0 = vec3(_v0);
  v1 = vec3(_v1);
  v2 = vec3(_v2);
  vec3 e1 = v1 - v0, e2 = v2 - v0;
  _normal = cross(e1, e2);
  material = m;
}

bool Triangle::FindIntersection(const Ray& ray, float& t) {
  vec3 e1, e2, pvec, qvec, tvec;

  e1 = v1 - v0;
  e2 = v2 - v0;
  pvec = cross(ray.direction, e2);

  float det = dot(pvec, e1);

  if (det != 0)
  {
    float invDet = 1.0f / det;
    tvec = ray.origin - v0;

    float u = invDet * dot(tvec, pvec);
    if (u < 0.0f || u > 1.0f)
    {
      return false;
    }
    qvec = cross(tvec, e1);

    float v = invDet * dot(qvec, ray.direction);
    if (v < 0.0f || u + v > 1.0f)
    {
      return false;
    }
    t = invDet * dot(e2,qvec);
    return true;
  }
  else
    return false;
}

//bool Triangle::FindIntersection(const Ray& ray, float& t) {
//  vec3 e1 = v1 - v0;
//  vec3 e2 = v2 - v0;
//  vec3 s1 = cross(ray.direction, e2);
//  float divisor = dot(s1, e1);
//  if (divisor == 0.)
//    return false;
//  float invDivisor = 1.f / divisor;
//  // Compute first barycentric coordinate
//  vec3 d = ray.origin - v0;
//  float b1 = dot(d, s1) * invDivisor;
//  if (b1 < 0. || b1 > 1.)
//    return false;
//  // Compute second barycentric coordinate
//  vec3 s2 = cross(d, e1);
//  float b2 = dot(ray.direction, s2) * invDivisor;
//  if (b2 < 0. || b1 + b2 > 1.)
//    return false;
//  // Compute _t_ to intersection point
//  t = dot(e2, s2) * invDivisor;
//
//  if (t <= 0)
//    return false;
//  return true;
//}

vec3 Triangle::GetNormal(vec3 &p)
{
  return _normal;
}

void Triangle::Transform(float* mat)
{
  multVertex(mat, v0);
  multVertex(mat, v1);
  multVertex(mat, v2);
  printf("Tria transform\n");
  printVec3(v0);
}
