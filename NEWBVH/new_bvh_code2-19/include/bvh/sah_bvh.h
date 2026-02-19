#ifndef SAH_BVH_H
#define SAH_BVH_H

#include "hitable.h"
#include "hitablelist.h"
#include <stdlib.h>
#include <iostream>
#include <vector>
#include <algorithm>
#include <limits>

using namespace std;

// 你原来的函数声明（保留，可继续用）
int box_x_compare(const void *a, const void *b);
int box_y_compare(const void *a, const void *b);
int box_z_compare(const void *a, const void *b);

// ===================== SAH 辅助函数（头文件内）=====================

static inline float aabb_surface_area(const aabb& b)
{
    vec3 d = b.v_max - b.v_min;
    // 防御：避免出现负数（若你的aabb保证min<=max可省略）
    float dx = d.x(), dy = d.y(), dz = d.z();
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    if (dz < 0) dz = -dz;
    return 2.0f * (dx*dy + dy*dz + dz*dx);
}

static inline vec3 aabb_center(const aabb& b)
{
    return (b.v_min + b.v_max) * 0.5f;
}

struct sah_item
{
    hitable* obj = nullptr;
    aabb box;
    vec3 center;
};

// 在给定轴(0/1/2)上，使用 SAH 找到最优切分位置：返回 bestSplit（左边数量）和 bestCost
static inline bool sah_best_split_on_axis(
    const vector<sah_item>& itemsSorted, // 已经按该轴 center 排序
    int axis,
    const aabb& parentBox,
    int& bestSplit,
    float& bestCost
){
    int n = (int)itemsSorted.size();
    if (n < 2) return false;

    float parentArea = aabb_surface_area(parentBox);
    if (parentArea <= 0.0f) parentArea = 1.0f;

    // 前缀/后缀包围盒
    vector<aabb> leftBox(n);
    vector<aabb> rightBox(n);

    leftBox[0] = itemsSorted[0].box;
    for (int i = 1; i < n; i++)
        leftBox[i] = surrounding_box(leftBox[i-1], itemsSorted[i].box);

    rightBox[n-1] = itemsSorted[n-1].box;
    for (int i = n-2; i >= 0; i--)
        rightBox[i] = surrounding_box(rightBox[i+1], itemsSorted[i].box);

    // SAH 参数：只做相对比较，取 Ct=0, Ci=1
    const float Ct = 0.0f;
    const float Ci = 1.0f;

    bestCost = std::numeric_limits<float>::infinity();
    bestSplit = 1;

    // split 表示左边数量 = split，右边数量 = n - split
    // split 取 1..n-1
    for (int split = 1; split <= n - 1; split++)
    {
        const aabb& bl = leftBox[split - 1];
        const aabb& br = rightBox[split];

        float SA_L = aabb_surface_area(bl);
        float SA_R = aabb_surface_area(br);

        int NL = split;
        int NR = n - split;

        float cost = Ct + (SA_L / parentArea) * NL * Ci + (SA_R / parentArea) * NR * Ci;
        if (cost < bestCost)
        {
            bestCost = cost;
            bestSplit = split;
        }
    }

    return true;
}

// ===================== BVH Node ======================
class sah_bvh : public hitable
{
public:
    sah_bvh() {}
    sah_bvh(hitable **l, int n, float t0, float t1, bool use_sah = true);

    virtual bool hit(const ray &r, float tmin, float tmax, hit_record &record) const;
    virtual bool bounding_box(float t0, float t1, aabb &box) const;

    hitable *left = nullptr;
    hitable *right = nullptr;
    aabb box;
};

inline bool sah_bvh::bounding_box(float t0, float t1, aabb &box) const
{
    box = this->box;
    return true;
}

inline bool sah_bvh::hit(const ray &r, float tmin, float tmax, hit_record &record) const
{
    if (!box.hit(r, tmin, tmax)) return false;

    hit_record left_record, right_record;
    bool hit_left = left->hit(r, tmin, tmax, left_record);
    bool hit_right = right->hit(r, tmin, tmax, right_record);

    if (hit_left && hit_right)
    {
        record = (left_record.t < right_record.t) ? left_record : right_record;
        return true;
    }
    else if (hit_left)
    {
        record = left_record;
        return true;
    }
    else if (hit_right)
    {
        record = right_record;
        return true;
    }
    return false;
}

