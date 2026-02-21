#ifndef OCT_TREE_OCT_TREE_H
#define OCT_TREE_OCT_TREE_H

#include "bvh/aabb.h"
#include "hitable.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include "vec3.h"

// 八叉树核心构建参数（算法研究可直接修改）
#define OCTREE_MAX_DEPTH 6    // 最大递归深度
#define OCTREE_MIN_OBJECTS 8 // 叶子节点最小物体数（小于则停止划分）
#define _EPS 0.000001f            // 浮点精度（防除零/空体积）

// 前向声明：八叉树节点类
class OctreeNode;

/**
 * 八叉树主类：继承hitable，无缝接入光线追踪渲染体系
 * 核心算法：空间划分 / 稀疏度计算 / 稀疏-密集区域划分 / 光线相交检测
 */
class Octree:public hitable
{
public:
    OctreeNode* root;          // 八叉树根节点
    int max_depth;             // 最大递归深度
    int min_objects;           // 叶子节点最小物体数
    int total_object_num;      // 场景总物体数
    aabb scene_box;            // 场景整体包围盒
    float avg_scene_sparsity;  // 场景平均稀疏度（归一化用）
    float t0,t1;               // 时间范围（适配运动物体AABB）

    // 构造函数：与BVH_node入参完全一致，直接替换使用
    Octree(hitable** hitables, int n, float t0 = 0.0f, float t1 = 1.0f);
    // 析构函数：递归释放节点
    ~Octree();

    // 重写hitable纯虚函数（光线追踪核心接口）
    virtual bool hit(const ray& r, float t_min, float t_max, hit_record& rec) const;
    virtual bool bounding_box(float t0, float t1, aabb& box) const;

    /**
     * 核心：计算节点稀疏度
     * 定义：(物体数/节点体积) / 场景平均稀疏度 → 归一化后跨节点可对比
     * 值域：<1 稀疏；>1 密集；值越小越稀疏
     */
    float calculate_sparsity(OctreeNode* node) const;

    /**
     * 核心：划分稀疏/密集区域
     * @param sparse_boxes/dense_boxes: 输出疏密区域AABB数组（需外部释放）
     * @param sparse_num/dense_num: 输出疏密区域数量
     * @param threshold: 疏密阈值（默认2.0，>阈值为密集区）
     */
    void divide_sparse_dense(aabb*& sparse_boxes, int& sparse_num,
                             aabb*& dense_boxes, int& dense_num,
                             float threshold = 2.0f) const;

    // 计算两个AABB的重叠区域，返回是否相交（轴分离定理）
    bool surrounding_box_intersect(const aabb& a, const aabb& b, aabb& out) const;

private:
    // 计算场景整体包围盒（合并所有物体AABB）
    aabb compute_scene_box(hitable** hitables, int n, float t0, float t1) const;

    // 递归构建八叉树（核心算法：空间划分+物体分配）
    OctreeNode* build_recursive(hitable** hitables, int n, const aabb& curr_box, int curr_depth, float t0, float t1);

    // 递归释放节点（深度优先：先子后父）
    void delete_node(OctreeNode* node);

    // 递归光线相交检测（核心优化：AABB剪枝+最近t值优化）
    bool hit_recursive(OctreeNode* node, const ray& r, float t_min, float t_max, hit_record& rec) const;

    // 将父AABB中心八等分为8个子AABB（八叉树空间划分核心）
    void split_aabb(const aabb& parent_box, aabb child_boxes[8]) const;

    // 判断物体与AABB是否相交（宽松判断，适配浮点误差）
    bool is_object_in_box(hitable* obj, const aabb& box, float t0, float t1) const;

    // 预统计叶子节点数量（为内存预分配用，避免频繁重分配）
    void count_leaf_nodes(OctreeNode* node, int& count) const;

    // 递归收集所有叶子节点的稀疏度和AABB（疏密划分前置）
    void collect_leaf_info(OctreeNode* node, float*& sparsities, aabb*& leaf_boxes, int& leaf_num) const;
};

/**
 * 八叉树节点类：核心数据结构
 * 叶子节点：有物体无子女；非叶子节点：有子女无物体
 */
