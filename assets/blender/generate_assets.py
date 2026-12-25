"""Headless Blender 5.2 asset generator for godot-cpp-gamepad-sandbox.

Run:
    blender --background --python assets/blender/generate_assets.py
Outputs:
    assets/blender/humanoid_and_arena.blend
    assets/models/humanoid.glb
    assets/models/test_arena.glb
"""

from __future__ import annotations

import json
import math
import os
import sys

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import bpy
from mathutils import Vector
from mesh_builders import build_humanoid_mesh, build_test_arena_mesh


def clear_scene() -> None:
    bpy.ops.wm.read_factory_settings(use_empty=True)


def build_humanoid_armature(collection: bpy.types.Collection) -> bpy.types.Object:
    arm_data = bpy.data.armatures.new("Humanoid_Rig")
    arm_obj = bpy.data.objects.new("Humanoid_Armature", arm_data)
    collection.objects.link(arm_obj)

    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode="EDIT")

    # (name, head, tail, parent_name)
    bone_defs = [
        ("Root", (0.0, 0.0, 0.0), (0.0, 0.0, 0.25), None),
        ("Hips", (0.0, 0.0, 0.90), (0.0, 0.0, 1.03), "Root"),
        ("Spine", (0.0, 0.0, 1.03), (0.0, 0.0, 1.26), "Hips"),
        ("Chest", (0.0, 0.0, 1.26), (0.0, 0.0, 1.50), "Spine"),
        ("Head", (0.0, 0.0, 1.54), (0.0, 0.0, 1.80), "Chest"),
        ("UpperArm_L", (-0.26, 0.0, 1.40), (-0.29, 0.0, 1.12), "Chest"),
        ("LowerArm_L", (-0.29, 0.0, 1.12), (-0.29, -0.02, 0.84), "UpperArm_L"),
        ("UpperArm_R", (0.26, 0.0, 1.40), (0.29, 0.0, 1.12), "Chest"),
        ("LowerArm_R", (0.29, 0.0, 1.12), (0.29, -0.02, 0.84), "UpperArm_R"),
        ("UpperLeg_L", (-0.11, 0.0, 0.88), (-0.11, 0.0, 0.48), "Hips"),
        ("LowerLeg_L", (-0.11, 0.0, 0.48), (-0.11, 0.0, 0.06), "UpperLeg_L"),
        ("UpperLeg_R", (0.11, 0.0, 0.88), (0.11, 0.0, 0.48), "Hips"),
        ("LowerLeg_R", (0.11, 0.0, 0.48), (0.11, 0.0, 0.06), "UpperLeg_R"),
    ]

    created: dict[str, bpy.types.EditBone] = {}
    for name, head, tail, parent_name in bone_defs:
        eb = arm_data.edit_bones.new(name)
        eb.head = Vector(head)
        eb.tail = Vector(tail)
        if parent_name is not None:
            eb.parent = created[parent_name]
        created[name] = eb

    bpy.ops.object.mode_set(mode="OBJECT")
    return arm_obj


def bind_humanoid_weights(
    mesh_obj: bpy.types.Object,
    arm_obj: bpy.types.Object,
    bone_vert_indices: dict[str, list[int]],
) -> None:
    mesh_obj.parent = arm_obj
    mod = mesh_obj.modifiers.new(name="Armature", type="ARMATURE")
    mod.object = arm_obj

    for bone_name, indices in bone_vert_indices.items():
        vg = mesh_obj.vertex_groups.new(name=bone_name)
        if indices:
            vg.add(indices, 1.0, "REPLACE")


def _reset_pose(arm_obj: bpy.types.Object) -> None:
    for pb in arm_obj.pose.bones:
        pb.rotation_mode = "XYZ"
        pb.location = (0.0, 0.0, 0.0)
        pb.rotation_euler = (0.0, 0.0, 0.0)


