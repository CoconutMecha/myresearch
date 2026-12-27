#ifndef SPHERE_SCENES_H
#define SPHERE_SCENES_H
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <limits>
#include "ray.h"
#include "object/sphere.h"
#include "object/cube.h"
#include "hitablelist.h"
#include "material/metal.h"
#include "material/lambertian.h"
#include "material/dielectric.h"
#include "object/moving_sphere.h"
#include "bvh/bvh_node.h"
#include "texture/checkerboard_texture.h"
#include "texture/const_texture.h"
#include "bvh/two_level_bvh_node_sdf.h"
#include "bvh/two_level_bvh_node.h"

// Global count of primitive intersection tests (spheres and boxes).
extern long long int g_hit_test_count;

// Uniform random number in [0, 1].
inline float rand_01() {
    return static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
}

// Controlled-overlap collision test supporting sphere-sphere, sphere-box, and box-box pairs.
// A common scale factor (0.9) is applied to primitive extents to allow dense packing without overlap.
inline bool is_geom_collide(hitable** list, int cur_idx, const vec3& new_center, const vec3& param, bool is_cube) {
    // `param` encodes (r, 0, 0) for spheres or half-extents (hx, hy, hz) for boxes.
    if (is_cube) {
        vec3 cube_min = new_center - param;
        vec3 cube_max = new_center + param;
        const float collide_coeff = 0.9f; // Shared shrink factor controlling packing density uniformly across geometries.
        for (int k = 0; k < cur_idx; k++) {
            sphere* s = dynamic_cast<sphere*>(list[k]);
            if (s) {
                vec3 s_ctr = s->get_center();
                float s_r = s->get_radius() * collide_coeff;
                vec3 closest = vec3(fmax(cube_min.x(), fmin(s_ctr.x(), cube_max.x())),
                                    fmax(cube_min.y(), fmin(s_ctr.y(), cube_max.y())),
                                    fmax(cube_min.z(), fmin(s_ctr.z(), cube_max.z())));
                if ((closest - s_ctr).squared_length() < s_r * s_r) return true;
            }
            cube* c = dynamic_cast<cube*>(list[k]);
            if (c) {
                vec3 c_min = c->get_center() - c->get_half_extent() * collide_coeff;
                vec3 c_max = c->get_center() + c->get_half_extent() * collide_coeff;
                bool no_collide = (cube_max.x() < c_min.x()) || (cube_min.x() > c_max.x()) ||
                                  (cube_max.y() < c_min.y()) || (cube_min.y() > c_max.y()) ||
                                  (cube_max.z() < c_min.z()) || (cube_min.z() > c_max.z());
                if (!no_collide) return true;
            }
        }
    } else {
        float new_r = param.x();
        const float collide_coeff = 0.9f;
        float min_dist = new_r * collide_coeff;
        for (int k = 0; k < cur_idx; k++) {
            sphere* s = dynamic_cast<sphere*>(list[k]);
            if (s) {
                float dist = (new_center - s->get_center()).length();
                if (dist < min_dist + s->get_radius() * collide_coeff) return true;
            }
            cube* c = dynamic_cast<cube*>(list[k]);
            if (c) {
                vec3 c_min = c->get_center() - c->get_half_extent();
                vec3 c_max = c->get_center() + c->get_half_extent();
                vec3 closest = vec3(fmax(c_min.x(), fmin(new_center.x(), c_max.x())),
                                    fmax(c_min.y(), fmin(new_center.y(), c_max.y())),
                                    fmax(c_min.z(), fmin(new_center.z(), c_max.z())));
                if ((closest - new_center).squared_length() < min_dist * min_dist) return true;
            }
        }
    }
    return false;
}

// Wrapper preserving the original sphere-collision call signature.
inline bool is_sphere_collide(hitable** list, int cur_idx, const vec3& new_center, float new_r) {
    return is_geom_collide(list, cur_idx, new_center, vec3(new_r, 0, 0), false);
}

