"""Jumpscare yuzu: duzensiz disler + CeneKayma morph'u.

Girdi : kiz_jumpscare.blend (agiz protezi + AgizAcik shape key'li)
Cikti : kiz_final_v2.fbx, kiz_jumpscare_v2.blend, onizleme PNG'leri

Disler (Tooth_M.* slotu, iki sira) tek parca oldugu icin "dis basina" islem, dis
genisligi kadar x kutularina bolunerek yapilir: her kutu kendi boy / egim / sivrilik
carpanini alir. Diş eti hattinda (ust sira ustu, alt sira alti) vertexler yerinde kalir.
Alt sira, AgizAcik'te dondugu icin (shape key mutlak koordinat tutar) aynı dönüşüm
anahtara da uygulanir: tabandan anahtara olan 2B rijit donusum (yz duzleminde) kestirilir.
"""
import bpy, os, sys, math
import numpy as np
from mathutils import Vector

K = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender"
OUT = os.environ.get("YUZ_OUT", K)
TOHUM = 1310
DIS_GEN = 0.0073          # bir disin yaklasik genisligi (x)
BOY_SAPMA = float(os.environ.get('YUZ_BOY', 0.38))          # boy carpani 1 +/- BOY_SAPMA
EGIM = float(os.environ.get('YUZ_EGIM', 0.005))              # uc kaymasi (x), disin boyuna orantili
SIVRI_ORAN = float(os.environ.get('YUZ_SIVRI', 0.30))         # disin bu orani sivri
CENE_KAYMA_X = 0.016      # alt sira yana kayma

rng = np.random.default_rng(TOHUM)
mesh = max([o for o in bpy.data.objects if o.type == 'MESH'], key=lambda o: len(o.data.vertices))
me = mesh.data
mw = mesh.matrix_world
mwi = mw.inverted()
sk_agiz = me.shape_keys.key_blocks["AgizAcik"]
temel = me.shape_keys.key_blocks["Basis"]

ds = next(i for i, m in enumerate(me.materials) if m and m.name.startswith("Tooth_M"))
dis_v = np.array(sorted({v for p in me.polygons if p.material_index == ds for v in p.vertices}))
n = len(me.vertices)
Wb = np.array([tuple(mw @ temel.data[i].co) for i in dis_v])       # taban (dunya)
Wk = np.array([tuple(mw @ sk_agiz.data[i].co) for i in dis_v])     # AgizAcik (dunya)

fark = np.linalg.norm(Wk - Wb, axis=1)
alt = fark > 1e-5
ust = ~alt
print("YUZ dis vertex", len(dis_v), "alt", int(alt.sum()), "ust", int(ust.sum()))

# ---- 1) alt sira icin taban -> anahtar 2B rijit donusum (yz) ----
Pb, Pk = Wb[alt][:, 1:3], Wk[alt][:, 1:3]
cb, ck = Pb.mean(0), Pk.mean(0)
H = (Pb - cb).T @ (Pk - ck)
U, S, Vt = np.linalg.svd(H)
R = (U @ Vt).T if False else (Vt.T @ U.T)
if np.linalg.det(R) < 0:
    Vt[-1] *= -1
    R = Vt.T @ U.T
tx = float(np.mean(Wk[alt][:, 0] - Wb[alt][:, 0]))
hata = np.linalg.norm((Pb - cb) @ R.T + ck - Pk, axis=1).max()
print("YUZ alt sira donusumu: aci %.2f derece, kalan hata %.5f" % (math.degrees(math.atan2(R[1, 0], R[0, 0])), hata))

# ---- 2) duzensiz dis geometrisi ----
x = Wb[:, 0]
x0 = x.min()
kutu = np.floor((x - x0) / DIS_GEN).astype(int)
nk = kutu.max() + 1
# her sira icin bagimsiz rastgele parametreler
boy = {s: 1.0 + rng.uniform(-BOY_SAPMA, BOY_SAPMA, nk) for s in (0, 1)}
egim = {s: rng.uniform(-EGIM, EGIM, nk) for s in (0, 1)}
sivri = {s: rng.random(nk) < SIVRI_ORAN for s in (0, 1)}
sivri_boy = {s: rng.uniform(1.15, 1.55, nk) for s in (0, 1)}

