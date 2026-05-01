// ============================================================
// main_const_time.cpp
// 固定时间随机像素渲染版本 (已添加 ns 抗锯齿)
// ============================================================

#include <cmath>
#include <fstream>
#include <chrono>
#include <iostream>
#include <cstdlib>
#include <vector>

#include "ray.h"
#include "hitable.h"
#include "camera.h"

// 场景
#include "scenes/obj_scenes.h"
#include "scenes/sphere_scenes.h"

long long int g_hit_test_count = 0;

// 使用对比：0=球簇场景，1=OBJ树场景
int select_scenes = 0;

hitable* world = nullptr;
obj_scene_assets obj_assets;

// 随机 [0,1]
// inline float rand_01() {
//     return float(rand()) / float(RAND_MAX);
// }

// ----------------------------------
// 颜色计算
// ----------------------------------
vec3 color(const ray &r, hitable *world, int depth) {
    hit_record temp_record;

    if (world->hit(r, 0.001f, 1000.0f, temp_record)) {
        ray scattered;
        vec3 attenuation;

        if (depth < 50 && 
            temp_record.mat_ptr &&
            temp_record.mat_ptr->scatter(r, temp_record, attenuation, scattered))
        {
            return attenuation * color(scattered, world, depth + 1);
        }
        else {
            return vec3(0,0,0);
        }
    }

    vec3 unit_dir = unit_vector(r.direction());
    float t = 0.5f * (unit_dir[1] + 1.0f);
    return (1.0f - t) * vec3(1,1,1) + t * vec3(0.5f, 0.7f, 1.0f);
}

// ============================================================
// MAIN
// ============================================================
int main() {

    srand(123456);

    // --------------------------
    // 输出文件
    // --------------------------
    std::ofstream ppm_file("output_const_time.ppm");
    if (!ppm_file.is_open()) {
        std::cerr << "无法写入 output_const_time.ppm" << std::endl;
        return -1;
    }

    // --------------------------
    // 分辨率与采样设置
    // --------------------------
    int nx = 1920;
    int ny = 1080;
    const int ns = 20; // 【新增】每像素采样数 (抗锯齿)

    ppm_file << "P3\n" << nx << " " << ny << "\n255\n";

    // --------------------------
    // 初始化场景
    // --------------------------
    if (select_scenes == 1) {
        world = obj_scene_build(
            "models/tree/6treeobj/obj/500/Untitled.obj",
            obj_assets,
            obj_accel_type::TWO_LEVEL_SDF_BVH
        );
        if (!world) {
            std::cerr << "OBJ 场景加载失败\n";
            return -2;
        }
    }
    else {
        //world = dense_1v1_geo_bvh_single();
        //world = dense_sparse_spheres_sdf_two_level_bvh();
        world = dense_sparse_spheres_octree_two_level_bvh();
    }

    // --------------------------
    // 相机
    // --------------------------
    vec3 look_from(28.0f, 18.0f, 28.0f);
    vec3 look_at(0.0f, 8.0f, 0.0f);
    vec3 vup(0.0f, 1.0f, 0.0f);
    float vfov = 25.0f;
    float aspect_ratio = float(nx) / float(ny);
    float aperture = 0.1f;
    float dist_to_focus = (look_from - look_at).length();

    camera cam(look_from, look_at, vup, vfov, aspect_ratio, aperture, dist_to_focus);

    // --------------------------
    // 固定渲染时间（秒）
    // --------------------------
    const double MAX_RENDER_TIME = 1800.0; 
    auto start_time = std::chrono::high_resolution_clock::now();

    // --------------------------
    // 累积颜色 buffer
    // --------------------------
    std::vector<vec3> framebuffer(nx * ny, vec3(0,0,0));
    std::vector<int> sample_count(nx * ny, 0);

    // --------------------------
    // 随机像素渲染循环
    // --------------------------
    while (true) {

        // 时间检查
        auto now = std::chrono::high_resolution_clock::now();
        double elapsed = std::chrono::duration<double>(now - start_time).count();
        if (elapsed >= MAX_RENDER_TIME) break;

        // 随机像素
        int i = rand() % nx;
        int j = rand() % ny;
        int idx = j * nx + i;

        // 【修改】这里加入 ns 循环，每次选中像素后发射 ns 条光线
        vec3 pixel_color_accum(0, 0, 0);
        for(int s = 0; s < ns; ++s) {
            float u = (i + rand_01()) / float(nx);
            float v = (j + rand_01()) / float(ny);

            ray r = cam.get_ray(u, v);
            pixel_color_accum += color(r, world, 0);
        }

        // 将这一轮 ns 次的采样结果累加到帧缓存
        framebuffer[idx] += pixel_color_accum;
        sample_count[idx] += 1; // 这里的 count 代表“该像素被完整渲染了几轮”
    }

    // --------------------------
    // 输出最终图像
    // --------------------------
    for (int j = ny - 1; j >= 0; j--) {
        for (int i = 0; i < nx; i++) {
            int idx = j * nx + i;

            vec3 col = framebuffer[idx];
            int rounds = sample_count[idx];

            if (rounds > 0) {
                // 总采样次数 = 轮数 * 每轮采样数 (ns)
                float total_samples = float(rounds * ns);
                col /= total_samples;
            }

            col = vec3(std::sqrt(col[0]), std::sqrt(col[1]), std::sqrt(col[2]));

            int ir = int(255.99f * col[0]);
            int ig = int(255.99f * col[1]);
            int ib = int(255.99f * col[2]);

            ir = std::min(255, std::max(0, ir));
            ig = std::min(255, std::max(0, ig));
            ib = std::min(255, std::max(0, ib));

            ppm_file << ir << " " << ig << " " << ib << "\n";
        }
    }

    // --------------------------
    // 统计并输出渲染比例
    // --------------------------
    int total_pixels = nx * ny;
    int rendered_pixels = 0;
    
    for (int count : sample_count) {
        if (count > 0) {
            rendered_pixels++;
        }
    }

    double percentage = (static_cast<double>(rendered_pixels) / static_cast<double>(total_pixels)) * 100.0;

    std::cout << "\n==============================\n";
    std::cout << "渲染完成统计:\n";
    std::cout << "全部像素: " << total_pixels << "\n";
    std::cout << "渲染像素: " << rendered_pixels << "\n";
    std::cout << "覆盖比例: " << percentage << "%\n";
    std::cout << "每像素采样(ns): " << ns << "\n";
    std::cout << "==============================\n";
    std::cout << "固定时间渲染结束，已写出 output_const_time.ppm\n";

    return 0;
}