#ifndef BVH_SDF_H
#define BVH_SDF_H

#include "vec3.h"
#include "bvh/aabb.h"
#include <cmath>
#include <limits>

// Sphere-tracing tolerances, iteration budget, and finite-difference step size.
const float SDF_EPSILON = 1e-6f;
const int SDF_MAX_ITER = 100;
const float SDF_HIT_THR = 1e-4f;
const float SDF_STEP_MUL = 0.5f;
const float SDF_GRAD_STEP = 2e-5f;

// Curvature-aware step-size control parameters.
const float SDF_CURVATURE_WEIGHT = 0.8f; // Curvature weight alpha: larger values reduce step size more strongly
const float SDF_STEP_MIN = 1e-5f;        // Minimum step size to prevent stagnation at high curvature
const float SDF_STEP_MAX = 1.0f;         // Maximum step size to limit overstepping in sparse regions

inline float ffpow2(float x) { return x * x; }
inline vec3 ffpow2(const vec3& v) { return vec3(ffpow2(v.x()), ffpow2(v.y()), ffpow2(v.z())); }
inline vec3 sdfSampleGrad(const vec3& p, const vec3& center, float radius);

inline vec3 mix(const vec3& a, const vec3& b, float t) {
    float x = a.x() * (1.0f - t) + b.x() * t;
    float y = a.y() * (1.0f - t) + b.y() * t;
    float z = a.z() * (1.0f - t) + b.z() * t;
    return vec3(x, y, z); 
}

inline float ffclamp(float x, float min_val, float max_val) {
    return x < min_val ? min_val : (x > max_val ? max_val : x);
}

// Signed distance to a sphere centered at `center`.
inline float sphereSDF(const vec3& p, const vec3& center, float radius)
{
    return (p - center).length() - radius;
}

// Exact signed distance to an axis-aligned bounding box.
inline float aabbSDF(const vec3& p, const aabb& aabb_box)
{
    vec3 q = p - aabb_box.center();
    vec3 b = (aabb_box.v_max - aabb_box.v_min) * 0.5f;
    vec3 d = vec3(fabs(q.x()), fabs(q.y()), fabs(q.z())) - b;
    // Branch-free formulation: ||max(d, 0)|| + min(max(d.x, max(d.y, d.z)), 0)
    // combines exterior Euclidean distance with interior signed penetration depth.
    return vec3(ffmax(d.x(), 0.0f), ffmax(d.y(), 0.0f), ffmax(d.z(), 0.0f)).length() + ffmin(ffmax(d.x(), ffmax(d.y(), d.z())), 0.0f);
}

inline vec3 sphereSDFGradient(const vec3& p, const vec3& center, float radius)
{
    float gx = sphereSDF(p + vec3(SDF_GRAD_STEP, 0.0f, 0.0f), center, radius) - sphereSDF(p - vec3(SDF_GRAD_STEP, 0.0f, 0.0f), center, radius);
    float gy = sphereSDF(p + vec3(0.0f, SDF_GRAD_STEP, 0.0f), center, radius) - sphereSDF(p - vec3(0.0f, SDF_GRAD_STEP, 0.0f), center, radius);
    float gz = sphereSDF(p + vec3(0.0f, 0.0f, SDF_GRAD_STEP), center, radius) - sphereSDF(p - vec3(0.0f, 0.0f, SDF_GRAD_STEP), center, radius);
    vec3 grad(gx / (2.0f * SDF_GRAD_STEP), gy / (2.0f * SDF_GRAD_STEP), gz / (2.0f * SDF_GRAD_STEP));
    // Substitute a fallback unit normal when the finite-difference gradient vanishes.
    return grad.length() < SDF_EPSILON ? vec3(0.0f, 1.0f, 0.0f) : unit_vector(grad);
}

inline vec3 aabbSDFGradient(const vec3& p, const aabb& aabb_box)
{
    float gx = aabbSDF(p + vec3(SDF_GRAD_STEP, 0.0f, 0.0f), aabb_box) - aabbSDF(p - vec3(SDF_GRAD_STEP, 0.0f, 0.0f), aabb_box);
    float gy = aabbSDF(p + vec3(0.0f, SDF_GRAD_STEP, 0.0f), aabb_box) - aabbSDF(p - vec3(0.0f, SDF_GRAD_STEP, 0.0f), aabb_box);
    float gz = aabbSDF(p + vec3(0.0f, 0.0f, SDF_GRAD_STEP), aabb_box) - aabbSDF(p - vec3(0.0f, 0.0f, SDF_GRAD_STEP), aabb_box);
    vec3 grad(gx / (2.0f * SDF_GRAD_STEP), gy / (2.0f * SDF_GRAD_STEP), gz / (2.0f * SDF_GRAD_STEP));
    return grad.length() < SDF_EPSILON ? vec3(0.0f, 1.0f, 0.0f) : unit_vector(grad);
}

