//几何方差选轴的方式
#ifndef BVH_BVH_NODE_H
#define BVH_BVH_NODE_H
#include "hitable.h"
#include "hitablelist.h"
#include <stdlib.h>
#include <iostream>
using namespace std;

//函数声明
int box_x_compare(const void *a, const void *b);
int box_y_compare(const void *a, const void *b);
int box_z_compare(const void *a, const void *b);

class bvh_node:public hitable
{
public:
    bvh_node(){}
    bvh_node(hitable **l, int n, float t0,float t1);
    virtual bool hit(const ray &r, float tmin, float tmax, hit_record &record) const;
    virtual bool bounding_box(float t0, float t1, aabb &box) const ;

    hitable *left;
    hitable *right;
    aabb box;

};

bool bvh_node::bounding_box(float t0,float t1,aabb &box) const
{
    box = this->box;//将引用的外部变量值修改为类中的box
    return true;
}

bool bvh_node::hit(const ray &r, float tmin, float tmax, hit_record &record)const
{
    if(box.hit(r,tmin,tmax))
    {
        hit_record left_record,right_record;
        //击中左节点
        bool hit_left = left->hit(r,tmin,tmax,left_record);
        //击中右节点
        bool hit_right = right->hit(r,tmin,tmax,right_record);
        //情况1，同时击中左右节点选择最近的
        if(hit_left && hit_right)
        {
            if(left_record.t<right_record.t)
            {
                record = left_record;
            }
            else
            {
                record = right_record;
            }
            return true;
        }
        //情况2命中左节点
        else if(hit_left)
        {
            record = left_record;
            return true;
        }
        //情况3命中右节点
        else if(hit_right)
        {
            record = right_record;
            return true;
        }
        else return false;
    }
    else return false;

}

//几何坐标方差选轴
bvh_node::bvh_node( hitable **l, int n,float t0,float t1)
{
    // ========== 几何坐标方差选轴 开始 ==========
    if (n <= 0) return; // 边界防护：空物体集直接返回
    vec3 sum_xyz(0.0f, 0.0f, 0.0f);    // 存储三轴坐标和
    vec3 sum_xyz2(0.0f, 0.0f, 0.0f);   // 存储三轴坐标平方和

    // 遍历所有物体，统计几何中心的坐标和、平方和
    for (int i = 0; i < n; i++)
    {
        aabb obj_box;
        if (!l[i]->bounding_box(t0, t1, obj_box))
        {
            cerr << "no bounding box in bvh_node constructor\n";
            continue;
        }
        // 计算物体包围盒的几何中心
        vec3 center = (obj_box.v_min + obj_box.v_max) / 2.0f;
        // 累加和、平方和
        sum_xyz += center;
        sum_xyz2 += center * center;
    }

    // 计算三轴的均值 E(X) 和方差 Var(X) = E(X?) - [E(X)]?
    vec3 mean = sum_xyz / float(n);
    vec3 var = (sum_xyz2 / float(n)) - (mean * mean);

    // 选择方差最大的轴作为分裂轴
    int axis = 0;
    if (var.y() > var.x()) axis = 1;
    if (var.z() > var[axis]) axis = 2;
    // ========== 几何坐标方差选轴 结束 ==========

    // 按选好的轴排序（复用原有排序函数，无修改）
    if(axis==0) qsort(l,n,sizeof(hitable*),box_x_compare);
    if(axis==1) qsort(l,n,sizeof(hitable*),box_y_compare);
    else qsort(l,n,sizeof(hitable*),box_z_compare);

    // 二分构建BVH树
    if(n==1) left = right = l[0];//单物体，左右节点指向同一物体，防止空指针
    else if(n==2)
    {
        left = l[0];
        right = l[1];
    }
    else
    {
        left = new bvh_node(l,n/2,t0,t1);
        right = new bvh_node(l + n/2, n - n/2, t0, t1);
    }

    // 合并左右子节点的包围盒
    aabb box_left, box_right;
    if(!left->bounding_box(t0, t1, box_left) || !right->bounding_box(t0, t1, box_right))
    {
       cerr << "no bounding box";
    }
    box = surrounding_box(box_left, box_right);
}

//x轴比较函数
inline int box_x_compare(const void *a, const void *b)
{
    aabb box_left, box_right;
    hitable *ah = *(hitable**)a;
    hitable *bh = *(hitable**)b;
    if(!ah->bounding_box(0,0, box_left) || !bh->bounding_box(0,0, box_right))
        std::cerr << "no bounding box in bvh_node constructor\n";
    if ( box_left.v_min.x() - box_right.v_min.x() < 0.0 )
        return -1;
    else
        return 1; 
}

//y轴比较函数
inline int box_y_compare(const void *a, const void *b)
{
    aabb box_left, box_right;
    hitable *ah = *(hitable**)a;
    hitable *bh = *(hitable**)b;
    if(!ah->bounding_box(0,0, box_left) || !bh->bounding_box(0,0, box_right))
        std::cerr << "no bounding box in bvh_node constructor\n";
    if ( box_left.v_min.y() - box_right.v_min.y() < 0.0 )
        return -1;
    else
        return 1; 
}

//z轴比较函数
inline int box_z_compare(const void *a, const void *b)
{
    aabb box_left, box_right;
    hitable *ah = *(hitable**)a;
    hitable *bh = *(hitable**)b;
    if(!ah->bounding_box(0,0, box_left) || !bh->bounding_box(0,0, box_right))
        std::cerr << "no bounding box in bvh_node constructor\n";
    if ( box_left.v_min.z() - box_right.v_min.z() < 0.0 )
        return -1;
    else
        return 1;   
}

#endif