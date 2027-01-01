"""Yeni ic mekan kapisi (alti panelli, pirinc kulp/mentese). 03.11.
Calistir: blender --background --python kapi_kit.py
Olcu: dunya cm olarak tasarlanir (kapi aktoru olcegi 0.45/0.40/0.38), sonda yerel olcege cevrilir.
Orijin: mentese-alt kose. X = genislik (0..103 cm dunya), Z = yukseklik, kalinlik Y merkezli (+5 cm yerel ofset).
"""
import bpy, bmesh, math, os, random
from mathutils import Matrix, Vector

bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete()
OUT = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/kapi"
os.makedirs(OUT, exist_ok=True)
SX, SY, SZ = 0.45, 0.40, 0.38          # aktor olcegi
W, H, T = 103.0, 209.0, 5.0            # dunya cm: genislik, yukseklik, kalinlik
YOFF = 5.0 / 0.40                      # orijinal kapinin kalinlik merkezi (yerel cm) -> dunya cm
random.seed(7)
MATS = ["Ahsap", "Pirinc"]

bm = bmesh.new()
cl = bm.loops.layers  # katmanlar finish'te
meta = []   # her yuz grubu icin (yuz sayisi araligi, mat, grain, ofset)


def box(cx, cy, cz, sx, sy, sz, mat="Ahsap", grain="v"):
    n0 = len(bm.faces)
    m = Matrix.Translation((cx, cy, cz)) @ Matrix.Diagonal((sx, sy, sz, 1.0))
    bmesh.ops.create_cube(bm, size=1.0, matrix=m)
    bm.faces.ensure_lookup_table()
    off = (random.random() * 3.0, random.random() * 3.0)
    for f in bm.faces[n0:]:
        f.material_index = MATS.index(mat)
        meta.append((f.index, grain, off))


def cyl(cx, cy, cz, r, h, axis, mat="Pirinc", seg=20):
    n0 = len(bm.faces)
    rot = {'z': Matrix.Identity(4), 'y': Matrix.Rotation(math.pi / 2, 4, 'X'), 'x': Matrix.Rotation(math.pi / 2, 4, 'Y')}[axis]
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=seg, radius1=r, radius2=r, depth=h,
                          matrix=Matrix.Translation((cx, cy, cz)) @ rot)
    bm.faces.ensure_lookup_table()
    for f in bm.faces[n0:]:
        f.material_index = MATS.index(mat)
        meta.append((f.index, 'b', (0, 0)))


def sph(cx, cy, cz, r, mat="Pirinc"):
    n0 = len(bm.faces)
    bmesh.ops.create_uvsphere(bm, u_segments=24, v_segments=14, radius=r, matrix=Matrix.Translation((cx, cy, cz)))
    bm.faces.ensure_lookup_table()
    for f in bm.faces[n0:]:
        f.material_index = MATS.index(mat)
        meta.append((f.index, 'b', (0, 0)))


# ---- iskelet ----
half = T / 2.0
box(W / 2, 0, H / 2, W, 3.0, H, grain="v")                           # arka dolgu (oluklarda gorunur)
STILE, CSTILE = 13.0, 10.0
rails = [(24.0), (10.0), (10.0), (13.0)]                            # alt, orta2, orta1, ust
hs = [52.0, 38.0, 62.0]                                              # panel yukseklikleri: alt, orta, ust
z = 0.0
zs = []                                                              # (z0, z1) panel acikliklari
for i in range(3):
    z += rails[i]
    zs.append((z, z + hs[i]))
    z += hs[i]
assert abs(z + rails[3] - H) < 0.01, z + rails[3]
pw = (W - 2 * STILE - CSTILE) / 2.0
cols = [(STILE, STILE + pw), (STILE + pw + CSTILE, W - STILE)]

# soyunlar (stile) ve raylar (rail): tam kalinlik
box(STILE / 2, 0, H / 2, STILE, T, H, grain="v")
box(W - STILE / 2, 0, H / 2, STILE, T, H, grain="v")
box(W / 2, 0, H / 2, CSTILE, T, H, grain="v")
zc = 0.0
for i in range(4):
    r = rails[i]
    box(W / 2, 0, zc + r / 2, W, T, r, grain="h")
    if i < 3:
        zc += r + hs[i]

# kabartmali paneller + cita (sticking)
for (z0, z1) in zs:
    for (x0, x1) in cols:
        cxm, czm = (x0 + x1) / 2, (z0 + z1) / 2
        pwid, phei = x1 - x0, z1 - z0
        # dis basamak (pah)
        box(cxm, 0, czm, pwid - 1.0, 3.4, phei - 1.0, grain="v")
        # ic yukselen alan
        box(cxm, 0, czm, pwid - 7.0, 4.3, phei - 7.0, grain="v")
        # acikligi cevreleyen ince profil (ovolo)
        e = 1.1
        box(cxm, 0, z0 + e / 2, pwid, 5.5, e, grain="h")
        box(cxm, 0, z1 - e / 2, pwid, 5.5, e, grain="h")
        box(x0 + e / 2, 0, czm, e, 5.5, phei, grain="v")
        box(x1 - e / 2, 0, czm, e, 5.5, phei, grain="v")

