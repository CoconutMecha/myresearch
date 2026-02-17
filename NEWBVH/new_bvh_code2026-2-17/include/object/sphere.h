#ifndef OBJECT_SPHERE_H
#define OBJECT_SPHERE_H
#include "hitable.h"
#include "material/material.h"

extern long long int g_hit_test_count;
class sphere:public hitable
{
    public:
        sphere(){}
        sphere(vec3 center, float radius):center(center),radius(radius){}
        sphere(vec3 center, float radius,material *mat):center(center),radius(radius),mat(mat){};
        virtual bool hit(const ray &r, float tmin, float tmax, hit_record &record) const;
        virtual bool bounding_box(float t0,float t1,aabb &box) const ;

         // ========== 新增以下2行 ==========
        vec3 get_center() const { return center; }
        float get_radius() const { return radius; }

        vec3 center;
        float radius;
        material *mat;
       
};

bool sphere::hit(const ray &r, float tmin, float tmax, hit_record &record) const
{
    g_hit_test_count++; // 仅加这1行，每一次球体相交测试计数+1
    vec3 oc = r.origin() - center;
    float a = dot(r.direction(),r.direction());
    float b = 2 * dot(r.direction(),r.origin() - center);
    float c = dot(oc,oc)  - radius * radius;
    float discriminant = b*b - 4*a*c;
    //以上是根据向量平方等于半径平方求出的判别式，后面是t的解
    if(discriminant > 0)
    {
        //先算近击中点，满足要求直接返回，不满足再算远击中点
        float t =  (-b - sqrtf(discriminant)) / (2.0 * a);
        if(t>tmin && t<tmax)
        {
            record.t = t;
            record.normal = unit_vector(r.point_at_parameter(t) - center);
            record.p = r.point_at_parameter(t);
            record.mat_ptr = this->mat;
            return true;
        }
        t =  (-b + sqrtf(discriminant)) / (2.0 * a);
        if(t>tmin && t<tmax)
        {
            record.t = t;
            record.normal = unit_vector(r.point_at_parameter(t) - center);
            record.p = r.point_at_parameter(t);
            record.mat_ptr = this->mat;
            return true;
        }
    }
    return false;

}
//静止球体不需要时间参数，加上默认值
bool sphere::bounding_box(float t0,float t1,aabb &box)const
{
    box = aabb((center-vec3(radius,radius,radius)),(center+vec3(radius,radius,radius)));//通过球心加减半径获得两个对角顶点
    return true;
}
#endif