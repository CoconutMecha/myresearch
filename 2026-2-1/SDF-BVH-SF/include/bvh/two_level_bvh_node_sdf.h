#ifndef TWO_LEVEL_BVH_NODE_SDF_H
#define TWO_LEVEL_BVH_NODE_SDF_H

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

// SDF双层BVH（实验组：SDF梯度方差智能选轴，与普通BVH完全对齐其他规则）
class two_level_bvh_node_sdf : public hitable {
public:
    hitable* left_bvh;
    hitable* right_bvh;
    aabb box;
    const int MIN_OBJECTS = 5; // 与普通BVH完全对齐：叶子节点阈值

public:
    two_level_bvh_node_sdf(hitable** l, int n, float t0 = 0.0f, float t1 = 1.0f);
    ~two_level_bvh_node_sdf() { delete left_bvh; delete right_bvh; }
    virtual bool hit(const ray& r, float tmin, float tmax, hit_record& rec) const override;
    virtual bool bounding_box(float t0, float t1, aabb& box) const override { box = this->box; return true; }

private:
    // 与普通BVH完全一致的辅助函数
    hitable** copy_hitable_array(hitable** l, int n) const;
    vec3 get_geo_center(hitable* geo, float t0, float t1) const;
    void sort_by_axis(hitable** l, int n, int axis) const;
    // SDF核心：强化版簇信息计算（更精准的中心/半径）
    void get_cluster_info(hitable** l, int n, const aabb& total_box, vec3& cluster_center, float& cluster_radius) const;

    // 新增：SDF簇信息（稠密区叶子节点专用）
    vec3 sdf_cluster_center;
    float sdf_cluster_radius;
    // 新增：标记是否为SDF叶子节点（稠密区）
    bool is_sdf_leaf;

};

// 与普通BVH完全一致：memcpy高效拷贝数组
hitable** two_level_bvh_node_sdf::copy_hitable_array(hitable** l, int n) const {
    if (!l || n <= 0) return NULL;
    hitable** new_arr = new hitable*[n];
    memcpy(new_arr, l, n * sizeof(hitable*));
    return new_arr;
}

// 与普通BVH完全一致：球/立方体通用中心获取
vec3 two_level_bvh_node_sdf::get_geo_center(hitable* geo, float t0, float t1) const {
    sphere* s = dynamic_cast<sphere*>(geo);
    if (s) return s->center;
    cube* c = dynamic_cast<cube*>(geo);
    if (c) return c->get_center();
    aabb temp_box;
    geo->bounding_box(t0, t1, temp_box);
    return temp_box.center();
}

// 与普通BVH完全一致：按指定轴升序排序
void two_level_bvh_node_sdf::sort_by_axis(hitable** l, int n, int axis) const {
    sort(l, l + n, [this, axis](hitable* a, hitable* b) {
        vec3 c_a = get_geo_center(a, 0.0f, 1.0f);
        vec3 c_b = get_geo_center(b, 0.0f, 1.0f);
        return c_a[axis] < c_b[axis];
    });
}

