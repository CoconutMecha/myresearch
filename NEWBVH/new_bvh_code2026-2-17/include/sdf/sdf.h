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

// 曲率感知步进新增常量
const float SDF_CURVATURE_WEIGHT = 0.8f; // 曲率权重α，越大曲率对步长影响越明显
const float SDF_STEP_MIN = 1e-5f;        // 最小步长，防止曲率过大导致步长无限小
const float SDF_STEP_MAX = 1.0f;         // 最大步长，防止稀疏区步长过大漏检

// 基础工具函数
inline float ffpow2(float x) { return x * x; }
inline vec3 ffpow2(const vec3& v) { return vec3(ffpow2(v.x()), ffpow2(v.y()), ffpow2(v.z())); }
inline vec3 sdfSampleGrad(const vec3& p, const vec3& center, float radius); // 前置声明（与原有梯度函数解耦）

// 插值函数
inline vec3 mix(const vec3& a, const vec3& b, float t) {
    float x = a.x() * (1.0f - t) + b.x() * t;
    float y = a.y() * (1.0f - t) + b.y() * t;
    float z = a.z() * (1.0f - t) + b.z() * t;
    return vec3(x, y, z); 
}

// 曲率工具函数，数值钳位，控制越界
inline float ffclamp(float x, float min_val, float max_val) {
    // 限制步长范围，即把越界x拉平到min,max之间
    return x < min_val ? min_val : (x > max_val ? max_val : x);
}

// 球体SDF
inline float sphereSDF(const vec3& p, const vec3& center, float radius)
{
    return (p - center).length() - radius;
}

// AABB SDF
inline float aabbSDF(const vec3& p, const aabb& aabb_box)
{
    //命中点到中心
    vec3 q = p - aabb_box.center();
    //计算半长向量
    vec3 b = (aabb_box.v_max - aabb_box.v_min) * 0.5f;
    //计算p是否在aabb中，即p对c的偏移三个方向都必须小于半轴长度才在内部
    vec3 d = vec3(fabs(q.x()), fabs(q.y()), fabs(q.z())) - b;
    /**
     * 说明：当点在aabb外部时，至少有一个分量>0,在内部时均小于0，
     * 所以无论内外dist_out,dist_in总有一个<0,可以优化掉if语句
     * 最后根据超界向量计算超界模长
     */
    // float dist_out = vec3(ffmax(d.x(),0.0f), ffmax(d.y(),0.0f), ffmax(d.z(),0.0f)).length();
    // float dist_in = ffmin(ffmax(d.x(), ffmax(d.y(), d.z())), 0.0f);
    // float sdf_value = dist_out + dist_in;
    // return sdf_value;
    return vec3(ffmax(d.x(), 0.0f), ffmax(d.y(), 0.0f), ffmax(d.z(), 0.0f)).length() + ffmin(ffmax(d.x(), ffmax(d.y(), d.z())), 0.0f);
}

// 球体SDF梯度
//1.球体特殊性，可用模长梯度：向量/模长，
//2.也可使用差分法，具备通用性
//差分法计算梯度如下
inline vec3 sphereSDFGradient(const vec3& p, const vec3& center, float radius)
{
    float gx = sphereSDF(p + vec3(SDF_GRAD_STEP, 0.0f, 0.0f), center, radius) - sphereSDF(p - vec3(SDF_GRAD_STEP, 0.0f, 0.0f), center, radius);
    float gy = sphereSDF(p + vec3(0.0f, SDF_GRAD_STEP, 0.0f), center, radius) - sphereSDF(p - vec3(0.0f, SDF_GRAD_STEP, 0.0f), center, radius);
    float gz = sphereSDF(p + vec3(0.0f, 0.0f, SDF_GRAD_STEP), center, radius) - sphereSDF(p - vec3(0.0f, 0.0f, SDF_GRAD_STEP), center, radius);
    //注意SDF_GRAD_STEP计算了两遍
    vec3 grad(gx / (2.0f * SDF_GRAD_STEP), gy / (2.0f * SDF_GRAD_STEP), gz / (2.0f * SDF_GRAD_STEP));
    //处理近似为0的梯度，这种梯度没有意义
    return grad.length() < SDF_EPSILON ? vec3(0.0f, 1.0f, 0.0f) : unit_vector(grad);
}

