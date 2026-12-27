// Dielectric material combining refraction with Schlick-approximated Fresnel reflection.
#ifndef MATERIAL_DIELECTRIC_H
#define MATERIAL_DIELECTRIC_H
#include "ray.h"
#include "hitable.h"
#include "material.h"

bool refract(const ray &ray_in, float ni_over_nt, const vec3 &normal,vec3 &refracted);
float schlick(float ray_in_cos, float ref_out ,float ref_idx);


class dielectric:public material
{
    public:
        vec3 albedo;
        float ref_idx; // Refractive index of the dielectric
        float ref_out; // Refractive index of the surrounding medium
        
        dielectric(const vec3 &a, float ref_idx, float ref_out)
        {
            this->albedo = a;
            this->ref_idx = ref_idx;
            this->ref_out = ref_out;
        }
        
        virtual bool scatter(const ray &ray_in, const hit_record &record, vec3 &attenuation, ray &scattered)const;
        

};



// Monte Carlo dielectric scattering using Snell's law, total internal reflection, and Schlick's approximation.
bool dielectric::scatter(const ray &ray_in, const hit_record &record, vec3 &attenuation, ray &scattered)const
{
    float ni;
    float nt;
    vec3 ray_in_normal;
    vec3 refracted;
    float ray_in_cos;
    float reflect_prob;

    float d = dot(ray_in.direction(), record.normal);
    // Ray traveling outward relative to the surface normal (exiting the dielectric).
    if(d>0)
    {
        // Orient the normal against the incident ray and assign incident/transmitted indices.
        ray_in_normal = -record.normal;
        ni = this->ref_idx;
        nt = this->ref_out;
        attenuation = this->albedo;
        ray_in_cos = fabs(dot(unit_vector(ray_in.direction()),ray_in_normal));
    }
    // Ray entering from the exterior medium.
    else
    {
        ray_in_normal = record.normal;
        ni = this->ref_out;
        nt = this->ref_idx;
        attenuation = this->albedo;
        ray_in_cos = fabs(dot(unit_vector(ray_in.direction()),ray_in_normal));
    }
    if(refract(ray_in, ni/nt, ray_in_normal, refracted))
    {
        if(d>0)reflect_prob = schlick(ray_in_cos,this->ref_idx,this->ref_out);
        else reflect_prob = schlick(ray_in_cos,this->ref_out,this->ref_idx);
    }
    else
    {
        scattered = ray(record.p,reflect(unit_vector(ray_in.direction()),record.normal));
       reflect_prob = 1.0;
    }

    // Stochastically select reflection versus refraction with the Fresnel probability.
    if(drand48()<reflect_prob)
    {
       
        scattered = ray(record.p,reflect(unit_vector(ray_in.direction()),record.normal));
    }
    else
    {
         scattered = ray(record.p,refracted);
    }
    return true;
}

bool refract(const ray &ray_in, float ni_over_nt, const vec3 &normal,vec3 &refracted)
{
    vec3 uray_in = unit_vector(ray_in.direction());
    // Cosine of the signed angle between incident direction and normal.
    float cos_ri = dot(uray_in,normal);
    float discriminant = 1 - (ni_over_nt * ni_over_nt*(1-cos_ri * cos_ri));
    if (discriminant > 0)
    {
        // Vector form of Snell's law: scale the tangential component by n_i/n_t and
        // reconstruct the transmitted normal component from sin(theta_t)^2.
        refracted = ni_over_nt*(uray_in-normal*cos_ri) - normal*sqrt(discriminant);
        return true;
    } 
    else
        return false;
}

// Schlick approximation: R(theta) = R0 + (1 - R0)(1 - cos(theta))^5, with R0 = ((n_t - n_i)/(n_t + n_i))^2.
float schlick(float ray_in_cos, float ref_out ,float ref_idx)
{
    float r0 = (ref_out-ref_idx) / (ref_out+ref_idx);
    r0 = r0 * r0;
    float r1 = r0 + (1 - r0) * pow((1 - ray_in_cos),5);
    return r1;
}

#endif