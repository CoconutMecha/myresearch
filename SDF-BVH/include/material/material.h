#ifndef MATERIAL_MATERIAL_H
#define MATERIAL_MATERIAL_H
#include "ray.h"
#include "hitable.h"
class material
{
    public:
        //attenuation决定了散射光线scatter会带上什么颜色
        virtual bool scatter(const ray &ray_in, const hit_record &record, vec3 &attenuation, ray &scattered)const=0;
};
#endif