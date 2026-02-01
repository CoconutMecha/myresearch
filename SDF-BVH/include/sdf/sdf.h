#ifndef BVH_SDF_H
#define BVH_SDF_H

#include "vec3.h"
#include "bvh/aabb.h"
#include <cmath>
#include <limits>

// 全局常量（全float，加f后缀）
const float SDF_EPSILON = 1e-6f;
const int SDF_MAX_ITER = 100;
const float SDF_HIT_THR = 1e-4f;
const float SDF_STEP_MUL = 0.5f;
const float SDF_GRAD_STEP = 2e-5f;

// 基础工具函数（仅支持你的vec3）
inline float ffpow2(float x) { return x * x; }
inline vec3 ffpow2(const vec3& v) { return vec3(ffpow2(v.x()), ffpow2(v.y()), ffpow2(v.z())); }
// 插值函数（适配vec3三数构造，无其他依赖）
inline vec3 mix(const vec3& a, const vec3& b, float t) {
    float x = a.x() * (1.0f - t) + b.x() * t;
    float y = a.y() * (1.0f - t) + b.y() * t;
    float z = a.z() * (1.0f - t) + b.z() * t;
    return vec3(x, y, z); // 严格三数传入vec3
}

// 球体SDF（原有不变，适配你的球体）
inline float sphereSDF(const vec3& p, const vec3& center, float radius)
{
    return (p - center).length() - radius;
}

// AABB SDF（原有不变）
inline float aabbSDF(const vec3& p, const aabb& aabb_box)
{
    vec3 q = p - aabb_box.center();
    vec3 b = (aabb_box.v_max - aabb_box.v_min) * 0.5f;
    vec3 d = vec3(fabs(q.x()), fabs(q.y()), fabs(q.z())) - b;
    return vec3(ffmax(d.x(), 0.0f), ffmax(d.y(), 0.0f), ffmax(d.z(), 0.0f)).length() + ffmin(ffmax(d.x(), ffmax(d.y(), d.z())), 0.0f);
}

// 球体SDF梯度（核心特征提取，严格三数创建vec3）
inline vec3 sphereSDFGradient(const vec3& p, const vec3& center, float radius)
{
    float gx = sphereSDF(p + vec3(SDF_GRAD_STEP, 0.0f, 0.0f), center, radius) - sphereSDF(p - vec3(SDF_GRAD_STEP, 0.0f, 0.0f), center, radius);
    float gy = sphereSDF(p + vec3(0.0f, SDF_GRAD_STEP, 0.0f), center, radius) - sphereSDF(p - vec3(0.0f, SDF_GRAD_STEP, 0.0f), center, radius);
    float gz = sphereSDF(p + vec3(0.0f, 0.0f, SDF_GRAD_STEP), center, radius) - sphereSDF(p - vec3(0.0f, 0.0f, SDF_GRAD_STEP), center, radius);
    vec3 grad(gx / (2.0f * SDF_GRAD_STEP), gy / (2.0f * SDF_GRAD_STEP), gz / (2.0f * SDF_GRAD_STEP));
    return grad.length() < SDF_EPSILON ? vec3(0.0f, 1.0f, 0.0f) : unit_vector(grad);
}

// AABB SDF梯度（原有不变）
inline vec3 aabbSDFGradient(const vec3& p, const aabb& aabb_box)
{
    float gx = aabbSDF(p + vec3(SDF_GRAD_STEP, 0.0f, 0.0f), aabb_box) - aabbSDF(p - vec3(SDF_GRAD_STEP, 0.0f, 0.0f), aabb_box);
    float gy = aabbSDF(p + vec3(0.0f, SDF_GRAD_STEP, 0.0f), aabb_box) - aabbSDF(p - vec3(0.0f, SDF_GRAD_STEP, 0.0f), aabb_box);
    float gz = aabbSDF(p + vec3(0.0f, 0.0f, SDF_GRAD_STEP), aabb_box) - aabbSDF(p - vec3(0.0f, 0.0f, SDF_GRAD_STEP), aabb_box);
    vec3 grad(gx / (2.0f * SDF_GRAD_STEP), gy / (2.0f * SDF_GRAD_STEP), gz / (2.0f * SDF_GRAD_STEP));
    return grad.length() < SDF_EPSILON ? vec3(0.0f, 1.0f, 0.0f) : unit_vector(grad);
}

// 光线球体追踪（仅扩展，本方案未使用，适配vec3）
inline float sdfSphereTracing(const ray& r, const vec3& center, float radius, float tmin, float tmax)
{
    float t = tmin;
    for (int iter = 0; iter < SDF_MAX_ITER; ++iter)
    {
        vec3 p = r.origin() + t * r.direction();
        float d = sphereSDF(p, center, radius);
        if (d < SDF_HIT_THR && t < tmax) return t;
        t += d * SDF_STEP_MUL;
        if (t > tmax) break;
    }
    return -1.0f;
}

// 核心算法修正：梯度方差（一次遍历+采样优化，适配vec3）
inline float sdfGradientVariance(const aabb& node_box, const vec3& geo_center, float geo_radius, int axis)
{
    vec3 corners[8] = {
        node_box.v_min,
        vec3(node_box.v_max.x(), node_box.v_min.y(), node_box.v_min.z()),
        vec3(node_box.v_min.x(), node_box.v_max.y(), node_box.v_min.z()),
        vec3(node_box.v_min.x(), node_box.v_min.y(), node_box.v_max.z()),
        vec3(node_box.v_max.x(), node_box.v_max.y(), node_box.v_min.z()),
        vec3(node_box.v_max.x(), node_box.v_min.y(), node_box.v_max.z()),
        vec3(node_box.v_min.x(), node_box.v_max.y(), node_box.v_max.z()),
        node_box.v_max
    };

    float sum_grad = 0.0f;
    float sum_grad2 = 0.0f;
    const int sample_num = 8;

    for (int i = 0; i < sample_num; ++i)
    {
        vec3 sample_p = mix(corners[i], geo_center, 0.85f);/// 推荐值：0.82~0.85（折中值，兼顾簇中心贴合度和外围分布）
        vec3 grad = sphereSDFGradient(sample_p, geo_center, geo_radius);
        float g = (axis == 0) ? grad.x() : (axis == 1) ? grad.y() : grad.z();
        sum_grad += g;
        sum_grad2 += ffpow2(g);
    }

    float avg_grad = sum_grad / sample_num;
    float avg_grad2 = sum_grad2 / sample_num;
    return avg_grad2 - ffpow2(avg_grad);
}

// SDF划分轴选择（算法有效，非随机）
inline int sdfSelectSplitAxis(const aabb& node_box, const vec3& geo_center, float geo_radius)
{
    float var_x = sdfGradientVariance(node_box, geo_center, geo_radius, 0);
    float var_y = sdfGradientVariance(node_box, geo_center, geo_radius, 1);
    float var_z = sdfGradientVariance(node_box, geo_center, geo_radius, 2);
    return var_x > var_y ? (var_x > var_z ? 0 : 2) : (var_y > var_z ? 1 : 2);
}

// SDF包围盒（严格三数vec3）
inline aabb sdfSurroundingBox(const vec3& center, float radius)
{
    vec3 r_vec(radius, radius, radius);
    vec3 min_p(center.x() - radius, center.y() - radius, center.z() - radius);
    vec3 max_p(center.x() + radius, center.y() + radius, center.z() + radius);
    return aabb(min_p, max_p);
}

#endif // BVH_SDF_H