"""blackrat.glb -> FBX (mesh + secili animasyonlar). blender --background --python fare_fbx.py
UE'nin GLB aktaricisi farenin animasyonlarini atlamisti."""
import os
import bpy

K = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Saved", "Hayvanlar", "yeni", "fare"))
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=os.path.join(K, "blackrat.glb"))
rig = [o for o in bpy.data.objects if o.type == "ARMATURE"][0]
print("FF eylem", [a.name for a in bpy.data.actions])
for istenen in ("run_A1", "idle_A1"):
    a = [x for x in bpy.data.actions if x.name.startswith(istenen)][0]
    rig.animation_data_create()
    for t in list(rig.animation_data.nla_tracks):
        rig.animation_data.nla_tracks.remove(t)
    rig.animation_data.action = a
    if hasattr(rig.animation_data, "action_slot") and a.slots:
        rig.animation_data.action_slot = a.slots[0]
    bpy.context.scene.frame_start = int(a.frame_range[0])
    bpy.context.scene.frame_end = int(a.frame_range[1])
    bpy.ops.export_scene.fbx(filepath=os.path.join(K, "fare_%s.fbx" % istenen), object_types={"ARMATURE", "MESH"},
                             add_leaf_bones=False, bake_anim=True, bake_anim_use_nla_strips=False,
                             bake_anim_use_all_actions=False, bake_anim_simplify_factor=0.5)
    print("FF yazildi", istenen, a.frame_range[:])
