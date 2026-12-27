// Axis-aligned bounding box (AABB) primitives and slab intersection test.
#ifndef BVH_AABB_H
#define BVH_AABB_H

#include "vec3.h"
#include "hitable.h"
#include "ray.h"
inline float ffmin(float a, float b){return a < b ? a : b;}
inline float ffmax(float a, float b){return a > b ? a : b;}
// Component-wise min/max for three-dimensional vectors.
inline vec3 ffmax(const vec3& a, const vec3& b)
{
    return vec3(ffmax(a.x(), b.x()), ffmax(a.y(), b.y()), ffmax(a.z(), b.z()));
}
inline vec3 ffmin(const vec3& a, const vec3& b)
{
    return vec3(ffmin(a.x(), b.x()), ffmin(a.y(), b.y()), ffmin(a.z(), b.z()));
}

class aabb
{
    public:
        // Minimum and maximum diagonal vertices.
        vec3 v_min;
        vec3 v_max;
        aabb(){}
        aabb(vec3 m, vec3 n):v_min(m),v_max(n){}
        vec3 vmin()const {return v_min;}
        vec3 vmax()const {return v_max;}
        vec3 center() const {
            return (v_min + v_max) * 0.5f;
        }
        // Box volume, used for spatial density estimation.
        float volume() const {
            vec3 d = v_max - v_min;
            return d.x() * d.y() * d.z();
        }
        // Slab-based ray-AABB overlap test.
        bool hit(const ray &ray_in, float tmin, float tmax) const;
};

bool aabb::hit(const ray &ray_in, float tmin, float tmax)const
{
    // Intersection interval bounds along each coordinate axis.
    for(int i=0; i<3; i++)
    {
        
        float Bx = ray_in.direction()[i]==0 ? std::numeric_limits<float>::epsilon() : ray_in.direction()[i];
        float t0 = ffmin((v_min[i] - ray_in.origin()[i]) / ray_in.direction()[i],
                         (v_max[i] - ray_in.origin()[i]) / ray_in.direction()[i]);
        float t1 = ffmax((v_min[i] - ray_in.origin()[i]) / ray_in.direction()[i],
                         (v_max[i] - ray_in.origin()[i]) / ray_in.direction()[i]);
        // Narrow the parameter interval [tmin, tmax]; reject when intervals become disjoint.
        tmin = ffmax(t0,tmin);
        tmax = ffmin(t1,tmax);
        if(tmax < tmin) return false;
    }
    return true;

}

inline aabb surrounding_box(aabb box0,aabb box1)
{
    // Bounding box enclosing both input boxes.
    vec3 small = vec3(
        ffmin(box0.vmin().x(), box1.vmin().x()),
        ffmin(box0.vmin().y(), box1.vmin().y()),
        ffmin(box0.vmin().z(), box1.vmin().z())
    );
    vec3 big = vec3(
        ffmax(box0.vmax().x(), box1.vmax().x()),
        ffmax(box0.vmax().y(), box1.vmax().y()),
        ffmax(box0.vmax().z(), box1.vmax().z())
    );

    return aabb(small,big);
}


#endif