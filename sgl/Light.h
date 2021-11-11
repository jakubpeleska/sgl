#pragma once
#include "utils.h"

struct Ray {
	float orig[3];
	float dir[3];
};

class Light
{
public:
	float r, g, b;
	Light(float r, float g, float b)
	{
		this->r = r;
		this->b = b;
		this->g = g;
	}
};

class PointLight : public Light
{
public:
	float x, y, z;

	PointLight(float x, float y, float z, float r, float g, float b) : Light(r, g, b)
	{
		this->x = x;
		this->y = y;
		this->z = z;
	}
};

class DirectionalLight : public Light
{

};

class SpotLight : public Light
{

};