// Generate a sphere under the same size, placement, and material-distribution rules as boxes.
// Sparse-region candidates are skipped with probability 0.6; radii lie in [0.3, 0.8].
void gen_rand_sphere(hitable** list, int& idx, float a, float b, float stretch, bool dense) {
    if (!dense && rand_01() < 0.6) return;
    float r = 0.3f + 0.5f * rand_01();
    // Radial stretch parameter produces elongated clusters along the placement axis.
    vec3 center(a + stretch*0.4f*rand_01(), r, b + 0.4f*rand_01());
    if (is_sphere_collide(list, idx, center, r)) return;

    // Material mixture: 70% diffuse, 25% metal, 5% dielectric (identical for spheres and boxes).
    float choose_mat = rand_01();
    if (choose_mat < 0.70f) {
        // Warm palette for spheres distinguishes primitive types visually.
        list[idx++] = new sphere(center, r, new lambertian(vec3(0.4f+rand_01()*0.6f, 0.2f+rand_01()*0.5f, 0.2f+rand_01()*0.5f)));
    } else if (choose_mat < 0.95f) {
        list[idx++] = new sphere(center, r, new metal(vec3(0.6f+rand_01()*0.4f, 0.4f+rand_01()*0.4f, 0.4f+rand_01()*0.4f), 0.2f*rand_01()));
    } else {
        list[idx++] = new sphere(center, r, new dielectric(vec3(1.0f, 1.0f, 1.0f), 1.5f, 1.0f));
    }
}

// Generate an axis-aligned box under controlled variables matched to sphere generation.
// Half-extents lie in [0.3, 0.8] with sparse-region skip probability 0.6.
void gen_rand_cube(hitable** list, int& idx, float a, float b, float stretch, bool dense) {
    if (!dense && rand_01() < 0.6) return;
    float hx = 0.3f + 0.5f * rand_01();
    float hy = 0.3f + 0.5f * rand_01();
    float hz = hx;
    vec3 half_extent(hx, hy, hz);
    vec3 center(a + stretch*0.4f*rand_01(), hy, b + 0.4f*rand_01());
    if (is_geom_collide(list, idx, center, half_extent, true)) return;

    // Identical material probabilities to sphere generation (70% / 25% / 5%).
    float choose_mat = rand_01();
    if (choose_mat < 0.70f) {
        // Cool palette for boxes provides visual contrast without altering material behavior.
        list[idx++] = new cube(center, half_extent, new lambertian(vec3(0.2f+rand_01()*0.5f, 0.2f+rand_01()*0.5f, 0.4f+rand_01()*0.6f)));
    } else if (choose_mat < 0.95f) {
        list[idx++] = new cube(center, half_extent, new metal(vec3(0.4f+rand_01()*0.4f, 0.6f+rand_01()*0.4f, 0.6f+rand_01()*0.4f), 0.2f*rand_01()));
    } else {
        list[idx++] = new cube(center, half_extent, new dielectric(vec3(1.0f, 1.0f, 1.0f), 1.5f, 1.0f));
    }
}

int gen_dense_sparse_geo_1v1(hitable** list, int max_n) {
    srand(12345);
    int i = 0;

    // Large ground sphere (excluded from octree density statistics via its bounding-box volume).
    texture* checker = new checkerboard_texture(
        new const_texture(vec3(1.0f, 1.0f, 1.0f)),
        new const_texture(vec3(0.1f, 0.3f, 0.1f))
    );
    list[i++] = new sphere(vec3(0, -100, -1), 100.0f, new lambertian(checker));

    // Three-dimensional spiral parameters
    const int arm_count = 7;            // Number of spiral arms
    const float r_min = 3.0f;
    const float r_max = 38.0f;
    const float dr = 0.010f;            // Radial sampling step; smaller values produce denser scenes (0.010 is the default stress setting).
    const float spiral_speed = 0.55f;   // Angular twist rate along the radius
    const float pitch = 0.30f;          // Vertical rise per unit radius
    const float vertical_twist = 0.25f; // Per-revolution vertical twist
    const float y_wobble_amp = 0.8f;    // Amplitude of vertical oscillation
    const float y_wobble_freq = 4.0f;   // Frequency of vertical oscillation
    const float tilt = 0.15f;           // Global inclination of the spiral envelope

    // Dense multi-arm spiral structure
    for (int arm = 0; arm < arm_count; arm++) {
        float base_angle = arm * (2.0f * M_PI / arm_count);

        for (float r = r_min; r < r_max; r += dr) {

            float theta = base_angle + r * spiral_speed;

            float x = r * cos(theta);
            float z = r * sin(theta);

            float y = 
                pitch * r
                + vertical_twist * theta
                + y_wobble_amp * sin(r * y_wobble_freq + arm)
                + tilt * r;

            gen_rand_sphere(list, i, x, z, 1.4f, true);
            gen_rand_cube(list, i, x, z, 1.4f, true);
        }
    }

    // Dense central core region
    for (float a = -4.0f; a < 4.0f; a += 0.045f) {
        for (float b = -4.0f; b < 4.0f; b += 0.045f) {

            float y = 
                0.8f * sin(a * 3.0f) + 
                0.8f * sin(b * 2.5f);

            gen_rand_sphere(list, i, a, b, 1.8f, true);
            gen_rand_cube(list, i, a, b, 1.8f, true);
        }
    }

    // Sparse outer shell to induce heterogeneous BVH branching
    for (float a = -45.0f; a < 45.0f; a += 3.0f) {
        for (float b = -45.0f; b < 45.0f; b += 3.0f) {
            float dist = sqrt(a*a + b*b);
            if (dist < r_min || dist > r_max + 6) {
                gen_rand_sphere(list, i, a, b, 1.0f, false);
                gen_rand_cube(list, i, a, b, 1.0f, false);
            }
        }
    }

    return i;
}