// AABB SDF梯度
//同样使用差分法
inline vec3 aabbSDFGradient(const vec3& p, const aabb& aabb_box)
{
    float gx = aabbSDF(p + vec3(SDF_GRAD_STEP, 0.0f, 0.0f), aabb_box) - aabbSDF(p - vec3(SDF_GRAD_STEP, 0.0f, 0.0f), aabb_box);
    float gy = aabbSDF(p + vec3(0.0f, SDF_GRAD_STEP, 0.0f), aabb_box) - aabbSDF(p - vec3(0.0f, SDF_GRAD_STEP, 0.0f), aabb_box);
    float gz = aabbSDF(p + vec3(0.0f, 0.0f, SDF_GRAD_STEP), aabb_box) - aabbSDF(p - vec3(0.0f, 0.0f, SDF_GRAD_STEP), aabb_box);
    vec3 grad(gx / (2.0f * SDF_GRAD_STEP), gy / (2.0f * SDF_GRAD_STEP), gz / (2.0f * SDF_GRAD_STEP));
    return grad.length() < SDF_EPSILON ? vec3(0.0f, 1.0f, 0.0f) : unit_vector(grad);
}

// 曲率计算：SDF梯度采样
inline vec3 sdfSampleGrad(const vec3& p, const vec3& center, float radius) {
    return sphereSDFGradient(p, center, radius);
}

// 曲率计算：计算单位法向量也是【sdf(p)梯度】的散度
inline float sdfNormalDivergence(const vec3& p, const vec3& center, float radius) {
    // 用中心差分计算偏导
    vec3 gx_p = sdfSampleGrad(p + vec3(SDF_GRAD_STEP, 0.0f, 0.0f), center, radius);
    vec3 gx_n = sdfSampleGrad(p - vec3(SDF_GRAD_STEP, 0.0f, 0.0f), center, radius);
    float dnx_dx = (gx_p.x() - gx_n.x()) / (2.0f * SDF_GRAD_STEP);

    vec3 gy_p = sdfSampleGrad(p + vec3(0.0f, SDF_GRAD_STEP, 0.0f), center, radius);
    vec3 gy_n = sdfSampleGrad(p - vec3(0.0f, SDF_GRAD_STEP, 0.0f), center, radius);
    float dny_dy = (gy_p.y() - gy_n.y()) / (2.0f * SDF_GRAD_STEP);

    vec3 gz_p = sdfSampleGrad(p + vec3(0.0f, 0.0f, SDF_GRAD_STEP), center, radius);
    vec3 gz_n = sdfSampleGrad(p - vec3(0.0f, 0.0f, SDF_GRAD_STEP), center, radius);
    float dnz_dz = (gz_p.z() - gz_n.z()) / (2.0f * SDF_GRAD_STEP);

    // 返回时避免数值震荡
    //法向量梯度的散度减去无效径向就是球体曲面散度因为与默认方向相反得到-2/R,R取0.02已经极小了，再小就无意义了
    return ffclamp(dnx_dx + dny_dy + dnz_dz, -1000.0f, 1000.0f);//-1000，0就能满足球体，扩大范围是增强更多几何体的适配性
}

// 获取SDF曲面的曲率值，曲率和散度趋势相同，直接用散度代表即可
inline float sdfGetCurvature(const vec3& p, const vec3& center, float radius) {
    float div = sdfNormalDivergence(p, center, radius);
    return fabs(div); // 取绝对值，仅影响步长大小，不影响方向
}


