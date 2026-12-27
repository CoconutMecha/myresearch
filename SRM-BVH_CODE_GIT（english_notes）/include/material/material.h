#ifndef MATERIAL_MATERIAL_H
#define MATERIAL_MATERIAL_H
#include "ray.h"
#include "hitable.h"
class material
{
    public:
        // Compute the scattered ray and spectral attenuation for an incident ray.
        virtual bool scatter(const ray &ray_in, const hit_record &record, vec3 &attenuation, ray &scattered)const=0;
};
#endif