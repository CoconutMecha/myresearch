#ifndef TWO_LEVEL_BVH_NODE_SDF_NOSTEP_H // Include guard matching the no-stepping ablation class name.
#define TWO_LEVEL_BVH_NODE_SDF_NOSTEP_H

#include "../hitable.h"
#include "aabb.h"
#include "bvh_node.h"
#include "../sdf/sdf.h"
#include "../object/sphere.h"
#include "../object/cube.h"
#include <cstdlib>
#include <cstring>
#include <algorithm>

using namespace std;

// Ablation variant: retains SDF gradient-variance axis selection but replaces SDF
// sphere tracing at leaves with exact per-primitive intersection.
class two_level_bvh_node_sdf_nostep : public hitable {
public:
    hitable* left_bvh;
    hitable* right_bvh;
    aabb box;
    const int MIN_OBJECTS = 5; // Leaf-size threshold shared with the full method

public:
    two_level_bvh_node_sdf_nostep(hitable** l, int n, float t0 = 0.0f, float t1 = 1.0f);
    ~two_level_bvh_node_sdf_nostep() { 
        delete left_bvh; 
        delete right_bvh; 
        if(leaf_list) delete[] leaf_list;
    }
    virtual bool hit(const ray& r, float tmin, float tmax, hit_record& rec) const override;
    virtual bool bounding_box(float t0, float t1, aabb& box) const override { box = this->box; return true; }

private:
    hitable** copy_hitable_array(hitable** l, int n) const;
    vec3 get_geo_center(hitable* geo, float t0, float t1) const;
    void sort_by_axis(hitable** l, int n, int axis) const;
    void get_cluster_info(hitable** l, int n, const aabb& total_box, vec3& cluster_center, float& cluster_radius) const;

    vec3 sdf_cluster_center;  // Cluster center for SDF-based axis selection
    float sdf_cluster_radius; // Cluster radius for SDF-based axis selection
    bool is_sdf_leaf;         // Marks nodes traversed by exact per-primitive leaf intersection

    // Leaf primitive storage for exact intersection in the no-stepping ablation
    hitable** leaf_list;
    int leaf_n;
};

hitable** two_level_bvh_node_sdf_nostep::copy_hitable_array(hitable** l, int n) const {
    if (!l || n <= 0) return NULL;
    hitable** new_arr = new hitable*[n];
    memcpy(new_arr, l, n * sizeof(hitable*));
    return new_arr;
}

vec3 two_level_bvh_node_sdf_nostep::get_geo_center(hitable* geo, float t0, float t1) const {
    sphere* s = dynamic_cast<sphere*>(geo);
    if (s) return s->center;
    cube* c = dynamic_cast<cube*>(geo);
    if (c) return c->get_center();
    aabb temp_box;
    geo->bounding_box(t0, t1, temp_box);
    return temp_box.center();
}

void two_level_bvh_node_sdf_nostep::sort_by_axis(hitable** l, int n, int axis) const {
    sort(l, l + n, [this, axis](hitable* a, hitable* b) {
        vec3 c_a = get_geo_center(a, 0.0f, 1.0f);
        vec3 c_b = get_geo_center(b, 0.0f, 1.0f);
        return c_a[axis] < c_b[axis];
    });
}

bool two_level_bvh_node_sdf_nostep::hit(const ray& r, float tmin, float tmax, hit_record& rec) const {
    if (!box.hit(r, tmin, tmax)) return false;

    // Exact per-primitive intersection at leaves; no SDF sphere tracing is performed.
    if (is_sdf_leaf) {
        hit_record temp_rec;
        bool hit_anything = false;
        float closest_so_far = tmax;
        for (int i = 0; i < leaf_n; ++i) {
            if (leaf_list[i]->hit(r, tmin, closest_so_far, temp_rec)) {
                hit_anything = true;
                closest_so_far = temp_rec.t;
                rec = temp_rec;
            }
        }
        return hit_anything;
    }

    hit_record left_rec, right_rec;
    bool hit_l = false, hit_r = false;
    float cur_tmax = tmax;

    if (left_bvh) {
        hit_l = left_bvh->hit(r, tmin, cur_tmax, left_rec);
        if (hit_l) cur_tmax = left_rec.t;
    }
    if (right_bvh) {
        hit_r = right_bvh->hit(r, tmin, cur_tmax, right_rec);
    }

    if (hit_l && hit_r) {
        rec = left_rec.t < right_rec.t ? left_rec : right_rec;
        return true;
    } else if (hit_l) {
        rec = left_rec;
        return true;
    } else if (hit_r) {
        rec = right_rec;
        return true;
    }
    return false;
}

