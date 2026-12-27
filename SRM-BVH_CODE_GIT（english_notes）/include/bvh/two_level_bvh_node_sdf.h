#ifndef BVH_TWO_LEVEL_BVH_NODE_SDF_H
#define BVH_TWO_LEVEL_BVH_NODE_SDF_H

#include "../hitable.h"
#include "bvh/aabb.h"
#include "bvh_node.h"
#include "../sdf/sdf.h"
#include "../object/sphere.h"
#include "../object/cube.h"
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include "sah/bvh_node_sah.h"
using namespace std;

// Proposed two-level BVH with SDF gradient-variance axis selection and SDF leaf traversal.
class two_level_bvh_node_sdf : public hitable {
public:
    hitable* left_bvh;
    hitable* right_bvh;
    aabb box;
    const int MIN_OBJECTS = 5; // Leaf-size threshold shared with the baseline two-level BVH
    float global_max_box_size; 

public:
    two_level_bvh_node_sdf(hitable** l, int n, float t0 = 0.0f, float t1 = 1.0f);
    ~two_level_bvh_node_sdf() { delete left_bvh; delete right_bvh; }
    virtual bool hit(const ray& r, float tmin, float tmax, hit_record& rec) const override;
    virtual bool bounding_box(float t0, float t1, aabb& box) const override { box = this->box; return true; }

private:
    hitable** copy_hitable_array(hitable** l, int n) const;
    vec3 get_geo_center(hitable* geo, float t0, float t1) const;
    void sort_by_axis(hitable** l, int n, int axis) const;
    void get_cluster_info(hitable** l, int n, const aabb& total_box, vec3& cluster_center, float& cluster_radius) const;

    // Parameters of the local spherical SDF proxy
    vec3 sdf_cluster_center;
    float sdf_cluster_radius;
    bool is_sdf_leaf;

};

hitable** two_level_bvh_node_sdf::copy_hitable_array(hitable** l, int n) const {
    if (!l || n <= 0) return NULL;
    hitable** new_arr = new hitable*[n];
    memcpy(new_arr, l, n * sizeof(hitable*));
    return new_arr;
}

// Retrieve primitive center: sphere center, box center, or AABB center.
vec3 two_level_bvh_node_sdf::get_geo_center(hitable* geo, float t0, float t1) const {
    sphere* s = dynamic_cast<sphere*>(geo);
    if (s) return s->center;
    cube* c = dynamic_cast<cube*>(geo);
    if (c) return c->get_center();
    aabb temp_box;
    geo->bounding_box(t0, t1, temp_box);
    return temp_box.center();
}

void two_level_bvh_node_sdf::sort_by_axis(hitable** l, int n, int axis) const {
    sort(l, l + n, [this, axis](hitable* a, hitable* b) {
        vec3 c_a = get_geo_center(a, 0.0f, 1.0f);
        vec3 c_b = get_geo_center(b, 0.0f, 1.0f);
        return c_a[axis] < c_b[axis];
    });
}