Yeni = Wb.copy()
for sira, maske in ((0, ust), (1, alt)):
    z = Wb[maske, 2]
    dis_eti = z.max() if sira == 0 else z.min()           # diş eti hatti
    uzun = np.abs(z - dis_eti).max()
    idx = np.where(maske)[0]
    for j in idx:
        b = kutu[j]
        t = abs(Wb[j, 2] - dis_eti) / uzun                  # 0 = dis eti, 1 = uc
        f = boy[sira][b] * (sivri_boy[sira][b] if sivri[sira][b] else 1.0)
        Yeni[j, 2] = dis_eti + (Wb[j, 2] - dis_eti) * f
        merkez = x0 + (b + 0.5) * DIS_GEN
        # sivri disler uca dogru daralir
        if sivri[sira][b]:
            Yeni[j, 0] = merkez + (Wb[j, 0] - merkez) * (1.0 - 0.55 * t)
        Yeni[j, 0] += egim[sira][b] * t
print("YUZ dis kutusu:", nk, "boy aralik %.2f..%.2f" % (min(boy[0].min(), boy[1].min()), max(boy[0].max(), boy[1].max())))

# ---- 3) taban ve AgizAcik anahtarina yaz ----
YeniK = Yeni.copy()
YeniK[ust] = Yeni[ust]
Q = Yeni[alt][:, 1:3]
YeniK[alt, 1:3] = (Q - cb) @ R.T + ck
YeniK[alt, 0] = Yeni[alt, 0] + tx
for a, j in enumerate(dis_v):
    temel.data[j].co = mwi @ Vector(Yeni[a])
    sk_agiz.data[j].co = mwi @ Vector(YeniK[a])
# me.vertices[...].co taban ile ayni olmali
for a, j in enumerate(dis_v):
    me.vertices[j].co = temel.data[j].co.copy()

# ---- 4) CeneKayma: alt sira yana ----
ck_key = me.shape_keys.key_blocks.get("CeneKayma") or mesh.shape_key_add(name="CeneKayma", from_mix=False)
for i in range(n):
    ck_key.data[i].co = me.vertices[i].co.copy()
for a, j in enumerate(dis_v):
    if alt[a]:
        p = mw @ me.vertices[j].co
        ck_key.data[j].co = mwi @ Vector((p.x + CENE_KAYMA_X, p.y, p.z))
ck_key.value = 0.0
me.update()
print("YUZ shape keys:", [k.name for k in me.shape_keys.key_blocks])

if os.environ.get('YUZ_SADE'):
    print('YUZ sade mod: onizleme/cikti atlandi')
else:
    # ---- 5) onizleme: oyuncu kamerasi, agiz acik + cene kaymis ----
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
    kam.data.type = 'PERSP'
    kam.data.lens_unit = 'FOV'
    kam.data.angle = math.radians(90)
    kam.data.clip_start = 0.02
    kam_konum = Vector((0.0, 0.054 - 0.54, 3.478))
    kam.location = kam_konum
    kam.rotation_euler = (Vector((0.0, 0.054, 3.478)) - kam_konum).normalized().to_track_quat('-Z', 'Y').to_euler()
    sc.camera = kam
    sc.render.resolution_x, sc.render.resolution_y = 900, 506
    sk_agiz.value = 1.0
    ck_key.value = 0.7
    sc.render.filepath = os.path.join(OUT, "yuz_v2_acik")
    bpy.ops.render.render(write_still=True)
    sk_agiz.value = 0.0
    ck_key.value = 0.0

    # ---- 6) cikti ----
    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, "kiz_jumpscare_v2.blend"), copy=True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, "kiz_final_v2.fbx"), use_selection=False,
                             object_types={'ARMATURE', 'MESH'}, use_mesh_modifiers=False,
                             mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False, path_mode='AUTO')
    print("YUZ FBX ->", os.path.getsize(os.path.join(OUT, "kiz_final_v2.fbx")))
