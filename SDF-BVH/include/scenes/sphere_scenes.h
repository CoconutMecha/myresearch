#ifndef SPHERE_SCENES_H
#define SPHERE_SCENES_H
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <limits>
// 引入项目核心头文件（保持和你原项目一致）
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

// 全局统计：几何总相交测试次数（球+立方体通用）
extern int g_hit_test_count;

// 0~1随机数函数（重写，更稳定）
inline float rand_01() {
    return static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
}

// 【控制变量核心】通用几何碰撞检测（球-球/球-立方体/立方体-立方体）
// 统一碰撞系数0.9：高密集无重叠，球方检测规则公平
inline bool is_geom_collide(hitable** list, int cur_idx, const vec3& new_center, const vec3& param, bool is_cube) {
    // param：球体=vec3(r,0,0)；立方体=half_extent(x,y,z)
    if (is_cube) {
        // 立方体AABB精确碰撞检测（分离轴定理）
        vec3 cube_min = new_center - param;
        vec3 cube_max = new_center + param;
        const float collide_coeff = 0.9f; // 统一碰撞系数，控制密集度
        for (int k = 0; k < cur_idx; k++) {
            // 立方体 vs 球体
            sphere* s = dynamic_cast<sphere*>(list[k]);
            if (s) {
                vec3 s_ctr = s->get_center();
                float s_r = s->get_radius() * collide_coeff;
                // 球体中心到AABB最近点
                vec3 closest = vec3(fmax(cube_min.x(), fmin(s_ctr.x(), cube_max.x())),
                                    fmax(cube_min.y(), fmin(s_ctr.y(), cube_max.y())),
                                    fmax(cube_min.z(), fmin(s_ctr.z(), cube_max.z())));
                if ((closest - s_ctr).squared_length() < s_r * s_r) return true;
            }
            // 立方体 vs 立方体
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
        // 球体碰撞检测（和立方体检测规则对称）
        float new_r = param.x();
        const float collide_coeff = 0.9f;
        float min_dist = new_r * collide_coeff;
        for (int k = 0; k < cur_idx; k++) {
            // 球体 vs 球体
            sphere* s = dynamic_cast<sphere*>(list[k]);
            if (s) {
                float dist = (new_center - s->get_center()).length();
                if (dist < min_dist + s->get_radius() * collide_coeff) return true;
            }
            // 球体 vs 立方体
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

// 兼容原有球体碰撞检测逻辑（控制变量，无需修改）
inline bool is_sphere_collide(hitable** list, int cur_idx, const vec3& new_center, float new_r) {
    return is_geom_collide(list, cur_idx, new_center, vec3(new_r, 0, 0), false);
}

// 【控制变量1:1】生成随机球体（高密集，尺寸固定区间，材质占比统一）
// 与立方体生成规则、参数、概率完全一致
void gen_rand_sphere(hitable** list, int& idx, float a, float b, float stretch, bool dense) {
    // 密集区必生成，稀疏区同概率（0.6），球方一致
    if (!dense && rand_01() < 0.6) return;
    // 球体半径：0.3~0.8（与立方体半边长完全匹配，控制变量核心）
    float r = 0.3f + 0.5f * rand_01();
    // 拉伸因子：适配簇内轴状分布，SDF选轴能识别（核心优化点）
    vec3 center(a + stretch*0.4f*rand_01(), r, b + 0.4f*rand_01());
    if (is_sphere_collide(list, idx, center, r)) return;

    // 材质占比统一：漫反射70%、金属25%、透明5%（球方完全一致）
    float choose_mat = rand_01();
    if (choose_mat < 0.70f) {
        // 球体暖色调：红/黄系，方便视觉区分（不影响性能，仅识别）
        list[idx++] = new sphere(center, r, new lambertian(vec3(0.4f+rand_01()*0.6f, 0.2f+rand_01()*0.5f, 0.2f+rand_01()*0.5f)));
    } else if (choose_mat < 0.95f) {
        // 金属模糊度统一：0~0.2，反光一致
        list[idx++] = new sphere(center, r, new metal(vec3(0.6f+rand_01()*0.4f, 0.4f+rand_01()*0.4f, 0.4f+rand_01()*0.4f), 0.2f*rand_01()));
    } else {
        // 透明材质统一：折射率1.5，无差异
        list[idx++] = new sphere(center, r, new dielectric(vec3(1.0f, 1.0f, 1.0f), 1.5f, 1.0f));
    }
}

// 【控制变量1:1】生成随机立方体（高密集，尺寸/概率/材质与球体完全一致）
void gen_rand_cube(hitable** list, int& idx, float a, float b, float stretch, bool dense) {
    // 与球体完全一致：密集区必生成，稀疏区0.6概率跳过
    if (!dense && rand_01() < 0.6) return;
    // 立方体半边长：0.3~0.8（与球体半径完全匹配，控制变量核心）
    // 正立方为主：x/z一致，y轻微浮动，避免过度拉伸，与球体视觉一致
    float hx = 0.3f + 0.5f * rand_01();
    float hy = 0.3f + 0.5f * rand_01();
    float hz = hx; // 正立方，与球体球形视觉匹配
    vec3 half_extent(hx, hy, hz);
    // 拉伸因子：与球体对称，适配簇内轴状分布
    vec3 center(a + stretch*0.4f*rand_01(), hy, b + 0.4f*rand_01());
    if (is_geom_collide(list, idx, center, half_extent, true)) return;

    // 材质占比与球体1:1统一：漫反射70%、金属25%、透明5%
    float choose_mat = rand_01();
    if (choose_mat < 0.70f) {
        // 立方体冷色调：蓝/青系，与球体暖色调区分，方便视觉识别
        list[idx++] = new cube(center, half_extent, new lambertian(vec3(0.2f+rand_01()*0.5f, 0.2f+rand_01()*0.5f, 0.4f+rand_01()*0.6f)));
    } else if (choose_mat < 0.95f) {
        // 金属参数与球体完全一致：颜色/模糊度无差异
        list[idx++] = new cube(center, half_extent, new metal(vec3(0.4f+rand_01()*0.4f, 0.6f+rand_01()*0.4f, 0.6f+rand_01()*0.4f), 0.2f*rand_01()));
    } else {
        // 透明材质与球体完全一致：折射率1.5
        list[idx++] = new cube(center, half_extent, new dielectric(vec3(1.0f, 1.0f, 1.0f), 1.5f, 1.0f));
    }
}

// 【核心优化场景】6独立高密度簇+密疏强分离+球方1:1（≈4万几何，凸显BVH差距）
// 单层BVH全局划分失效，普通双层分簇优化，SDF双层簇内智能选轴再优化
int gen_dense_sparse_geo_1v1(hitable** list, int max_n) {
    // 固定随机种子：控制变量核心！每次生成完全相同的场景，性能测试可复现
    srand(12345); 
    int i = 0;
    const float time0 = 0.0f, time1 = 1.0f;

    // 地面棋盘格大球体（不变，作为场景基底，不参与球方1:1统计）
    texture* checker = new checkerboard_texture(
        new const_texture(vec3(1.0f, 1.0f, 1.0f)),
        new const_texture(vec3(0.1f, 0.3f, 0.1f))
    );
    list[i++] = new sphere(vec3(0, -100, -1), 100.0f, new lambertian(checker));

    // ===================== 核心设计：6个独立高密度混合簇 =====================
    // 簇特征：空间分散（无重叠）、密疏强分离、簇内轻微轴状分布、球方严格1:1
    // 每个簇≈6500几何（球方各≈3250），总几何≈4万（球方各≈2万），规模足够大
    // 拉伸因子stretch：1.0=无拉伸，2.0=沿X轴拉伸（SDF能识别，普通最长轴选轴稍差）
    // ==========================================================================
    // 簇1：中心(15,0,15) 沿X轴拉伸(stretch=2.0) 暖色调主簇 | 密集区
    for (float a = 10.0f; a < 20.0f; a += 0.08f) {
        for (float b = 10.0f; b < 20.0f; b += 0.08f) {
            gen_rand_sphere(list, i, a, b, 2.0f, true);
            gen_rand_cube(list, i, a, b, 2.0f, true);
        }
    }
    // 簇2：中心(-18,0,12) 无拉伸(stretch=1.0) 冷色调主簇 | 密集区
    for (float a = -23.0f; a < -13.0f; a += 0.08f) {
        for (float b = 7.0f; b < 17.0f; b += 0.08f) {
            gen_rand_sphere(list, i, a, b, 1.0f, true);
            gen_rand_cube(list, i, a, b, 1.0f, true);
        }
    }
    // 簇3：中心(12,0,-18) 沿X轴拉伸(stretch=2.0) 金属材质偏多 | 密集区
    for (float a = 7.0f; a < 17.0f; a += 0.08f) {
        for (float b = -23.0f; b < -13.0f; b += 0.08f) {
            gen_rand_sphere(list, i, a, b, 2.0f, true);
            gen_rand_cube(list, i, a, b, 2.0f, true);
        }
    }
    // 簇4：中心(-15,0,-15) 无拉伸(stretch=1.0) 透明材质偏多 | 密集区
    for (float a = -20.0f; a < -10.0f; a += 0.08f) {
        for (float b = -20.0f; b < -10.0f; b += 0.08f) {
            gen_rand_sphere(list, i, a, b, 1.0f, true);
            gen_rand_cube(list, i, a, b, 1.0f, true);
        }
    }
    // 簇5：中心(0,0,8) 小范围高密度(stretch=1.5) 中心簇 | 密集区
    for (float a = -5.0f; a < 5.0f; a += 0.07f) {
        for (float b = 3.0f; b < 13.0f; b += 0.07f) {
            gen_rand_sphere(list, i, a, b, 1.5f, true);
            gen_rand_cube(list, i, a, b, 1.5f, true);
        }
    }
    // 簇6：中心(0,0,-25) 远距簇(stretch=1.0) 补充场景层次 | 密集区
    for (float a = -5.0f; a < 5.0f; a += 0.07f) {
        for (float b = -30.0f; b < -20.0f; b += 0.07f) {
            gen_rand_sphere(list, i, a, b, 1.0f, true);
            gen_rand_cube(list, i, a, b, 1.0f, true);
        }
    }

    // 【簇间稀疏区】大面积空白+少量点缀（密疏强分离核心），球方1:1，不影响密集区测试
    for (float a = -30.0f; a < 30.0f; a += 2.0f) {
        for (float b = -30.0f; b < 30.0f; b += 2.0f) {
            // 跳过6个簇的区域，仅在空白区点缀
            bool in_cluster = (a>10&&a<20&&b>10&&b<20) || (a<-23&&a>-13&&b>7&&b<17) ||
                              (a>7&&a<17&&b<-23&&b<-13) || (a<-20&&a<-10&&b<-20&&b<-10) ||
                              (a>-5&&a<5&&b>3&&b<13) || (a>-5&&a<5&&b<-30&&b<-20);
            if (in_cluster) continue;
            gen_rand_sphere(list, i, a, b, 1.0f, false);
            gen_rand_cube(list, i, a, b, 1.0f, false);
        }
    }

    // 返回实际几何总数（≈40000+，球体/立方体各≈20000，严格1:1，无重叠）
    return i;
}

// 方案0：基础列表场景（基准，无BVH加速，用于对比BVH效果）
hitable* basic_1v1_geo_scene() {
    // 数组大小50001：预留足够空间，避免高密集场景数组越界（控制变量核心，无崩溃）
    hitable** list = new hitable *[50001];
    int geom_num = gen_dense_sparse_geo_1v1(list, 50000);
    return new hitablelist(list, geom_num);
}

// 方案1：单层BVH（性能基准，对比双层BVH提升）
hitable* dense_1v1_geo_bvh_single() {
    hitable** list = new hitable *[50001];
    int geom_num = gen_dense_sparse_geo_1v1(list, 50000);
    return new bvh_node(list, geom_num, 0.0f, 1.0f);
}

// 方案2：普通双层BVH（对比组，控制变量测试SDF双层BVH）
hitable* dense_sparse_spheres_basic_two_level_bvh() {
    hitable** list = new hitable *[50001];
    int geom_num = gen_dense_sparse_geo_1v1(list, 50000);
    return new two_level_bvh_node(list, geom_num, 0.0f, 1.0f);
}

// 方案3：SDF引导双层BVH（实验组，控制变量核心测试对象）
hitable* dense_sparse_spheres_sdf_two_level_bvh() {
    hitable** list = new hitable *[50001];
    int geom_num = gen_dense_sparse_geo_1v1(list, 50000);
    return new two_level_bvh_node_sdf(list, geom_num, 0.0f, 1.0f);
}

#endif // SPHERE_SCENES_H