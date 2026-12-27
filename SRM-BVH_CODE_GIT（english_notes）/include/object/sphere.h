#ifndef OBJECT_SPHERE_H
#define OBJECT_SPHERE_H
#include "hitable.h"
#include "material/material.h"

extern long long int g_hit_test_count;
class sphere:public hitable
{
    public:
        sphere(){}
        sphere(vec3 center, float radius):center(center),radius(radius){}
        sphere(vec3 center, float radius,material *mat):center(center),radius(radius),mat(mat){};
        virtual bool hit(const ray &r, float tmin, float tmax, hit_record &record) const;
        virtual bool bounding_box(float t0,float t1,aabb &box) const ;

        vec3 get_center() const { return center; }
        float get_radius() const { return radius; }

        vec3 center;
        float radius;
        material *mat;
       
};

bool sphere::hit(const ray &r, float tmin, float tmax, hit_record &record) const
{
    g_hit_test_count++; // Increment global primitive intersection-test counter.
    vec3 oc = r.origin() - center;
    float a = dot(r.direction(),r.direction());
    float b = 2 * dot(r.direction(),r.origin() - center);
    float c = dot(oc,oc)  - radius * radius;
    float discriminant = b*b - 4*a*c;
    if(discriminant > 0)
    {
        // Test the nearer quadratic root first, then the farther root.
        float t =  (-b - sqrtf(discriminant)) / (2.0 * a);
        if(t>tmin && t<tmax)
        {
            record.t = t;
            record.normal = unit_vector(r.point_at_parameter(t) - center);
            record.p = r.point_at_parameter(t);
            record.mat_ptr = this->mat;
            return true;
        }
        t =  (-b + sqrtf(discriminant)) / (2.0 * a);
        if(t>tmin && t<tmax)
        {
            record.t = t;
            record.normal = unit_vector(r.point_at_parameter(t) - center);
            record.p = r.point_at_parameter(t);
            record.mat_ptr = this->mat;
            return true;
        }
    }
    return false;

}
// Static bounding box (independent of the time interval).
bool sphere::bounding_box(float t0,float t1,aabb &box)const
{
    box = aabb((center-vec3(radius,radius,radius)),(center+vec3(radius,radius,radius)));
    return true;
}
#endif