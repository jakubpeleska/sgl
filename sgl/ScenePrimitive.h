#pragma once
#include "utils.h"
#include <math.h>
#include <cfloat>

#define LIGHT_SAMPLES_COUNT 16.0f

class Triangle;

struct Material 
{
	vec3 color;
	vec3 diffuse;
	vec3 specular;
	float shininess;
	float tr;
	float ks;
	float ior;
	Material(vec3 color, float _kd, float _ks, float _shine, float _T, float _ior);
	virtual ~Material() {}
};

struct EmissiveMaterial : Material
{
	vec3 attenuation;
	
	EmissiveMaterial(vec3 color, vec3 attenuation) : Material(color, 1, 0, 0, 0, 0)	{ this->attenuation = attenuation; }
	virtual ~EmissiveMaterial() {}
};

struct Ray
{
	vec3 origin;
	vec3 direction;
};

struct HitInfo
{
	float t;
	vec3 position;
	vec3 normal;
	HitInfo() : t(FLT_MAX), position(vec3()), normal(vec3()) {}
};

class ScenePrimitive {
	public:
		Material* material;
		
		virtual bool FindIntersection(const Ray& ray, HitInfo& h) = 0;
		virtual vec3 GetNormal(vec3 &p) = 0;
		virtual void Transform(float* mat) = 0;
		virtual ~ScenePrimitive() {};
};

class Sphere: public ScenePrimitive {
	public:
		float radius;
		vec3 position;

		Sphere(float x, float y, float z, float rad, Material* m);

		bool FindIntersection(const Ray& ray, HitInfo& h);
		vec3 GetNormal(vec3 &p);
		void Transform(float* mat);

		~Sphere() {};
};

class Triangle: public ScenePrimitive {
	private:
		vec3 _normal;
	public:
		vec3 v0, v1, v2;

		Triangle(vec3 _v0, vec3 _v1, vec3 _v2, Material* m);
		Triangle(vec4 _v0, vec4 _v1, vec4 _v2, Material* m);

		vec3 randomPoint();

		bool FindIntersection(const Ray& ray, HitInfo& h);
		vec3 GetNormal(vec3 &p);
		void Transform(float* mat);
		float computeAttenuation(float d, vec3& rayDir);
		~Triangle() {};
};

