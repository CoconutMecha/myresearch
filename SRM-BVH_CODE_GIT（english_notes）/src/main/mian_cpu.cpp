// Performance-monitoring entry point for ray-tracing algorithm comparisons.

#include <iostream>
#include <chrono>
#include <fstream>
#include <cstdlib>
#include <cmath>
#include <iomanip>


// Windows
#ifdef _WIN32
    #define NOMINMAX
    #include <windows.h>
    #include <psapi.h>
    #pragma comment(lib, "psapi.lib")

    double get_cpu_time() {
        FILETIME a, b, kernel, user;
        if (GetProcessTimes(GetCurrentProcess(), &a, &b, &kernel, &user)) {
            ULARGE_INTEGER k, u;
            k.LowPart = kernel.dwLowDateTime; k.HighPart = kernel.dwHighDateTime;
            u.LowPart = user.dwLowDateTime;   u.HighPart = user.dwHighDateTime;
            return (k.QuadPart + u.QuadPart) * 1e-7; // 100ns -> seconds
        }
        return 0.0;
    }

    double get_peak_rss_mb() {
        PROCESS_MEMORY_COUNTERS pmc;
        if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
            return pmc.PeakWorkingSetSize / 1024.0 / 1024.0; // Byte -> MB
        }
        return 0.0;
    }

// Linux / macOS
#else
    #include <sys/resource.h>
    #include <sys/time.h>
    #include <unistd.h>

    double get_cpu_time() {
        struct rusage ru;
        getrusage(RUSAGE_SELF, &ru);
        return (ru.ru_utime.tv_sec + ru.ru_stime.tv_sec) +
               (ru.ru_utime.tv_usec + ru.ru_stime.tv_usec) * 1e-6;
    }

    double get_peak_rss_mb() {
        struct rusage ru;
        getrusage(RUSAGE_SELF, &ru);
        // Linux: ru_maxrss is in KB. macOS: ru_maxrss is in Bytes.
        #ifdef __APPLE__
            return ru.ru_maxrss / 1024.0 / 1024.0;
        #else
            return ru.ru_maxrss / 1024.0;
        #endif
    }
#endif

#include "ray.h"
#include "hitable.h"
#include "camera.h"
#include "scenes/obj_scenes.h"
#include "scenes/sphere_scenes.h"


// Global counter incremented in primitive intersection routines (e.g., sphere and box hits).
long long int g_hit_test_count = 0;

int select_scenes = 1; // Scene selector: 0 = geometry cluster scene, 1 = OBJ forest scene.

// Benchmark rendering configuration
const int nx = 800;
const int ny = 600;
const int ns = 1;      // Samples per pixel (1 for timing runs; increase for image-quality output)


hitable* world = nullptr;
obj_scene_assets obj_assets;

vec3 color(const ray &r, hitable *world, int depth) {
    hit_record temp_record;

    if (depth > 50) return vec3(0,0,0);

    if (world->hit(r, 0.001f, 1000.0f, temp_record)) {
        ray scattered;
        vec3 attenuation;
        if (temp_record.mat_ptr && temp_record.mat_ptr->scatter(r, temp_record, attenuation, scattered)) {
            return attenuation * color(scattered, world, depth + 1);
        } else {
            return vec3(0,0,0);
        }
    }

    vec3 unit_dir = unit_vector(r.direction());
    float t = 0.5f * (unit_dir[1] + 1.0f);
    return (1.0f - t) * vec3(1.0f, 1.0f, 1.0f) + t * vec3(0.5f, 0.7f, 1.0f);
}


