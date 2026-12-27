#ifndef SCENES_OBJ_SCENES_H
#define SCENES_OBJ_SCENES_H

#include "scenes/obj_scene_loader.h"
extern long long int g_hit_test_count;
// Build an OBJ scene with the selected acceleration structure.
// `assets` must remain alive for the entire lifetime of the returned scene.
inline hitable* obj_scene_build(const std::string& obj_path,
                                obj_scene_assets& assets,
                                obj_accel_type accel)
{
    return load_obj_scene(obj_path, assets, accel, 0.0f, 1.0f);
}

#endif