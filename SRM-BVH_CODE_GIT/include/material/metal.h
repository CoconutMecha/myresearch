#ifndef MATERIAL_METAL_H
#define MATERIAL_METAL_H
#include "ray.h"
#include "hitable.h"
#include "material.h"
class metal:public material
{
    public:
        metal(const vec3 &a):albedo(a),fuzz(0.5f){}//默认粗糙度为0.5f
        metal(const vec3 &a,const float f):albedo(a){if (f<1.0&&f>0.0) fuzz=f; else if(f<=0) fuzz=0.0; else fuzz=1.0;}
        vec3 albedo;
        float fuzz;
        virtual bool scatter(const ray &ray_in, const hit_record &record, vec3 &attenuation, ray &scattered)const override;
};

//普通（fuzz=1.0）//粗糙度(0.0<fuzz<1.0)金属材质
bool metal::scatter(const ray &ray_in, const hit_record &record, vec3 &attenuation, ray &scattered)const
{
    attenuation = this->albedo;
    vec3 reflected;
    reflected = reflect(unit_vector(ray_in.direction()),record.normal);//粗糙度越高越不金属，粗糙度0就是镜面反射
    scattered = ray(record.p, unit_vector(reflected+fuzz * random_in_unit_sphere()),ray_in.time());//这里是否需要归一化还需要探讨

    //金属是 “镜面反射”，反射方向有严格约束即结果 > 0：反射方向和法线同向（指向外部）
    return (dot(scattered.direction(),record.normal)>0);
}
#endif