class OctreeNode
{
public:
    aabb box;                  // 节点对应的AABB空间
    OctreeNode* children[8];   // 8个子节点（0~7对应8个象限）
    hitable** objects;         // 节点内物体数组
    int object_num;            // 节点内物体数量
    bool is_leaf;              // 是否为叶子节点
    int depth;                 // 节点递归深度

    // 构造函数：初始化核心成员，子节点默认NULL
    OctreeNode(const aabb& b, int d) : box(b), depth(d), is_leaf(true), object_num(0), objects(NULL)
    {
        memset(children, 0, sizeof(OctreeNode*) * 8);
    }

    // 析构函数：仅释放物体数组（物体由外部场景管理）
    ~OctreeNode()
    {
        delete[] objects;
    }
};

// -------------------------- 核心成员函数实现 --------------------------
Octree::Octree(hitable** hitables, int n, float t0, float t1)
    : max_depth(OCTREE_MAX_DEPTH), min_objects(OCTREE_MIN_OBJECTS), total_object_num(n),
      t0(t0), t1(t1), avg_scene_sparsity(0.0f), root(NULL)
{
    // ===== 仅加这5行：统计非地面球（体积<1e9f），算法层面剔除地面球影响 =====
    hitable** non_ground_hits = new hitable*[n];
    int non_ground_n = 0;
    for (int i=0; i<n; i++) { aabb b; hitables[i]->bounding_box(t0,t1,b); if (b.volume()<1e9f) non_ground_hits[non_ground_n++] = hitables[i]; }
    // ==========================================================================

    // 原代码不变，仅将hitable** hitables → non_ground_hits，n → non_ground_n
    scene_box = compute_scene_box(non_ground_hits, non_ground_n, t0, t1); // 改这里
    float scene_vol = scene_box.volume();
    avg_scene_sparsity = (scene_vol < _EPS) ? 1e9f : (float)non_ground_n / scene_vol; // 改这里
    root = build_recursive(non_ground_hits, non_ground_n, scene_box, 0, t0, t1); // 改这里

    delete[] non_ground_hits; // 加这1行，释放临时数组
}

Octree::~Octree()
{
    delete_node(root);
}

// 光线追踪：返回场景整体包围盒
bool Octree::bounding_box(float t0, float t1, aabb& box) const {
    box = this->scene_box;
    return true;
}

// 光线追踪：相交检测入口，调用递归检测
bool Octree::hit(const ray& r, float t_min, float t_max, hit_record& rec) const {
    return hit_recursive(root, r, t_min, t_max, rec);
}

// 计算节点稀疏度（归一化，跨节点可对比）
float Octree::calculate_sparsity(OctreeNode* node) const
{
    float node_vol = node->box.volume();
    // 空体积/无物体设为极值，避免除零
    if (node_vol < _EPS || node->object_num == 0) return 0.0f;
    if (avg_scene_sparsity < _EPS) return 1e9f;
    // 绝对稀疏度 → 归一化稀疏度
    float abs_sparsity = (float)node->object_num / node_vol;
    return abs_sparsity / avg_scene_sparsity;
}

// 划分稀疏/密集区域（核心算法：叶子遍历+阈值对比）
void Octree::divide_sparse_dense(aabb*& sparse_boxes, int& sparse_num,
                                 aabb*& dense_boxes, int& dense_num,
                                 float threshold) const
{
    // 1. 收集所有叶子节点的稀疏度和AABB
    float* leaf_sparsities = NULL;
    aabb* leaf_boxes = NULL;
    int leaf_num = 0;
    collect_leaf_info(root, leaf_sparsities, leaf_boxes, leaf_num);

    // 2. 预分配内存（叶子数为最大可能数量）
    sparse_boxes = new aabb[leaf_num];
    dense_boxes = new aabb[leaf_num];
    sparse_num = 0;
    dense_num = 0;

    // 3. 阈值对比划分疏密区域（核心逻辑）
    for (int i = 0; i < leaf_num; i++)
    {
        if (leaf_sparsities[i] < threshold - _EPS)
            sparse_boxes[sparse_num++] = leaf_boxes[i];
        else
            dense_boxes[dense_num++] = leaf_boxes[i];
    }

    // 释放临时内存
    delete[] leaf_sparsities;
    delete[] leaf_boxes;
}

