//2026-1-22
//对于移动球体的处理有两种方案
/**
 * 1-单独创建一个移动球体类，对于移动的球体直接使用，缺点是代码多，优点是效率高
 * 2-共用一个球体类，默认所有球体都会移动，静止的球体采用时间间隔为0或坐标位置相同的方式，这样代码少，效率低
 * 我使用的是第一种方式
 */

#ifndef OBJECT_MOVING_SPHERE_H
#define OBJECT_MOVING_SPHERE_H
#include "hitable.h"
#include "material/material.h"
class moving_sphere:public hitable
{
    public:
        moving_sphere(){}
        moving_sphere(vec3 c0, vec3 c1, float radius, float t0, float t1,material *mat):radius(radius), time0(t0), time1(t1),center0(c0),center1(c1),mat(mat){}
        virtual bool hit(const ray &r, float tmin, float tmax, hit_record &record) const;
        virtual bool bounding_box(float t0,float t1,aabb &box) const ;
        vec3 center_pos(float _time) const;
        float radius;
        material *mat;
        //时间轴
        float time0;
        float time1;
        //时间轴对应的球心
        vec3 center0;
        vec3 center1;
};

//计算在time时间，球心的位置
vec3 moving_sphere::center_pos (float _time) const
{
    return  center0 + (_time - time0) / (time1 - time0) * (center1 - center0);
}

bool moving_sphere::hit(const ray &r, float tmin, float tmax, hit_record &record) const
{
    vec3 oc = r.origin() - center_pos(r.time());
    float a = dot(r.direction(),r.direction());
    float b = 2 * dot(r.direction(),r.origin() - center_pos(r.time()));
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
            record.normal = unit_vector(r.point_at_parameter(t) - center_pos(r.time()));
            record.p = r.point_at_parameter(t);
            record.mat_ptr = this->mat;
            return true;
        }
        t =  (-b + sqrtf(discriminant)) / (2.0 * a);
        if(t>tmin && t<tmax)
        {
            record.t = t;
            record.normal = unit_vector(r.point_at_parameter(t) - center_pos(r.time()));
            record.p = r.point_at_parameter(t);
            record.mat_ptr = this->mat;
            return true;
        }
    }
    return false;

}

//移动球体的包围盒,即合并成区间盒子
bool moving_sphere::bounding_box(float t0,float t1,aabb &box)const
{
    aabb box0 = aabb((center_pos(t0)-vec3(radius,radius,radius)),(center_pos(t0)+vec3(radius,radius,radius)));//通过球心加减半径获得两个对角顶点
    aabb box1 = aabb((center_pos(t1)-vec3(radius,radius,radius)),(center_pos(t1)+vec3(radius,radius,radius)));
    box = surrounding_box(box0,box1);
    return true;
}
#endif