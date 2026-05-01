#ifndef TWO_LEVEL_BVH_NODE_SDF_NOSTEP_H // 宏名对应新类名，避免冲突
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

// SDF梯度方差智能选轴双层BVH - 无步进版（nostep）
// 仅保留SDF空间特征选轴优化，求交为普通逐几何体精确求交
class two_level_bvh_node_sdf_nostep : public hitable {
public:
    hitable* left_bvh;
    hitable* right_bvh;
    aabb box;
    const int MIN_OBJECTS = 5; // 与普通双层BVH对齐，控制叶子节点阈值

public:
    // 构造/析构函数 - 同步新类名
    two_level_bvh_node_sdf_nostep(hitable** l, int n, float t0 = 0.0f, float t1 = 1.0f);
    ~two_level_bvh_node_sdf_nostep() { 
        delete left_bvh; 
        delete right_bvh; 
        if(leaf_list) delete[] leaf_list; // 释放叶子节点几何数组，避免内存泄漏
    }
    // 虚函数重写 - 继承hitable的核心接口，逻辑不变
    virtual bool hit(const ray& r, float tmin, float tmax, hit_record& rec) const override;
    virtual bool bounding_box(float t0, float t1, aabb& box) const override { box = this->box; return true; }

private:
    // 工具函数 - 作用域均绑定新类名
    hitable** copy_hitable_array(hitable** l, int n) const;
    vec3 get_geo_center(hitable* geo, float t0, float t1) const;
    void sort_by_axis(hitable** l, int n, int axis) const;
    void get_cluster_info(hitable** l, int n, const aabb& total_box, vec3& cluster_center, float& cluster_radius) const;

    // SDF选轴必备参数 - 保留，无修改
    vec3 sdf_cluster_center;  // 簇中心（SDF选轴用）
    float sdf_cluster_radius; // 簇半径（SDF选轴用）
    bool is_sdf_leaf;         // 叶子节点标记

    // 无步进求交新增 - 叶子节点几何存储（逐几何体精确求交用）
    hitable** leaf_list; // 叶子节点几何体数组
    int leaf_n;          // 叶子节点几何体数量
};

// 复制几何体数组 - 作用域绑定two_level_bvh_node_sdf_nostep
hitable** two_level_bvh_node_sdf_nostep::copy_hitable_array(hitable** l, int n) const {
    if (!l || n <= 0) return NULL;
    hitable** new_arr = new hitable*[n];
    memcpy(new_arr, l, n * sizeof(hitable*));
    return new_arr;
}

// 获取几何体中心（球/立方体/AABB兼容）- 作用域绑定
vec3 two_level_bvh_node_sdf_nostep::get_geo_center(hitable* geo, float t0, float t1) const {
    sphere* s = dynamic_cast<sphere*>(geo);
    if (s) return s->center;
    cube* c = dynamic_cast<cube*>(geo);
    if (c) return c->get_center();
    aabb temp_box;
    geo->bounding_box(t0, t1, temp_box);
    return temp_box.center();
}

// 按指定轴排序几何体 - 作用域绑定
void two_level_bvh_node_sdf_nostep::sort_by_axis(hitable** l, int n, int axis) const {
    sort(l, l + n, [this, axis](hitable* a, hitable* b) {
        vec3 c_a = get_geo_center(a, 0.0f, 1.0f);
        vec3 c_b = get_geo_center(b, 0.0f, 1.0f);
        return c_a[axis] < c_b[axis];
    });
}