// 计算场景整体包围盒（合并所有物体AABB）
aabb Octree::compute_scene_box(hitable** hitables, int n, float t0, float t1) const
{
    aabb total_box = hitables[0]->bounding_box(t0, t1, total_box) ? total_box : aabb(vec3(0,0,0), vec3(1,1,1));
    for (int i = 1; i < n; i++)
    {
        aabb obj_box;
        if (hitables[i]->bounding_box(t0, t1, obj_box))
            total_box = surrounding_box(total_box, obj_box);
    }
    // 空体积兜底（研究场景基本不会触发）
    if (total_box.volume() < _EPS)
        total_box = aabb(vec3(-1.0f,1.0,1.0), vec3(1.0f,1.0,1.0));
    return total_box;
}

// 两个AABB的重叠区域计算（轴分离定理）
bool Octree::surrounding_box_intersect(const aabb& a, const aabb& b, aabb& out) const {
    vec3 min_v(ffmax(a.vmin().x(), b.vmin().x()),
               ffmax(a.vmin().y(), b.vmin().y()),
               ffmax(a.vmin().z(), b.vmin().z()));
    vec3 max_v(ffmin(a.vmax().x(), b.vmax().x()),
               ffmin(a.vmax().y(), b.vmax().y()),
               ffmin(a.vmax().z(), b.vmax().z()));
    out = aabb(min_v, max_v);
    return (min_v.x() < max_v.x() && min_v.y() < max_v.y() && min_v.z() < max_v.z());
}

// 递归构建八叉树（核心：终止条件+空间划分+物体分配）
OctreeNode* Octree::build_recursive(hitable** hitables, int n, const aabb& curr_box, int curr_depth, float t0, float t1)
{
    OctreeNode* node = new OctreeNode(curr_box, curr_depth);

    // 终止条件：深度达上限 或 物体数不足 → 作为叶子节点存储物体
    if (curr_depth >= max_depth || n <= min_objects)
    {
        node->objects = new hitable*[n];
        node->object_num = n;
        for (int i=0; i<n; i++) node->objects[i] = hitables[i];
        return node;
    }

    // 1. 空间划分：将当前AABB八等分为8个子AABB
    aabb child_boxes[8];
    split_aabb(curr_box, child_boxes);

    // 2. 物体分配：为每个子节点分配物体（堆内存，避免栈溢出）
    int child_obj_nums[8] = {0};
    hitable** child_objs = new hitable*[8 * n];

    for (int i = 0; i < n; i++) {
        hitable* obj = hitables[i];
        aabb obj_box;
        obj->bounding_box(t0, t1, obj_box);

        // 找物体与子AABB重叠体积最大的节点（核心分配逻辑）
        int best_child = 0;
        float max_vol = 0.0f;
        for (int c = 0; c < 8; c++) {
            aabb overlap;
            if (surrounding_box_intersect(obj_box, child_boxes[c], overlap)) {
                float vol = overlap.volume();
                if (vol > max_vol + _EPS) {
                    max_vol = vol;
                    best_child = c;
                }
            }
        }
        child_objs[best_child * n + child_obj_nums[best_child]++] = obj;
    }

    // 3. 递归构建子节点（非叶子节点，无物体）
    node->is_leaf = false;
    for (int c = 0; c < 8; c++)
    {
        if (child_obj_nums[c] > 0)
            node->children[c] = build_recursive(child_objs + c * n, child_obj_nums[c], child_boxes[c], curr_depth + 1, t0, t1);
    }

    // 释放临时内存
    delete[] child_objs;
    return node;
}

// 递归释放节点（深度优先）
void Octree::delete_node(OctreeNode* node)
{
    if (node == NULL) return;
    for (int c = 0; c < 8; c++) delete_node(node->children[c]);
    delete node;
}

