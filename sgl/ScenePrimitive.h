#pragma once
#include "utils.h"
#include <math.h>

struct Material 
{
	vec3 rgb;
	float Kd;
	float Ks;
	float shininess;
	float tr;
	float ior;
};

struct EmissiveMaterial : Material
{

};

struct Ray
{
	vec3 origin;
	vec3 direction;
};

class ScenePrimitive
{
	Material* material;

	void virtual collider();
	virtual bool FindIntersection(const Ray& ray, float& t);
};

class Sphere : ScenePrimitive {
	float rad;
	vec3 position;
	Sphere(float x, float y, float z, float rad, Material* m);
	bool FindIntersection(const Ray& ray, float& t);
};

class Triangle : ScenePrimitive {
	vec3 p1, p2, p3;
};