"""Jumpscare kizinin ellerini bilek ekseni etrafinda 180 derece cevirir (basparmak asagidan yukariya, avuc ice).

Kullanim (iki mod):
  blender -b kiz_jumpscare_v3.blend --python el_cevir.py              -> acik agiz mesh'i: v4.blend + kiz_final_v4.fbx
  blender -b --python el_cevir.py -- kiz_kapali.fbx kiz_kapali_v2.fbx   -> kapali agiz mesh'i (FBX'ten)
Donus bilege kadar kademeli yayilir (bilekte yirtilma olmasin).
"""
import bpy, os, sys, math
import numpy as np
from mathutils import Vector

K = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender"
OUT = os.environ.get("YUZ_OUT", K)
argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
FBX_GIRDI = argv[0] if len(argv) >= 2 else None
FBX_CIKTI = argv[1] if len(argv) >= 2 else os.path.join(OUT, "kiz_final_v4.fbx")

if FBX_GIRDI:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=FBX_GIRDI)

mesh = max([o for o in bpy.data.objects if o.type == 'MESH'], key=lambda o: len(o.data.vertices))
arm = [o for o in bpy.data.objects if o.type == 'ARMATURE'][0]
me = mesh.data
mw = mesh.matrix_world
mwi = mw.inverted()
aw = arm.matrix_world
n = len(me.vertices)
W = np.array([tuple(mw @ v.co) for v in me.vertices])

grup_ad = {g.index: g.name for g in mesh.vertex_groups}


def baskin(i):
    v = me.vertices[i]
    if not v.groups:
        return ""
    g = max(v.groups, key=lambda x: x.weight)
    return grup_ad.get(g.group, "")


def el_grubu(ad, t):
    if not ad.endswith("_" + t):
        return False
    return ad.startswith(("hand_", "thumb_", "index_", "middle_", "ring_", "pinky_"))


def smooth(x):
    x = min(1.0, max(0.0, x))
    return x * x * (3 - 2 * x)


Yeni = W.copy()
etk = 0
for t in ("l", "r"):
    h = arm.data.bones["hand_" + t]
    pivot = np.array(tuple(aw @ h.head_local))
    uc = np.array(tuple(aw @ arm.data.bones["middle_03_" + t].tail_local))
    eksen = (uc - pivot); eksen /= np.linalg.norm(eksen)
    for i in range(n):
        d = W[i] - pivot
        s = float(d @ eksen)
        radyal = np.linalg.norm(d - s * eksen)
        if el_grubu(baskin(i), t) and s > -0.03:
            aci = math.pi
        elif -0.14 < s <= -0.03 and radyal < 0.075:
            aci = math.pi * smooth((s + 0.14) / 0.11)
        else:
            continue
        # Rodrigues, eksen etrafinda 'aci' donusu
        c, sn = math.cos(aci), math.sin(aci)
        Yeni[i] = pivot + d * c + np.cross(eksen, d) * sn + eksen * (eksen @ d) * (1 - c)
        etk += 1
print("EC etkilenen vertex:", etk)

# taban + tum shape key'ler (eller shape key'lerden etkilenmez; mutlak koordinat tuttuklari icin hepsi guncellenir)
degisen = [i for i in range(n) if np.abs(Yeni[i] - W[i]).sum() > 1e-9]
for i in degisen:
    p = mwi @ Vector(Yeni[i])
    me.vertices[i].co = p
if me.shape_keys:
    for kb in me.shape_keys.key_blocks:
        for i in degisen:
            kb.data[i].co = mwi @ Vector(Yeni[i])
me.update()
print("EC shape key'ler:", [k.name for k in me.shape_keys.key_blocks] if me.shape_keys else None)

# ---- onizleme: oyuncu kamerasi (FOV 90) ----
sys.path.append(K)
import kafa_render as kr
kr.sahne_kur(900)
sc = bpy.context.scene
sc.display.shading.color_type = 'SINGLE'
sc.display.shading.single_color = (0.8, 0.72, 0.6)
sc.display.shading.light = 'STUDIO'
kam = bpy.data.objects.get("OYUNCU_KAM")
if kam is None:
    kam = bpy.data.objects.new("OYUNCU_KAM", bpy.data.cameras.new("OYUNCU_KAM")); sc.collection.objects.link(kam)
kam.data.type = 'PERSP'; kam.data.lens_unit = 'FOV'; kam.data.angle = math.radians(75); kam.data.clip_start = 0.02
kp = Vector((0.0, -1.2, 3.55))
kam.location = kp
kam.rotation_euler = (Vector((0.0, 0.0, 3.5)) - kp).normalized().to_track_quat('-Z', 'Y').to_euler()
sc.camera = kam
sc.render.resolution_x, sc.render.resolution_y = 900, 506
sc.render.filepath = os.path.join(OUT, "el_sonra" + ("_kapali" if FBX_GIRDI else ""))
bpy.ops.render.render(write_still=True)

if not FBX_GIRDI:
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, "kiz_jumpscare_v4.blend"), copy=True)
bpy.ops.export_scene.fbx(filepath=FBX_CIKTI, use_selection=False,
                         object_types={'ARMATURE', 'MESH'}, use_mesh_modifiers=False,
                         mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False, path_mode='AUTO')
print("EC FBX ->", FBX_CIKTI, os.path.getsize(FBX_CIKTI))