# ---- pirinc donanim ----
KX, KZ = W - 9.0, 100.0
for s in (1, -1):
    cyl(KX, s * (half + 0.35), KZ, 3.1, 0.7, 'y')            # gul (rose)
    cyl(KX, s * (half + 0.7 + 2.2), KZ, 0.95, 4.4, 'y')      # boyun
    sph(KX, s * (half + 0.7 + 4.4 + 1.2), KZ, 2.8)           # topuz
    box(KX, s * (half + 0.15), KZ - 20.0, 3.6, 0.3, 11.0, mat="Pirinc")  # anahtar deligi plakasi
    cyl(KX, s * (half + 0.42), KZ - 18.0, 0.55, 0.2, 'y', seg=12)
    cyl(KX, s * (half + 0.42), KZ - 21.5, 0.3, 0.2, 'y', seg=10)
for zh in (26.0, 104.0, 182.0):                               # menteseler
    cyl(0.6, 0, zh, 1.2, 13.0, 'z', seg=14)
    for s in (1, -1):
        box(3.8, s * (half + 0.15), zh, 6.5, 0.3, 13.0, mat="Pirinc")
box(W - 0.2, 0, 100.0, 0.5, 3.6, 16.0, mat="Pirinc")         # dil plakasi (serbest kenar)

# ---- UV + dikey renk (ao) ----
uv = bm.loops.layers.uv.new("UVMap")
col = bm.loops.layers.float_color.new("Col")
bm.faces.ensure_lookup_table()
for (fi, grain, off) in meta:
    f = bm.faces[fi]
    n = f.normal
    ax = max(range(3), key=lambda i: abs(n[i]))
    for l in f.loops:
        c = l.vert.co
        if grain == 'v':
            a, b = c.z, (c.x if ax == 1 else c.y if ax == 0 else c.x)
        elif grain == 'h':
            a, b = c.x, (c.z if ax != 2 else c.y)
        else:
            a, b = (c.y, c.z) if ax == 0 else (c.x, c.z) if ax == 1 else (c.x, c.y)
        l[uv].uv = ((a + off[0] * 40) / 80.0, (b + off[1] * 40) / 80.0)
        d = abs(c.y) / 2.8
        ao = min(1.0, 0.50 + 0.50 * min(1.0, d))
        l[col] = (ao, ao, ao, 1.0)

me = bpy.data.meshes.new("Kapi_Yeni")
bm.to_mesh(me)
bm.free()
for m in MATS:
    me.materials.append(bpy.data.materials.get(m) or bpy.data.materials.new(m))
ob = bpy.data.objects.new("Door", me)
bpy.context.scene.collection.objects.link(ob)
bpy.context.view_layer.objects.active = ob
ob.select_set(True)

# pah (bevel) dunya olceginde
mod = ob.modifiers.new("Bv", 'BEVEL')
mod.width = 0.22
mod.segments = 2
mod.limit_method = 'ANGLE'
mod.angle_limit = math.radians(30)
bpy.ops.object.modifier_apply(modifier="Bv")
bpy.ops.object.shade_smooth()
try:
    bpy.ops.object.shade_auto_smooth(angle=math.radians(35))
except Exception:
    pass

# ---- gercek hasar: siklastir, oyuk/centik/egrilik, maskeler, UV ----
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hasar
bm2 = bmesh.new(); bm2.from_mesh(ob.data)
hasar.subdiv(bm2, 7.0)
depth = hasar.displace(bm2, seed=3, warp=0.35, dent=0.55, scratch=0.30)
hasar.paint_colors(bm2, depth, lambda c: min(1.0, 0.50 + 0.50 * min(1.0, abs(c.y) / 2.8)), 35.0, hand=(KX, KZ, 16.0))
uv2 = bm2.loops.layers.uv.get("UVMap")
RAIL_ZS = [(0.0, 24.0), (76.0, 86.0), (124.0, 134.0), (196.0, 209.0)]
for f in bm2.faces:
    n = f.normal
    ax = max(range(3), key=lambda i: abs(n[i]))
    cz = sum(l.vert.co.z for l in f.loops) / len(f.loops)
    brass = f.material_index == 1
    horiz = any(a <= cz <= b for a, b in RAIL_ZS)
    for l in f.loops:
        c = l.vert.co
        if brass:
            a_, b_ = (c.y, c.z) if ax == 0 else (c.x, c.z) if ax == 1 else (c.x, c.y)
        elif horiz:
            a_, b_ = c.x, (c.z if ax != 2 else c.y)
        else:
            a_, b_ = c.z, (c.x if ax == 1 else c.y)
        l[uv2].uv = (a_ / 80.0, b_ / 80.0)
bm2.to_mesh(ob.data); bm2.free()

# dunya cm -> yerel (aktor olcegi tersi) ve metre
me = ob.data
for v in me.vertices:
    v.co = Vector((v.co.x / SX / 100.0, (v.co.y / SY + 0.0) / 100.0 - 0.0, v.co.z / SZ / 100.0))
# kalinlik merkezini orijinal kapiyla ayni yere tasi (+5 cm yerel, FBX'te Y donuyor -> Blender -Y)
for v in me.vertices:
    v.co.y -= 5.0 / 100.0
me.update()
xs = [v.co.x for v in me.vertices]; ys = [v.co.y for v in me.vertices]; zs_ = [v.co.z for v in me.vertices]
print("BOUNDS m  x", min(xs), max(xs), " y", min(ys), max(ys), " z", min(zs_), max(zs_), " tris", sum(len(p.vertices) - 2 for p in me.polygons))
ca = me.color_attributes.get('Col')
print("RENK", [(c.name, c.domain, c.data_type) for c in me.color_attributes])
me.color_attributes.active_color = ca
me.color_attributes.render_color_index = list(me.color_attributes).index(ca)
bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, "Door.fbx"), use_selection=True, object_types={'MESH'},
                         use_mesh_modifiers=False, mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False,
                         colors_type='LINEAR')
print("FBX tamam")
