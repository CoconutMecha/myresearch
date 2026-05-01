// include/scenes/obj_scenes.h
#ifndef SCENES_OBJ_SCENES_H
#define SCENES_OBJ_SCENES_H

#include "scenes/obj_scene_loader.h"
extern long long int g_hit_test_count;
// 一个简单入口：你在main里调用它，选择加速结构
// 注意：assets 必须在 main 中保持生命周期（不要用临时变量）
inline hitable* obj_scene_build(const std::string& obj_path,
                                obj_scene_assets& assets,
                                obj_accel_type accel)
{
    return load_obj_scene(obj_path, assets, accel, 0.0f, 1.0f);
}

#endif