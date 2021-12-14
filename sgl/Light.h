#pragma once
#include "utils.h"

#define LIGHT_SAMPLES_COUNT 16

class Light
{
public:
	vec3 color;
	Light(vec3& c) : color(c){}
	Light(float r, float g, float b)
	{
		color = vec3(r, g, b);
	}
	virtual float getIntensity(float, vec3&) = 0;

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
	float getIntensity(float, vec3&) override {
		return 1;
	}

	virtual ~PointLight() {};
};

class AreaLight : public Light
{
public:
	Triangle* base;

	AreaLight(Triangle * t) : Light(t->material->color)
	{
		base = t;
	}

	float getIntensity(float dist, vec3& dir) override {
		return base->computeAttenuation(dist, dir);
	}

	vec3 Sample() {
		return base->randomPoint();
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