// ===================== 构建：SAH or fallback ======================
inline sah_bvh::sah_bvh(hitable **l, int n, float t0, float t1, bool use_sah)
{
    if (n <= 0) return;

    // 先收集每个物体的 box / center
    vector<sah_item> items;
    items.reserve(n);

    for (int i = 0; i < n; i++)
    {
        aabb obj_box;
        if (!l[i]->bounding_box(t0, t1, obj_box))
        {
            cerr << "no bounding box in bvh_node constructor\n";
            continue;
        }
        sah_item it;
        it.obj = l[i];
        it.box = obj_box;
        it.center = aabb_center(obj_box);
        items.push_back(it);
    }

    // 可能有物体没有 box，被 continue 掉了
    n = (int)items.size();
    if (n == 0) return;

    // n==1/2 直接收敛
    if (n == 1)
    {
        left = right = items[0].obj;
        box = items[0].box;
        return;
    }
    if (n == 2)
    {
        left = items[0].obj;
        right = items[1].obj;
        box = surrounding_box(items[0].box, items[1].box);
        return;
    }

    // 父包围盒
    aabb parentBox = items[0].box;
    for (int i = 1; i < n; i++)
        parentBox = surrounding_box(parentBox, items[i].box);

    int axis = 0;
    int bestSplit = n / 2;
    float bestCost = std::numeric_limits<float>::infinity();

    // 若 use_sah=false，就退化成“最长轴/随便轴 + 中点二分”（这里给个简单版本）
    if (use_sah)
    {
        // 对三个轴分别排序并找 best split
        for (int ax = 0; ax < 3; ax++)
        {
            vector<sah_item> sorted = items;
            std::sort(sorted.begin(), sorted.end(),
                [ax](const sah_item& A, const sah_item& B){
                    if (ax == 0) return A.center.x() < B.center.x();
                    if (ax == 1) return A.center.y() < B.center.y();
                    return A.center.z() < B.center.z();
                });

            int splitTmp = 1;
            float costTmp = 0.0f;
            if (sah_best_split_on_axis(sorted, ax, parentBox, splitTmp, costTmp))
            {
                if (costTmp < bestCost)
                {
                    bestCost = costTmp;
                    bestSplit = splitTmp;
                    axis = ax;
                }
            }
        }
    }
    else
    {
        // fallback：用 parentBox 的最长轴
        vec3 d = parentBox.v_max - parentBox.v_min;
        axis = (d.y() > d.x()) ? 1 : 0;
        axis = (d.z() > (axis==0? d.x(): d.y())) ? 2 : axis;
        bestSplit = n / 2;
    }

    // 以最终 axis 排序一次，然后按 bestSplit 切开
    std::sort(items.begin(), items.end(),
        [axis](const sah_item& A, const sah_item& B){
            if (axis == 0) return A.center.x() < B.center.x();
            if (axis == 1) return A.center.y() < B.center.y();
            return A.center.z() < B.center.z();
        });

    // 准备递归用的 hitable** 数组
    // 注意：你原本的构造函数吃 hitable**，这里临时组装指针数组再递归
    vector<hitable*> leftList(bestSplit);
    vector<hitable*> rightList(n - bestSplit);

    for (int i = 0; i < bestSplit; i++) leftList[i] = items[i].obj;
    for (int i = bestSplit; i < n; i++) rightList[i - bestSplit] = items[i].obj;

    left = new sah_bvh(leftList.data(), (int)leftList.size(), t0, t1, use_sah);
    right = new sah_bvh(rightList.data(), (int)rightList.size(), t0, t1, use_sah);

    // 合并 box
    aabb box_left, box_right;
    if (!left->bounding_box(t0, t1, box_left) || !right->bounding_box(t0, t1, box_right))
        cerr << "no bounding box\n";
    box = surrounding_box(box_left, box_right);
}

// ===================== 你原来的 qsort 比较函数（保留）=====================
// inline int box_x_compare(const void *a, const void *b)
// {
//     aabb box_left, box_right;
//     hitable *ah = *(hitable**)a;
//     hitable *bh = *(hitable**)b;
//     if(!ah->bounding_box(0,0, box_left) || !bh->bounding_box(0,0, box_right))
//         std::cerr << "no bounding box in bvh_node constructor\n";
//     if ( box_left.v_min.x() - box_right.v_min.x() < 0.0 ) return -1;
//     else return 1;
// }

// inline int box_y_compare(const void *a, const void *b)
// {
//     aabb box_left, box_right;
//     hitable *ah = *(hitable**)a;
//     hitable *bh = *(hitable**)b;
//     if(!ah->bounding_box(0,0, box_left) || !bh->bounding_box(0,0, box_right))
//         std::cerr << "no bounding box in bvh_node constructor\n";
//     if ( box_left.v_min.y() - box_right.v_min.y() < 0.0 ) return -1;
//     else return 1;
// }

// inline int box_z_compare(const void *a, const void *b)
// {
//     aabb box_left, box_right;
//     hitable *ah = *(hitable**)a;
//     hitable *bh = *(hitable**)b;
//     if(!ah->bounding_box(0,0, box_left) || !bh->bounding_box(0,0, box_right))
//         std::cerr << "no bounding box in bvh_node constructor\n";
//     if ( box_left.v_min.z() - box_right.v_min.z() < 0.0 ) return -1;
//     else return 1;
// }

#endif