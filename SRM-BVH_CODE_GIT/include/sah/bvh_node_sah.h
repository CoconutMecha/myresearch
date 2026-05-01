#ifndef BVH_NODE_SAH_H
#define BVH_NODE_SAH_H

#include "../hitable.h"
#include "bvh/aabb.h"
#include <algorithm>
#include <cfloat>
#include <cstring>

// SAH BVH node: drop-in replacement for bvh_node (same constructor signature).
class bvh_node_sah : public hitable {
public:
    hitable* left;
    hitable* right;
    aabb box;

public:
    bvh_node_sah(hitable** l, int n, float t0 = 0.0f, float t1 = 1.0f)
        : left(nullptr), right(nullptr) {

        if (!l || n <= 0) {
            box = aabb(vec3(-1.0f, -1.0f, -1.0f), vec3(1.0f, 1.0f, 1.0f));
            return;
        }

        // Small leaf: keep behavior stable (no SAH overhead)
        if (n == 1) {
            left = right = l[0];
            l[0]->bounding_box(t0, t1, box);
            return;
        }
        if (n == 2) {
            left = l[0];
            right = l[1];
            aabb b0, b1;
            left->bounding_box(t0, t1, b0);
            right->bounding_box(t0, t1, b1);
            box = surrounding_box(b0, b1);
            return;
        }

        // Copy pointers so we can reorder safely
        hitable** arr = new hitable*[n];
        memcpy(arr, l, n * sizeof(hitable*));

        // Precompute bboxes once (SAH needs many accesses)
        aabb* b = new aabb[n];
        for (int i = 0; i < n; ++i) {
            arr[i]->bounding_box(t0, t1, b[i]);
        }

        // Helper: surface area of AABB
        auto surface_area = [](const aabb& bb) -> float {
            // Try to be compatible with both vmax()/vmin() and v_max/v_min styles.
            vec3 mn = bb.vmin();
            vec3 mx = bb.vmax();
            vec3 d = mx - mn;
            float dx = d.x(), dy = d.y(), dz = d.z();
            dx = dx < 0 ? -dx : dx;
            dy = dy < 0 ? -dy : dy;
            dz = dz < 0 ? -dz : dz;
            return 2.0f * (dx * dy + dy * dz + dz * dx);
        };

        auto center_on_axis = [&](int i, int axis) -> float {
            return b[i].center()[axis];
        };

        // Choose best split among 3 axes using "sort by centroid and scan" SAH.
        int best_axis = 0;
        int best_split = n / 2;
        float best_cost = FLT_MAX;

        // We use a stable index array for sorting to avoid shuffling b/arr repeatedly per axis.
        int* idx = new int[n];
        for (int i = 0; i < n; ++i) idx[i] = i;

        // SAH constants (classic)
        const float Ct = 1.0f; // traversal cost
        const float Ci = 1.0f; // intersection cost

        for (int axis = 0; axis < 3; ++axis) {
            std::sort(idx, idx + n, [&](int ia, int ib) {
                return center_on_axis(ia, axis) < center_on_axis(ib, axis);
            });

            // Prefix/suffix boxes for O(n) sweep
            aabb* left_box = new aabb[n];
            aabb* right_box = new aabb[n];

            left_box[0] = b[idx[0]];
            for (int i = 1; i < n; ++i) {
                left_box[i] = surrounding_box(left_box[i - 1], b[idx[i]]);
            }

            right_box[n - 1] = b[idx[n - 1]];
            for (int i = n - 2; i >= 0; --i) {
                right_box[i] = surrounding_box(right_box[i + 1], b[idx[i]]);
            }

            float parent_sa = surface_area(left_box[n - 1]); // total bbox SA

            // Evaluate split between i and i+1 => left count i+1, right count n-i-1
            for (int i = 0; i < n - 1; ++i) {
                int nl = i + 1;
                int nr = n - nl;

                float sa_l = surface_area(left_box[i]);
                float sa_r = surface_area(right_box[i + 1]);

                // SAH cost: Ct + (sa_l/sa_p)*nl*Ci + (sa_r/sa_p)*nr*Ci
                float cost = Ct;
                if (parent_sa > 1e-12f) {
                    cost += (sa_l / parent_sa) * (float)nl * Ci;
                    cost += (sa_r / parent_sa) * (float)nr * Ci;
                } else {
                    // Degenerate parent area: fallback to counts
                    cost += (float)(nl + nr) * Ci;
                }

                if (cost < best_cost) {
                    best_cost = cost;
                    best_axis = axis;
                    best_split = nl;
                }
            }

            delete[] left_box;
            delete[] right_box;
        }

        // Now do the best axis sort on a real pointer array and split.
        std::sort(arr, arr + n, [&](hitable* A, hitable* B) {
            aabb aA, aB;
            A->bounding_box(t0, t1, aA);
            B->bounding_box(t0, t1, aB);
            return aA.center()[best_axis] < aB.center()[best_axis];
        });

        int left_n = best_split;
        int right_n = n - left_n;

        // Recurse
        left = new bvh_node_sah(arr, left_n, t0, t1);
        right = new bvh_node_sah(arr + left_n, right_n, t0, t1);

        aabb l_box, r_box;
        left->bounding_box(t0, t1, l_box);
        right->bounding_box(t0, t1, r_box);
        box = surrounding_box(l_box, r_box);

        delete[] idx;
        delete[] b;
        delete[] arr;
    }

    ~bvh_node_sah() override { delete left; delete right; }

    bool hit(const ray& r, float tmin, float tmax, hit_record& rec) const override {
        if (!box.hit(r, tmin, tmax)) return false;

        hit_record left_rec, right_rec;
        bool hit_l = false, hit_r = false;
        float cur_tmax = tmax;

        if (left) {
            hit_l = left->hit(r, tmin, cur_tmax, left_rec);
            if (hit_l) cur_tmax = left_rec.t;
        }
        if (right) {
            hit_r = right->hit(r, tmin, cur_tmax, right_rec);
        }

        if (hit_l && hit_r) {
            rec = (left_rec.t < right_rec.t) ? left_rec : right_rec;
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

    bool bounding_box(float t0, float t1, aabb& out) const override {
        out = box;
        return true;
    }
};

#endif // BVH_NODE_SAH_H