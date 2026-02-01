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
    // 构造函数
    vec3() {}
    vec3(float e0, float e1, float e2) { e[0] = e0; e[1] = e1; e[2] = e2; }

    // 访问接口（位置用x/y/z，颜色用r/g/b）
    inline float x() const { return e[0]; }
    inline float y() const { return e[1]; }
    inline float z() const { return e[2]; }
    inline float r() const { return e[0]; }
    inline float g() const { return e[1]; }
    inline float b() const { return e[2]; }

    // 一元运算符
    inline const vec3& operator+() const { return *this; }
    inline vec3 operator-() const { return vec3(-e[0], -e[1], -e[2]); }
    inline float operator[](int i) const { return e[i]; }

    // 复合赋值运算符（声明）
    inline vec3& operator+=(const vec3 &v2);
    inline vec3& operator-=(const vec3 &v2);
    inline vec3& operator*=(const vec3 &v2);
    inline vec3& operator/=(const vec3 &v2);
    inline vec3& operator*=(const float t);
    inline vec3& operator/=(const float t);

    // 长度相关函数
    inline float length() const {
        return sqrt(e[0]*e[0] + e[1]*e[1] + e[2]*e[2]);
    }
    inline float squared_length() const {
        return e[0]*e[0] + e[1]*e[1] + e[2]*e[2];
    }

    // 单位向量函数（声明）
    inline void make_unit_vector();

    // 成员变量
    float e[3];
};

// -------------------------- 类成员函数实现 --------------------------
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

// -------------------------- 全局函数实现 --------------------------
// 输入输出运算符
inline std::istream& operator>>(std::istream &is, vec3 &t) {
    is >> t.e[0] >> t.e[1] >> t.e[2];
    return is;
}

inline std::ostream& operator<<(std::ostream &os, const vec3 &t) {
    os << t.e[0] << " " << t.e[1] << " " << t.e[2];
    return os;
}

// 二元运算符（向量-向量）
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

// 标量运算
inline vec3 operator*(float t, const vec3 &v) {
    return vec3(t*v.e[0], t*v.e[1], t*v.e[2]);
}

inline vec3 operator/(vec3 v, float t) {
    return vec3(v.e[0]/t, v.e[1]/t, v.e[2]/t);
}

inline vec3 operator*(const vec3 &v, float t) {
    return vec3(t*v.e[0], t*v.e[1], t*v.e[2]);
}

// 点积 & 叉积
inline float dot(const vec3 &v1, const vec3 &v2) {
    return v1.e[0]*v2.e[0] + v1.e[1]*v2.e[1] + v1.e[2]*v2.e[2];
}

inline vec3 cross(const vec3 &v1, const vec3 &v2) {
    return vec3( (v1.e[1]*v2.e[2] - v1.e[2]*v2.e[1]),
                -(v1.e[0]*v2.e[2] - v1.e[2]*v2.e[0]),
                 (v1.e[0]*v2.e[1] - v1.e[1]*v2.e[0]) );
}

// 单位向量工具函数
inline vec3 unit_vector(vec3 v) {
    return v / v.length();
}



//环境不支持drand48(),使用别的方法
inline double drand48()
{
    // 1. static修饰：整个程序只创建1次，避免高频构造/析构导致的崩溃
    static std::default_random_engine eng(static_cast<unsigned int>(time(nullptr)));
    static std::uniform_real_distribution<double> dist(0.0, 1.0); // [0.0,1.0)

    return dist(eng);
}
//单位球内的随机点
inline vec3 random_in_unit_sphere()
{
    vec3 p;
    do
    {
        //范围在[-1，1）,左闭右开是图形学常见写法，这里开闭空间影响不大，改为（-1，1）性价比极低
        p = (2.0 * vec3(drand48(),drand48(),drand48())) - vec3(1.0,1.0,1.0);
        
    } while (p.squared_length()>=1.0);//>=,>没区别，取求内部和球面都可以
    return p;
}

//指定半径球内的随机点
inline vec3 random_in_sphere(float radius)
{
    vec3 p;
    do
    {
        //范围在[-1，1）,左闭右开是图形学常见写法，这里开闭空间影响不大，改为（-1，1）性价比极低
        p = (2.0 * vec3(drand48(),drand48(),drand48())) - vec3(1.0,1.0,1.0);
        
    } while (p.squared_length()>=radius);//>=,>没区别，取求内部和球面都可以
    return p;
}

//单位圆盘内的随机点
inline vec3 random_in_unit_disk()
{
    vec3 p;
    do
    {
        p = (2.0 * vec3(drand48(),drand48(),0)) - vec3(1.0,1.0,0.0);
        
    } while (dot(p,p)>=1.0);
    return p;
}

//求反射光线
//a：入射光线 n:法线
inline vec3 reflect(const vec3 &a, const vec3 &n)
{
    vec3 a1 = unit_vector(a);
    vec3 n1 = unit_vector(n);
    return a1- (2 * dot(a1,n1) * n1);
}

#endif // VEC3_H