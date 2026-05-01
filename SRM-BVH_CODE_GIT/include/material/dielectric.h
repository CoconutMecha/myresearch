//2026-1-9
//折射和反射p31,在原书的基础上略微改进
/**
 * 修复bug
 * 左值：简单说就是「有名字、能被取地址（用&符号）的东西」，可以理解为「实实在在存在、能被我们找到并操作的对象」。
 * 右值：简单说就是「没名字、不能被取地址的东西」，可以理解为「临时出现、用完就消失的临时产物」。
 */
#ifndef MATERIAL_DIELECTRIC_H
#define MATERIAL_DIELECTRIC_H
#include "ray.h"
#include "hitable.h"
#include "material.h"

bool refract(const ray &ray_in, float ni_over_nt, const vec3 &normal,vec3 &refracted);
float schlick(float ray_in_cos, float ref_out ,float ref_idx);


class dielectric:public material
{
    public:
        vec3 albedo;
        float ref_idx;//物体的折射率
        float ref_out;//外部介质的折射率
        
        dielectric(const vec3 &a, float ref_idx, float ref_out)//本质上都是传值const vec3 &a比vec3 a效率更高
        {
            this->albedo = a;
            this->ref_idx = ref_idx;
            this->ref_out = ref_out;
        }
        
        virtual bool scatter(const ray &ray_in, const hit_record &record, vec3 &attenuation, ray &scattered)const;
        

};

//v1.0只有折射忽略反射
// bool dielectric::scatter(const ray &ray_in, const hit_record &record, vec3 &attenuation, ray &scattered)const
// {
//     /**
//      * 需要参与计算的变量
//      */
//     //1.ray_in_normal 入射法向量
//     //2.ni 入射介质折射率
//     //3.nt 出射介质折射率
//     //4.refracted 折射光线
//     float ni;
//     float nt;
//     vec3 ray_in_normal;
//     vec3 refracted;

//     float d = dot(ray_in.direction(), record.normal);
//     //与法向量同侧
//     if(d>0)
//     {
//         //d>0说明与物体的法向量同侧，即光是从物体设想外部的，所以射入法向量取反
//         ray_in_normal = -record.normal;
//         ni = this->ref_idx;
//         nt = this->ref_out;
//         attenuation = this->albedo;
//     }
//     //与法向量异侧
//     else
//     {
//         ray_in_normal = record.normal;
//         //相当于从内向外，所以这两个值要倒过来
//         ni = this->ref_out;
//         nt = this->ref_idx;
//         attenuation = this->albedo;
//     }
//     //判断是折射还是全反射
//     if(refract(ray_in, ni/nt, ray_in_normal, refracted))
//     {
//         scattered = ray(record.p,refracted);
//     }
//     else
//     {
//         scattered = ray(record.p,reflect(unit_vector(ray_in.direction()),record.normal));
//         return false;
//     }
//     return true;
// }

//v2.0折射和反射同时产生，使用 Schlick 近似公式代替菲涅尔方程
bool dielectric::scatter(const ray &ray_in, const hit_record &record, vec3 &attenuation, ray &scattered)const
{
    /**
     * 需要参与计算的变量
     */
    //1.ray_in_normal 入射法向量
    //2.ni 入射介质折射率
    //3.nt 出射介质折射率
    //4.refracted 折射光线
    //5.ray_in_cos 入射角θ1的余弦
    //6.feflect_prob 反射概率
    float ni;
    float nt;
    vec3 ray_in_normal;
    vec3 refracted;
    float ray_in_cos;
    float reflect_prob;

    float d = dot(ray_in.direction(), record.normal);
    //与法向量同侧
    if(d>0)
    {
        //d>0说明与物体的法向量同侧，即光是从物体射向外部的，所以射入法向量取反
        ray_in_normal = -record.normal;
        ni = this->ref_idx;
        nt = this->ref_out;
        attenuation = this->albedo;
        ray_in_cos = fabs(dot(unit_vector(ray_in.direction()),ray_in_normal));
        //ray_in_cos = this->ref_idx * dot(ray_in.direction(), record.normal) / ray_in.direction().length();
        //计算入射角余弦值，这里原书是计算的折射角余弦值因为整体趋势是一样的所以也可以如下
        /**
         * 核心原因是 “菲涅尔反射率的变化趋势，同时和入射角，折射角正相关”，而 Schlick 是 “近似公式”，
         * 只要能捕捉到 “角度增大，反射率提升” 的趋势，结果就符合视觉预期。

         */
    }
    //与法向量异侧
    else
    {
        ray_in_normal = record.normal;
        //相当于从外到内，所以这两个值要倒过来
        ni = this->ref_out;
        nt = this->ref_idx;
        attenuation = this->albedo;
        ray_in_cos = fabs(dot(unit_vector(ray_in.direction()),ray_in_normal));
    }
    //判断是折射还是全反射，并计算反射率
    if(refract(ray_in, ni/nt, ray_in_normal, refracted))
    {
        //shlick近似计算
        if(d>0)reflect_prob = schlick(ray_in_cos,this->ref_idx,this->ref_out);
        else reflect_prob = schlick(ray_in_cos,this->ref_out,this->ref_idx);
    }
    else
    {
        scattered = ray(record.p,reflect(unit_vector(ray_in.direction()),record.normal));//重复赋值可删除
       //反射率为1
       reflect_prob = 1.0;
    }

    //使用蒙特卡洛模拟
    if(drand48()<reflect_prob)
    {
       
        scattered = ray(record.p,reflect(unit_vector(ray_in.direction()),record.normal));
    }
    else
    {
         scattered = ray(record.p,refracted);
    }
    return true;
}

//ni 入射介质折射率
//nt 出射介质折射率
//ni_over_nt = ni/nt
bool refract(const ray &ray_in, float ni_over_nt, const vec3 &normal,vec3 &refracted)
{
    vec3 uray_in = unit_vector(ray_in.direction());
    //入射角的cos值
    float cos_ri = dot(uray_in,normal);
    float discriminant = 1 - (ni_over_nt * ni_over_nt*(1-cos_ri * cos_ri));
    if (discriminant > 0)
    {
        //这个部分需要使用切向分量，因为斯涅尔定律 n?·sinθ? = n?·sinθ? 的本质，
        //就是「入射光线切向分量的模长 × 入射介质折射率」，等于「折射光线切向分量的模长 × 折射介质折射率」 
        //—— 这个公式就是切向分量的「折射率加权守恒定律」。
        refracted = ni_over_nt*(uray_in-normal*cos_ri) - normal*sqrt(discriminant);//折射光线的切向分量+倒过来的法向分量（- normal*sqrt(discriminant)）就是射出光线向量
        return true;
    } 
    else
        return false;
}

//Schlick 近似公式计算反射率
// 入射角，入射材质折射率，折射材质折射率
float schlick(float ray_in_cos, float ref_out ,float ref_idx)
{
    //入射时的基础反射率 r0 = （(入-折射材质折射率) / （入+折射材质折射率））^2
    float r0 = (ref_out-ref_idx) / (ref_out+ref_idx);
    r0 = r0 * r0;
    //实际反射率 r1 = r0 + (1 - r0) * (1 - cosθ)^5
    float r1 = r0 + (1 - r0) * pow((1 - ray_in_cos),5);
    return r1;
}

#endif