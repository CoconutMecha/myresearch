#ifndef OBJECT_CUBE_H
#define OBJECT_CUBE_H
#include "hitable.h"
#include "material/material.h"

// 和球体一致：全局相交测试计数
extern long long int g_hit_test_count;

// ========== 修复1：新增sign函数实现（解决undefined，仅适配float）==========
inline float sign(float x) {
    if (x > 1e-6f) return 1.0f;
    else if (x < -1e-6f) return -1.0f;
    return 0.0f;
}

// 轴对齐立方体：继承hitable，参考sphere类设计
class cube:public hitable
{
    public:
        // 无参构造：和sphere一致
        cube(){}
        // 仅中心+半边长构造：对应sphere(center, radius)
        cube(vec3 center, vec3 half_extent):center(center), half_extent(half_extent){}
        // 完整构造：中心+半边长+材质，对应sphere的完整构造
        cube(vec3 center, vec3 half_extent, material *mat):center(center), half_extent(half_extent), mat(mat){};

        // 虚函数：和sphere完全一致，光线相交检测
        virtual bool hit(const ray &r, float tmin, float tmax, hit_record &record) const;
        // 虚函数：和sphere完全一致，包围盒生成
        virtual bool bounding_box(float t0, float t1, aabb &box) const ;

        // 新增get方法：和sphere的get_center/get_radius对应，适配后续BVH/SDF
        vec3 get_center() const { return center; }
        vec3 get_half_extent() const { return half_extent; }

        // 成员变量：和sphere风格一致
        vec3 center;    // 立方体中心（对应球体center）
        vec3 half_extent; // 半边长（x/y/z轴，对应球体radius，轴对齐核心）
        material *mat;  // 材质指针（和球体完全一致）
};

// 立方体光线相交检测：Slab算法（高效轻量化），包含计数
bool cube::hit(const ray &r, float tmin, float tmax, hit_record &record) const
{
    g_hit_test_count++; // 和球体一致：每一次相交测试计数+1
    vec3 inv_dir = vec3(1.0f/r.direction().x(), 1.0f/r.direction().y(), 1.0f/r.direction().z()); // 修复2：手动逐分量求倒数，避免vec3运算符问题
    vec3 min_p = center - half_extent;
    vec3 max_p = center + half_extent;

    // 修复2：手动逐分量计算t0s/t1s，替代直接vec3相乘，彻底解决运算符未定义
    float t0x = (min_p.x() - r.origin().x()) * inv_dir.x();
    float t0y = (min_p.y() - r.origin().y()) * inv_dir.y();
    float t0z = (min_p.z() - r.origin().z()) * inv_dir.z();
    float t1x = (max_p.x() - r.origin().x()) * inv_dir.x();
    float t1y = (max_p.y() - r.origin().y()) * inv_dir.y();
    float t1z = (max_p.z() - r.origin().z()) * inv_dir.z();

    // 计算x/y/z轴的近/远t值（保证t0 < t1）
    float tx_min = ffmin(t0x, t1x);
    float tx_max = ffmax(t0x, t1x);
    float ty_min = ffmin(t0y, t1y);
    float ty_max = ffmax(t0y, t1y);
    float tz_min = ffmin(t0z, t1z);
    float tz_max = ffmax(t0z, t1z);

    // 计算光线在x/y/z轴上的有效t范围（Slab核心逻辑，不变）
    float t_min = ffmax(tx_min, ffmax(ty_min, tz_min));
    float t_max = ffmin(tx_max, ffmin(ty_max, tz_max));

    // 无有效交点：t范围无效 或 超出用户指定的tmin/tmax
    if (t_max < 0.0f || t_min > t_max || t_min > tmax)
    {
        return false;
    }

    // 确定最终命中的t值（取近的交点，和球体求交逻辑一致）
    float t_hit = t_min;
    if (t_hit < tmin)
    {
        t_hit = t_max;
        if (t_hit < tmin || t_hit > tmax)
        {
            return false;
        }
    }

    // 填充hit_record：和球体赋值逻辑完全一致
    record.t = t_hit;
    record.p = r.point_at_parameter(t_hit); // 命中点坐标
    record.mat_ptr = this->mat;             // 材质指针

    // 计算立方体表面法向量（轴对齐，仅单轴为±1，其余为0，单位化后直接使用）
    vec3 p_local = record.p - center; // 命中点相对中心的坐标
    vec3 normal(0, 0, 0);
    if (fabs(p_local.x()) > ffmax(fabs(p_local.y()), fabs(p_local.z())))
    {
        normal = vec3(sign(p_local.x()), 0, 0); // x轴方向法向量
    }
    else if (fabs(p_local.y()) > fabs(p_local.z()))
    {
        normal = vec3(0, sign(p_local.y()), 0); // y轴方向法向量
    }
    else
    {
        normal = vec3(0, 0, sign(p_local.z())); // z轴方向法向量
    }
    record.normal = unit_vector(normal); // 和球体一致：法向量单位化

    return true;
}

// 立方体包围盒生成：和球体逻辑一致，轴对齐天然适配现有BVH
bool cube::bounding_box(float t0, float t1, aabb &box) const
{
    // 中心±半边长，得到包围盒的最小/最大顶点（和球体center±radius完全对应）
    box = aabb(center - half_extent, center + half_extent);
    return true;
}

#endif