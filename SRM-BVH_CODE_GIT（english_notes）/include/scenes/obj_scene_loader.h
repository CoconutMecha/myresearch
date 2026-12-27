#ifndef SCENES_OBJ_SCENE_LOADER_H
#define SCENES_OBJ_SCENE_LOADER_H

#include "hitable.h"
#include "hitablelist.h"
#include "bvh/bvh_node.h"
#include "bvh/two_level_bvh_node.h"
#include "bvh/two_level_bvh_node_sdf.h"
#include "bvh/two_level_bvh_node_sdf_nostep.h"
#include "bvh/two_level_bvh_node_octree.h"
#include "bvh/sah_bvh.h"
#include "object/triangle.h"
#include "material/lambertian.h"
#include "texture/const_texture.h"
#include "texture/image_texture.h"

#include "tinyobjloader/tiny_obj_loader.h"

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <iostream>

extern long long int g_hit_test_count;

struct obj_scene_assets {
    
    std::vector<std::unique_ptr<hitable>> owned_hitables;
    std::vector<std::unique_ptr<material>> owned_materials;
    std::vector<std::unique_ptr<texture>> owned_textures;

   
    std::vector<hitable*> hitable_ptrs;
};

inline std::string obj_join_path(const std::string& dir, const std::string& file) {
    if (file.empty()) return file;
    if (file.size() > 1 && (file[0] == '/' || file[0] == '\\')) return file;
    if (dir.empty()) return file;
    char back = dir.back();
    if (back == '/' || back == '\\') return dir + file;
    return dir + "/" + file;
}

inline std::string obj_dirname(const std::string& path) {
    size_t p = path.find_last_of("/\\");
    if (p == std::string::npos) return "";
    return path.substr(0, p + 1);
}

// Non-owning texture cache keyed by file path; textures are owned by obj_scene_assets.
class obj_texture_cache {
public:
    texture* get_or_load(obj_scene_assets& assets, const std::string& path) {
        if (path.empty()) return nullptr;
        auto it = cache.find(path);
        if (it != cache.end()) return it->second;

       
        std::unique_ptr<texture> tex(new image_texture(path.c_str()));
        texture* raw = tex.get();
        assets.owned_textures.push_back(std::move(tex));
        cache[path] = raw;
        return raw;
    }

private:
    std::unordered_map<std::string, texture*> cache;
};

// Construct a Lambertian material from tinyobj data: use a diffuse texture only when
// texture coordinates are available, otherwise use diffuse color (default gray if missing).
inline material* obj_build_material(obj_scene_assets& assets,
                                   obj_texture_cache& tex_cache,
                                   const tinyobj::material_t* mtl,
                                   const std::string& mtl_base_dir,
                                   bool mesh_has_texcoord)
{
    vec3 diffuse(0.8f, 0.8f, 0.8f);

    if (mtl) {
        diffuse = vec3(mtl->diffuse[0], mtl->diffuse[1], mtl->diffuse[2]);

        // Fall back to diffuse color when texture coordinates are absent.
        if (mesh_has_texcoord && !mtl->diffuse_texname.empty()) {
            std::string texpath = obj_join_path(mtl_base_dir, mtl->diffuse_texname);
            texture* tex = tex_cache.get_or_load(assets, texpath);
            if (tex) {
                assets.owned_materials.push_back(std::unique_ptr<material>(new lambertian(tex)));
                return assets.owned_materials.back().get();
            }
        }
    }

    assets.owned_materials.push_back(std::unique_ptr<material>(new lambertian(diffuse)));
    return assets.owned_materials.back().get();
}

// Load an OBJ file and build the requested acceleration structure.
// `out_assets` owns all objects, materials, and textures and must outlive the returned scene.
enum class obj_accel_type {
    LIST = 0,
    BVH_SINGLE = 1,
    TWO_LEVEL_BVH = 2,
    TWO_LEVEL_SDF_BVH = 3,
    // Ablation configuration
    TWO_LEVEL_SDF_BVH_NOSTEP = 4,
    // Comparison spatial-partition baseline
    TWO_LEVEL_SDF_BVH_OCTREE = 5,
    SAH_BVH = 6
};