// 与普通BVH完全一致：求交逻辑（无任何额外SDF开销）
// 修改后：SDF叶子节点用曲率感知步进求交，非叶子节点继续BVH遍历
bool two_level_bvh_node_sdf::hit(const ray& r, float tmin, float tmax, hit_record& rec) const {
    // 第一步：包围盒未命中，直接返回
    if (!box.hit(r, tmin, tmax)) return false;

    // 核心分支：如果是SDF叶子节点（稠密区），调用曲率感知的SDF步进求交
    if (is_sdf_leaf) {
        float t_hit = sdfCurvatureAwareTracing(r, sdf_cluster_center, sdf_cluster_radius, tmin, tmax);
        if (t_hit > 0.0f && t_hit < tmax) {
            // 填充hit_record（适配你的hit_record结构，核心赋值t/normal/p）
            rec.t = t_hit;
            rec.p = r.origin() + t_hit * r.direction();
            // SDF的法线=梯度的单位向量，直接采样
            rec.normal = sdfSampleGrad(rec.p, sdf_cluster_center, sdf_cluster_radius);
            rec.normal.make_unit_vector(); // 确保单位化
            return true;
        }
        return false;
    }

    // 非SDF节点：与普通BVH完全一致的遍历逻辑，无任何修改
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

// SDF强化版：簇信息计算（结合总包围盒，避免极端值，半径更精准）
void two_level_bvh_node_sdf::get_cluster_info(hitable** l, int n, const aabb& total_box, vec3& cluster_center, float& cluster_radius) const {
    vec3 sum_center(0.0f, 0.0f, 0.0f);
    vec3 max_dist(0.0f, 0.0f, 0.0f);
    int valid = 0;
    const vec3 box_center = total_box.center(); // 结合总包围盒中心，避免簇中心偏移

    for (int k = 0; k < n; ++k) {
        sphere* s = dynamic_cast<sphere*>(l[k]);
        if (s) {
            sum_center += s->center;
            // 计算球体中心到总包围盒中心的距离，替代原单纯取最大半径
            float dist = (s->center - box_center).length() + s->radius;
            if (dist > cluster_radius) cluster_radius = dist;
            valid++;
        } else {
            // 立方体：用包围盒中心参与簇计算，兼容球方混合
            vec3 c = get_geo_center(l[k], 0.0f, 1.0f);
            sum_center += c;
            float dist = (c - box_center).length() + (total_box.v_max - total_box.v_min).x() * 0.1f;
            if (dist > cluster_radius) cluster_radius = dist;
            valid++;
        }
    }

    // 边界保护：无有效几何时，用总包围盒中心兜底
    if (valid == 0) {
        cluster_center = box_center;
        cluster_radius = (total_box.v_max - total_box.v_min).length() * 0.5f;
    } else {
        cluster_center = sum_center / (float)valid;
        cluster_radius = cluster_radius * 1.1f; // 适度放大，比原1.2f更精准，减少包围盒冗余
    }
}

// 构建逻辑：与普通BVH完全一致，仅选轴方式为「SDF梯度方差智能选轴」
// 构建逻辑：与普通BVH完全一致，仅选轴方式为「SDF梯度方差智能选轴」
two_level_bvh_node_sdf::two_level_bvh_node_sdf(hitable** l, int n, float t0, float t1)
    : left_bvh(NULL), right_bvh(NULL), is_sdf_leaf(false), sdf_cluster_center(0.0f,0.0f,0.0f), sdf_cluster_radius(0.0f){ // 新增初始化
    // 边界1：空节点，初始化合法包围盒
    if (n <= 0) {
        box = aabb(vec3(-1.0f, -1.0f, -1.0f), vec3(1.0f, 1.0f, 1.0f));
        return;
    }
    // 边界2：≤MIN_OBJECTS，构建SDF叶子节点（稠密区）→ 替代原有普通BVH节点
    if (n <= MIN_OBJECTS) {
        // 计算当前稠密区的SDF簇信息（中心+半径）
        aabb total_box;
        l[0]->bounding_box(t0, t1, total_box);
        for (int i = 1; i < n; ++i) {
            aabb temp_box;
            l[i]->bounding_box(t0, t1, temp_box);
            total_box = surrounding_box(total_box, temp_box);
        }
        get_cluster_info(l, n, total_box, sdf_cluster_center, sdf_cluster_radius);
        // 标记为SDF叶子节点，包围盒沿用总包围盒
        is_sdf_leaf = true;
        box = total_box;
        return;
    }

    // 与普通BVH完全一致：拷贝数组→计算总包围盒
    hitable** arr = copy_hitable_array(l, n);
    aabb total_box;
    arr[0]->bounding_box(t0, t1, total_box);
    for (int i = 1; i < n; ++i) {
        aabb temp_box;
        arr[i]->bounding_box(t0, t1, temp_box);
        total_box = surrounding_box(total_box, temp_box);
    }

    // SDF核心：计算簇信息→梯度方差选轴（比随机轴更精准匹配几何分布）
    vec3 cluster_center;
    float cluster_radius;
    get_cluster_info(arr, n, total_box, cluster_center, cluster_radius);
    int split_axis = sdfSelectSplitAxis(total_box, cluster_center, cluster_radius);

    // 与普通BVH完全一致：按轴排序→均分左右→构建子BVH→合并包围盒→释放数组
    sort_by_axis(arr, n, split_axis);
    int left_n = n / 2;
    int right_n = n - left_n;
    left_bvh = new bvh_node(arr, left_n, t0, t1);
    right_bvh = new bvh_node(arr + left_n, right_n, t0, t1);

    aabb l_box, r_box;
    left_bvh->bounding_box(t0, t1, l_box);
    right_bvh->bounding_box(t0, t1, r_box);
    box = surrounding_box(l_box, r_box);
    delete[] arr;
}

#endif // TWO_LEVEL_BVH_NODE_SDF_H