def _key_pose(
    arm_obj: bpy.types.Object,
    frame: int,
    rotations_deg: dict[str, tuple[float, float, float]],
    hips_z: float = 0.0,
) -> None:
    _reset_pose(arm_obj)
    hips = arm_obj.pose.bones["Hips"]
    hips.location = (0.0, 0.0, hips_z)
    hips.keyframe_insert(data_path="location", frame=frame)
    for pb in arm_obj.pose.bones:
        rx, ry, rz = rotations_deg.get(pb.name, (0.0, 0.0, 0.0))
        pb.rotation_euler = (math.radians(rx), math.radians(ry), math.radians(rz))
        pb.keyframe_insert(data_path="rotation_euler", frame=frame)


def build_animation_clips(arm_obj: bpy.types.Object) -> list[str]:
    clips = {
        "Idle": [
            (1, 0.0, {"Chest": (2, 0, 0), "UpperArm_L": (4, 0, -6), "UpperArm_R": (4, 0, 6)}),
            (16, 0.02, {"Chest": (-2, 0, 0), "UpperArm_L": (6, 0, -8), "UpperArm_R": (6, 0, 8)}),
            (31, 0.0, {"Chest": (2, 0, 0), "UpperArm_L": (4, 0, -6), "UpperArm_R": (4, 0, 6)}),
        ],
        "Walk": [
            (1, 0.0, {"UpperLeg_L": (24, 0, 0), "LowerLeg_L": (-10, 0, 0), "UpperLeg_R": (-22, 0, 0), "LowerLeg_R": (-18, 0, 0), "UpperArm_L": (-18, 0, 0), "UpperArm_R": (18, 0, 0)}),
            (11, 0.03, {"UpperLeg_L": (0, 0, 0), "UpperLeg_R": (0, 0, 0), "UpperArm_L": (0, 0, 0), "UpperArm_R": (0, 0, 0)}),
            (21, 0.0, {"UpperLeg_L": (-22, 0, 0), "LowerLeg_L": (-18, 0, 0), "UpperLeg_R": (24, 0, 0), "LowerLeg_R": (-10, 0, 0), "UpperArm_L": (18, 0, 0), "UpperArm_R": (-18, 0, 0)}),
            (31, 0.03, {"UpperLeg_L": (0, 0, 0), "UpperLeg_R": (0, 0, 0), "UpperArm_L": (0, 0, 0), "UpperArm_R": (0, 0, 0)}),
            (41, 0.0, {"UpperLeg_L": (24, 0, 0), "LowerLeg_L": (-10, 0, 0), "UpperLeg_R": (-22, 0, 0), "LowerLeg_R": (-18, 0, 0), "UpperArm_L": (-18, 0, 0), "UpperArm_R": (18, 0, 0)}),
        ],
        "Run": [
            (1, 0.02, {"Spine": (10, 0, 0), "UpperLeg_L": (42, 0, 0), "LowerLeg_L": (-25, 0, 0), "UpperLeg_R": (-36, 0, 0), "LowerLeg_R": (-42, 0, 0), "UpperArm_L": (-36, 0, 0), "LowerArm_L": (45, 0, 0), "UpperArm_R": (36, 0, 0), "LowerArm_R": (45, 0, 0)}),
            (9, -0.03, {"Spine": (12, 0, 0), "UpperLeg_L": (-36, 0, 0), "LowerLeg_L": (-42, 0, 0), "UpperLeg_R": (42, 0, 0), "LowerLeg_R": (-25, 0, 0), "UpperArm_L": (36, 0, 0), "LowerArm_L": (45, 0, 0), "UpperArm_R": (-36, 0, 0), "LowerArm_R": (45, 0, 0)}),
            (17, 0.02, {"Spine": (10, 0, 0), "UpperLeg_L": (42, 0, 0), "LowerLeg_L": (-25, 0, 0), "UpperLeg_R": (-36, 0, 0), "LowerLeg_R": (-42, 0, 0), "UpperArm_L": (-36, 0, 0), "LowerArm_L": (45, 0, 0), "UpperArm_R": (36, 0, 0), "LowerArm_R": (45, 0, 0)}),
        ],
        "Jump": [
            (1, -0.08, {"Spine": (12, 0, 0), "UpperLeg_L": (26, 0, 0), "LowerLeg_L": (-48, 0, 0), "UpperLeg_R": (26, 0, 0), "LowerLeg_R": (-48, 0, 0), "UpperArm_L": (-20, 0, 0), "UpperArm_R": (-20, 0, 0)}),
            (9, 0.14, {"Spine": (-4, 0, 0), "UpperLeg_L": (22, 0, 0), "LowerLeg_L": (-36, 0, 0), "UpperLeg_R": (-12, 0, 0), "LowerLeg_R": (-22, 0, 0), "UpperArm_L": (55, 0, -14), "UpperArm_R": (55, 0, 14)}),
            (19, 0.0, {"Spine": (0, 0, 0), "UpperLeg_L": (0, 0, 0), "UpperLeg_R": (0, 0, 0), "UpperArm_L": (6, 0, -6), "UpperArm_R": (6, 0, 6)}),
        ],
    }

    arm_obj.animation_data_create()
    created_names: list[str] = []
    for clip_name, frames in clips.items():
        action = bpy.data.actions.new(name=clip_name)
        arm_obj.animation_data.action = action
        for frame, hips_z, rots in frames:
            _key_pose(arm_obj, frame, rots, hips_z=hips_z)
        track = arm_obj.animation_data.nla_tracks.new()
        track.name = clip_name
        track.strips.new(clip_name, int(frames[0][0]), action)
        created_names.append(clip_name)

    arm_obj.animation_data.action = None
    _reset_pose(arm_obj)
    return created_names


