// include/material/lambertian.h
#ifndef MATERIAL_LAMBERTIAN_H
#define MATERIAL_LAMBERTIAN_H

#include "ray.h"
#include "hitable.h"
#include "material/material.h"
#include "texture/texture.h"

class lambertian:public material
{
public:
    lambertian(const texture *a):tex(a),color(vec3(0,0,0)){texture_or_color=true;}
    lambertian(const vec3 &a):color(a),tex(nullptr){texture_or_color=false;}

    const texture *tex;
    const vec3 color;
    bool texture_or_color;

    virtual bool scatter(const ray &ray_in, const hit_record &record, vec3 &attenuation, ray &scattered)const override;
};

inline bool lambertian::scatter(const ray &ray_in, const hit_record &record, vec3 &attenuation, ray &scattered)const 
{
    vec3 target = record.p + record.normal + random_in_unit_sphere();
    scattered = ray(record.p,(target - record.p),ray_in.time());

    if(texture_or_color) attenuation = tex->texture_value(record.u, record.v, record.p);
    else attenuation = color;

    return true;
}

#endif