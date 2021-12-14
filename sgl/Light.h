#pragma once
#include "utils.h"



class Light
{
public:
	vec3 color;
	Light(vec3& color)
	{
		this->color = color;
	}
	Light(float r, float g, float b)
	{
		color = vec3(r, g, b);
	}
	virtual float getIntensity(float, const vec3& dir) = 0;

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
	float getIntensity(float, const vec3&) override {
		return 1;
	}

	virtual ~PointLight() {};
};

class AreaLight : public Light
{
public:
	ScenePrimitive* base;

	AreaLight(Triangle* t) : Light(t->material->color)
	{
		base = t;
	}

	void Sample(vec3& position) {
		position = ((Triangle*)base)->randomPoint();
	}

	float getIntensity(float dist, const vec3& dir) override {
		return ((Triangle*)base)->computeWeight(dist, dir);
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

