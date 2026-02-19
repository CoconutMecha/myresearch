/**
 * 2026-1-23
 * BVH优化算法-aabb盒子
 */
#ifndef BVH_AABB_H
#define BVH_AABB_H

#include "vec3.h"
#include "hitable.h"
#include "ray.h"
inline float ffmin(float a, float b){return a < b ? a : b;}
inline float ffmax(float a, float b){return a > b ? a : b;}
//vec3版本
// 新增：vec3向量版本
// 向量与向量比较：x/y/z分别取最大/最小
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
        //aabb盒子的大小两个对角顶点
        vec3 v_min;
        vec3 v_max;
        aabb(){}
        //初始化
        aabb(vec3 m, vec3 n):v_min(m),v_max(n){}
        vec3 vmin()const {return v_min;}
        vec3 vmax()const {return v_max;}
         //新增：计算包围盒中心用于稀疏度计算
        vec3 center() const {
            return (v_min + v_max) * 0.5f;
        }
        // 新增：计算AABB体积（八叉树稀疏度核心依赖）
        float volume() const {
            vec3 d = v_max - v_min;
            return d.x() * d.y() * d.z();
        }
        //计算是否击中aabb盒子
        bool hit(const ray &ray_in, float tmin, float tmax) const;
};

bool aabb::hit(const ray &ray_in, float tmin, float tmax)const
{
    //x/y/z
    for(int i=0; i<3; i++)
    {
        
        //先计算出当前轴的t0,t1
        //(x0-Ax0) / Bx0
        //解决分母为零的情况,分母为0时用极小值替代
        float Bx = ray_in.direction()[i]==0 ? std::numeric_limits<float>::epsilon() : ray_in.direction()[i];
        float t0 = ffmin((v_min[i] - ray_in.origin()[i]) / ray_in.direction()[i],
                         (v_max[i] - ray_in.origin()[i]) / ray_in.direction()[i]);
        float t1 = ffmax((v_min[i] - ray_in.origin()[i]) / ray_in.direction()[i],
                         (v_max[i] - ray_in.origin()[i]) / ray_in.direction()[i]);
        //计算是否有交界
        //这里不断更新tmin,tamx的范围，tmax<tmin说明二者无交集直接退出，画图可明显看出
        tmin = ffmax(t0,tmin);
        tmax = ffmin(t1,tmax);
        if(tmax < tmin) return false;
    }
    return true;

}

inline aabb surrounding_box(aabb box0,aabb box1)
{
    //最小的顶点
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