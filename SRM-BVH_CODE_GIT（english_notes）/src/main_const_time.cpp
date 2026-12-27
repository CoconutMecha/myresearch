// Fixed-time progressive renderer that traces random pixel batches with supersampling.

#include <cmath>
#include <fstream>
#include <chrono>
#include <iostream>
#include <cstdlib>
#include <vector>

#include "ray.h"
#include "hitable.h"
#include "camera.h"

#include "scenes/obj_scenes.h"
#include "scenes/sphere_scenes.h"

long long int g_hit_test_count = 0;

// Scene selector: 0 = geometry cluster scene, 1 = OBJ forest scene.
int select_scenes = 0;

hitable* world = nullptr;
obj_scene_assets obj_assets;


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

int main() {

    srand(123456);

    std::ofstream ppm_file("output_const_time.ppm");
    if (!ppm_file.is_open()) {
        std::cerr << "无法写入 output_const_time.ppm" << std::endl;
        return -1;
    }

    int nx = 1920;
    int ny = 1080;
    const int ns = 20; // Supersampling batch size per selected pixel visit.

    ppm_file << "P3\n" << nx << " " << ny << "\n255\n";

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
        world = dense_sparse_spheres_octree_two_level_bvh();
    }

    vec3 look_from(28.0f, 18.0f, 28.0f);
    vec3 look_at(0.0f, 8.0f, 0.0f);
    vec3 vup(0.0f, 1.0f, 0.0f);
    float vfov = 25.0f;
    float aspect_ratio = float(nx) / float(ny);
    float aperture = 0.1f;
    float dist_to_focus = (look_from - look_at).length();

    camera cam(look_from, look_at, vup, vfov, aspect_ratio, aperture, dist_to_focus);

    const double MAX_RENDER_TIME = 1800.0; 
    auto start_time = std::chrono::high_resolution_clock::now();

    std::vector<vec3> framebuffer(nx * ny, vec3(0,0,0));
    std::vector<int> sample_count(nx * ny, 0);

    // Progressive rendering loop: sample random pixels in batches of ns rays until the time budget expires.
    while (true) {

        auto now = std::chrono::high_resolution_clock::now();
        double elapsed = std::chrono::duration<double>(now - start_time).count();
        if (elapsed >= MAX_RENDER_TIME) break;

        int i = rand() % nx;
        int j = rand() % ny;
        int idx = j * nx + i;

        vec3 pixel_color_accum(0, 0, 0);
        for(int s = 0; s < ns; ++s) {
            float u = (i + rand_01()) / float(nx);
            float v = (j + rand_01()) / float(ny);

            ray r = cam.get_ray(u, v);
            pixel_color_accum += color(r, world, 0);
        }

        framebuffer[idx] += pixel_color_accum;
        sample_count[idx] += 1; // Number of completed ns-sample batches accumulated for this pixel.
    }

    for (int j = ny - 1; j >= 0; j--) {
        for (int i = 0; i < nx; i++) {
            int idx = j * nx + i;

            vec3 col = framebuffer[idx];
            int rounds = sample_count[idx];

            if (rounds > 0) {
                // Total ray samples per visited pixel equal visit count multiplied by ns.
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