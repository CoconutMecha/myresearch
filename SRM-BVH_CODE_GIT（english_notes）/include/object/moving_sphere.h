// Linear-motion sphere with center interpolated over [time0, time1].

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
        float time0;
        float time1;
        vec3 center0;
        vec3 center1;
};

// Linearly interpolated center position at the given time.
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
    if(discriminant > 0)
    {
        // Test the nearer quadratic root first, then the farther root.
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

// Conservative AABB enclosing the endpoint positions over the time interval.
bool moving_sphere::bounding_box(float t0,float t1,aabb &box)const
{
    aabb box0 = aabb((center_pos(t0)-vec3(radius,radius,radius)),(center_pos(t0)+vec3(radius,radius,radius)));
    aabb box1 = aabb((center_pos(t1)-vec3(radius,radius,radius)),(center_pos(t1)+vec3(radius,radius,radius)));
    box = surrounding_box(box0,box1);
    return true;
}
#endif