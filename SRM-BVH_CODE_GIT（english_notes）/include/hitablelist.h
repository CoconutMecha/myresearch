#ifndef HITABLELISTH
#define HITABLELISTH
#include "hitable.h"

class hitablelist:public hitable
{
    public:
        hitablelist(){}
        hitablelist(hitable **list, int list_size):list(list), list_size(list_size){};
        virtual bool hit(const ray &r, float tmin, float tmax, hit_record &record) const;
        virtual bool bounding_box(float t0,float t1,aabb &box) const;
        hitable **list; // Array of primitive pointers
        int list_size;
};

bool hitablelist::hit(const ray &r, float tmin, float tmax,hit_record &record) const
{
    hit_record temp_record;
    bool ishit = false;
    double closest = tmax; // Track the closest intersection found so far.
    for(int i=0; i<list_size; i++)
    {
        if( list[i]->hit(r, tmin, closest, temp_record))
        {
            closest = temp_record.t;
            ishit = true;
            record = temp_record;
        }
    }
    
    return ishit;
}

// Compute the union bounding box of all non-null primitives in the list.
bool hitablelist::bounding_box(float t0, float t1, aabb &box)const
{
    if(list_size < 1||list[0] == nullptr) return false;
    aabb temp_box;
   
    bool first_hit = list[0]->bounding_box(t0,t1,temp_box);
    if(!first_hit) 
        return false;
    else 
        box = temp_box;
    for(int i=1; i<list_size; i++)
    {
        if(list[i] == nullptr) return false;
        if(list[i]->bounding_box(t0,t1,temp_box))
            box = surrounding_box(box,temp_box);
        else
            return false;
    }
    return true;
}

#endif