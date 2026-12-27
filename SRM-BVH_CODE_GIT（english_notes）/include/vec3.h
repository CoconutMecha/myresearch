#ifndef VEC3_H
#define VEC3_H
#define M_PI 3.14159265358979323846
#include <math.h>
#include <stdlib.h>
#include <iostream>
#include <random>
#include <ctime>
#include <algorithm>
class vec3 {
public:
    vec3() {}
    vec3(float e0, float e1, float e2) { e[0] = e0; e[1] = e1; e[2] = e2; }

    // Positional accessors (x, y, z) and color accessors (r, g, b).
    inline float x() const { return e[0]; }
    inline float y() const { return e[1]; }
    inline float z() const { return e[2]; }
    inline float r() const { return e[0]; }
    inline float g() const { return e[1]; }
    inline float b() const { return e[2]; }

    inline const vec3& operator+() const { return *this; }
    inline vec3 operator-() const { return vec3(-e[0], -e[1], -e[2]); }
    inline float operator[](int i) const { return e[i]; }

    inline vec3& operator+=(const vec3 &v2);
    inline vec3& operator-=(const vec3 &v2);
    inline vec3& operator*=(const vec3 &v2);
    inline vec3& operator/=(const vec3 &v2);
    inline vec3& operator*=(const float t);
    inline vec3& operator/=(const float t);

    inline float length() const {
        return sqrt(e[0]*e[0] + e[1]*e[1] + e[2]*e[2]);
    }
    inline float squared_length() const {
        return e[0]*e[0] + e[1]*e[1] + e[2]*e[2];
    }

    inline void make_unit_vector();

    float e[3];
};

inline void vec3::make_unit_vector() {
    float k = 1.0 / sqrt(e[0]*e[0] + e[1]*e[1] + e[2]*e[2]);
    e[0] *= k; e[1] *= k; e[2] *= k;
}

inline vec3& vec3::operator+=(const vec3 &v) {
    e[0] += v.e[0];
    e[1] += v.e[1];
    e[2] += v.e[2];
    return *this;
}

inline vec3& vec3::operator*=(const vec3 &v) {
    e[0] *= v.e[0];
    e[1] *= v.e[1];
    e[2] *= v.e[2];
    return *this;
}

inline vec3& vec3::operator/=(const vec3 &v) {
    e[0] /= v.e[0];
    e[1] /= v.e[1];
    e[2] /= v.e[2];
    return *this;
}

inline vec3& vec3::operator-=(const vec3 &v) {
    e[0] -= v.e[0];
    e[1] -= v.e[1];
    e[2] -= v.e[2];
    return *this;
}

inline vec3& vec3::operator*=(const float t) {
    e[0] *= t;
    e[1] *= t;
    e[2] *= t;
    return *this;
}

inline vec3& vec3::operator/=(const float t) {
    float k = 1.0/t;
    e[0] *= k;
    e[1] *= k;
    e[2] *= k;
    return *this;
}

inline std::istream& operator>>(std::istream &is, vec3 &t) {
    is >> t.e[0] >> t.e[1] >> t.e[2];
    return is;
}

inline std::ostream& operator<<(std::ostream &os, const vec3 &t) {
    os << t.e[0] << " " << t.e[1] << " " << t.e[2];
    return os;
}

inline vec3 operator+(const vec3 &v1, const vec3 &v2) {
    return vec3(v1.e[0] + v2.e[0], v1.e[1] + v2.e[1], v1.e[2] + v2.e[2]);
}

inline vec3 operator-(const vec3 &v1, const vec3 &v2) {
    return vec3(v1.e[0] - v2.e[0], v1.e[1] - v2.e[1], v1.e[2] - v2.e[2]);
}

inline vec3 operator*(const vec3 &v1, const vec3 &v2) {
    return vec3(v1.e[0] * v2.e[0], v1.e[1] * v2.e[1], v1.e[2] * v2.e[2]);
}

inline vec3 operator/(const vec3 &v1, const vec3 &v2) {
    return vec3(v1.e[0] / v2.e[0], v1.e[1] / v2.e[1], v1.e[2] / v2.e[2]);
}

inline vec3 operator*(float t, const vec3 &v) {
    return vec3(t*v.e[0], t*v.e[1], t*v.e[2]);
}

inline vec3 operator/(vec3 v, float t) {
    return vec3(v.e[0]/t, v.e[1]/t, v.e[2]/t);
}

inline vec3 operator*(const vec3 &v, float t) {
    return vec3(t*v.e[0], t*v.e[1], t*v.e[2]);
}

inline float dot(const vec3 &v1, const vec3 &v2) {
    return v1.e[0]*v2.e[0] + v1.e[1]*v2.e[1] + v1.e[2]*v2.e[2];
}

inline vec3 cross(const vec3 &v1, const vec3 &v2) {
    return vec3( (v1.e[1]*v2.e[2] - v1.e[2]*v2.e[1]),
                -(v1.e[0]*v2.e[2] - v1.e[2]*v2.e[0]),
                 (v1.e[0]*v2.e[1] - v1.e[1]*v2.e[0]) );
}

inline vec3 unit_vector(vec3 v) {
    return v / v.length();
}



// Portable replacement for POSIX drand48() using a persistent random engine.
inline double drand48()
{
    // Static storage constructs the engine and distribution only once.
    static std::default_random_engine eng(static_cast<unsigned int>(time(nullptr)));
    static std::uniform_real_distribution<double> dist(0.0, 1.0);

    return dist(eng);
}
// Rejection-sampled random point inside the unit sphere.
inline vec3 random_in_unit_sphere()
{
    vec3 p;
    do
    {
        p = (2.0 * vec3(drand48(),drand48(),drand48())) - vec3(1.0,1.0,1.0);
        
    } while (p.squared_length()>=1.0);
    return p;
}

inline vec3 random_in_sphere(float radius)
{
    vec3 p;
    do
    {
        p = (2.0 * vec3(drand48(),drand48(),drand48())) - vec3(1.0,1.0,1.0);
        
    } while (p.squared_length()>=radius);
    return p;
}

// Rejection-sampled random point inside the unit disk in the z = 0 plane.
inline vec3 random_in_unit_disk()
{
    vec3 p;
    do
    {
        p = (2.0 * vec3(drand48(),drand48(),0)) - vec3(1.0,1.0,0.0);
        
    } while (dot(p,p)>=1.0);
    return p;
}

// Compute reflection of incident direction `a` about surface normal `n`.
inline vec3 reflect(const vec3 &a, const vec3 &n)
{
    vec3 a1 = unit_vector(a);
    vec3 n1 = unit_vector(n);
    return a1- (2 * dot(a1,n1) * n1);
}

#endif // VEC3_H