def export_objects_glb(objects: list[bpy.types.Object], output_path: str, export_anim: bool) -> None:
    os.makedirs(os.path.dirname(output_path), exist_ok=True)
    for obj in bpy.data.objects:
        obj.select_set(False)
    for obj in objects:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = objects[0]

    bpy.ops.export_scene.gltf(
        filepath=output_path,
        export_format="GLB",
        use_selection=True,
        export_yup=True,
        export_apply=False,
        export_normals=True,
        export_materials="EXPORT",
        export_animations=export_anim,
        export_skins=export_anim,
    )


def main() -> None:
    clear_scene()
    scene = bpy.context.scene
    scene.render.fps = 30

    repo_root = os.path.abspath(os.path.join(SCRIPT_DIR, "..", ".."))
    models_dir = os.path.join(repo_root, "assets", "models")
    blend_path = os.path.join(SCRIPT_DIR, "humanoid_and_arena.blend")

    col_char = bpy.data.collections.new("01_Humanoid")
    col_arena = bpy.data.collections.new("02_TestArena")
    scene.collection.children.link(col_char)
    scene.collection.children.link(col_arena)

    humanoid_mesh, bone_vert_indices = build_humanoid_mesh(col_char)
    armature_obj = build_humanoid_armature(col_char)
    bind_humanoid_weights(humanoid_mesh, armature_obj, bone_vert_indices)
    clip_names = build_animation_clips(armature_obj)
    arena_obj = build_test_arena_mesh(col_arena)

    bpy.ops.wm.save_as_mainfile(filepath=blend_path)
    humanoid_glb = os.path.join(models_dir, "humanoid.glb")
    arena_glb = os.path.join(models_dir, "test_arena.glb")

    export_objects_glb([armature_obj, humanoid_mesh], humanoid_glb, export_anim=True)
    export_objects_glb([arena_obj], arena_glb, export_anim=False)

    summary = {
        "blender_version": bpy.app.version_string,
        "blend_file": blend_path,
        "humanoid_glb": humanoid_glb,
        "humanoid_bytes": os.path.getsize(humanoid_glb),
        "humanoid_verts": len(humanoid_mesh.data.vertices),
        "humanoid_polys": len(humanoid_mesh.data.polygons),
        "humanoid_bones": len(armature_obj.data.bones),
        "humanoid_clips": clip_names,
        "arena_glb": arena_glb,
        "arena_bytes": os.path.getsize(arena_glb),
        "arena_verts": len(arena_obj.data.vertices),
        "arena_polys": len(arena_obj.data.polygons),
    }
    print("BLENDER_ASSET_SUMMARY=" + json.dumps(summary, ensure_ascii=False))


if __name__ == "__main__":
    main()
