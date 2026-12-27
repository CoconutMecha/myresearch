#ifndef OCT_TREE_OCT_TREE_H
#define OCT_TREE_OCT_TREE_H

#include "bvh/aabb.h"
#include "hitable.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include "vec3.h"

// Octree construction parameters.
#define OCTREE_MAX_DEPTH 6    // Maximum tree depth
#define OCTREE_MIN_OBJECTS 8 // Minimum leaf object count
#define _EPS 0.000001f            // Floating-point comparison tolerance

// Forward declaration of octree nodes.
class OctreeNode;

// Octree spatial partition used to identify sparse and dense scene regions.
class Octree:public hitable
{
public:
    OctreeNode* root;
    int max_depth;
    int min_objects;
    int total_object_num;
    aabb scene_box;
    float avg_scene_sparsity;  // Scene-wide mean object density (objects per unit volume)
    float t0,t1;

    
    Octree(hitable** hitables, int n, float t0 = 0.0f, float t1 = 1.0f);
    ~Octree();

    virtual bool hit(const ray& r, float t_min, float t_max, hit_record& rec) const;
    virtual bool bounding_box(float t0, float t1, aabb& box) const;

   
    float calculate_sparsity(OctreeNode* node) const;

  
    void divide_sparse_dense(aabb*& sparse_boxes, int& sparse_num,
                             aabb*& dense_boxes, int& dense_num,
                             float threshold = 2.0f) const;

    bool surrounding_box_intersect(const aabb& a, const aabb& b, aabb& out) const;

private:
    aabb compute_scene_box(hitable** hitables, int n, float t0, float t1) const;

    OctreeNode* build_recursive(hitable** hitables, int n, const aabb& curr_box, int curr_depth, float t0, float t1);

    void delete_node(OctreeNode* node);

    bool hit_recursive(OctreeNode* node, const ray& r, float t_min, float t_max, hit_record& rec) const;

    void split_aabb(const aabb& parent_box, aabb child_boxes[8]) const;

    bool is_object_in_box(hitable* obj, const aabb& box, float t0, float t1) const;

    void count_leaf_nodes(OctreeNode* node, int& count) const;

    void collect_leaf_info(OctreeNode* node, float*& sparsities, aabb*& leaf_boxes, int& leaf_num) const;
};

class OctreeNode
{
public:
    aabb box;
    OctreeNode* children[8];
    hitable** objects;
    int object_num;
    bool is_leaf;
    int depth;

    OctreeNode(const aabb& b, int d) : box(b), depth(d), is_leaf(true), object_num(0), objects(NULL)
    {
        memset(children, 0, sizeof(OctreeNode*) * 8);
    }

    ~OctreeNode()
    {
        delete[] objects;
    }
};


Octree::Octree(hitable** hitables, int n, float t0, float t1)
    : max_depth(OCTREE_MAX_DEPTH), min_objects(OCTREE_MIN_OBJECTS), total_object_num(n),
      t0(t0), t1(t1), avg_scene_sparsity(0.0f), root(NULL)
{
    // Exclude the ground plane sphere (very large bounding-box volume) from density estimation.
    hitable** non_ground_hits = new hitable*[n];
    int non_ground_n = 0;
    for (int i=0; i<n; i++) { aabb b; hitables[i]->bounding_box(t0,t1,b); if (b.volume()<1e9f) non_ground_hits[non_ground_n++] = hitables[i]; }
 
    scene_box = compute_scene_box(non_ground_hits, non_ground_n, t0, t1); 
    float scene_vol = scene_box.volume();
    avg_scene_sparsity = (scene_vol < _EPS) ? 1e9f : (float)non_ground_n / scene_vol; 
    root = build_recursive(non_ground_hits, non_ground_n, scene_box, 0, t0, t1); 

    delete[] non_ground_hits;
}

Octree::~Octree()
{
    delete_node(root);
}

bool Octree::bounding_box(float t0, float t1, aabb& box) const {
    box = this->scene_box;
    return true;
}

bool Octree::hit(const ray& r, float t_min, float t_max, hit_record& rec) const {
    return hit_recursive(root, r, t_min, t_max, rec);
}

// Relative density of a node (objects per unit volume divided by scene mean density).
float Octree::calculate_sparsity(OctreeNode* node) const
{
    float node_vol = node->box.volume();
 
    if (node_vol < _EPS || node->object_num == 0) return 0.0f;
    if (avg_scene_sparsity < _EPS) return 1e9f;
    float abs_sparsity = (float)node->object_num / node_vol;
    return abs_sparsity / avg_scene_sparsity;
}

// Partition octree leaves into sparse and dense boxes using the relative density threshold.
void Octree::divide_sparse_dense(aabb*& sparse_boxes, int& sparse_num,
                                 aabb*& dense_boxes, int& dense_num,
                                 float threshold) const
{
    float* leaf_sparsities = NULL;
    aabb* leaf_boxes = NULL;
    int leaf_num = 0;
    collect_leaf_info(root, leaf_sparsities, leaf_boxes, leaf_num);

    sparse_boxes = new aabb[leaf_num];
    dense_boxes = new aabb[leaf_num];
    sparse_num = 0;
    dense_num = 0;

    for (int i = 0; i < leaf_num; i++)
    {
        if (leaf_sparsities[i] < threshold - _EPS)
            sparse_boxes[sparse_num++] = leaf_boxes[i];
        else
            dense_boxes[dense_num++] = leaf_boxes[i];
    }

    delete[] leaf_sparsities;
    delete[] leaf_boxes;
}

