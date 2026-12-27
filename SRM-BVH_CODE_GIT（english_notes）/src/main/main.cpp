#include <cmath>
#include <fstream>
#include <chrono>
#include <iostream>
#include <cstdlib>

#include "ray.h"
#include "hitable.h"
#include "camera.h"


#include "scenes/obj_scenes.h"
#include "scenes/sphere_scenes.h"

// Global primitive intersection-test counter.
long long int g_hit_test_count = 0;

// Scene selector: 0 = synthetic geometry cluster scene, 1 = OBJ forest scene.
int select_scenes = 0;

 hitable* world = nullptr;
 // `obj_assets` owns OBJ resources and must remain alive throughout rendering.
 obj_scene_assets obj_assets;

// Recursive path-tracing radiance estimate with a maximum bounce depth of 50.
vec3 color(const ray &r, hitable *world, int depth) {
    hit_record temp_record;

    if (world->hit(r, 0.001f, 1000.0f, temp_record)) {
        ray scattered;
        vec3 attenuation;

        if (depth < 50 && temp_record.mat_ptr && temp_record.mat_ptr->scatter(r, temp_record, attenuation, scattered)) {
            return attenuation * color(scattered, world, depth + 1);
        } else {
            return vec3(0.0f, 0.0f, 0.0f);
        }
    }

    vec3 unit_dir = unit_vector(r.direction());
    float t = 0.5f * (unit_dir[1] + 1.0f);
    return (1.0f - t) * vec3(1.0f, 1.0f, 1.0f) + t * vec3(0.5f, 0.7f, 1.0f);
}

int main() {
    // Fixed random seed for reproducible scene generation and sampling.
    srand(123456);

    std::ofstream ppm_file("output.ppm");
    if (!ppm_file.is_open()) {
        std::cerr << "错误：无法打开output.ppm文件！" << std::endl;
        return -1;
    }

    // Image resolution and supersampling rate.
    int nx = 1920;
    int ny = 1080;
    int ns = 10;

    ppm_file << "P3\n" << nx << " " << ny << "\n255\n";


    if(select_scenes==1)
    {
        // Branch A: load OBJ tree scene.
        world = obj_scene_build(
            "models/tree/Untitled.obj",
            obj_assets,
            obj_accel_type::BVH_SINGLE
        );

        if (!world) 
        {
            std::cerr << "OBJ 场景加载失败，world为空！" << std::endl;
            return -2;
        }
    
    }
    if(select_scenes==0)
    {
        // Branch B: synthetic geometry-cluster scene; select an acceleration method below.
        // world = basic_1v1_geo_scene();                                 // Brute-force baseline
        // world = dense_1v1_geo_bvh_single();                       // Single-level variance-guided BVH
        // world = dense_sparse_spheres_basic_two_level_bvh();       // Random-axis two-level BVH
        world = dense_sparse_spheres_sdf_two_level_bvh();
        // world = dense_sparse_spheres_octree_two_level_bvh();      // Octree-guided baseline
        // world = dense_sparse_spheres_sdf_two_level_bvh_nostep();  // No-stepping SDF ablation
        // world = basic_sah_bvh();                                  // SAH BVH baseline

    }

    

    vec3 look_from(28.0f, 18.0f, 28.0f);
    vec3 look_at(0.0f, 8.0f, 0.0f);
    vec3 vup(0.0f, 1.0f, 0.0f);
    float dist_to_focus = (look_from - look_at).length();
    float aperture = 0.1f;
    float vfov = 25.0f;
    float aspect_ratio = float(nx) / float(ny);

    camera cam(look_from, look_at, vup, vfov, aspect_ratio, aperture, dist_to_focus);


    // Measure wall-clock rendering time.
    auto start_time = std::chrono::high_resolution_clock::now();

    for (int j = ny - 1; j >= 0; j--) {
        for (int i = 0; i < nx; i++) {
            vec3 col(0.0f, 0.0f, 0.0f);

            for (int s = 0; s < ns; s++) {
                float u = static_cast<float>(i + rand_01()) / static_cast<float>(nx);
                float v = static_cast<float>(j + rand_01()) / static_cast<float>(ny);
                ray r = cam.get_ray(u, v);
                col += color(r, world, 0);
            }

            col /= static_cast<float>(ns); // Average supersamples per pixel.
            col = vec3(std::sqrt(col[0]), std::sqrt(col[1]), std::sqrt(col[2])); // Gamma correction (gamma = 2.0).

            int ir = static_cast<int>(255.99f * col[0]);
            int ig = static_cast<int>(255.99f * col[1]);
            int ib = static_cast<int>(255.99f * col[2]);

            ir = ir < 0 ? 0 : (ir > 255 ? 255 : ir);
            ig = ig < 0 ? 0 : (ig > 255 ? 255 : ig);
            ib = ib < 0 ? 0 : (ib > 255 ? 255 : ib);

            ppm_file << ir << " " << ig << " " << ib << "\n";
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> render_duration = end_time - start_time;

    std::cout << "渲染完成！总耗时：" << render_duration.count() << " 秒" << std::endl;
    std::cout << "相交测试计数（全局计数器g_hit_test_count）： " << g_hit_test_count << std::endl;

    ppm_file.close();
    return 0;
}

