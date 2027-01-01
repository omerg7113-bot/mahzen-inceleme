"""Jumpscare'in ILK ANI icin kapali agizli mesh uretir.

kiz_agiz_uret.py ile AYNI kol pozunu uygular ama agiz ameliyati yapmaz:
yuzde delik yok, dis yok, shape key yok. Boylece kiz once agzi kapali belirir,
cekme aninda C++ mesh'i agzi acik olanla degistirir.
"""
import bpy, os, sys, math
from mathutils import Vector, Matrix

K = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender"
sys.path.append(K)
KIZ = r"C:/Users/KULLANICI/walk-relaxed-loop-378936.fbx"
CIKTI = os.path.join(K, "kiz_kapali.fbx")

# kiz_agiz_uret.py ile ayni hedefler
DIRSEK_HEDEF = Vector((0.24, -0.19, 3.47))
EL_HEDEF = Vector((0.19, -0.57, 3.45))


def aim(arm, kemik, cocuk, hedef):
    pb = arm.pose.bones[kemik]
    aw = arm.matrix_world
    h = aw @ pb.head
    d = (aw @ arm.pose.bones[cocuk].head) - h
    if d.length < 1e-9:
        return
    q = d.normalized().rotation_difference((hedef - h).normalized())
    Rw = q.to_matrix().to_4x4()
    pb.matrix = (aw.inverted() @ Matrix.Translation(h) @ Rw @ Matrix.Translation(-h) @ aw) @ pb.matrix
    bpy.context.view_layer.update()


bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=KIZ)
kiz = max([x for x in bpy.data.objects if x.type == 'MESH'], key=lambda x: len(x.data.vertices))
arm = [x for x in bpy.data.objects if x.type == 'ARMATURE'][0]

# shape key'ler silinmeli, yoksa armature modifier uygulanamiyor
if kiz.data.shape_keys:
    kiz.shape_key_clear()

bpy.context.view_layer.objects.active = arm
bpy.ops.object.mode_set(mode='POSE')
for taraf, isaret in (("l", 1.0), ("r", -1.0)):
    aim(arm, "upperarm_" + taraf, "lowerarm_" + taraf,
        Vector((DIRSEK_HEDEF.x * isaret, DIRSEK_HEDEF.y, DIRSEK_HEDEF.z)))
    aim(arm, "lowerarm_" + taraf, "hand_" + taraf,
        Vector((EL_HEDEF.x * isaret, EL_HEDEF.y, EL_HEDEF.z)))
    d = arm.matrix_world @ arm.pose.bones["lowerarm_" + taraf].head
    print("   %s dirsek %s" % (taraf, [round(c, 3) for c in d]))
bpy.ops.object.mode_set(mode='OBJECT')

bpy.ops.object.select_all(action='DESELECT')
kiz.select_set(True)
bpy.context.view_layer.objects.active = kiz
mod = next((m for m in kiz.modifiers if m.type == 'ARMATURE'), None)
bpy.ops.object.modifier_apply(modifier=mod.name)
bpy.context.view_layer.objects.active = arm
bpy.ops.object.mode_set(mode='POSE')
bpy.ops.pose.armature_apply()
bpy.ops.object.mode_set(mode='OBJECT')
bpy.context.view_layer.objects.active = kiz
yeni = kiz.modifiers.new("Armature", 'ARMATURE')
yeni.object = arm
print("poz rest poza uygulandi; vertex:", len(kiz.data.vertices), "poly:", len(kiz.data.polygons))

bpy.ops.export_scene.fbx(filepath=CIKTI, use_selection=False,
                         object_types={'ARMATURE', 'MESH'}, use_mesh_modifiers=False,
                         mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False,
                         path_mode='AUTO')
print("FBX ->", CIKTI, os.path.getsize(CIKTI))
