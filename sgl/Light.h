#pragma once
#include "utils.h"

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
	virtual float getIntensity() = 0;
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

	
	float getIntensity() override { return 0; }
};

class DirectionalLight : public Light
{

};

class SpotLight : public Light
{

};