bool two_level_bvh_node_sdf::hit(const ray& r, float tmin, float tmax, hit_record& rec) const {
    if (!box.hit(r, tmin, tmax)) return false;

    // Dense leaves use curvature-aware tracing on the cluster's spherical SDF proxy.
    if (is_sdf_leaf) {
        float t_hit = sdfCurvatureAwareTracing(r, sdf_cluster_center, sdf_cluster_radius, tmin, tmax);
        if (t_hit > 0.0f && t_hit < tmax) {
            
            rec.t = t_hit;
            rec.p = r.origin() + t_hit * r.direction();
            // Estimate the surface normal from the unit SDF gradient.
            rec.normal = sdfSampleGrad(rec.p, sdf_cluster_center, sdf_cluster_radius);
            rec.normal.make_unit_vector();
            return true;
        }
        return false;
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

void two_level_bvh_node_sdf::get_cluster_info(hitable** l, int n, const aabb& total_box, vec3& cluster_center, float& cluster_radius) const {
    vec3 sum_center(0.0f, 0.0f, 0.0f);
    vec3 max_dist(0.0f, 0.0f, 0.0f);
    int valid = 0;
    const vec3 box_center = total_box.center(); // Anchor distance measurements at the bounding-box center to limit cluster drift.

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

    // Fallback cluster parameters when no valid primitives are present.
    if (valid == 0) {
        cluster_center = box_center;
        cluster_radius = (total_box.v_max - total_box.v_min).length() * 0.5f;
    } else {
        cluster_center = sum_center / (float)valid;
        cluster_radius = cluster_radius * 1.1f; // Small margin around the cluster envelope to reduce bounding slack.
    }
}

two_level_bvh_node_sdf::two_level_bvh_node_sdf(hitable** l, int n, float t0, float t1)
    : left_bvh(NULL), right_bvh(NULL), is_sdf_leaf(false), sdf_cluster_center(0.0f,0.0f,0.0f), sdf_cluster_radius(0.0f){
    if (n <= 0) {
        box = aabb(vec3(-1.0f, -1.0f, -1.0f), vec3(1.0f, 1.0f, 1.0f));
        return;
    }

    // Convert small nodes into SDF leaves only when solid geometry fills enough of the node volume.
    if (n <= MIN_OBJECTS) {
        aabb total_box;
        l[0]->bounding_box(t0, t1, total_box);
        
        float geo_volume_sum = 0.0f; 
        
        auto get_approx_volume = [](hitable* obj, float t0, float t1) -> float {
            sphere* s = dynamic_cast<sphere*>(obj);
            if (s) return 4.18879f * s->radius * s->radius * s->radius; // Sphere volume: (4/3) * pi * r^3
            
            cube* c = dynamic_cast<cube*>(obj);
            if (c) { 
                 aabb box; c->bounding_box(t0, t1, box);
                 vec3 d = box.vmax() - box.vmin();
                 return d.x() * d.y() * d.z();
            }
            aabb box; obj->bounding_box(t0, t1, box);
            vec3 d = box.vmax() - box.vmin();
            return d.x() * d.y() * d.z() * 0.5f; // Approximate non-box primitives as occupying half of their bounding-box volume.
        };

        geo_volume_sum += get_approx_volume(l[0], t0, t1);

        for (int i = 1; i < n; ++i) {
            aabb temp_box;
            l[i]->bounding_box(t0, t1, temp_box);
            total_box = surrounding_box(total_box, temp_box);
            geo_volume_sum += get_approx_volume(l[i], t0, t1);
        }

        vec3 dims = total_box.vmax() - total_box.vmin();
        float box_volume = dims.x() * dims.y() * dims.z();
        
        if (box_volume < 1e-6f) box_volume = 1e-6f;

        // Occupancy threshold: convert to an SDF leaf when fill rate exceeds 20%.
        const float SDF_DENSITY_THRESHOLD = 0.2f; 
        float fill_rate = geo_volume_sum / box_volume;

        if (fill_rate > SDF_DENSITY_THRESHOLD) {
            get_cluster_info(l, n, total_box, sdf_cluster_center, sdf_cluster_radius);
            is_sdf_leaf = true;
            box = total_box;
            return; // Stop construction at a qualifying dense SDF leaf.
        }
    }

    // Otherwise partition recursively along the axis of maximum SDF gradient variance.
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
    // Compute the cluster's spherical SDF proxy.
    get_cluster_info(arr, n, total_box, cluster_center, cluster_radius);
    int split_axis = sdfSelectSplitAxis(total_box, cluster_center, cluster_radius);

    // Sort along the split axis, matching conventional BVH partitioning.
    sort_by_axis(arr, n, split_axis);
    int left_n = n / 2;
    int right_n = n - left_n;
    left_bvh = new bvh_node_sah(arr, left_n, t0, t1);
    right_bvh = new bvh_node_sah(arr + left_n, right_n, t0, t1);

    aabb l_box, r_box;
    left_bvh->bounding_box(t0, t1, l_box);
    right_bvh->bounding_box(t0, t1, r_box);
    box = surrounding_box(l_box, r_box);
    delete[] arr;
}

#endif // TWO_LEVEL_BVH_NODE_SDF_H
