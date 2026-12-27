#ifndef MATERIAL_METAL_H
#define MATERIAL_METAL_H
#include "ray.h"
#include "hitable.h"
#include "material.h"
class metal:public material
{
    public:
        metal(const vec3 &a):albedo(a),fuzz(0.5f){} // Default roughness of 0.5
        metal(const vec3 &a,const float f):albedo(a){if (f<1.0&&f>0.0) fuzz=f; else if(f<=0) fuzz=0.0; else fuzz=1.0;}
        vec3 albedo;
        float fuzz;
        virtual bool scatter(const ray &ray_in, const hit_record &record, vec3 &attenuation, ray &scattered)const override;
};

// Perturb the specular reflection direction according to surface roughness (fuzz).
bool metal::scatter(const ray &ray_in, const hit_record &record, vec3 &attenuation, ray &scattered)const
{
    attenuation = this->albedo;
    vec3 reflected;
    reflected = reflect(unit_vector(ray_in.direction()),record.normal);
    scattered = ray(record.p, unit_vector(reflected+fuzz * random_in_unit_sphere()),ray_in.time()); // Perturb the reflected direction with random-in-sphere roughness.

    // Accept only scattered rays on the exterior side of the surface.
    return (dot(scattered.direction(),record.normal)>0);
}
#endif