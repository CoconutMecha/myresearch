// ============================================================
// main_const_time.cpp
// 固定时间随机像素渲染版本
// ============================================================

#include <cmath>
#include <fstream>
#include <chrono>
#include <iostream>
#include <cstdlib>

#include "ray.h"
#include "hitable.h"
#include "camera.h"

// 场景
#include "scenes/obj_scenes.h"
#include "scenes/sphere_scenes.h"

long long int g_hit_test_count = 0;

// 使用对比：0=球簇场景，1=OBJ树场景
int select_scenes = 1;

hitable* world = nullptr;
obj_scene_assets obj_assets;

// 随机 [0,1]
inline float rand_01() {
    return float(rand()) / float(RAND_MAX);
}

// ----------------------------------
// 颜色计算（和你的渲染保持一致）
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
// MAIN (固定时间渲染)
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
    // 分辨率（你可根据需要调整）
    // --------------------------
    int nx = 1920;
    int ny = 1080;

    ppm_file << "P3\n" << nx << " " << ny << "\n255\n";

    // --------------------------
    // 初始化场景
    // --------------------------
    if (select_scenes == 1) {
        world = obj_scene_build(
            "models/tree/Untitled.obj",
            obj_assets,
            obj_accel_type::BVH_SINGLE
        );
        if (!world) {
            std::cerr << "OBJ 场景加载失败\n";
            return -2;
        }
    }
    else {
        world = dense_sparse_spheres_sdf_two_level_bvh();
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
    const double MAX_RENDER_TIME = 10.0; // 例如渲染 10 秒
    auto start_time = std::chrono::high_resolution_clock::now();


    // --------------------------
    // 累积颜色 buffer（浮点）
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

        // 像素索引（从左下到右上的顺序）
        int idx = j * nx + i;

        // 随机采样
        float u = (i + rand_01()) / float(nx);
        float v = (j + rand_01()) / float(ny);

        ray r = cam.get_ray(u, v);
        vec3 c = color(r, world, 0);

        framebuffer[idx] += c;
        sample_count[idx] += 1;
    }

    // --------------------------
    // 输出最终图像
    // --------------------------
    for (int j = ny - 1; j >= 0; j--) {
        for (int i = 0; i < nx; i++) {
            int idx = j * nx + i;

            vec3 col = framebuffer[idx];
            int count = sample_count[idx];

            if (count > 0)
                col /= float(count);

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

    std::cout << "固定时间渲染结束，已写出 output_const_time.ppm\n";
    return 0;
}