#include "ScenePrimitive.h"

// source: http://www.devmaster.net/wiki/Ray-sphere_intersection
bool Sphere::FindIntersection(const Ray& ray, float& t) {

	const vec3 dst = ray.origin - position;
	const float b = dot(dst, ray.direction);
	const float c = dot(dst, dst) - rad * rad;
	const float d = b * b - c;

	if (d > 0) {
		t = -b - sqrtf(d);
		if (t < 0.0f)
			t = -b + sqrtf(d);

		return true;
	}
	return false;
}