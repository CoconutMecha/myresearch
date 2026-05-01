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

// SDF梯度方差智能选轴，与普通BVH区分
class two_level_bvh_node_sdf : public hitable {
public:
    hitable* left_bvh;
    hitable* right_bvh;
    aabb box;
    const int MIN_OBJECTS = 5; // 与普通BVH对齐
    //新增场景尺寸用于计算当前内部节点包围盒尺寸，更新全局最大值，影响性能实验时注释掉
    float global_max_box_size; 

public:
    two_level_bvh_node_sdf(hitable** l, int n, float t0 = 0.0f, float t1 = 1.0f);
    ~two_level_bvh_node_sdf() { delete left_bvh; delete right_bvh; }
    virtual bool hit(const ray& r, float tmin, float tmax, hit_record& rec) const override;
    virtual bool bounding_box(float t0, float t1, aabb& box) const override { box = this->box; return true; }

private:
    // 与普通BVH对齐
    hitable** copy_hitable_array(hitable** l, int n) const;
    vec3 get_geo_center(hitable* geo, float t0, float t1) const;
    void sort_by_axis(hitable** l, int n, int axis) const;
    //簇信息计算
    void get_cluster_info(hitable** l, int n, const aabb& total_box, vec3& cluster_center, float& cluster_radius) const;

    // SDF簇信息，用于稠密区
    vec3 sdf_cluster_center;
    float sdf_cluster_radius;
    //是否为叶子节点
    bool is_sdf_leaf;

};

//复制一份
hitable** two_level_bvh_node_sdf::copy_hitable_array(hitable** l, int n) const {
    if (!l || n <= 0) return NULL;
    hitable** new_arr = new hitable*[n];
    memcpy(new_arr, l, n * sizeof(hitable*));
    return new_arr;
}

//计算中心，按照球体-立方体-AABB的顺序
vec3 two_level_bvh_node_sdf::get_geo_center(hitable* geo, float t0, float t1) const {
    sphere* s = dynamic_cast<sphere*>(geo);
    if (s) return s->center;
    cube* c = dynamic_cast<cube*>(geo);
    if (c) return c->get_center();
    aabb temp_box;
    geo->bounding_box(t0, t1, temp_box);
    return temp_box.center();
}

//与普通BVH对齐
void two_level_bvh_node_sdf::sort_by_axis(hitable** l, int n, int axis) const {
    //lambda表达式定义规则
    sort(l, l + n, [this, axis](hitable* a, hitable* b) {
        vec3 c_a = get_geo_center(a, 0.0f, 1.0f);
        vec3 c_b = get_geo_center(b, 0.0f, 1.0f);
        return c_a[axis] < c_b[axis];
    });
}

// 与普通BVH对齐：求交逻辑
bool two_level_bvh_node_sdf::hit(const ray& r, float tmin, float tmax, hit_record& rec) const {
    // 第一步：包围盒未命中，直接返回
    if (!box.hit(r, tmin, tmax)) return false;

    // 核心分支：如果是SDF叶子节点（稠密区），调用曲率感知的SDF步进求交，立方体会自动退化为普通sdf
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

// 簇信息计算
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

    // 边界保护，无有效几何时，用总包围盒中心兜底
    if (valid == 0) {
        cluster_center = box_center;
        cluster_radius = (total_box.v_max - total_box.v_min).length() * 0.5f;
    } else {
        cluster_center = sum_center / (float)valid;
        cluster_radius = cluster_radius * 1.1f; // 适度放大，比原1.2f更精准，减少包围盒冗余
    }
}