// 光线球体追踪，不用了
// inline float sdfSphereTracing(const ray& r, const vec3& center, float radius, float tmin, float tmax)
// {
//     float t = tmin;
//     for (int iter = 0; iter < SDF_MAX_ITER; ++iter)
//     {
//         vec3 p = r.origin() + t * r.direction();
//         float d = sphereSDF(p, center, radius);
//         if (d < SDF_HIT_THR && t < tmax) return t;
//         t += d * SDF_STEP_MUL;
//         if (t > tmax) break;
//     }
//     return -1.0f;
// }


// 曲率感知的SDF自适应步进追踪
inline float sdfCurvatureAwareTracing(const ray& r, const vec3& cluster_center, float cluster_radius, float tmin, float tmax) {
    float t = tmin;
    float last_step = SDF_STEP_MIN; // 记录上一步长
    for (int iter = 0; iter < SDF_MAX_ITER; ++iter) {
        // 1. 计算当前点和SDF值，超出tmax直接终止
        vec3 p = r.origin() + t * r.direction();
        float d = sphereSDF(p, cluster_center, cluster_radius);
        if (t > tmax) break;
        // 2. 命中判断：SDF值小于阈值，返回当前t
        if (d < SDF_HIT_THR) return t;
        // 3. 曲率感知步长计算
        float curvature = sdfGetCurvature(p, cluster_center, cluster_radius); // 获取当前点曲率
        float step = (d * SDF_STEP_MUL) / (1.0f + SDF_CURVATURE_WEIGHT * curvature); // 曲率调整步长，曲率越大步长越小，非球体时可退化为普通sdf
        // 4. 限制步长突变
        step = ffclamp(step, SDF_STEP_MIN, SDF_STEP_MAX); // 钳位到上下限
        step = ffclamp(step, 0.0f, 2.0f * last_step);     // 步长最大放大2倍，防止突变
        // 5. 更新t和上一步长
        t += step;
        last_step = step;
    }
    return -1.0f; // 未命中
}

// 梯度方差
inline float sdfGradientVariance(const aabb& node_box, const vec3& geo_center, float geo_radius, int axis)
{
    //AABB的八个顶点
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

    float sum_grad = 0.0f; //梯度分量
    float sum_grad2 = 0.0f;//梯度分量平方
    const int sample_num = 8;//采样点8个

    for (int i = 0; i < sample_num; ++i)
    {
        //采样八个点，选择0.82~0.85即被采样点呈现大部分集中在球心，沿着8个角点方向向外扩散的趋势
        vec3 sample_p = mix(corners[i], geo_center, 0.85f);//0.82~0.85（折中值，兼顾簇中心贴合度和外围分布）
        vec3 grad = sphereSDFGradient(sample_p, geo_center, geo_radius);
        float g = (axis == 0) ? grad.x() : (axis == 1) ? grad.y() : grad.z();
        sum_grad += g;
        sum_grad2 += ffpow2(g);
    }

    float avg_grad = sum_grad / sample_num;
    float avg_grad2 = sum_grad2 / sample_num;
    return avg_grad2 - ffpow2(avg_grad);
}

// SDF划分轴选择
//选出方差最大的轴作为 BVH 的空间划分轴
inline int sdfSelectSplitAxis(const aabb& node_box, const vec3& geo_center, float geo_radius)
{
    float var_x = sdfGradientVariance(node_box, geo_center, geo_radius, 0);
    float var_y = sdfGradientVariance(node_box, geo_center, geo_radius, 1);
    float var_z = sdfGradientVariance(node_box, geo_center, geo_radius, 2);
    return var_x > var_y ? (var_x > var_z ? 0 : 2) : (var_y > var_z ? 1 : 2);
}

// SDF包围盒
inline aabb sdfSurroundingBox(const vec3& center, float radius)
{
    vec3 r_vec(radius, radius, radius);
    vec3 min_p(center.x() - radius, center.y() - radius, center.z() - radius);//球心减半径
    vec3 max_p(center.x() + radius, center.y() + radius, center.z() + radius);//球心加半径
    return aabb(min_p, max_p);
}

#endif // BVH_SDF_H