inline hitable* load_obj_scene(const std::string& obj_path,
                              obj_scene_assets& out_assets,
                              obj_accel_type accel = obj_accel_type::TWO_LEVEL_SDF_BVH,
                              float t0 = 0.0f, float t1 = 1.0f)
{
    tinyobj::ObjReaderConfig config;
    config.mtl_search_path = obj_dirname(obj_path); // Locate .mtl files in the OBJ file's directory by default.
    config.triangulate = true;                      // Triangulate polygonal faces during parsing.
    config.vertex_color = false;

    tinyobj::ObjReader reader;
    if (!reader.ParseFromFile(obj_path, config)) {
        std::cerr << "[OBJ] 读取失败: " << obj_path << "\n";
        if (!reader.Error().empty()) std::cerr << "Error: " << reader.Error() << "\n";
        return nullptr;
    }
    if (!reader.Warning().empty()) {
        std::cerr << "[OBJ] Warning: " << reader.Warning() << "\n";
    }

    const tinyobj::attrib_t& attrib = reader.GetAttrib();
    const std::vector<tinyobj::shape_t>& shapes = reader.GetShapes();
    const std::vector<tinyobj::material_t>& materials = reader.GetMaterials();

    const bool has_vn_global = !attrib.normals.empty();
    const bool has_vt_global = !attrib.texcoords.empty();

    obj_texture_cache tex_cache;
    const std::string base_dir = obj_dirname(obj_path);

    // Cache materials by (material_id, has_texcoord) because the same material can require
    // texture-based and diffuse-color variants across faces with partial UV availability.
    struct mat_key { int id; bool has_vt; };
    struct mat_key_hash {
        size_t operator()(const mat_key& k) const {
            return (std::hash<int>()(k.id) ^ (std::hash<int>()(k.has_vt) << 1));
        }
    };
    struct mat_key_eq {
        bool operator()(const mat_key& a, const mat_key& b) const { return a.id == b.id && a.has_vt == b.has_vt; }
    };
    std::unordered_map<mat_key, material*, mat_key_hash, mat_key_eq> mat_cache;

    auto get_material_for = [&](int material_id, bool mesh_has_vt) -> material* {
        mat_key key{material_id, mesh_has_vt};
        auto it = mat_cache.find(key);
        if (it != mat_cache.end()) return it->second;

        const tinyobj::material_t* mtl = nullptr;
        if (material_id >= 0 && material_id < (int)materials.size()) mtl = &materials[material_id];

        material* m = obj_build_material(out_assets, tex_cache, mtl, base_dir, mesh_has_vt);
        mat_cache[key] = m;
        return m;
    };

    size_t tri_count = 0;
    for (const auto& sh : shapes) {
        (void)sh;
        tri_count += sh.mesh.num_face_vertices.size();
    }
    out_assets.owned_hitables.reserve(tri_count);
    out_assets.hitable_ptrs.reserve(tri_count);

    for (const auto& shape : shapes) {
        const auto& mesh = shape.mesh;

        // With triangulate=true, every face has three vertices.
        size_t index_offset = 0;

        // Check that all three vertices carry valid normal and texture-coordinate indices.
        bool mesh_has_vt = has_vt_global;
        bool mesh_has_vn = has_vn_global;

        for (size_t f = 0; f < mesh.num_face_vertices.size(); f++) {
            int fv = mesh.num_face_vertices[f];
            if (fv != 3) { index_offset += fv; continue; }

            tinyobj::index_t idx0 = mesh.indices[index_offset + 0];
            tinyobj::index_t idx1 = mesh.indices[index_offset + 1];
            tinyobj::index_t idx2 = mesh.indices[index_offset + 2];
            index_offset += 3;

            auto get_v = [&](int vi)->vec3 {
                return vec3(attrib.vertices[3 * vi + 0],
                            attrib.vertices[3 * vi + 1],
                            attrib.vertices[3 * vi + 2]);
            };

            vec3 v0 = get_v(idx0.vertex_index);
            vec3 v1 = get_v(idx1.vertex_index);
            vec3 v2 = get_v(idx2.vertex_index);

            bool has_vn = mesh_has_vn && idx0.normal_index >= 0 && idx1.normal_index >= 0 && idx2.normal_index >= 0;
            vec3 n0(0,0,0), n1(0,0,0), n2(0,0,0);
            if (has_vn) {
                auto get_n = [&](int ni)->vec3 {
                    return vec3(attrib.normals[3 * ni + 0],
                                attrib.normals[3 * ni + 1],
                                attrib.normals[3 * ni + 2]);
                };
                n0 = get_n(idx0.normal_index);
                n1 = get_n(idx1.normal_index);
                n2 = get_n(idx2.normal_index);
            }

            bool has_vt = mesh_has_vt && idx0.texcoord_index >= 0 && idx1.texcoord_index >= 0 && idx2.texcoord_index >= 0;
            vec3 t0(0,0,0), t1(0,0,0), t2(0,0,0);
            if (has_vt) {
                auto get_t = [&](int ti)->vec3 {
                    return vec3(attrib.texcoords[2 * ti + 0],
                                attrib.texcoords[2 * ti + 1],
                                0.0f);
                };
                t0 = get_t(idx0.texcoord_index);
                t1 = get_t(idx1.texcoord_index);
                t2 = get_t(idx2.texcoord_index);
            }

            int material_id = -1;
            if (f < mesh.material_ids.size()) material_id = mesh.material_ids[f];
            material* mat = get_material_for(material_id, has_vt);

            std::unique_ptr<hitable> tri(new triangle(v0, v1, v2, n0, n1, n2, has_vn, t0, t1, t2, has_vt, mat));
            out_assets.hitable_ptrs.push_back(tri.get());
            out_assets.owned_hitables.push_back(std::move(tri));
        }
    }

    std::cout << "[OBJ] triangles: " << out_assets.hitable_ptrs.size() << "\n";
    if (out_assets.hitable_ptrs.empty()) return nullptr;

    // Pass a stable array of primitive pointers to the acceleration constructors.
    hitable** arr = out_assets.hitable_ptrs.data();
    int n = (int)out_assets.hitable_ptrs.size();

    switch (accel) {
        case obj_accel_type::LIST: // Brute-force list
            return new hitablelist(arr, n);
        case obj_accel_type::BVH_SINGLE: // Single-level variance BVH
            return new bvh_node(arr, n, t0, t1);
        case obj_accel_type::TWO_LEVEL_BVH: // Random-axis two-level BVH
            return new two_level_bvh_node(arr, n, t0, t1);
        case obj_accel_type::TWO_LEVEL_SDF_BVH: // Proposed SDF-guided two-level BVH
            return new two_level_bvh_node_sdf(arr, n, t0, t1);
        case obj_accel_type::TWO_LEVEL_SDF_BVH_NOSTEP: // No-stepping SDF ablation
             return new two_level_bvh_node_sdf_nostep(arr, n, t0, t1);
        case obj_accel_type::TWO_LEVEL_SDF_BVH_OCTREE: // Octree-guided baseline
             return new octree_guided_two_level_bvh_node(arr, n, t0, t1);
        case obj_accel_type::SAH_BVH: // SAH BVH baseline
             return new sah_bvh(arr, n, t0, t1);
        default:
            return new bvh_node(arr, n, t0, t1);
    }
}

#endif