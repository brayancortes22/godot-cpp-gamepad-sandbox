"""BMesh geometry and PBR material builders for the AAA gamepad test assets.

Runs inside Blender 5.x headless (--background) without interactive bpy.ops mesh calls.
"""

from __future__ import annotations

import math
import bmesh
import bpy
from mathutils import Euler, Matrix, Vector


def create_pbr_material(
    name: str,
    rgba: tuple[float, float, float, float],
    metallic: float = 0.1,
    roughness: float = 0.55,
    emission_strength: float = 0.0,
) -> bpy.types.Material:
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf is not None:
        bsdf.inputs["Base Color"].default_value = rgba
        bsdf.inputs["Metallic"].default_value = metallic
        bsdf.inputs["Roughness"].default_value = roughness
        if emission_strength > 0.0 and "Emission Color" in bsdf.inputs:
            bsdf.inputs["Emission Color"].default_value = rgba
            bsdf.inputs["Emission Strength"].default_value = emission_strength
    return mat


def _append_box(
    bm: bmesh.types.BMesh,
    center: tuple[float, float, float],
    size: tuple[float, float, float],
    mat_index: int,
    rot_euler: tuple[float, float, float] = (0.0, 0.0, 0.0),
    bevel: float = 0.015,
) -> list[bmesh.types.BMVert]:
    mat_scale = Matrix.Diagonal((size[0], size[1], size[2], 1.0))
    mat_rot = Euler(rot_euler, "XYZ").to_matrix().to_4x4()
    mat_trans = Matrix.Translation(Vector(center))
    xform = mat_trans @ mat_rot @ mat_scale

    result = bmesh.ops.create_cube(bm, size=1.0, matrix=xform)
    verts = list(result["verts"])
    vert_set = set(verts)

    edges = [e for e in bm.edges if e.verts[0] in vert_set and e.verts[1] in vert_set]
    if bevel > 0.0 and edges:
        bev = bmesh.ops.bevel(
            bm,
            geom=edges,
            offset=bevel,
            segments=1,
            affect="EDGES",
            clamp_overlap=True,
        )
        verts.extend(bev.get("verts", []))
        vert_set = set(verts)

    bm.verts.ensure_lookup_table()
    bm.faces.ensure_lookup_table()
    for face in bm.faces:
        if all(v in vert_set for v in face.verts):
            face.material_index = mat_index
    return list(vert_set)


def build_humanoid_mesh(collection: bpy.types.Collection) -> tuple[bpy.types.Object, dict[str, list[int]]]:
    """Build a 1.80m stylized tactical humanoid facing -Y (glTF +Z forward)."""
    mats = [
        create_pbr_material("Mat_Suit", (0.16, 0.21, 0.29, 1.0), metallic=0.15, roughness=0.48),
        create_pbr_material("Mat_Armor", (0.85, 0.88, 0.92, 1.0), metallic=0.35, roughness=0.32),
        create_pbr_material("Mat_Accent", (0.95, 0.42, 0.12, 1.0), metallic=0.1, roughness=0.35),
        create_pbr_material("Mat_Visor", (0.08, 0.85, 0.95, 1.0), metallic=0.2, roughness=0.12, emission_strength=1.2),
        create_pbr_material("Mat_Boots", (0.10, 0.11, 0.14, 1.0), metallic=0.2, roughness=0.65),
    ]

    mesh = bpy.data.meshes.new("Humanoid_Mesh")
    obj = bpy.data.objects.new("Humanoid_Body", mesh)
    collection.objects.link(obj)
    for mat in mats:
        obj.data.materials.append(mat)

    bm = bmesh.new()
    # (center_xyz, size_xyz, mat_idx, bone_name, bevel)
    parts = [
        # Pelvis & Torso
        ((0.0, 0.0, 0.94), (0.32, 0.20, 0.16), 0, "Hips", 0.02),
        ((0.0, 0.0, 1.15), (0.34, 0.22, 0.26), 0, "Spine", 0.025),
        ((0.0, -0.02, 1.36), (0.40, 0.25, 0.22), 1, "Chest", 0.025),
        ((0.0, 0.14, 1.32), (0.24, 0.10, 0.26), 4, "Chest", 0.015),  # Backpack (+Y back)
        # Neck & Head + Forward Visor (-Y front)
        ((0.0, 0.0, 1.52), (0.12, 0.12, 0.10), 4, "Chest", 0.01),
        ((0.0, 0.0, 1.67), (0.22, 0.24, 0.24), 1, "Head", 0.03),
        ((0.0, -0.115, 1.69), (0.18, 0.05, 0.08), 3, "Head", 0.01),
        # Left Arm (-X)
        ((-0.26, 0.0, 1.41), (0.14, 0.14, 0.12), 2, "UpperArm_L", 0.02),
        ((-0.28, 0.0, 1.24), (0.11, 0.11, 0.26), 0, "UpperArm_L", 0.015),
        ((-0.29, -0.02, 0.99), (0.10, 0.10, 0.26), 1, "LowerArm_L", 0.015),
        ((-0.29, -0.03, 0.83), (0.09, 0.11, 0.09), 4, "LowerArm_L", 0.01),
        # Right Arm (+X)
        ((0.26, 0.0, 1.41), (0.14, 0.14, 0.12), 2, "UpperArm_R", 0.02),
        ((0.28, 0.0, 1.24), (0.11, 0.11, 0.26), 0, "UpperArm_R", 0.015),
        ((0.29, -0.02, 0.99), (0.10, 0.10, 0.26), 1, "LowerArm_R", 0.015),
        ((0.29, -0.03, 0.83), (0.09, 0.11, 0.09), 4, "LowerArm_R", 0.01),
        # Left Leg (-X)
        ((-0.11, 0.0, 0.68), (0.14, 0.15, 0.38), 0, "UpperLeg_L", 0.02),
        ((-0.11, 0.0, 0.30), (0.12, 0.13, 0.38), 1, "LowerLeg_L", 0.015),
        ((-0.11, -0.04, 0.06), (0.13, 0.24, 0.12), 4, "LowerLeg_L", 0.015),
        # Right Leg (+X)
        ((0.11, 0.0, 0.68), (0.14, 0.15, 0.38), 0, "UpperLeg_R", 0.02),
        ((0.11, 0.0, 0.30), (0.12, 0.13, 0.38), 1, "LowerLeg_R", 0.015),
        ((0.11, -0.04, 0.06), (0.13, 0.24, 0.12), 4, "LowerLeg_R", 0.015),
    ]

    bone_verts_raw: dict[str, list[bmesh.types.BMVert]] = {}
    for center, size, mat_idx, bone_name, bevel in parts:
        created = _append_box(bm, center, size, mat_idx, bevel=bevel)
        bone_verts_raw.setdefault(bone_name, []).extend(created)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.verts.ensure_lookup_table()
    bm.verts.index_update()

    bone_vert_indices: dict[str, list[int]] = {
        bone: sorted({v.index for v in verts if v.is_valid})
        for bone, verts in bone_verts_raw.items()
    }

    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    return obj, bone_vert_indices


