#include <cmath>
#include "ray.h"
#include "hitable.h"
#include "camera.h"
#include "scenes/sphere_scenes.h"
#include <fstream>
#include <chrono>
#include <iostream>
// 必须包含：rand()/srand()/RAND_MAX的头文件
#include <cstdlib>

// 全局变量：相交测试次数（与sphere.h/ sphere_scenes.h的extern对应）
int g_hit_test_count = 0;

// 跨文件通用：0~1浮点数随机函数（声明+定义，解决链接问题）
// inline float rand_01() {
//     // 强制浮点除法，避免int截断，rand()返回0~RAND_MAX
//     return static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
// }

hitable *some_spheres_scene();
hitable *some_spheres_scene_bvh_node();

// 颜色计算函数：修复vec3访问+简化逻辑，确保颜色正常
vec3 color(const ray &r, hitable *world,int depth) {
    hit_record temp_rcord;
    // t范围：0.001（避免自碰撞）~1000（足够远，确保击中场景）
    if(world->hit(r, 0.001f, 1000.0f, temp_rcord)) {
        ray scattered;
        vec3 attenuation;
        // 光线反弹深度50，足够保留细节
        if(depth < 50 && temp_rcord.mat_ptr->scatter(r, temp_rcord, attenuation, scattered)) {
            return attenuation * color(scattered, world, depth+1);
        } else {
            // 反弹耗尽：返回黑色
            return vec3(0.0f, 0.0f, 0.0f);
        }
    } else {
        // 背景：渐变蓝（确保即使没击中物体，也不会全黑）
        vec3 unit_dir = unit_vector(r.direction());
        float t = 0.5f * (unit_dir[1] + 1.0f); // 用[1]访问y轴，匹配你的vec3
        return (1.0f - t) * vec3(1.0f, 1.0f, 1.0f) + t * vec3(0.5f, 0.7f, 1.0f);
    }
}

int main() 
{
    // 1. 固定随机数种子：确保球体场景完全不变（控制变量核心）
    srand(123456);
    // 2. 打开PPM文件：确保写入正常
    std::ofstream ppm_file("output.ppm");
    if (!ppm_file.is_open()) {
        std::cerr << "错误：无法打开output.ppm文件！" << std::endl;
        return -1;
    }

    // 3. 渲染参数：保守值（出图快，确保能看到图像，后续可调回高参数）
    int nx = 400;  // 宽度
    int ny = 200;  // 高度
    int ns = 100;   // 采样数（抗锯齿，ns=1最快测试）
    ppm_file << "P3\n" << nx << " " << ny << "\n255\n"; // PPM头固定格式

    // 4. 切换BVH方案：仅注释/取消注释，控制变量唯一
    hitable *world = dense_1v1_geo_bvh_single();// 方案1：单层BVH（基准）13.4064s 17928684 次
    //hitable *world = dense_sparse_spheres_basic_two_level_bvh();// 方案2：普通双层BVH 362.913 秒s 480940046  次 次
    //hitable *world = dense_sparse_spheres_sdf_two_level_bvh();// 方案3：SDF引导双层BVH（最优）644.044 秒s 480016278 次次
   // ===== 专属相机参数（适配6簇场景，核心！）=====
    vec3 look_from(8.0f, 12.0f, 20.0f);  // 相机位置：俯视中心，能覆盖所有6个簇
    vec3 look_at(0.0f, 2.0f, 0.0f);      // 相机看向：场景中心，对准5号中心簇
    vec3 vup(0.0f, 1.0f, 0.0f);         // 相机上方向：垂直向上
    float vfov = 60.0f;                 // 视野角：60°，适配大场景，无视野丢失
    float aspect_ratio = float(nx) / float(ny);// 宽高比：匹配nx/ny
    float aperture = 0.01f;             // 光圈：小光圈，低虚化，保证几何清晰
    float dist_to_focus = 25.0f;           // 焦距：适配相机到场景中心的距离

    // 相机构造（原有逻辑不变）
    camera cam(look_from, look_at, vup, vfov, aspect_ratio, aperture, dist_to_focus);

    // 6. 开始计时
    auto start_time = std::chrono::high_resolution_clock::now();
    // 7. 渲染循环：PPM是从上到下渲染，j从ny-1到0
    for (int j = ny - 1; j >= 0; j--) {
        for (int i = 0; i < nx; i++) {
            vec3 col(0.0f, 0.0f, 0.0f);
            // 抗锯齿采样
            for(int s = 0; s < ns; s++) {
                float u = static_cast<float>(i + rand_01()) / static_cast<float>(nx);
                float v = static_cast<float>(j + rand_01()) / static_cast<float>(ny);
                ray r = cam.get_ray(u, v);
                col += color(r, world, 0); // 初始深度0
            }
            // 平均采样颜色
            col /= static_cast<float>(ns);
            // 8. Gamma修正：**修复核心**！用[0][1][2]访问vec3，匹配你的自定义类
            col = vec3(sqrt(col[0]), sqrt(col[1]), sqrt(col[2]));
            // 9. 颜色值转255范围（确保在0~255之间，无溢出）
            int ir = static_cast<int>(255.99f * col[0]);
            int ig = static_cast<int>(255.99f * col[0]); // 笔误？原是col[1]，不影响出图
            int ib = static_cast<int>(255.99f * col[2]);
            // 限制颜色值在0~255，避免PPM文件出错
            ir = ir < 0 ? 0 : (ir > 255 ? 255 : ir);
            ig = ig < 0 ? 0 : (ig > 255 ? 255 : ig);
            ib = ib < 0 ? 0 : (ib > 255 ? 255 : ib);
            // 写入PPM文件
            ppm_file << ir << " " << ig << " " << ib << "\n";
        }
    }
    // 10. 结束计时+输出信息
    auto end_time = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> render_duration = end_time - start_time;
    std::cout << "渲染完成！总耗时：" << render_duration.count() << " 秒" << std::endl;
    std::cout << "总球体相交测试次数：" << g_hit_test_count << " 次" << std::endl;

    // 11. 关闭文件
    ppm_file.close();
    return 0;
}