aabb Octree::compute_scene_box(hitable** hitables, int n, float t0, float t1) const
{
    aabb total_box = hitables[0]->bounding_box(t0, t1, total_box) ? total_box : aabb(vec3(0,0,0), vec3(1,1,1));
    for (int i = 1; i < n; i++)
    {
        aabb obj_box;
        if (hitables[i]->bounding_box(t0, t1, obj_box))
            total_box = surrounding_box(total_box, obj_box);
    }
    if (total_box.volume() < _EPS)
        total_box = aabb(vec3(-1.0f,1.0,1.0), vec3(1.0f,1.0,1.0));
    return total_box;
}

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

OctreeNode* Octree::build_recursive(hitable** hitables, int n, const aabb& curr_box, int curr_depth, float t0, float t1)
{
    OctreeNode* node = new OctreeNode(curr_box, curr_depth);

    if (curr_depth >= max_depth || n <= min_objects)
    {
        node->objects = new hitable*[n];
        node->object_num = n;
        for (int i=0; i<n; i++) node->objects[i] = hitables[i];
        return node;
    }

    aabb child_boxes[8];
    split_aabb(curr_box, child_boxes);

    int child_obj_nums[8] = {0};
    hitable** child_objs = new hitable*[8 * n];

    for (int i = 0; i < n; i++) {
        hitable* obj = hitables[i];
        aabb obj_box;
        obj->bounding_box(t0, t1, obj_box);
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
    node->is_leaf = false;
    for (int c = 0; c < 8; c++)
    {
        if (child_obj_nums[c] > 0)
            node->children[c] = build_recursive(child_objs + c * n, child_obj_nums[c], child_boxes[c], curr_depth + 1, t0, t1);
    }

    delete[] child_objs;
    return node;
}

void Octree::delete_node(OctreeNode* node)
{
    if (node == NULL) return;
    for (int c = 0; c < 8; c++) delete_node(node->children[c]);
    delete node;
}

bool Octree::hit_recursive(OctreeNode* node, const ray& r, float t_min, float t_max, hit_record& rec) const {
    if (!node->box.hit(r, t_min, t_max)) return false;

    bool hit_anything = false;
    float closest_t = t_max;
    hit_record temp_rec;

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

    for (int c = 0; c < 8; c++) {
        if (node->children[c] && hit_recursive(node->children[c], r, t_min, closest_t, temp_rec)) {
            hit_anything = true;
            closest_t = temp_rec.t;
            rec = temp_rec;
        }
    }

    return hit_anything;
}

void Octree::split_aabb(const aabb& parent_box, aabb child_boxes[8]) const
{
    vec3 center = parent_box.center();
    const vec3& min = parent_box.vmin();
    const vec3& max = parent_box.vmax();

    // Octants obtained by splitting the parent AABB through its midpoint along x, y, and z.
    child_boxes[0] = aabb(min, center);
    child_boxes[1] = aabb(vec3(center.x(), min.y(), min.z()), vec3(max.x(), center.y(), center.z()));
    child_boxes[2] = aabb(vec3(min.x(), center.y(), min.z()), vec3(center.x(), max.y(), center.z()));
    child_boxes[3] = aabb(vec3(center.x(), center.y(), min.z()), vec3(max.x(), max.y(), center.z()));
    child_boxes[4] = aabb(vec3(min.x(), min.y(), center.z()), vec3(center.x(), center.y(), max.z()));
    child_boxes[5] = aabb(vec3(center.x(), min.y(), center.z()), vec3(max.x(), center.y(), max.z()));
    child_boxes[6] = aabb(vec3(min.x(), center.y(), center.z()), vec3(center.x(), max.y(), max.z()));
    child_boxes[7] = aabb(center, max);
}

// Inclusive AABB overlap test with a small floating-point tolerance.
bool Octree::is_object_in_box(hitable* obj, const aabb& box, float t0, float t1) const
{
    aabb obj_box;
    obj->bounding_box(t0, t1, obj_box);
    return (obj_box.vmin().x() < box.vmax().x() + _EPS) && (obj_box.vmax().x() > box.vmin().x() - _EPS) &&
           (obj_box.vmin().y() < box.vmax().y() + _EPS) && (obj_box.vmax().y() > box.vmin().y() - _EPS) &&
           (obj_box.vmin().z() < box.vmax().z() + _EPS) && (obj_box.vmax().z() > box.vmin().z() - _EPS);
}

void Octree::count_leaf_nodes(OctreeNode* node, int& count) const
{
    if (node->is_leaf) { count++; return; }
    for (int c = 0; c < 8; c++) {
        if (node->children[c]) count_leaf_nodes(node->children[c], count);
    }
}

// Local functor compatible with pre-C++11 compilers for collecting leaf statistics.
void Octree::collect_leaf_info(OctreeNode* node, float*& sparsities, aabb*& leaf_boxes, int& leaf_num) const
{
    // Count leaves first to allocate exact output arrays.
    int total_leaves = 0;
    count_leaf_nodes(node, total_leaves);
    sparsities = new float[total_leaves];
    leaf_boxes = new aabb[total_leaves];
    leaf_num = 0;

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