// 构建逻辑与普通BVH完全一致，选轴方式为SDF梯度方差选轴
two_level_bvh_node_sdf::two_level_bvh_node_sdf(hitable** l, int n, float t0, float t1)
    : left_bvh(NULL), right_bvh(NULL), is_sdf_leaf(false), sdf_cluster_center(0.0f,0.0f,0.0f), sdf_cluster_radius(0.0f){ // 新增初始化
    // 边界1：空节点，初始化合法包围盒，这个参数可适当调整
    if (n <= 0) {
        box = aabb(vec3(-1.0f, -1.0f, -1.0f), vec3(1.0f, 1.0f, 1.0f));
        return;
    }
    // n<=5 叶子节点
    // if (n <= MIN_OBJECTS) {
    //     // 计算当前稠密区的SDF簇信息（中心+半径）
    //     aabb total_box;
    //     l[0]->bounding_box(t0, t1, total_box);
    //     for (int i = 1; i < n; ++i) {
    //         aabb temp_box;
    //         l[i]->bounding_box(t0, t1, temp_box);
    //         total_box = surrounding_box(total_box, temp_box);
    //     }
    //     get_cluster_info(l, n, total_box, sdf_cluster_center, sdf_cluster_radius);
    //     // 标记为SDF叶子节点，包围盒沿用总包围盒
    //     is_sdf_leaf = true;
    //     box = total_box;
    //     return;
    // }

    //优化逻辑，防止全局退化，引入一个 “密度判据”，只有当填充率（Fill Rate）够高（即稠密）时
    if (n <= MIN_OBJECTS) {
        // 1. 先计算总包围盒（原逻辑）
        aabb total_box;
        l[0]->bounding_box(t0, t1, total_box);
        
        // 预估几何体的实体体积总和
        float geo_volume_sum = 0.0f; 
        
        // 辅助Lambda：计算单个几何体体积（如果你类里有volume()函数更好，没有则估算）
        auto get_approx_volume = [](hitable* obj, float t0, float t1) -> float {
            sphere* s = dynamic_cast<sphere*>(obj);
            if (s) return 4.18879f * s->radius * s->radius * s->radius; // 4/3 * pi * r^3
            
            cube* c = dynamic_cast<cube*>(obj);
            // 假设cube有获取边长的方法，或者通过包围盒估算
            if (c) { 
                 aabb box; c->bounding_box(t0, t1, box);
                 vec3 d = box.vmax() - box.vmin();
                 return d.x() * d.y() * d.z();
            }
            // 默认用包围盒体积估算
            aabb box; obj->bounding_box(t0, t1, box);
            vec3 d = box.vmax() - box.vmin();
            return d.x() * d.y() * d.z() * 0.5f; // 非规则物体假设占包围盒一半
        };

        geo_volume_sum += get_approx_volume(l[0], t0, t1);

        for (int i = 1; i < n; ++i) {
            aabb temp_box;
            l[i]->bounding_box(t0, t1, temp_box);
            total_box = surrounding_box(total_box, temp_box);
            geo_volume_sum += get_approx_volume(l[i], t0, t1);
        }

        // 2. 计算包围盒体积
        vec3 dims = total_box.vmax() - total_box.vmin();
        float box_volume = dims.x() * dims.y() * dims.z();
        
        // 防止除零
        if (box_volume < 1e-6f) box_volume = 1e-6f;

        // 3. 核心判据：SDF 密度阈值 (建议 0.1 ~ 0.3)
        // 含义：如果实体占了包围盒 20% 以上的空间，才值得做 SDF
        const float SDF_DENSITY_THRESHOLD = 0.2f; 
        float fill_rate = geo_volume_sum / box_volume;

        // 【关键修改点】只有满足密度条件，才成为 SDF 叶子
        if (fill_rate > SDF_DENSITY_THRESHOLD) {
            get_cluster_info(l, n, total_box, sdf_cluster_center, sdf_cluster_radius);
            is_sdf_leaf = true;
            box = total_box;
            return; //只有稠密时才返回，结束构造
        }
    }

    // 与普通2-BVH对齐
    hitable** arr = copy_hitable_array(l, n);
    aabb total_box;
    arr[0]->bounding_box(t0, t1, total_box);
    for (int i = 1; i < n; ++i) {
        aabb temp_box;
        arr[i]->bounding_box(t0, t1, temp_box);
        total_box = surrounding_box(total_box, temp_box);
    }


    //新增：计算当前内部节点包围盒尺寸，更新全局最大值，影响性能实验时注释掉
    // vec3 box_size = total_box.vmax() - total_box.vmin();
    // float curr_max = max(box_size.x(), max(box_size.y(), box_size.z()));
    // if (curr_max > global_max_box_size) {
    //     global_max_box_size = curr_max;
    // }
    // // 可选：打印当前内部节点尺寸（便于调试）
    // cout << "[BVH内部节点] 物体数：" << n 
    //         << " 包围盒尺寸(x:" << box_size.x() << ", y:" << box_size.y() << ", z:" << box_size.z() 
    //         << ") 当前最大尺寸：" << global_max_box_size << endl;

    vec3 cluster_center;
    float cluster_radius;
    //计算簇信息
    get_cluster_info(arr, n, total_box, cluster_center, cluster_radius);
    //梯度方差选轴
    int split_axis = sdfSelectSplitAxis(total_box, cluster_center, cluster_radius);

    // 与普通BVH对齐：按轴排序 均分左右 构建子BVH 合并包围盒 释放数组
    sort_by_axis(arr, n, split_axis);
    int left_n = n / 2;
    int right_n = n - left_n;
    // left_bvh = new bvh_node(arr, left_n, t0, t1);
    // right_bvh = new bvh_node(arr + left_n, right_n, t0, t1);
    left_bvh = new bvh_node_sah(arr, left_n, t0, t1);
    right_bvh = new bvh_node_sah(arr + left_n, right_n, t0, t1);

    aabb l_box, r_box;
    left_bvh->bounding_box(t0, t1, l_box);
    right_bvh->bounding_box(t0, t1, r_box);
    box = surrounding_box(l_box, r_box);
    delete[] arr;
}

#endif // TWO_LEVEL_BVH_NODE_SDF_H
