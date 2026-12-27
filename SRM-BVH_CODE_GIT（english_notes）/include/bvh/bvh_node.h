// Bounding volume hierarchy with variance-based split-axis selection.
#ifndef BVH_BVH_NODE_H
#define BVH_BVH_NODE_H
#include "hitable.h"
#include "hitablelist.h"
#include <stdlib.h>
#include <iostream>
using namespace std;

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
    box = this->box; // Copy the stored bounding box to the output reference.
    return true;
}

bool bvh_node::hit(const ray &r, float tmin, float tmax, hit_record &record)const
{
    if(box.hit(r,tmin,tmax))
    {
        hit_record left_record,right_record;
        bool hit_left = left->hit(r,tmin,tmax,left_record);
        bool hit_right = right->hit(r,tmin,tmax,right_record);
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
        else if(hit_left)
        {
            record = left_record;
            return true;
        }
        else if(hit_right)
        {
            record = right_record;
            return true;
        }
        else return false;
    }
    else return false;

}

bvh_node::bvh_node( hitable **l, int n,float t0,float t1)
{
    if (n <= 0) return; // Handle an empty primitive set defensively.
    vec3 sum_xyz(0.0f, 0.0f, 0.0f);
    vec3 sum_xyz2(0.0f, 0.0f, 0.0f);

    for (int i = 0; i < n; i++)
    {
        aabb obj_box;
        if (!l[i]->bounding_box(t0, t1, obj_box))
        {
            cerr << "no bounding box in bvh_node constructor\n";
            continue;
        }
        vec3 center = (obj_box.v_min + obj_box.v_max) / 2.0f;
        sum_xyz += center;
        sum_xyz2 += center * center;
    }

    // Component-wise variance Var(X) = E(X^2) - E(X)^2 of bounding-box centroids.
    vec3 mean = sum_xyz / float(n);
    vec3 var = (sum_xyz2 / float(n)) - (mean * mean);

    // Select the coordinate axis with maximum centroid variance.
    int axis = 0;
    if (var.y() > var.x()) axis = 1;
    if (var.z() > var[axis]) axis = 2;

    // Partition objects along the chosen axis and recurse on equal-size subsets.
    if(axis==0) qsort(l,n,sizeof(hitable*),box_x_compare);
    if(axis==1) qsort(l,n,sizeof(hitable*),box_y_compare);
    else qsort(l,n,sizeof(hitable*),box_z_compare);

    if(n==1) left = right = l[0]; // For a single primitive, both child pointers reference the same object.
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

    // Union child bounding boxes to form the parent bounds.
    aabb box_left, box_right;
    if(!left->bounding_box(t0, t1, box_left) || !right->bounding_box(t0, t1, box_right))
    {
       cerr << "no bounding box";
    }
    box = surrounding_box(box_left, box_right);
}

// Comparator along the x-axis.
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

// Comparator along the y-axis.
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

// Comparator along the z-axis.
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