#pragma once

struct Material 
{
	float r, g, b, Kd, Ks, shininess, tr, ior;
};

struct EmissiveMaterial : Material
{

};

class ScenePrimitive
{
	Material material;

	void collider();
};

class Sphere : ScenePrimitive {

};

class Polygon : ScenePrimitive {

};

class Triangle : ScenePrimitive {

};