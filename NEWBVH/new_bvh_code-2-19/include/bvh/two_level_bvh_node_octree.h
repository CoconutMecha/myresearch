//这部分是基于八叉树引导的双层BVH仅作为对照试验使用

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

// 八叉树引导的双层BVH（疏密区域分离构建）
class octree_guided_two_level_bvh_node : public hitable {
public:
    Octree* octree;               // 引导用八叉树
    hitable* sparse_bvh;          // 稀疏区域单层BVH
    hitable* dense_bvh;           // 密集区域单层BVH
    aabb box;                     // 顶层包围盒
    const int MIN_OBJECTS = 5;    // 单层BVH最小物体数（同普通双层BVH）
    const float DENSE_THRESHOLD = 2.0f; // 八叉树疏密划分阈值

public:
    octree_guided_two_level_bvh_node(hitable** l, int n, float t0 = 0.0f, float t1 = 1.0f);
    virtual ~octree_guided_two_level_bvh_node() { delete octree; delete sparse_bvh; delete dense_bvh; }
    virtual bool hit(const ray& r, float tmin, float tmax, hit_record& record) const;
    virtual bool bounding_box(float t0, float t1, aabb& box) const { box = this->box; return true; }

private:
    // 禁用拷贝赋值
    octree_guided_two_level_bvh_node(const octree_guided_two_level_bvh_node&);
    octree_guided_two_level_bvh_node& operator=(const octree_guided_two_level_bvh_node&);

    // 拷贝物体数组（同普通双层BVH）
    hitable** copy_hitable_array(hitable** l, int n) const;
    // 按八叉树疏密盒分配物体到稀疏/密集数组
    void assign_objects_to_sparse_dense(hitable** all_objs, int n, float t0, float t1,
                                        hitable**& sparse_objs, int& sparse_n,
                                        hitable**& dense_objs, int& dense_n) const;
};

// 拷贝hitable数组（内存独立，避免原数组修改影响）
hitable** octree_guided_two_level_bvh_node::copy_hitable_array(hitable** l, int n) const {
    if (!l || n <= 0) return NULL;
    hitable** new_arr = new hitable*[n];
    memcpy(new_arr, l, n * sizeof(hitable*));
    return new_arr;
}

// 核心：将所有物体分配到八叉树划分的稀疏/密集区域（跨区域归为密集）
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
    // 八叉树划分疏密区域AABB
    octree->divide_sparse_dense(sparse_boxes, sparse_box_num, dense_boxes, dense_box_num, DENSE_THRESHOLD);

    for (int i = 0; i < n; i++) {
        hitable* obj = all_objs[i];
        aabb obj_box;
        if (!obj->bounding_box(t0, t1, obj_box)) {
            dense_objs[dense_n++] = obj;
            continue;
        }
        // 判断是否在密集区（跨区/在密集区都归为密集）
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

    // 释放八叉树疏密盒临时内存
    delete[] sparse_boxes;
    delete[] dense_boxes;
}

// 光线求交：顶层AABB剪枝→稀疏/密集区BVH依次求交（最近t值优化）
bool octree_guided_two_level_bvh_node::hit(const ray& r, float tmin, float tmax, hit_record& record) const {
    if (!box.hit(r, tmin, tmax)) return false;

    hit_record sparse_rec, dense_rec;
    bool hit_sparse = false, hit_dense = false;
    float cur_tmax = tmax;

    // 先求交稀疏区（更新最近t），再求交密集区
    if (sparse_bvh) {
        hit_sparse = sparse_bvh->hit(r, tmin, cur_tmax, sparse_rec);
        if (hit_sparse) cur_tmax = sparse_rec.t;
    }
    if (dense_bvh) {
        hit_dense = dense_bvh->hit(r, tmin, cur_tmax, dense_rec);
    }

    // 合并求交结果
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

// 构建逻辑：八叉树引导→疏密分治→双层BVH
octree_guided_two_level_bvh_node::octree_guided_two_level_bvh_node(hitable** l, int n, float t0, float t1)
    : octree(NULL), sparse_bvh(NULL), dense_bvh(NULL) {
    // 边界：空节点/少量物体直接构建单层BVH
    if (n <= 0) {
        box = aabb(vec3(-1.0f, -1.0f, -1.0f), vec3(1.0f, 1.0f, 1.0f));
        return;
    }
    if (n <= MIN_OBJECTS) {
        sparse_bvh = new bvh_node(l, n, t0, t1);
        sparse_bvh->bounding_box(t0, t1, box);
        return;
    }

    // 1. 构建八叉树（核心引导）
    octree = new Octree(l, n, t0, t1);
    // 2. 分配物体到稀疏/密集数组
    hitable** sparse_objs = NULL;
    hitable** dense_objs = NULL;
    int sparse_n = 0, dense_n = 0;
    assign_objects_to_sparse_dense(l, n, t0, t1, sparse_objs, sparse_n, dense_objs, dense_n);
    // 3. 为疏密区域分别构建单层BVH
    if (sparse_n > 0) sparse_bvh = new bvh_node(sparse_objs, sparse_n, t0, t1);
    if (dense_n > 0) dense_bvh = new bvh_node(dense_objs, dense_n, t0, t1);
    // 4. 构建顶层包围盒
    aabb s_box, d_box;
    bool has_s = sparse_bvh && sparse_bvh->bounding_box(t0, t1, s_box);
    bool has_d = dense_bvh && dense_bvh->bounding_box(t0, t1, d_box);
    if (has_s && has_d) box = surrounding_box(s_box, d_box);
    else if (has_s) box = s_box;
    else if (has_d) box = d_box;
    else box = aabb(vec3(-1.0f, -1.0f, -1.0f), vec3(1.0f, 1.0f, 1.0f));
    // 5. 释放临时物体数组
    delete[] sparse_objs;
    delete[] dense_objs;
}

#endif // OCTREE_GUIDED_TWO_LEVEL_BVH_NODE_H