// 递归光线相交检测（核心优化：AABB剪枝+最近t值剪枝）
bool Octree::hit_recursive(OctreeNode* node, const ray& r, float t_min, float t_max, hit_record& rec) const {
    // AABB剪枝：光线与当前节点无相交，直接返回
    if (!node->box.hit(r, t_min, t_max)) return false;

    bool hit_anything = false;
    float closest_t = t_max;
    hit_record temp_rec;

    // 叶子节点：遍历物体做精确相交检测（最近t值优化）
    if (node->is_leaf) {
        for (int i = 0; i < node->object_num; i++) {
            if (node->objects[i]->hit(r, t_min, closest_t, temp_rec)) {
                hit_anything = true;
                closest_t = temp_rec.t;
                rec = temp_rec;
            }
        }
        return hit_anything;
    }

    // 非叶子节点：递归遍历子节点（最近t值优化）
    for (int c = 0; c < 8; c++) {
        if (node->children[c] && hit_recursive(node->children[c], r, t_min, closest_t, temp_rec)) {
            hit_anything = true;
            closest_t = temp_rec.t;
            rec = temp_rec;
        }
    }

    return hit_anything;
}

// AABB中心八等分（八叉树空间划分核心，8个象限顺序固定）
void Octree::split_aabb(const aabb& parent_box, aabb child_boxes[8]) const
{
    vec3 center = parent_box.center();
    const vec3& min = parent_box.vmin();
    const vec3& max = parent_box.vmax();

    // 8个子AABB：按x/y/z中心切分，覆盖所有象限
    child_boxes[0] = aabb(min, center);
    child_boxes[1] = aabb(vec3(center.x(), min.y(), min.z()), vec3(max.x(), center.y(), center.z()));
    child_boxes[2] = aabb(vec3(min.x(), center.y(), min.z()), vec3(center.x(), max.y(), center.z()));
    child_boxes[3] = aabb(vec3(center.x(), center.y(), min.z()), vec3(max.x(), max.y(), center.z()));
    child_boxes[4] = aabb(vec3(min.x(), min.y(), center.z()), vec3(center.x(), center.y(), max.z()));
    child_boxes[5] = aabb(vec3(center.x(), min.y(), center.z()), vec3(max.x(), center.y(), max.z()));
    child_boxes[6] = aabb(vec3(min.x(), center.y(), center.z()), vec3(center.x(), max.y(), max.z()));
    child_boxes[7] = aabb(center, max);
}

// 物体与AABB的宽松相交判断（适配浮点误差）
bool Octree::is_object_in_box(hitable* obj, const aabb& box, float t0, float t1) const
{
    aabb obj_box;
    obj->bounding_box(t0, t1, obj_box);
    return (obj_box.vmin().x() < box.vmax().x() + _EPS) && (obj_box.vmax().x() > box.vmin().x() - _EPS) &&
           (obj_box.vmin().y() < box.vmax().y() + _EPS) && (obj_box.vmax().y() > box.vmin().y() - _EPS) &&
           (obj_box.vmin().z() < box.vmax().z() + _EPS) && (obj_box.vmax().z() > box.vmin().z() - _EPS);
}

// 预统计叶子节点数量
void Octree::count_leaf_nodes(OctreeNode* node, int& count) const
{
    if (node->is_leaf) { count++; return; }
    for (int c = 0; c < 8; c++) {
        if (node->children[c]) count_leaf_nodes(node->children[c], count);
    }
}

// 收集所有叶子节点的稀疏度和AABB（C++98替代lambda的辅助类）
void Octree::collect_leaf_info(OctreeNode* node, float*& sparsities, aabb*& leaf_boxes, int& leaf_num) const
{
    // 预统计数量，一次性分配内存
    int total_leaves = 0;
    count_leaf_nodes(node, total_leaves);
    sparsities = new float[total_leaves];
    leaf_boxes = new aabb[total_leaves];
    leaf_num = 0;

    // 递归收集核心逻辑
    struct CollectHelper
    {
        static void collect(OctreeNode* node, float* sparsities, aabb* leaf_boxes, int& leaf_num, const Octree* octree)
        {
            if (node->is_leaf) {
                sparsities[leaf_num] = octree->calculate_sparsity(node);
                leaf_boxes[leaf_num++] = node->box;
                return;
            }
            for (int c = 0; c < 8; c++) {
                if (node->children[c]) collect(node->children[c], sparsities, leaf_boxes, leaf_num, octree);
            }
        }
    };
    CollectHelper::collect(node, sparsities, leaf_boxes, leaf_num, this);
}

#endif // OCT_TREE_OCT_TREE_H