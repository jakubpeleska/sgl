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

// source: https://en.wikipedia.org/wiki/M%C3%B6ller%E2%80%93Trumbore_intersection_algorithm
bool Triangle::FindIntersection(const Ray& ray, float& t) {
  const float EPSILON = 0.0000001;
  vec3 edge1, edge2, h, s, q;
  float a, f, u, v;
  edge1 = v1 - v0;
  edge2 = v2 - v0;
  h = cross(ray.direction, edge2);
  a = dot(edge1, h);
  if (a > -EPSILON && a < EPSILON)
    return false;    // This ray is parallel to this triangle.
  f = 1.0 / a;
  s = ray.origin - v0;
  u = f * dot(s, h);
  if (u < 0.0 || u > 1.0)
    return false;
  q = cross(s, edge1);
  v = f * dot(ray.direction, q);
  if (v < 0.0 || u + v > 1.0)
    return false;
  // At this stage we can compute t to find out where the intersection point is on the line.
  t = f * dot(edge2, q);
  if (t > EPSILON) // ray intersection
  {
    return true;
  }
  else // This means that there is a line intersection but not a ray intersection.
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
  printf("Tria transform\n");
  printVec3(v0);
}