// 核心求交逻辑 - 无步进，纯逐几何体精确求交（与普通BVH完全一致）
bool two_level_bvh_node_sdf_nostep::hit(const ray& r, float tmin, float tmax, hit_record& rec) const {
    // 包围盒快速剔除：未命中直接返回
    if (!box.hit(r, tmin, tmax)) return false;

    // SDF叶子节点：逐几何体精确求交（移除所有步进/曲率相关逻辑）
    if (is_sdf_leaf) {
        hit_record temp_rec;
        bool hit_anything = false;
        float closest_so_far = tmax;
        // 遍历叶子节点所有几何体，精准求交
        for (int i = 0; i < leaf_n; ++i) {
            if (leaf_list[i]->hit(r, tmin, closest_so_far, temp_rec)) {
                hit_anything = true;
                closest_so_far = temp_rec.t;
                rec = temp_rec;
            }
        }
        return hit_anything;
    }

    // 非叶子节点：普通BVH递归遍历逻辑（无修改）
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

// 计算簇信息（SDF梯度方差选轴必备）- 作用域绑定，逻辑不变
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

    // 边界保护：无有效几何时用包围盒兜底
    if (valid == 0) {
        cluster_center = box_center;
        cluster_radius = (total_box.v_max - total_box.v_min).length() * 0.5f;
    } else {
        cluster_center = sum_center / (float)valid;
        cluster_radius = cluster_radius * 1.1f; // 适度放大，减少包围盒冗余
    }
}

// 构造函数 - SDF梯度方差智能选轴（核心优化保留），仅新增叶子节点存储
two_level_bvh_node_sdf_nostep::two_level_bvh_node_sdf_nostep(hitable** l, int n, float t0, float t1)
    : left_bvh(NULL), right_bvh(NULL), is_sdf_leaf(false), 
      sdf_cluster_center(0.0f,0.0f,0.0f), sdf_cluster_radius(0.0f),
      leaf_list(NULL), leaf_n(0) { // 初始化所有成员，避免野指针
    // 空节点处理：初始化合法包围盒
    if (n <= 0) {
        box = aabb(vec3(-1.0f, -1.0f, -1.0f), vec3(1.0f, 1.0f, 1.0f));
        return;
    }

    // 叶子节点（n<=MIN_OBJECTS）：保存几何数组，用于精确求交
    if (n <= MIN_OBJECTS) {
        // 计算叶子节点总包围盒
        aabb total_box;
        l[0]->bounding_box(t0, t1, total_box);
        for (int i = 1; i < n; ++i) {
            aabb temp_box;
            l[i]->bounding_box(t0, t1, temp_box);
            total_box = surrounding_box(total_box, temp_box);
        }
        // 计算SDF簇信息（选轴残留，不影响求交）
        get_cluster_info(l, n, total_box, sdf_cluster_center, sdf_cluster_radius);
        // 保存叶子节点几何，用于逐几何体精确求交
        leaf_list = copy_hitable_array(l, n);
        leaf_n = n;
        // 标记为SDF叶子节点，设置包围盒
        is_sdf_leaf = true;
        box = total_box;
        return;
    }

    // 非叶子节点：SDF梯度方差智能选轴（核心优化，与原逻辑一致）
    hitable** arr = copy_hitable_array(l, n);
    // 计算总包围盒
    aabb total_box;
    arr[0]->bounding_box(t0, t1, total_box);
    for (int i = 1; i < n; ++i) {
        aabb temp_box;
        arr[i]->bounding_box(t0, t1, temp_box);
        total_box = surrounding_box(total_box, temp_box);
    }

    // SDF核心：梯度方差选轴（区别于普通BVH的最长轴/随机选轴）
    vec3 cluster_center;
    float cluster_radius;
    get_cluster_info(arr, n, total_box, cluster_center, cluster_radius);
    int split_axis = sdfSelectSplitAxis(total_box, cluster_center, cluster_radius);

    // 按SDF选轴结果排序，构建左右子BVH
    sort_by_axis(arr, n, split_axis);
    int left_n = n / 2;
    int right_n = n - left_n;
    //与消融前保持一致
    left_bvh = new bvh_node_sah(arr, left_n, t0, t1);
    right_bvh = new bvh_node_sah(arr + left_n, right_n, t0, t1);

    // 合并左右子BVH包围盒，作为当前节点包围盒
    aabb l_box, r_box;
    left_bvh->bounding_box(t0, t1, l_box);
    right_bvh->bounding_box(t0, t1, r_box);
    box = surrounding_box(l_box, r_box);
    // 释放临时数组
    delete[] arr;
}

#endif // TWO_LEVEL_BVH_NODE_SDF_NOSTEP_H