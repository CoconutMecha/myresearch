import bpy
import random
import math
from mathutils import Vector

# Scene density presets
# Select one of six tree-count presets via its 0-based index.
DENSITY_LEVEL = 4 
DENSITIES = [10, 50, 100, 200, 350, 500]
TREE_COUNT = DENSITIES[DENSITY_LEVEL]

LOOK_FROM = (28.0, 18.0, 28.0)
LOOK_AT = (0.0, 8.0, 0.0)
VFOV = 25.0

# Scene and material utilities

def reset_scene():
    """清空场景并释放内存"""
    if bpy.ops.object.select_all.poll():
        bpy.ops.object.select_all(action='SELECT')
        bpy.ops.object.delete()
    
    # Remove orphaned material and mesh datablocks.
    for mat in bpy.data.materials:
        bpy.data.materials.remove(mat)
    for mesh in bpy.data.meshes:
        bpy.data.meshes.remove(mesh)

def get_principled_node(mat):
    """获取或创建原理化BSDF节点"""
    nodes = mat.node_tree.nodes
    node = nodes.get("Principled BSDF")
    if not node:
        node = nodes.new('ShaderNodeBsdfPrincipled')
    return node

def create_material(name, m_type):
    """创建符合物理特性的材质"""
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    node = get_principled_node(mat)
    
    color = (random.random(), random.random(), random.random(), 1.0)
    node.inputs['Base Color'].default_value = color
    
    # Handle Principled BSDF socket naming changes introduced in Blender 4.0.
    is_v4 = bpy.app.version[0] >= 4
    
    if m_type == "LAMBERTIAN":
        node.inputs['Roughness'].default_value = 1.0
        if is_v4: 
            if 'Metallic' in node.inputs: node.inputs['Metallic'].default_value = 0.0
        else:
            node.inputs['Metallic'].default_value = 0.0
            
    elif m_type == "METAL":
        node.inputs['Metallic'].default_value = 1.0
        node.inputs['Roughness'].default_value = 0.1
        
    elif m_type == "DIELECTRIC":
        # Blender 4.0 renamed the Transmission input to Transmission Weight.
        trans_prop = 'Transmission Weight' if is_v4 else 'Transmission'
        if trans_prop in node.inputs:
            node.inputs[trans_prop].default_value = 1.0
        node.inputs['IOR'].default_value = 1.5
        node.inputs['Roughness'].default_value = 0.02
        
    return mat

def add_tree(index, pos):
    """生成树并分配材质"""
    x, y = pos
    
    # Tree trunk
    bpy.ops.mesh.primitive_cylinder_add(radius=0.15, depth=1.2, location=(x, y, 0.6))
    trunk = bpy.context.active_object
    trunk.name = f"Trunk_{index}"
    
    # Conical foliage
    bpy.ops.mesh.primitive_cone_add(radius1=0.8, radius2=0, depth=2.0, location=(x, y, 2.0))
    foliage = bpy.context.active_object
    foliage.name = f"Foliage_{index}"
    
    m_type = random.choice(["LAMBERTIAN", "METAL", "DIELECTRIC"])
    foliage.active_material = create_material(f"Mat_{index}", m_type)
    
    # Assign a shared brown material to trunks.
    if "Trunk_Base_Mat" not in bpy.data.materials:
        t_mat = bpy.data.materials.new("Trunk_Base_Mat")
        t_mat.diffuse_color = (0.1, 0.05, 0.02, 1.0)
        trunk.active_material = t_mat
    else:
        trunk.active_material = bpy.data.materials["Trunk_Base_Mat"]


def main():
    reset_scene()
    
    # Ground plane
    bpy.ops.mesh.primitive_plane_add(size=100)
    ground = bpy.context.active_object
    g_mat = bpy.data.materials.new("GroundMat")
    g_mat.use_nodes = True
    get_principled_node(g_mat).inputs['Base Color'].default_value = (0.1, 0.08, 0.05, 1.0)
    ground.active_material = g_mat
    
    # Camera setup
    bpy.ops.object.camera_add(location=LOOK_FROM)
    cam_obj = bpy.context.active_object
    cam_obj.data.angle = math.radians(VFOV)
    # Orient the camera's -Z axis toward LOOK_AT with +Y up.
    direction = Vector(LOOK_AT) - Vector(LOOK_FROM)
    cam_obj.rotation_euler = direction.to_track_quat('-Z', 'Y').to_euler()
    bpy.context.scene.camera = cam_obj
    
    # Directional sunlight
    bpy.ops.object.light_add(type='SUN', location=(10, 10, 20))
    bpy.context.active_object.data.energy = 3.0
    
    # Populate the scene with trees at random positions.
    for i in range(TREE_COUNT):
        rx = random.uniform(-25, 25)
        ry = random.uniform(-25, 25)
        add_tree(i, (rx, ry))

if __name__ == "__main__":
    main()