int main() {
    srand(123456);

    std::ofstream ppm_file("output.ppm");
    ppm_file << "P3\n" << nx << " " << ny << "\n255\n";

    std::cout << "===== 渲染任务启动 =====" << std::endl;
    std::cout << "分辨率: " << nx << "x" << ny << " | 采样数(ns): " << ns << std::endl;

    // Phase A: construct the scene (excluded from ray-tracing timing).
    std::cout << "正在构建场景..." << std::endl;
    auto build_start = std::chrono::high_resolution_clock::now();

    if (select_scenes == 1) {
        world = obj_scene_build("models/tree/6treeobj/obj/500/Untitled.obj", obj_assets, obj_accel_type::TWO_LEVEL_SDF_BVH);
    } else {
        // world = basic_1v1_geo_scene();                              // Brute-force baseline
        // world = dense_1v1_geo_bvh_single();                        // Variance-guided single-level BVH
        // world = dense_sparse_spheres_basic_two_level_bvh();       // Random-axis two-level BVH
        world = dense_sparse_spheres_sdf_two_level_bvh();
        // world = dense_sparse_spheres_octree_two_level_bvh();      // Octree-guided baseline
        // world = dense_sparse_spheres_sdf_two_level_bvh_nostep();  // No-stepping SDF ablation
 
    }

    if (!world) {
        std::cerr << "Error: 场景构建失败！" << std::endl;
        return -1;
    }

    auto build_end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> build_time = build_end - build_start;
    std::cout << "场景构建完成. 耗时: " << build_time.count() << " s" << std::endl;



    vec3 look_from(28.0f, 5.0f, 28.0f);
    vec3 look_at(0.0f, 1.0f, 0.0f);
    float dist_to_focus = (look_from - look_at).length();
    float aperture = 0.1f;
    float vfov = 35.0f;
    float aspect = float(nx) / float(ny);

    
    camera cam(look_from, look_at, vec3(0,1,0), vfov, aspect, aperture, dist_to_focus);

    std::cout << "开始光线追踪计算..." << std::endl;

    // Reset the intersection counter immediately before timing.
    g_hit_test_count = 0; 
    
    auto wall_start = std::chrono::high_resolution_clock::now();
    double cpu_start = get_cpu_time();

    for (int j = ny - 1; j >= 0; j--) {
        if (j % 50 == 0) std::cerr << "\r扫描线剩余: " << j << " " << std::flush;
        
        for (int i = 0; i < nx; i++) {
            vec3 col(0, 0, 0);
            for (int s = 0; s < ns; s++) {
                float u = float(i + (rand() / (RAND_MAX + 1.0))) / float(nx);
                float v = float(j + (rand() / (RAND_MAX + 1.0))) / float(ny);
                ray r = cam.get_ray(u, v);
                col += color(r, world, 0);
            }
            col /= float(ns);
            col = vec3(sqrt(col[0]), sqrt(col[1]), sqrt(col[2])); // Gamma correction (gamma = 2.0).

            int ir = int(255.99 * col[0]);
            int ig = int(255.99 * col[1]);
            int ib = int(255.99 * col[2]);
            
            ir = (ir > 255) ? 255 : ir;
            ig = (ig > 255) ? 255 : ig;
            ib = (ib > 255) ? 255 : ib;

            ppm_file << ir << " " << ig << " " << ib << "\n";
        }
    }
    std::cerr << "\r渲染完成.             \n" << std::endl;

    auto wall_end = std::chrono::high_resolution_clock::now();
    double cpu_end = get_cpu_time();
    double peak_mem = get_peak_rss_mb();

    std::chrono::duration<double> wall_diff = wall_end - wall_start;
    double wall_seconds = wall_diff.count();
    double cpu_seconds = cpu_end - cpu_start;

    
    std::cout << "========================================" << std::endl;
    std::cout << "          性能测试报告 (Performance)    " << std::endl;
    std::cout << "========================================" << std::endl;
    
    std::cout << std::fixed << std::setprecision(4);
    std::cout << "[Time] 渲染 Wall Time  : " << wall_seconds << " s  <-- 画图用这个" << std::endl;
    std::cout << "[Time] 渲染 CPU Time   : " << cpu_seconds  << " s  (纯算法耗时)" << std::endl;
    
    std::cout << "[Algo] 射线求交次数    : " << g_hit_test_count << " 次" << std::endl;
    
    std::cout << "[Res]  内存峰值 (RSS)  : " << peak_mem << " MB" << std::endl;
    
    // Effective CPU utilization relative to wall time (approximately 100% for single-threaded execution).
    if (wall_seconds > 0) {
        double cpu_usage = (cpu_seconds / wall_seconds) * 100.0;
        std::cout << "[Info] CPU 利用率      : " << std::setprecision(2) << cpu_usage << " %" << std::endl;
    }
    std::cout << "========================================" << std::endl;

    ppm_file.close();
    return 0;
}