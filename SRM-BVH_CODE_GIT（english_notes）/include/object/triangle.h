#ifndef OBJECT_TRIANGLE_H
#define OBJECT_TRIANGLE_H

#include "hitable.h"
#include "ray.h"
#include "vec3.h"
#include "bvh/aabb.h"
#include <cmath>

class triangle : public hitable {
public:
    triangle() : mat_ptr(nullptr), has_vn(false), has_vt(false) {}

    triangle(const vec3& _v0, const vec3& _v1, const vec3& _v2,
             const vec3& _n0, const vec3& _n1, const vec3& _n2, bool _has_vn,
             const vec3& _t0, const vec3& _t1, const vec3& _t2, bool _has_vt,
             material* m)
        : v0(_v0), v1(_v1), v2(_v2),
          n0(_n0), n1(_n1), n2(_n2),
          t0(_t0), t1(_t1), t2(_t2),
          mat_ptr(m), has_vn(_has_vn), has_vt(_has_vt) {}

    virtual bool hit(const ray& r, float tmin, float tmax, hit_record& rec) const override {
        g_hit_test_count++;
        // Moller-Trumbore ray-triangle intersection algorithm.
        const float EPS = 1e-7f;
        vec3 e1 = v1 - v0;
        vec3 e2 = v2 - v0;
        vec3 pvec = cross(r.direction(), e2);
        float det = dot(e1, pvec);

        if (fabs(det) < EPS) return false;
        float invDet = 1.0f / det;

        vec3 tvec = r.origin() - v0;
        float u = dot(tvec, pvec) * invDet;
        if (u < 0.0f || u > 1.0f) return false;

        vec3 qvec = cross(tvec, e1);
        float v = dot(r.direction(), qvec) * invDet;
        if (v < 0.0f || (u + v) > 1.0f) return false;

        float t = dot(e2, qvec) * invDet;
        if (t < tmin || t > tmax) return false;

        rec.t = t;
        rec.p = r.point_at_parameter(t);
        rec.mat_ptr = mat_ptr;

        float w = 1.0f - u - v;

        // Interpolate vertex normals when available; otherwise use the geometric face normal.
        vec3 gn = cross(e1, e2);
        if (gn.squared_length() > 0.0f) gn = unit_vector(gn);
        if (has_vn) {
            vec3 sn = w * n0 + u * n1 + v * n2;
            rec.normal = (sn.squared_length() > 0.0f) ? unit_vector(sn) : gn;
        } else {
            rec.normal = gn;
        }

        // Interpolate texture coordinates when present; otherwise default to (0, 0).
        if (has_vt) {
            // Texture coordinates are stored in the x and y components.
            float uu = w * t0.x() + u * t1.x() + v * t2.x();
            float vv = w * t0.y() + u * t1.y() + v * t2.y();
            rec.u = uu;
            rec.v = vv;
        } else {
            rec.u = 0.0f;
            rec.v = 0.0f;
        }

        return true;
    }

    virtual bool bounding_box(float t0_, float t1_, aabb& box) const override {
        (void)t0_; (void)t1_;
        const float eps = 1e-4f;

        vec3 minp(
            std::fmin(v0.x(), std::fmin(v1.x(), v2.x())),
            std::fmin(v0.y(), std::fmin(v1.y(), v2.y())),
            std::fmin(v0.z(), std::fmin(v1.z(), v2.z()))
        );
        vec3 maxp(
            std::fmax(v0.x(), std::fmax(v1.x(), v2.x())),
            std::fmax(v0.y(), std::fmax(v1.y(), v2.y())),
            std::fmax(v0.z(), std::fmax(v1.z(), v2.z()))
        );

        // Pad the AABB slightly to avoid zero-thickness numerical issues in BVH tests.
        minp = minp - vec3(eps, eps, eps);
        maxp = maxp + vec3(eps, eps, eps);
        box = aabb(minp, maxp);
        return true;
    }

private:
    vec3 v0, v1, v2;
    vec3 n0, n1, n2;      // vertex normals
    vec3 t0, t1, t2;      // texcoords in (u,v,0)
    material* mat_ptr;
    bool has_vn;
    bool has_vt;
};

#endif