/**
 * 光线类
 * 2025.12.30
 * 2026.1.21 增加时间轴
 */
#ifndef RAYH
#define RAYH
#include <vec3.h>

class ray
{
    public:
        ray(){}
        ray(const vec3& a, const vec3 & b, float ti = 0.0){A = a; B = b; _time = ti;}//add
        vec3 origin() const {return A;}
        vec3 direction() const {return B;}
        float time() const {return _time;}//add
        vec3 point_at_parameter(float t) const {return A + t*B; }
        
        vec3 A;
        vec3 B;
        //add:增加时间变量
        float _time;
};

#endif