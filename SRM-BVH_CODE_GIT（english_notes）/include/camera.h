#ifndef CAMERAH
#define CAMERAH
#include <ray.h>

class camera
{
    vec3 lower_left_corner;
    vec3 horizontal;
    vec3 vertical;
    vec3 origin;
    vec3 u,v,w;
    float len_radius;

    float time0;
    float time1;
    
    public:
        camera():lower_left_corner(vec3(-2.0, -1.0, -1.0)),horizontal(vec3(4.0, 0.0, 0.0)), vertical(vec3(0.0, 2.0, 0.0)), origin(vec3(0.0, 0.0, 0.0)),time0(0.0),time1(1.0){};
        camera(float vfov,float aspect,float t0,float t1) // Vertical field of view in degrees, image aspect ratio, and shutter interval.
        {
            float rand_theta = vfov * M_PI / 180;
            float height = 2 * tan(rand_theta / 2);
            float width = height * aspect;
            this->lower_left_corner = vec3(-width/2,-height/2,-1);
            this->horizontal = vec3(width, 0.0, 0.0);
            this->vertical = vec3(0.0, height, 0.0);
            this->origin = vec3(0.0, 0.0, 0.0);

            this->len_radius=0.0f;
            this->time0 = t0;
            this->time1 = t1;
        }
        // Pinhole camera specified by position, target, up vector, vertical FOV (degrees), and aspect ratio.
        // Camera basis: w points from target to camera; u = normalize(vup x w); v = w x u.
         camera(vec3 look_from, vec3 look_at, vec3 vup ,float vfov, float aspect,float t0,float t1):
         origin(look_from),time0(t0),time1(t1)
         {
            this->w = unit_vector(origin - look_at);
            this->u = unit_vector(cross(vup,w));
            this->v = cross(w,u);
            float rand_theta = vfov * M_PI / 180;
            float height = 2 * tan(rand_theta / 2);
            float width = height * aspect;
            this->horizontal = width*u;
            this->vertical = height*v;
            this->lower_left_corner = origin - w - u * width/2 - v * height/2;

            this->len_radius=0.0f;
         }

         // Depth-of-field camera; aperture denotes lens diameter and focus_dist the focal-plane distance.
        camera(vec3 look_from, vec3 look_at, vec3 vup ,float vfov, float aspect, float aperture, float focus_dist,float t0,float t1):origin(look_from),time0(t0),time1(t1)
        {
            this->len_radius = aperture/2;
            this->w = unit_vector(origin - look_at);
            this->u = unit_vector(cross(vup,w));
            this->v = cross(w,u);
            float rand_theta = vfov * M_PI / 180;
            float height = 2 * tan(rand_theta / 2);
            float width = height * aspect;
            this->horizontal = focus_dist*width*u;
            this->vertical = focus_dist*height*v;
            this->lower_left_corner = origin - w * focus_dist - u * focus_dist * width/2 - v * focus_dist * height/2;
        }
        ray get_ray(float s, float t)
        {
            // Sample ray time uniformly over the shutter interval [time0, time1].
            float time = this->time0 + (this->time1 - this->time0) * drand48();

            if(this->len_radius==0.0f)
                return ray(origin, lower_left_corner + s*horizontal + t*vertical - this->origin,time);
            else
                {
                    vec3 rd = this->len_radius * random_in_unit_disk();
                    vec3 offset = u*rd.x() + v*rd.y();
                    return ray(origin+offset, lower_left_corner + s*horizontal + t*vertical - this->origin - offset,time);
                }
        }
};

#endif