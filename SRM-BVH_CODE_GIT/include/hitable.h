#ifndef HITABLE_H
#define HITABLE_H
#include <ray.h>
#include "bvh/aabb.h"

class material;

struct hit_record
{
    vec3 p;//击中点坐标
    vec3 normal;//法向量
    float t;//倍数
    material *mat_ptr;
    //纹理坐标
    float u;//水平
    float v;//垂直
};

class hitable
{
    public:
        virtual bool hit(const ray &r, float tmin, float tmax, hit_record &record) const = 0;
        //生成包围盒
        virtual bool bounding_box(float t0, float t1, aabb &box) const = 0;

        // 新增：虚析构函数，确保子类能正确析构
        virtual ~hitable() = default; 
};

#endif