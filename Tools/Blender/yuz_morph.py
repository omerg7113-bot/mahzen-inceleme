"""Jumpscare yuzu: bozulma morph'lari + sac ayrilmasi.

Girdi : kiz_jumpscare_v2.blend (duzensiz disler + CeneKayma)
Cikti : kiz_final_v3.fbx, kiz_jumpscare_v3.blend, onizleme PNG'leri

Yeni shape key'ler (hepsi tabana gore, 0..1):
  YanakCokme     yanaklar iceri cokup yuzu kemikli gosterir
  AgizYanGerilme agiz koseleri disa/yukari gerilir
  KasCat         kaslar asagi ve merkeze cekilir
  BurunKirisma   burun kemeri yukari kirisir
  SacAyrilma     yuzun iki yanindaki sac perdesi disa acilir (yuz genis gorunur)
Dunya uzayi olculeri: yuz seridi |x|<0.057, goz hizasi z~3.652, agiz z~3.47, on yuzey y~-0.205
(yuz +Y'ye degil -Y'ye bakar; "iceri" = +y).
"""
import bpy, os, sys, math
import numpy as np
from mathutils import Vector

K = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender"
OUT = os.environ.get("YUZ_OUT", K)

mesh = max([o for o in bpy.data.objects if o.type == 'MESH'], key=lambda o: len(o.data.vertices))
me = mesh.data
mw = mesh.matrix_world
mwi = mw.inverted()
n = len(me.vertices)
tabanlar = me.shape_keys.key_blocks["Basis"]
W = np.array([tuple(mw @ tabanlar.data[i].co) for i in range(n)])
x, y, z = W[:, 0], W[:, 1], W[:, 2]

# yuz secimi: tripo slotu (govde/yuz), agiz boslugu ve diş slotu haric
agiz_slot = next(i for i, m in enumerate(me.materials) if m and m.name.startswith("M_Agiz_Ici"))
dis_slot = next(i for i, m in enumerate(me.materials) if m and m.name.startswith("Tooth_M"))
dis_agiz = np.zeros(n, bool)
for p in me.polygons:
    if p.material_index in (agiz_slot, dis_slot):
        for v in p.vertices:
            dis_agiz[v] = True
yuzde = (~dis_agiz) & (np.abs(x) < 0.052) & (y > -0.30) & (y < -0.14) & (z > 3.38) & (z < 3.84)
print("MORPH yuz vertex:", int(yuzde.sum()))


def gauss(v, m, s):
    return np.exp(-(((v - m) / s) ** 2))


def yumusak(v, a, b):
    t = np.clip((v - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


ax = np.abs(x)
sg = np.sign(x)
morphlar = {}

# yanaklar: z ~3.53, kenara dogru
w = gauss(z, 3.53, 0.045) * yumusak(ax, 0.015, 0.045) * yuzde
d = np.zeros((n, 3)); d[:, 1] = 0.014 * w; d[:, 0] = -sg * 0.004 * w
morphlar["YanakCokme"] = d

# agiz koseleri
w = gauss(z, 3.47, 0.05) * yumusak(ax, 0.02, 0.05) * (~(dis_agiz) & (np.abs(x) < 0.06) & (y > -0.30) & (y < -0.14))
d = np.zeros((n, 3)); d[:, 0] = sg * 0.011 * w; d[:, 2] = 0.007 * w
morphlar["AgizYanGerilme"] = d

# kaslar: asagi ve merkeze
w = gauss(z, 3.705, 0.03) * yuzde
d = np.zeros((n, 3)); d[:, 2] = -0.011 * w; d[:, 0] = -sg * 0.005 * w; d[:, 1] = -0.003 * w
morphlar["KasCat"] = d

# burun kemeri
w = gauss(z, 3.605, 0.03) * yumusak(0.035 - ax, 0.0, 0.03) * yuzde
d = np.zeros((n, 3)); d[:, 2] = 0.007 * w; d[:, 1] = 0.005 * w
morphlar["BurunKirisma"] = d

# sac perdesi: yuzun iki yaninda (|x| 0.055-0.17), on tarafta; kollardan uzak
sac = (~dis_agiz) & (ax > 0.054) & (ax < 0.17) & (y > -0.30) & (y < -0.15) & (z > 3.30) & (z < 3.98)
w = yumusak(z, 3.30, 3.45) * yumusak(3.98 - z, 0.0, 0.14) * sac
d = np.zeros((n, 3)); d[:, 0] = sg * 0.034 * w; d[:, 1] = 0.006 * w
morphlar["SacAyrilma"] = d
print("MORPH sac vertex:", int(sac.sum()))

for ad, delta in morphlar.items():
    kb = me.shape_keys.key_blocks.get(ad) or mesh.shape_key_add(name=ad, from_mix=False)
    for i in range(n):
        if abs(delta[i]).sum() > 0:
            kb.data[i].co = mwi @ Vector(W[i] + delta[i])
        else:
            kb.data[i].co = tabanlar.data[i].co.copy()
    kb.value = 0.0
    print("MORPH %-15s etkilenen %d  en buyuk kayma %.4f" % (ad, int((np.abs(delta).sum(1) > 0).sum()), np.abs(delta).max()))
me.update()
print("MORPH anahtarlar:", [k.name for k in me.shape_keys.key_blocks])

if os.environ.get('YUZ_SADE'):
    print('MORPH sade mod: onizleme/cikti atlandi')
else:
    # ---- onizleme: oyuncu kamerasi; ham yuz ve tum morph'lar 1 ----
    sys.path.append(K)
    import kafa_render as kr
    kr.sahne_kur(900)
    sc = bpy.context.scene
    sc.display.shading.color_type = 'TEXTURE'
    sc.display.shading.light = 'FLAT'
    kam = bpy.data.objects.get("OYUNCU_KAM")
    if kam is None:
        kam = bpy.data.objects.new("OYUNCU_KAM", bpy.data.cameras.new("OYUNCU_KAM"))
        sc.collection.objects.link(kam)
    kam.data.type = 'PERSP'; kam.data.lens_unit = 'FOV'; kam.data.angle = math.radians(90); kam.data.clip_start = 0.02
    kp = Vector((0.0, 0.054 - 0.54, 3.478))
    kam.location = kp
    kam.rotation_euler = (Vector((0.0, 0.054, 3.478)) - kp).normalized().to_track_quat('-Z', 'Y').to_euler()
    sc.camera = kam
    sc.render.resolution_x, sc.render.resolution_y = 900, 506
    kb = me.shape_keys.key_blocks
    for ad in ("YanakCokme", "AgizYanGerilme", "KasCat", "BurunKirisma", "SacAyrilma", "CeneKayma", "AgizAcik"):
        kb[ad].value = 1.0 if ad != "CeneKayma" else 0.7
    sc.render.filepath = os.path.join(OUT, "yuz_v3_hepsi")
    bpy.ops.render.render(write_still=True)
    for ad in ("YanakCokme", "AgizYanGerilme", "KasCat", "BurunKirisma", "SacAyrilma", "CeneKayma", "AgizAcik"):
        kb[ad].value = 0.0
    sc.render.filepath = os.path.join(OUT, "yuz_v3_ham")
    bpy.ops.render.render(write_still=True)

    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, "kiz_jumpscare_v3.blend"), copy=True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, "kiz_final_v3.fbx"), use_selection=False,
                             object_types={'ARMATURE', 'MESH'}, use_mesh_modifiers=False,
                             mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False, path_mode='AUTO')
    print("MORPH FBX ->", os.path.getsize(os.path.join(OUT, "kiz_final_v3.fbx")))
