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

// 曲率感知步进新增常量（核心可调节）
const float SDF_CURVATURE_WEIGHT = 0.8f; // 曲率权重α，越大曲率对步长影响越明显
const float SDF_STEP_MIN = 1e-5f;        // 最小步长，防止曲率过大导致步长无限小
const float SDF_STEP_MAX = 1.0f;         // 最大步长，防止稀疏区步长过大漏检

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


// 曲率感知新增工具函数
inline float ffclamp(float x, float min_val, float max_val) {
    // 浮点数钳位，限制步长范围
    return x < min_val ? min_val : (x > max_val ? max_val : x);
}
inline vec3 sdfSampleGrad(const vec3& p, const vec3& center, float radius); // 前置声明（与原有梯度函数解耦）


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

// 曲率计算核心：SDF梯度采样（统一球体SDF梯度调用，方便后续扩展）
inline vec3 sdfSampleGrad(const vec3& p, const vec3& center, float radius) {
    return sphereSDFGradient(p, center, radius);
}

// 曲率计算核心：计算单位法向量的散度（?·n，n是单位法向量）
inline float sdfNormalDivergence(const vec3& p, const vec3& center, float radius) {
    // 用中心差分计算梯度的偏导（散度=?nx/?x + ?ny/?y + ?nz/?z）
    vec3 gx_p = sdfSampleGrad(p + vec3(SDF_GRAD_STEP, 0.0f, 0.0f), center, radius);
    vec3 gx_n = sdfSampleGrad(p - vec3(SDF_GRAD_STEP, 0.0f, 0.0f), center, radius);
    float dnx_dx = (gx_p.x() - gx_n.x()) / (2.0f * SDF_GRAD_STEP);

    vec3 gy_p = sdfSampleGrad(p + vec3(0.0f, SDF_GRAD_STEP, 0.0f), center, radius);
    vec3 gy_n = sdfSampleGrad(p - vec3(0.0f, SDF_GRAD_STEP, 0.0f), center, radius);
    float dny_dy = (gy_p.y() - gy_n.y()) / (2.0f * SDF_GRAD_STEP);

    vec3 gz_p = sdfSampleGrad(p + vec3(0.0f, 0.0f, SDF_GRAD_STEP), center, radius);
    vec3 gz_n = sdfSampleGrad(p - vec3(0.0f, 0.0f, SDF_GRAD_STEP), center, radius);
    float dnz_dz = (gz_p.z() - gz_n.z()) / (2.0f * SDF_GRAD_STEP);

    // 返回散度，鲁棒性保护：避免数值震荡
    return ffclamp(dnx_dx + dny_dy + dnz_dz, -1000.0f, 1000.0f);
}

// 曲率计算核心：获取SDF曲面的曲率值（κ=|?·n|，取绝对值保证曲率为正）
inline float sdfGetCurvature(const vec3& p, const vec3& center, float radius) {
    float div = sdfNormalDivergence(p, center, radius);
    return fabs(div); // 曲率取绝对值，仅影响步长大小，不影响方向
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




// 核心：曲率感知的SDF自适应步进追踪（替代原有固定自适应，适配双层BVH稠密区）
inline float sdfCurvatureAwareTracing(const ray& r, const vec3& cluster_center, float cluster_radius, float tmin, float tmax) {
    float t = tmin;
    float last_step = SDF_STEP_MIN; // 记录上一步长，防止步长突变（鲁棒性）
    for (int iter = 0; iter < SDF_MAX_ITER; ++iter) {
        // 1. 计算当前点和SDF值，超出tmax直接终止
        vec3 p = r.origin() + t * r.direction();
        float d = sphereSDF(p, cluster_center, cluster_radius);
        if (t > tmax) break;
        // 2. 命中判断：SDF值小于阈值，返回当前t
        if (d < SDF_HIT_THR) return t;
        // 3. 曲率感知步长计算：核心逻辑
        float curvature = sdfGetCurvature(p, cluster_center, cluster_radius); // 获取当前点曲率
        float step = (d * SDF_STEP_MUL) / (1.0f + SDF_CURVATURE_WEIGHT * curvature); // 曲率调整步长
        // 4. 鲁棒性处理：钳位步长+限制步长突变（避免过冲/漏检）
        step = ffclamp(step, SDF_STEP_MIN, SDF_STEP_MAX); // 钳位到上下限
        step = ffclamp(step, 0.0f, 2.0f * last_step);     // 步长最大放大2倍，防止突变
        // 5. 更新t和上一步长
        t += step;
        last_step = step;
    }
    return -1.0f; // 未命中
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