// Gradient of the spherical SDF used for curvature estimation.
inline vec3 sdfSampleGrad(const vec3& p, const vec3& center, float radius) {
    return sphereSDFGradient(p, center, radius);
}

// Divergence of the unit SDF gradient (normal divergence / Laplacian) via central differences.
inline float sdfNormalDivergence(const vec3& p, const vec3& center, float radius) {
    vec3 gx_p = sdfSampleGrad(p + vec3(SDF_GRAD_STEP, 0.0f, 0.0f), center, radius);
    vec3 gx_n = sdfSampleGrad(p - vec3(SDF_GRAD_STEP, 0.0f, 0.0f), center, radius);
    float dnx_dx = (gx_p.x() - gx_n.x()) / (2.0f * SDF_GRAD_STEP);

    vec3 gy_p = sdfSampleGrad(p + vec3(0.0f, SDF_GRAD_STEP, 0.0f), center, radius);
    vec3 gy_n = sdfSampleGrad(p - vec3(0.0f, SDF_GRAD_STEP, 0.0f), center, radius);
    float dny_dy = (gy_p.y() - gy_n.y()) / (2.0f * SDF_GRAD_STEP);

    vec3 gz_p = sdfSampleGrad(p + vec3(0.0f, 0.0f, SDF_GRAD_STEP), center, radius);
    vec3 gz_n = sdfSampleGrad(p - vec3(0.0f, 0.0f, SDF_GRAD_STEP), center, radius);
    float dnz_dz = (gz_p.z() - gz_n.z()) / (2.0f * SDF_GRAD_STEP);

    return ffclamp(dnx_dx + dny_dy + dnz_dz, -1000.0f, 1000.0f); // Clamp divergence to limit numerical instability.
}

// Curvature proxy given by the magnitude of normal divergence.
inline float sdfGetCurvature(const vec3& p, const vec3& center, float radius) {
    float div = sdfNormalDivergence(p, center, radius);
    return fabs(div);
}


// Curvature-aware sphere tracing of the cluster's spherical SDF proxy.
inline float sdfCurvatureAwareTracing(const ray& r, const vec3& cluster_center, float cluster_radius, float tmin, float tmax) {
    float t = tmin;
    float last_step = SDF_STEP_MIN;
    for (int iter = 0; iter < SDF_MAX_ITER; ++iter) {
        vec3 p = r.origin() + t * r.direction();
        float d = sphereSDF(p, cluster_center, cluster_radius);
        if (t > tmax) break;
        if (d < SDF_HIT_THR) return t;
        float curvature = sdfGetCurvature(p, cluster_center, cluster_radius);
        float step = (d * SDF_STEP_MUL) / (1.0f + SDF_CURVATURE_WEIGHT * curvature);
        // Bound the step magnitude and limit its growth to at most 2x per iteration.
        step = ffclamp(step, SDF_STEP_MIN, SDF_STEP_MAX);
        step = ffclamp(step, 0.0f, 2.0f * last_step);
        t += step;
        last_step = step;
    }
    return -1.0f; // No intersection found before tmax or the iteration budget.
}

// Variance of an SDF gradient component used for split-axis selection.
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
        // Interpolate eight box corners toward the cluster center (t = 0.85) for interior sampling.
        vec3 sample_p = mix(corners[i], geo_center, 0.85f);
        vec3 grad = sphereSDFGradient(sample_p, geo_center, geo_radius);
        float g = (axis == 0) ? grad.x() : (axis == 1) ? grad.y() : grad.z();
        sum_grad += g;
        sum_grad2 += ffpow2(g);
    }

    float avg_grad = sum_grad / sample_num;
    float avg_grad2 = sum_grad2 / sample_num;
    return avg_grad2 - ffpow2(avg_grad);
}

inline int sdfSelectSplitAxis(const aabb& node_box, const vec3& geo_center, float geo_radius)
{
    float var_x = sdfGradientVariance(node_box, geo_center, geo_radius, 0);
    float var_y = sdfGradientVariance(node_box, geo_center, geo_radius, 1);
    float var_z = sdfGradientVariance(node_box, geo_center, geo_radius, 2);
    return var_x > var_y ? (var_x > var_z ? 0 : 2) : (var_y > var_z ? 1 : 2);
}

// Axis-aligned bounding box enclosing a spherical SDF cluster.
inline aabb sdfSurroundingBox(const vec3& center, float radius)
{
    vec3 r_vec(radius, radius, radius);
    vec3 min_p(center.x() - radius, center.y() - radius, center.z() - radius);
    vec3 max_p(center.x() + radius, center.y() + radius, center.z() + radius);
    return aabb(min_p, max_p);
}

#endif // BVH_SDF_H