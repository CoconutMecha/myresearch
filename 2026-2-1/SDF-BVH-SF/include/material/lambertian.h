//2026-1-26 保留之前颜色传递的方式，新增了材质传递颜色的方式，书中推荐的是材质传递颜色
#ifndef MATERIAL_LAMBERTIAN_H
#define MATERIAL_LAMBERTIAN_H
#include "ray.h"
#include "hitable.h"
#include "material.h"
#include "texture/texture.h"
class lambertian:public material
{
    public:
        lambertian(const texture *a):tex(a),color(vec3(0,0,0)){texture_or_color=true;}//使用材质着色,
        lambertian(const vec3 &a):color(a),tex(nullptr){texture_or_color=false;}//使用固有色着色
        //两个const都要初始化，另一个用不到起到占位作用
        const texture *tex;
        const vec3 color;
        bool texture_or_color;//true-texture,false-color
        virtual bool scatter(const ray &ray_in, const hit_record &record, vec3 &attenuation, ray &scattered)const;
};

bool lambertian::scatter(const ray &ray_in, const hit_record &record, vec3 &attenuation, ray &scattered)const 
{
    vec3 target = record.p + record.normal + random_in_unit_sphere();//相当于把中心移动到地面上方然后找随机点，防止光线发射到地下
    scattered = ray(record.p,(target - record.p),ray_in.time());//根据随机点生成光线
    //如果使用材质
    if(texture_or_color) attenuation = tex->texture_value(0,0,record.p);//const_texture不依赖uv
    //如果使用颜色
    else attenuation = color;
    //漫反射材质的物理特性是 “光线 100% 向外散射，不会被吸收”，且代码逻辑已确保散射方向必然指向物体外部，无需额外判断。
    return true;
}


#endif