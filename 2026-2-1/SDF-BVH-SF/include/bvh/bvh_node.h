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

//构造函数
bvh_node::bvh_node( hitable **l, int n,float t0,float t1)
{
    //采用选择随机轴排序的方法
    int axis = int(3 * drand48());
    //x轴
    if(axis==0) qsort(l,n,sizeof(hitable*),box_x_compare);
    //y轴
    if(axis==1) qsort(l,n,sizeof(hitable*),box_y_compare);
    //z轴
    else qsort(l,n,sizeof(hitable*),box_z_compare);
    //当只有一个元素时，作为叶子节点
    if(n==1) left = right = l[0];//这里左右同时赋值可以防止空指针，同时命中其中一个后会更新t，再命中另一侧会因为t不满足条件而跳过
    else if(n==2)
    {
        left = l[0];
        right = l[1];
    }
    //当元素大于两个是开始二分法构建BVH树
    else
    {
        left = new bvh_node(l,n/2,t0,t1);
        right = new bvh_node(l + n/2, n - n/2, t0, t1);
    }
    aabb box_left, box_right;
    if(!left->bounding_box(t0, t1, box_left) || !right->bounding_box(t0, t1, box_right))
    {
       cerr << "no bounding box";
    }
    box = surrounding_box(box_left, box_right);
}

//const void *a, const void *b:qsort会根据内部排序算法自动取出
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