// Brute-force baseline: unaccelerated linear list of primitives.
hitable* basic_1v1_geo_scene() {
    hitable** list = new hitable *[50001];
    int geom_num = gen_dense_sparse_geo_1v1(list, 50000);
    cout<<"总数："<<geom_num;
    return new hitablelist(list, geom_num);
}

// Baseline: single-level variance-guided BVH.
hitable* dense_1v1_geo_bvh_single() {
    hitable** list = new hitable *[50001];
    int geom_num = gen_dense_sparse_geo_1v1(list, 50000);
    cout<<"总数："<<geom_num;
    return new bvh_node(list, geom_num, 0.0f, 1.0f);
}

// Baseline: two-level BVH with random top-level axis selection.
hitable* dense_sparse_spheres_basic_two_level_bvh() {
    hitable** list = new hitable *[50001];
    int geom_num = gen_dense_sparse_geo_1v1(list, 50000);
    cout<<"总数："<<geom_num;
    return new two_level_bvh_node(list, geom_num, 0.0f, 1.0f);
}

// Proposed method: SDF-guided two-level BVH with curvature-aware stepping.
hitable* dense_sparse_spheres_sdf_two_level_bvh() {
    hitable** list = new hitable *[50001];
    int geom_num = gen_dense_sparse_geo_1v1(list, 50000);
    cout<<"总数："<<geom_num;
    return new two_level_bvh_node_sdf(list, geom_num, 0.0f, 1.0f);
}

// Baseline: octree-guided sparse/dense two-level BVH.
#include "bvh/two_level_bvh_node_octree.h"
hitable* dense_sparse_spheres_octree_two_level_bvh() {
    hitable** list = new hitable *[50001];
    int geom_num = gen_dense_sparse_geo_1v1(list, 50000);
    cout<<"总数："<<geom_num;
    return new octree_guided_two_level_bvh_node(list, geom_num, 0.0f, 1.0f);
}
// Ablation: SDF-guided axis selection without SDF sphere tracing.
#include "bvh/two_level_bvh_node_sdf_nostep.h"
hitable* dense_sparse_spheres_sdf_two_level_bvh_nostep() {
    hitable** list = new hitable *[50001];
    int geom_num = gen_dense_sparse_geo_1v1(list, 50000);
    cout<<"总数："<<geom_num;
    return new two_level_bvh_node_sdf_nostep(list, geom_num, 0.0f, 1.0f);
}

// Baseline: surface area heuristic (SAH) BVH.
#include "bvh/sah_bvh.h"
hitable* basic_sah_bvh() {
    hitable** list = new hitable *[50001];
    int geom_num = gen_dense_sparse_geo_1v1(list, 50000);
    return new sah_bvh(list, geom_num, 0.0f, 1.0f);
}
#endif // SPHERE_SCENES_H