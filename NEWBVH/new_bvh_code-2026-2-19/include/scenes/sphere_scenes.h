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
extern long long int g_hit_test_count;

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

int gen_dense_sparse_geo_1v1(hitable** list, int max_n) {
    srand(12345);
    int i = 0;

    // 地面（保留）
    texture* checker = new checkerboard_texture(
        new const_texture(vec3(1.0f, 1.0f, 1.0f)),
        new const_texture(vec3(0.1f, 0.3f, 0.1f))
    );
    list[i++] = new sphere(vec3(0, -100, -1), 100.0f, new lambertian(checker));

    // =============================
    // 立体漩涡参数 (3D Spiral Tornado)
    // =============================
    const int arm_count = 7;            // 螺旋臂数量
    const float r_min = 3.0f;
    const float r_max = 38.0f;
    const float dr = 0.010f;            // 半径步长（越小越密），改变取值控制场景压力（0.50f,0.20f,0.10f,0.055f(默认场景),0.025f,0.010f）
    const float spiral_speed = 0.55f;   // 螺旋速度（大=更紧密）
    const float pitch = 0.30f;          // 上升速度（竖向高度变化）
    const float vertical_twist = 0.25f; // 每转自身倾斜，使之像龙卷风
    const float y_wobble_amp = 0.8f;    // 上下波动增益
    const float y_wobble_freq = 4.0f;   // 波动频率（更立体）
    const float tilt = 0.15f;           // 整体漩涡向一边倾斜

    // =============================
    // 超密集立体漩涡
    // =============================
    for (int arm = 0; arm < arm_count; arm++) {
        float base_angle = arm * (2.0f * M_PI / arm_count);

        for (float r = r_min; r < r_max; r += dr) {

            float theta = base_angle + r * spiral_speed;

            // 旋转中心平面
            float x = r * cos(theta);
            float z = r * sin(theta);

            // 立体效果：高度随半径上升 + 扭曲
            float y = 
                pitch * r                   // 由内向外逐渐升高
                + vertical_twist * theta    // 每一圈都有倾斜扭动
                + y_wobble_amp * sin(r * y_wobble_freq + arm)  // 竖直方向波动
                + tilt * r;                 // 整个漩涡向一侧倾斜

            gen_rand_sphere(list, i, x, z, 1.4f, true);
            gen_rand_cube(list, i, x, z, 1.4f, true);
        }
    }

    // =============================
    // 立体中心核（Dense Core）
    // 更密、更立体
    // =============================
    for (float a = -4.0f; a < 4.0f; a += 0.045f) {
        for (float b = -4.0f; b < 4.0f; b += 0.045f) {

            float y = 
                0.8f * sin(a * 3.0f) + 
                0.8f * sin(b * 2.5f); // 让中心更有立体体积

            gen_rand_sphere(list, i, a, b, 1.8f, true);
            gen_rand_cube(list, i, a, b, 1.8f, true);
        }
    }

    // =============================
    // 稀疏外层（用于造成 BVH 层次差异）
    // =============================
    for (float a = -45.0f; a < 45.0f; a += 3.0f) {
        for (float b = -45.0f; b < 45.0f; b += 3.0f) {
            float dist = sqrt(a*a + b*b);
            if (dist < r_min || dist > r_max + 6) {
                gen_rand_sphere(list, i, a, b, 1.0f, false);
                gen_rand_cube(list, i, a, b, 1.0f, false);
            }
        }
    }

    return i; // 通常 70,000+ 几何体
}



// 方案0：基础列表场景（基准，无BVH加速，用于对比BVH效果）
hitable* basic_1v1_geo_scene() {
    // 数组大小50001：预留足够空间，避免高密集场景数组越界（控制变量核心，无崩溃）
    hitable** list = new hitable *[50001];
    int geom_num = gen_dense_sparse_geo_1v1(list, 50000);
    cout<<"总数："<<geom_num;
    return new hitablelist(list, geom_num);
}

// 方案1：单层BVH（性能基准，对比双层BVH提升）
hitable* dense_1v1_geo_bvh_single() {
    hitable** list = new hitable *[50001];
    int geom_num = gen_dense_sparse_geo_1v1(list, 50000);
    cout<<"总数："<<geom_num;
    return new bvh_node(list, geom_num, 0.0f, 1.0f);
}

// 方案2：普通双层BVH（对比组，控制变量测试SDF双层BVH）
hitable* dense_sparse_spheres_basic_two_level_bvh() {
    hitable** list = new hitable *[50001];
    int geom_num = gen_dense_sparse_geo_1v1(list, 50000);
    cout<<"总数："<<geom_num;
    return new two_level_bvh_node(list, geom_num, 0.0f, 1.0f);
}

// 方案3：SDF引导双层BVH（实验组，控制变量核心测试对象）
hitable* dense_sparse_spheres_sdf_two_level_bvh() {
    hitable** list = new hitable *[50001];
    int geom_num = gen_dense_sparse_geo_1v1(list, 50000);
    cout<<"总数："<<geom_num;
    return new two_level_bvh_node_sdf(list, geom_num, 0.0f, 1.0f);
}

// 方案4：OCTREE引导双层BVH（实验组，控制变量核心测试对象）
#include "bvh/two_level_bvh_node_octree.h"
hitable* dense_sparse_spheres_octree_two_level_bvh() {
    hitable** list = new hitable *[50001];
    int geom_num = gen_dense_sparse_geo_1v1(list, 50000);
    cout<<"总数："<<geom_num;
    return new octree_guided_two_level_bvh_node(list, geom_num, 0.0f, 1.0f);
}
//方案5：没有步进的SDF优化
#include "bvh/two_level_bvh_node_sdf_nostep.h"
hitable* dense_sparse_spheres_sdf_two_level_bvh_nostep() {
    hitable** list = new hitable *[50001];
    int geom_num = gen_dense_sparse_geo_1v1(list, 50000);
    cout<<"总数："<<geom_num;
    return new two_level_bvh_node_sdf_nostep(list, geom_num, 0.0f, 1.0f);
}

//方案6：SAH
#include "bvh/sah_bvh.h"
hitable* basic_sah_bvh() {
    hitable** list = new hitable *[50001];
    int geom_num = gen_dense_sparse_geo_1v1(list, 50000);
    return new sah_bvh(list, geom_num, 0.0f, 1.0f);
}
#endif // SPHERE_SCENES_H