#ifndef HITABLE_H
#define HITABLE_H
#include <ray.h>
#include "bvh/aabb.h"

class material;

struct hit_record
{
    vec3 p; // Intersection position
    vec3 normal; // Surface normal
    float t; // Ray parameter at the hit
    material *mat_ptr;
    float u; // Horizontal texture coordinate
    float v; // Vertical texture coordinate
};

class hitable
{
    public:
        virtual bool hit(const ray &r, float tmin, float tmax, hit_record &record) const = 0;
        // Bounding box over time interval [t0, t1].
        virtual bool bounding_box(float t0, float t1, aabb &box) const = 0;

        // Virtual destructor for safe deletion through base-class pointers.
        virtual ~hitable() = default; 
};

#endif