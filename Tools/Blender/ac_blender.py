"""Jumpscare mesh'ini Blender arayuzunde acar.

Kullanim: Blender'i GUI olarak su betikle baslat; sahne hazir gelir:
  blender --python "...\Tools\Blender\ac_blender.py"

Sahnede:
  - kiz_final.fbx (agiz + disler + kucaklama pozu)
  - AgizAcik shape key'i 1.0 (agiz acik gorunsun)
  - OYUNCU_KAM: jumpscare'deki oyuncu kamerasi (FOV 90, kafa kemiginin 0.54 onunde)
  - viewport Material Preview modunda, kamera gorusunde
"""
import bpy, os, math
from mathutils import Vector

K = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender"
DOKU = r"C:/Users/KULLANICI/Downloads/horror-ghost-character-blood-stained-spirit/textures/tripo_image_2d99349c_0.jpeg"
KAFA = Vector((0.0, 0.054, 3.478))
MESAFE = 0.54

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=os.path.join(K, "kiz_final.fbx"))

mesh = max([o for o in bpy.data.objects if o.type == 'MESH'], key=lambda o: len(o.data.vertices))

# govde dokusunu bagla (FBX icinde gomulu degil)
if os.path.exists(DOKU):
    for m in mesh.data.materials:
        if m and "tripo" in m.name.lower():
            m.use_nodes = True
            nt = m.node_tree
            if not any(n.type == 'TEX_IMAGE' for n in nt.nodes):
                tex = nt.nodes.new("ShaderNodeTexImage")
                tex.image = bpy.data.images.load(DOKU)
                bsdf = next((n for n in nt.nodes if n.type == 'BSDF_PRINCIPLED'), None)
                if bsdf:
                    nt.links.new(tex.outputs['Color'], bsdf.inputs['Base Color'])

# agzi ac
if mesh.data.shape_keys:
    kb = mesh.data.shape_keys.key_blocks.get("AgizAcik")
    if kb:
        kb.value = 1.0
        print("AgizAcik = 1.0")

# oyuncu kamerasi
kam_data = bpy.data.cameras.new("OYUNCU_KAM")
kam_data.lens_unit = 'FOV'
kam_data.angle = math.radians(90)
kam_data.clip_start = 0.02
kam = bpy.data.objects.new("OYUNCU_KAM", kam_data)
bpy.context.scene.collection.objects.link(kam)
kam.location = Vector((KAFA.x, KAFA.y - MESAFE, KAFA.z))
kam.rotation_euler = (KAFA - kam.location).normalized().to_track_quat('-Z', 'Y').to_euler()
bpy.context.scene.camera = kam

# isik (viewport'ta goz gecirmek icin)
isik_data = bpy.data.lights.new("KAN_ISIGI", type='POINT')
isik_data.energy = 60
isik_data.color = (1.0, 0.12, 0.08)
isik = bpy.data.objects.new("KAN_ISIGI", isik_data)
bpy.context.scene.collection.objects.link(isik)
isik.location = kam.location + Vector((0, 0.10, -0.12))

# viewport: material preview + kamera gorusu
for ekran in bpy.data.screens:
    for alan in ekran.areas:
        if alan.type == 'VIEW_3D':
            for bolge in alan.spaces:
                if bolge.type == 'VIEW_3D':
                    bolge.shading.type = 'MATERIAL'
                    bolge.clip_start = 0.02
                    bolge.region_3d.view_perspective = 'CAMERA'

bpy.ops.wm.save_as_mainfile(filepath=os.path.join(K, "kiz_jumpscare.blend"))
print("hazir:", os.path.join(K, "kiz_jumpscare.blend"))
