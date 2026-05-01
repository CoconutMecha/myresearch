#include <cmath>
#include <fstream>
#include <chrono>
#include <iostream>
#include <cstdlib>

#include "ray.h"
#include "hitable.h"
#include "camera.h"


// 新增：OBJ场景入口
#include "scenes/obj_scenes.h"
#include "scenes/sphere_scenes.h"

// 全局变量：相交测试次数（用 extern 对应）
long long int g_hit_test_count = 0;

//切换方案隐式场景（几何簇）=0/显示场景（树林）=1
int select_scenes = 0;

//世界初始化为基础场景
 hitable* world = nullptr;
 //初始化obj_asset， assets 必须在整个渲染期间活着，不能是临时变量
 obj_scene_assets obj_assets;
// 0~1随机数,sphere_scene已经定义，此处注释
// inline float rand_01() {
//     return static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
// }

// 颜色计算（保持你的递归散射逻辑）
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
    // 固定随机数种子（控制变量）
    srand(123456);

    // 打开PPM
    std::ofstream ppm_file("output.ppm");
    if (!ppm_file.is_open()) {
        std::cerr << "错误：无法打开output.ppm文件！" << std::endl;
        return -1;
    }

    // 渲染参数
    int nx = 1920;
    int ny = 1080;
    int ns = 10;

    ppm_file << "P3\n" << nx << " " << ny << "\n255\n";

    // =========================
    // 场景切换：OBJ / 球体簇
    //这部分算法切换在obj_scene_loader进行更好？
    // =========================

    if(select_scenes==1)
    {
        // --- 方案A：OBJ场景 ---
        world = obj_scene_build(
            "models/tree/Untitled.obj",
            obj_assets,
            obj_accel_type::BVH_SINGLE
        );
        //cout<<"start:-----";

        if (!world) 
        {
            std::cerr << "OBJ 场景加载失败，world为空！" << std::endl;
            return -2;
        }
    
    }
    if(select_scenes==0)
    {
        // --- 方案B：几何簇场景,取消对应算法的注释即可, ---
        //world =  basic_1v1_geo_scene()
        // world = dense_1v1_geo_bvh_single();//单层bvh，梯度方差选轴
        //world = dense_sparse_spheres_basic_two_level_bvh();//普通双层bvh，随机选轴均分
        world = dense_sparse_spheres_sdf_two_level_bvh();//本文的算法，sdf选轴，步进优化
        // world = dense_sparse_spheres_octree_two_level_bvh();//同类算法，八叉树选轴
        // world = dense_sparse_spheres_sdf_two_level_bvh_nostep();//消融实验无步进的sdf选轴双层bvh
        //world = basic_sah_bvh();
        //同类算法SAH选轴

    }

    
    // =========================
    // 相机（参数1）
    // =========================
    // vec3 look_from(25.0f, 20.0f, 25.0f);
    // vec3 look_at(0.0f, 0.0f, 0.0f);
    // vec3 vup(0.0f, 1.0f, 0.0f);
    // float vfov = 50.0f;
    // float aspect_ratio = float(nx) / float(ny);
    // float aperture = 0.02f;
    // float dist_to_focus = (look_from - look_at).length();

    vec3 look_from(28.0f, 18.0f, 28.0f);
    vec3 look_at(0.0f, 8.0f, 0.0f);
    vec3 vup(0.0f, 1.0f, 0.0f);
    float dist_to_focus = (look_from - look_at).length();
    float aperture = 0.1f;
    float vfov = 25.0f;
    float aspect_ratio = float(nx) / float(ny);

    camera cam(look_from, look_at, vup, vfov, aspect_ratio, aperture, dist_to_focus);



    //camera cam(look_from, look_at, vup, vfov, aspect_ratio, aperture, dist_to_focus);

    // 计时
    auto start_time = std::chrono::high_resolution_clock::now();

    // 渲染
    for (int j = ny - 1; j >= 0; j--) {
        for (int i = 0; i < nx; i++) {
            vec3 col(0.0f, 0.0f, 0.0f);

            for (int s = 0; s < ns; s++) {
                float u = static_cast<float>(i + rand_01()) / static_cast<float>(nx);
                float v = static_cast<float>(j + rand_01()) / static_cast<float>(ny);
                ray r = cam.get_ray(u, v);
                col += color(r, world, 0);
            }

            col /= static_cast<float>(ns);//SSAA抗锯齿
            col = vec3(std::sqrt(col[0]), std::sqrt(col[1]), std::sqrt(col[2])); // gamma

            int ir = static_cast<int>(255.99f * col[0]);
            int ig = static_cast<int>(255.99f * col[1]); // 修复：这里原来写成 col[0]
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