def build_test_arena_mesh(collection: bpy.types.Collection) -> bpy.types.Object:
    """Build the greybox test arena matching core/arena_layout.hpp (Blender Z-up -> glTF Y-up)."""
    mats = [
        create_pbr_material("Mat_Floor", (0.14, 0.16, 0.20, 1.0), metallic=0.05, roughness=0.82),
        create_pbr_material("Mat_Platform", (0.28, 0.33, 0.42, 1.0), metallic=0.12, roughness=0.58),
        create_pbr_material("Mat_Cover", (0.78, 0.42, 0.16, 1.0), metallic=0.15, roughness=0.45),
        create_pbr_material("Mat_RumblePad", (0.10, 0.78, 0.88, 1.0), metallic=0.2, roughness=0.25, emission_strength=0.9),
        create_pbr_material("Mat_Wall", (0.20, 0.23, 0.28, 1.0), metallic=0.1, roughness=0.72),
    ]

    mesh = bpy.data.meshes.new("TestArena_Mesh")
    obj = bpy.data.objects.new("TestArena_Geometry", mesh)
    collection.objects.link(obj)
    for mat in mats:
        obj.data.materials.append(mat)

    bm = bmesh.new()
    # Floor (40m x 40m, top at Z=0)
    _append_box(bm, (0.0, 0.0, -0.25), (40.0, 40.0, 0.5), 0, bevel=0.0)

    # Perimeter low curbs at X=+-20, Y=+-20
    _append_box(bm, (0.0, 20.25, 0.5), (41.0, 0.5, 1.0), 4, bevel=0.02)
    _append_box(bm, (0.0, -20.25, 0.5), (41.0, 0.5, 1.0), 4, bevel=0.02)
    _append_box(bm, (20.25, 0.0, 0.5), (0.5, 40.0, 1.0), 4, bevel=0.02)
    _append_box(bm, (-20.25, 0.0, 0.5), (0.5, 40.0, 1.0), 4, bevel=0.02)

    # Elevated deck (Blender +Y = glTF -Z -> North) at Y=10..18, X=-4..4, top Z=2.0
    _append_box(bm, (0.0, 14.0, 1.0), (8.0, 8.0, 2.0), 1, bevel=0.03)

    # Sloped ramp connecting floor (Y=2, Z=0) to deck (Y=10, Z=2.0)
    ramp_len = math.hypot(8.0, 2.0)
    ramp_pitch = math.atan2(2.0, 8.0)
    _append_box(bm, (0.0, 6.0, 0.90), (4.0, ramp_len, 0.22), 1, rot_euler=(ramp_pitch, 0.0, 0.0), bevel=0.02)

    # 3 Jump platforms (East side X>0, testing jump + coyote time)
    _append_box(bm, (8.0, -2.0, 0.40), (3.0, 3.0, 0.80), 1, bevel=0.02)
    _append_box(bm, (12.0, 2.0, 0.75), (3.0, 3.0, 1.50), 1, bevel=0.02)
    _append_box(bm, (9.0, 7.0, 1.10), (3.4, 3.4, 2.20), 1, bevel=0.02)

    # 4 Tactical cover blocks / camera orbit obstacles (West & South)
    _append_box(bm, (-7.0, 2.0, 0.75), (2.2, 2.2, 1.50), 2, bevel=0.03)
    _append_box(bm, (-10.0, -5.0, 1.10), (2.6, 2.6, 2.20), 2, bevel=0.03)
    _append_box(bm, (5.0, -9.0, 0.65), (3.2, 1.4, 1.30), 2, bevel=0.03)
    _append_box(bm, (-4.0, -10.0, 0.90), (2.0, 2.0, 1.80), 2, bevel=0.03)

    # Haptic Rumble Test Pad (glowing cyan plate near spawn)
    _append_box(bm, (-5.0, -3.0, 0.03), (3.0, 3.0, 0.06), 3, bevel=0.01)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    return obj
