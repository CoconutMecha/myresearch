// Octree-guided two-level BVH baseline separating sparse and dense regions (control group).

#ifndef OCTREE_GUIDED_TWO_LEVEL_BVH_NODE_H
#define OCTREE_GUIDED_TWO_LEVEL_BVH_NODE_H

#include "oct_tree/oct_tree.h"
#include "bvh/bvh_node.h"
#include "bvh/aabb.h"
#include "hitable.h"
#include "vec3.h"
#include <cstdlib>
#include <cstring>
#include <algorithm>

// Octree-guided two-level BVH with separate BVHs for sparse and dense spatial regions.
class octree_guided_two_level_bvh_node : public hitable {
public:
    Octree* octree;               // Guiding octree
    hitable* sparse_bvh;          // BVH for sparse regions
    hitable* dense_bvh;           // BVH for dense regions
    aabb box;                     // Top-level bounding box
    const int MIN_OBJECTS = 5;    // Threshold for direct single-level BVH construction
    const float DENSE_THRESHOLD = 2.0f; // Relative density threshold separating sparse and dense leaves

public:
    octree_guided_two_level_bvh_node(hitable** l, int n, float t0 = 0.0f, float t1 = 1.0f);
    virtual ~octree_guided_two_level_bvh_node() { delete octree; delete sparse_bvh; delete dense_bvh; }
    virtual bool hit(const ray& r, float tmin, float tmax, hit_record& record) const;
    virtual bool bounding_box(float t0, float t1, aabb& box) const { box = this->box; return true; }

private:
    // Non-copyable (owns raw pointers)
    octree_guided_two_level_bvh_node(const octree_guided_two_level_bvh_node&);
    octree_guided_two_level_bvh_node& operator=(const octree_guided_two_level_bvh_node&);

    hitable** copy_hitable_array(hitable** l, int n) const;
    void assign_objects_to_sparse_dense(hitable** all_objs, int n, float t0, float t1,
                                        hitable**& sparse_objs, int& sparse_n,
                                        hitable**& dense_objs, int& dense_n) const;
};

hitable** octree_guided_two_level_bvh_node::copy_hitable_array(hitable** l, int n) const {
    if (!l || n <= 0) return NULL;
    hitable** new_arr = new hitable*[n];
    memcpy(new_arr, l, n * sizeof(hitable*));
    return new_arr;
}

// Assign primitives to sparse/dense subsets; cross-region or unbounded primitives go to the dense set.
void octree_guided_two_level_bvh_node::assign_objects_to_sparse_dense(hitable** all_objs, int n, float t0, float t1,
                                                                    hitable**& sparse_objs, int& sparse_n,
                                                                    hitable**& dense_objs, int& dense_n) const {
    sparse_objs = new hitable*[n];
    dense_objs = new hitable*[n];
    sparse_n = 0;
    dense_n = 0;

    aabb* sparse_boxes = NULL;
    aabb* dense_boxes = NULL;
    int sparse_box_num = 0, dense_box_num = 0;
    octree->divide_sparse_dense(sparse_boxes, sparse_box_num, dense_boxes, dense_box_num, DENSE_THRESHOLD);

    for (int i = 0; i < n; i++) {
        hitable* obj = all_objs[i];
        aabb obj_box;
        if (!obj->bounding_box(t0, t1, obj_box)) {
            dense_objs[dense_n++] = obj;
            continue;
        }
        // Any overlap with a dense leaf box classifies the primitive as dense.
        bool in_dense = false;
        for (int d = 0; d < dense_box_num; d++) {
            aabb overlap;
            if (octree->surrounding_box_intersect(obj_box, dense_boxes[d], overlap)) {
                in_dense = true;
                break;
            }
        }
        if (in_dense) {
            dense_objs[dense_n++] = obj;
        } else {
            sparse_objs[sparse_n++] = obj;
        }
    }

    delete[] sparse_boxes;
    delete[] dense_boxes;
}

// Traverse sparse and dense BVHs while propagating the closest hit parameter.
bool octree_guided_two_level_bvh_node::hit(const ray& r, float tmin, float tmax, hit_record& record) const {
    if (!box.hit(r, tmin, tmax)) return false;

    hit_record sparse_rec, dense_rec;
    bool hit_sparse = false, hit_dense = false;
    float cur_tmax = tmax;

    // Intersect the sparse subtree first to tighten tmax for the dense subtree.
    if (sparse_bvh) {
        hit_sparse = sparse_bvh->hit(r, tmin, cur_tmax, sparse_rec);
        if (hit_sparse) cur_tmax = sparse_rec.t;
    }
    if (dense_bvh) {
        hit_dense = dense_bvh->hit(r, tmin, cur_tmax, dense_rec);
    }

    if (hit_sparse && hit_dense) {
        record = sparse_rec.t < dense_rec.t ? sparse_rec : dense_rec;
        return true;
    } else if (hit_sparse) {
        record = sparse_rec;
        return true;
    } else if (hit_dense) {
        record = dense_rec;
        return true;
    }
    return false;
}

octree_guided_two_level_bvh_node::octree_guided_two_level_bvh_node(hitable** l, int n, float t0, float t1)
    : octree(NULL), sparse_bvh(NULL), dense_bvh(NULL) {
    // Handle empty or small primitive sets with a single subtree.
    if (n <= 0) {
        box = aabb(vec3(-1.0f, -1.0f, -1.0f), vec3(1.0f, 1.0f, 1.0f));
        return;
    }
    if (n <= MIN_OBJECTS) {
        sparse_bvh = new bvh_node(l, n, t0, t1);
        sparse_bvh->bounding_box(t0, t1, box);
        return;
    }

    // 1. Build the guiding octree.
    octree = new Octree(l, n, t0, t1);
    // 2. Partition primitives into sparse and dense subsets.
    hitable** sparse_objs = NULL;
    hitable** dense_objs = NULL;
    int sparse_n = 0, dense_n = 0;
    assign_objects_to_sparse_dense(l, n, t0, t1, sparse_objs, sparse_n, dense_objs, dense_n);
    // 3. Build independent single-level BVHs for non-empty subsets.
    if (sparse_n > 0) sparse_bvh = new bvh_node(sparse_objs, sparse_n, t0, t1);
    if (dense_n > 0) dense_bvh = new bvh_node(dense_objs, dense_n, t0, t1);
    // 4. Compute the enclosing top-level bounding box.
    aabb s_box, d_box;
    bool has_s = sparse_bvh && sparse_bvh->bounding_box(t0, t1, s_box);
    bool has_d = dense_bvh && dense_bvh->bounding_box(t0, t1, d_box);
    if (has_s && has_d) box = surrounding_box(s_box, d_box);
    else if (has_s) box = s_box;
    else if (has_d) box = d_box;
    else box = aabb(vec3(-1.0f, -1.0f, -1.0f), vec3(1.0f, 1.0f, 1.0f));
    delete[] sparse_objs;
    delete[] dense_objs;
}

#endif // OCTREE_GUIDED_TWO_LEVEL_BVH_NODE_H