void two_level_bvh_node_sdf_nostep::get_cluster_info(hitable** l, int n, const aabb& total_box, vec3& cluster_center, float& cluster_radius) const {
    vec3 sum_center(0.0f, 0.0f, 0.0f);
    int valid = 0;
    const vec3 box_center = total_box.center();

    for (int k = 0; k < n; ++k) {
        sphere* s = dynamic_cast<sphere*>(l[k]);
        if (s) {
            sum_center += s->center;
            float dist = (s->center - box_center).length() + s->radius;
            if (dist > cluster_radius) cluster_radius = dist;
            valid++;
        } else {
            vec3 c = get_geo_center(l[k], 0.0f, 1.0f);
            sum_center += c;
            float dist = (c - box_center).length() + (total_box.v_max - total_box.v_min).x() * 0.1f;
            if (dist > cluster_radius) cluster_radius = dist;
            valid++;
        }
    }

    if (valid == 0) {
        cluster_center = box_center;
        cluster_radius = (total_box.v_max - total_box.v_min).length() * 0.5f;
    } else {
        cluster_center = sum_center / (float)valid;
        cluster_radius = cluster_radius * 1.1f; // Margin around the cluster envelope.
    }
}

two_level_bvh_node_sdf_nostep::two_level_bvh_node_sdf_nostep(hitable** l, int n, float t0, float t1)
    : left_bvh(NULL), right_bvh(NULL), is_sdf_leaf(false), 
      sdf_cluster_center(0.0f,0.0f,0.0f), sdf_cluster_radius(0.0f),
      leaf_list(NULL), leaf_n(0) {
    if (n <= 0) {
        box = aabb(vec3(-1.0f, -1.0f, -1.0f), vec3(1.0f, 1.0f, 1.0f));
        return;
    }

    // Small nodes store their primitives for exact leaf intersection.
    if (n <= MIN_OBJECTS) {
        aabb total_box;
        l[0]->bounding_box(t0, t1, total_box);
        for (int i = 1; i < n; ++i) {
            aabb temp_box;
            l[i]->bounding_box(t0, t1, temp_box);
            total_box = surrounding_box(total_box, temp_box);
        }
        get_cluster_info(l, n, total_box, sdf_cluster_center, sdf_cluster_radius);
        leaf_list = copy_hitable_array(l, n);
        leaf_n = n;
        is_sdf_leaf = true;
        box = total_box;
        return;
    }

    // Internal nodes select the split axis by SDF gradient variance.
    hitable** arr = copy_hitable_array(l, n);
    aabb total_box;
    arr[0]->bounding_box(t0, t1, total_box);
    for (int i = 1; i < n; ++i) {
        aabb temp_box;
        arr[i]->bounding_box(t0, t1, temp_box);
        total_box = surrounding_box(total_box, temp_box);
    }

    vec3 cluster_center;
    float cluster_radius;
    get_cluster_info(arr, n, total_box, cluster_center, cluster_radius);
    int split_axis = sdfSelectSplitAxis(total_box, cluster_center, cluster_radius);

    sort_by_axis(arr, n, split_axis);
    int left_n = n / 2;
    int right_n = n - left_n;
    // Use SAH child subtrees to match the full proposed method.
    left_bvh = new bvh_node_sah(arr, left_n, t0, t1);
    right_bvh = new bvh_node_sah(arr + left_n, right_n, t0, t1);

    aabb l_box, r_box;
    left_bvh->bounding_box(t0, t1, l_box);
    right_bvh->bounding_box(t0, t1, r_box);
    box = surrounding_box(l_box, r_box);
    delete[] arr;
}

#endif // TWO_LEVEL_BVH_NODE_SDF_NOSTEP_H