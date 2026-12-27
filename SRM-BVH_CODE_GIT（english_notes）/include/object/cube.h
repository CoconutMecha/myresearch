#ifndef OBJECT_CUBE_H
#define OBJECT_CUBE_H
#include "hitable.h"
#include "material/material.h"

// Global primitive intersection-test counter shared with other geometry types.
extern long long int g_hit_test_count;

// Sign function with a small tolerance for points near face boundaries.
inline float sign(float x) {
    if (x > 1e-6f) return 1.0f;
    else if (x < -1e-6f) return -1.0f;
    return 0.0f;
}

// Axis-aligned box primitive defined by its center and half-extents.
class cube:public hitable
{
    public:
        cube(){}
        cube(vec3 center, vec3 half_extent):center(center), half_extent(half_extent){}
        cube(vec3 center, vec3 half_extent, material *mat):center(center), half_extent(half_extent), mat(mat){};

        virtual bool hit(const ray &r, float tmin, float tmax, hit_record &record) const;
        virtual bool bounding_box(float t0, float t1, aabb &box) const ;

        vec3 get_center() const { return center; }
        vec3 get_half_extent() const { return half_extent; }

        vec3 center;
        vec3 half_extent; // Half-extents along the x, y, and z axes
        material *mat;
};

// Slab-based ray-box intersection test.
bool cube::hit(const ray &r, float tmin, float tmax, hit_record &record) const
{
    g_hit_test_count++; 
    vec3 inv_dir = vec3(1.0f/r.direction().x(), 1.0f/r.direction().y(), 1.0f/r.direction().z());
    vec3 min_p = center - half_extent;
    vec3 max_p = center + half_extent;

    float t0x = (min_p.x() - r.origin().x()) * inv_dir.x();
    float t0y = (min_p.y() - r.origin().y()) * inv_dir.y();
    float t0z = (min_p.z() - r.origin().z()) * inv_dir.z();
    float t1x = (max_p.x() - r.origin().x()) * inv_dir.x();
    float t1y = (max_p.y() - r.origin().y()) * inv_dir.y();
    float t1z = (max_p.z() - r.origin().z()) * inv_dir.z();

    float tx_min = ffmin(t0x, t1x);
    float tx_max = ffmax(t0x, t1x);
    float ty_min = ffmin(t0y, t1y);
    float ty_max = ffmax(t0y, t1y);
    float tz_min = ffmin(t0z, t1z);
    float tz_max = ffmax(t0z, t1z);

    float t_min = ffmax(tx_min, ffmax(ty_min, tz_min));
    float t_max = ffmin(tx_max, ffmin(ty_max, tz_max));

    if (t_max < 0.0f || t_min > t_max || t_min > tmax)
    {
        return false;
    }

    float t_hit = t_min;
    if (t_hit < tmin)
    {
        t_hit = t_max;
        if (t_hit < tmin || t_hit > tmax)
        {
            return false;
        }
    }

    record.t = t_hit;
    record.p = r.point_at_parameter(t_hit);
    record.mat_ptr = this->mat;

    vec3 p_local = record.p - center;
    vec3 normal(0, 0, 0);
    if (fabs(p_local.x()) > ffmax(fabs(p_local.y()), fabs(p_local.z())))
    {
        normal = vec3(sign(p_local.x()), 0, 0);
    }
    else if (fabs(p_local.y()) > fabs(p_local.z()))
    {
        normal = vec3(0, sign(p_local.y()), 0);
    }
    else
    {
        normal = vec3(0, 0, sign(p_local.z()));
    }
    record.normal = unit_vector(normal);

    return true;
}

bool cube::bounding_box(float t0, float t1, aabb &box) const
{
    box = aabb(center - half_extent, center + half_extent);
    return true;
}

#endif