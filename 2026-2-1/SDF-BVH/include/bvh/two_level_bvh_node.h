#ifndef two_level_bvh_node_H
#define two_level_bvh_node_H

#include "bvh/bvh_node.h"
#include "bvh/aabb.h"
#include "hitable.h"
#include "vec3.h"
#include "../object/sphere.h"
#include "../object/cube.h"
#include <cstdlib>
#include <cstring>
#include <algorithm>

using namespace std;

// 纯原生双层BVH（基准组：随机轴选轴，与SDF-BVH完全对齐所有规则）
class two_level_bvh_node : public hitable {
public:
    hitable* left_bvh;
    hitable* right_bvh;
    aabb box;
    const int MIN_OBJECTS = 5; // 与SDF-BVH完全对齐：叶子节点阈值

public:
    two_level_bvh_node(hitable** l, int n, float t0 = 0.0f, float t1 = 1.0f);
    virtual ~two_level_bvh_node() { delete left_bvh; delete right_bvh; }
    virtual bool hit(const ray& r, float tmin, float tmax, hit_record& record) const;
    virtual bool bounding_box(float t0, float t1, aabb& box) const { box = this->box; return true; }

private:
    two_level_bvh_node(const two_level_bvh_node&);
    two_level_bvh_node& operator=(const two_level_bvh_node&);
    // 与SDF-BVH完全一致：memcpy高效拷贝数组
    hitable** copy_hitable_array(hitable** l, int n) const;
    // 与SDF-BVH完全一致：球/立方体通用中心获取
    vec3 get_geo_center(hitable* geo, float t0, float t1) const;
    // 与SDF-BVH完全一致：按轴排序逻辑
    void sort_by_axis(hitable** l, int n, int axis) const;
    // 基准组核心：随机选轴（0/1/2），行业标准BVH选轴方式
    int random_select_axis() const { return rand() % 3; }
};

// 与SDF-BVH完全一致：memcpy拷贝，避免原数组修改
hitable** two_level_bvh_node::copy_hitable_array(hitable** l, int n) const {
    if (!l || n <= 0) return NULL;
    hitable** new_arr = new hitable*[n];
    memcpy(new_arr, l, n * sizeof(hitable*));
    return new_arr;
}

// 与SDF-BVH完全一致：球/立方体通用中心，兜底包围盒中心
vec3 two_level_bvh_node::get_geo_center(hitable* geo, float t0, float t1) const {
    sphere* s = dynamic_cast<sphere*>(geo);
    if (s) return s->center;
    cube* c = dynamic_cast<cube*>(geo);
    if (c) return c->get_center();
    aabb temp_box;
    geo->bounding_box(t0, t1, temp_box);
    return temp_box.center();
}

// 与SDF-BVH完全一致：按指定轴升序排序，球方混合兼容
void two_level_bvh_node::sort_by_axis(hitable** l, int n, int axis) const {
    sort(l, l + n, [this, axis](hitable* a, hitable* b) {
        vec3 c_a = get_geo_center(a, 0.0f, 1.0f);
        vec3 c_b = get_geo_center(b, 0.0f, 1.0f);
        return c_a[axis] < c_b[axis];
    });
}

// 与SDF-BVH完全一致：求交逻辑（顶层剪枝→左求交更新t→右求交→合并结果）
bool two_level_bvh_node::hit(const ray& r, float tmin, float tmax, hit_record& record) const {
    if (!box.hit(r, tmin, tmax)) return false;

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
        record = left_rec.t < right_rec.t ? left_rec : right_rec;
        return true;
    } else if (hit_l) {
        record = left_rec;
        return true;
    } else if (hit_r) {
        record = right_rec;
        return true;
    }
    return false;
}

// 构建逻辑：与SDF-BVH完全一致，仅选轴方式为「随机轴」
two_level_bvh_node::two_level_bvh_node(hitable** l, int n, float t0, float t1)
    : left_bvh(NULL), right_bvh(NULL) {
    // 边界1：空节点，初始化合法包围盒（修正原笔误，加f后缀）
    if (n <= 0) {
        box = aabb(vec3(-1.0f, -1.0f, -1.0f), vec3(1.0f, 1.0f, 1.0f));
        return;
    }
    // 边界2：≤MIN_OBJECTS，直接构建单层BVH（与SDF-BVH对齐，避免过度拆分）
    if (n <= MIN_OBJECTS) {
        left_bvh = new bvh_node(l, n, t0, t1);
        left_bvh->bounding_box(t0, t1, box);
        return;
    }

    // 与SDF-BVH完全一致：拷贝数组→计算总包围盒
    hitable** arr = copy_hitable_array(l, n);
    aabb total_box;
    arr[0]->bounding_box(t0, t1, total_box);
    for (int i = 1; i < n; ++i) {
        aabb temp_box;
        arr[i]->bounding_box(t0, t1, temp_box);
        total_box = surrounding_box(total_box, temp_box);
    }

    // 基准组核心：随机选轴（0=x,1=y,2=z）
    int split_axis = random_select_axis();
    // 与SDF-BVH完全一致：按轴排序→均分左右→构建子BVH
    sort_by_axis(arr, n, split_axis);
    int left_n = n / 2;
    int right_n = n - left_n;
    left_bvh = new bvh_node(arr, left_n, t0, t1);
    right_bvh = new bvh_node(arr + left_n, right_n, t0, t1);

    // 与SDF-BVH完全一致：合并子包围盒→释放临时数组
    aabb l_box, r_box;
    left_bvh->bounding_box(t0, t1, l_box);
    right_bvh->bounding_box(t0, t1, r_box);
    box = surrounding_box(l_box, r_box);
    delete[] arr;
}

#endif // two_level_bvh_node_H