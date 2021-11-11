#pragma once
#include "utils.h"

struct Material 
{
	float r;
	float g;
	float b;
	float Kd;
	float Ks;
	float shininess;
	float tr;
	float ior;
};

struct EmissiveMaterial : Material
{

};

class ScenePrimitive
{
	Material* material;

	void virtual collider();
};
/*
class Sphere : ScenePrimitive {
	float x, y, z, rad;
	Sphere(float x, float y, z, rad, Material* m);
};*/

class Triangle : ScenePrimitive {
	Vertex p1, p2, p3;
};