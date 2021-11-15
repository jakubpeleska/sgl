#pragma once
#include "utils.h"

class Light
{
public:
	vec3 color;
	Light(float r, float g, float b)
	{
		color = vec3(r, g, b);
	}
};

class PointLight : public Light
{
public:
	vec3 position;

	PointLight(float x, float y, float z, float r, float g, float b) : Light(r, g, b)
	{
		position = vec3(x, y, z);
	}
};

class DirectionalLight : public Light
{

};

class SpotLight : public Light
{

};

