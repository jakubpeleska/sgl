#pragma once
#include "utils.h"

#define LIGHT_SAMPLES_COUNT 16

class Light
{
public:
	vec3 color;
	Light(float r, float g, float b)
	{
		color = vec3(r, g, b);
	}
	virtual float getIntensity() = 0;

	virtual ~Light() {};
};

class PointLight : public Light
{
public:
	vec3 position;

	PointLight(float x, float y, float z, float r, float g, float b) : Light(r, g, b)
	{
		position = vec3(x, y, z);
	}
	float getIntensity() override {
		return 1;
	}

	virtual ~PointLight() {};
};

class AreaLight : public Light
{
public:
	vec3 position;
	float attenuation;

	AreaLight(float x, float y, float z, float r, float g, float b) : Light(r, g, b)
	{
		position = vec3(x, y, z);
	}
	float getIntensity() override {
		return attenuation;
	}

	virtual ~AreaLight() {};
};

//class DirectionalLight : public Light
//{
//
//};
//
//class SpotLight : public Light
//{
//
//};

