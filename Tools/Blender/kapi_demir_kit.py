"""Eski demir hapishane kapisi (perçinli levha + kayis + parmaklikli goz penceresi). 05.12.
Calistir: blender --background --python kapi_demir_kit.py
Olcu/orijin kapi_kit.py ile ayni: dunya cm, aktor olcegi 0.45/0.40/0.38, mentese-alt kose orijin, Y kalinlik merkezli.
Hafif tutuldu (VRAM): Nanite yok, hasar subdiv yok, ~6k ucgen hedefi. Tek materyal slotu: Demir.
"""
import bpy, bmesh, math, os, random
from mathutils import Matrix, Vector

bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete()
OUT = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/kapi"
os.makedirs(OUT, exist_ok=True)
SX, SY, SZ = 0.45, 0.40, 0.38
W, H, T = 103.0, 209.0, 5.0
random.seed(11)

bm = bmesh.new()     # kutular (pah uygulanir)
bmr = bmesh.new()    # yuvarlak parcalar: silindir/perçin (pahsiz, hafif)


def box(cx, cy, cz, sx, sy, sz):
    m = Matrix.Translation((cx, cy, cz)) @ Matrix.Diagonal((sx, sy, sz, 1.0))
    bmesh.ops.create_cube(bm, size=1.0, matrix=m)


def cyl(cx, cy, cz, r, h, axis, seg=10):
    rot = {'z': Matrix.Identity(4), 'y': Matrix.Rotation(math.pi / 2, 4, 'X'), 'x': Matrix.Rotation(math.pi / 2, 4, 'Y')}[axis]
    bmesh.ops.create_cone(bmr, cap_ends=True, cap_tris=False, segments=seg, radius1=r, radius2=r, depth=h,
                          matrix=Matrix.Translation((cx, cy, cz)) @ rot)


def rivet(cx, cy, cz, r=1.0):
    bmesh.ops.create_uvsphere(bmr, u_segments=6, v_segments=3, radius=r, matrix=Matrix.Translation((cx, cy, cz)))


half = T / 2.0
PL = 3.2                      # ana levha kalinligi
# ---- ana levha: alt kisim tam, ust kisimda pencere acikligi ----
WZ0, WZ1 = 132.0, 188.0       # goz penceresi (parmaklikli) yuksekligi
WX0, WX1 = 24.0, W - 24.0     # pencere genisligi
box(W / 2, 0, WZ0 / 2, W, PL, WZ0)                       # alt levha
box(W / 2, 0, (WZ1 + H) / 2, W, PL, H - WZ1)             # ust levha
box(WX0 / 2, 0, (WZ0 + WZ1) / 2, WX0, PL, WZ1 - WZ0)     # pencere solu
box(W - (W - WX1) / 2, 0, (WZ0 + WZ1) / 2, W - WX1, PL, WZ1 - WZ0)  # pencere sagi

# ---- cerceve (kenar profili, her iki yuzde cikinti) ----
B = 5.0
for s in (1, -1):
    y = s * (PL / 2 + 0.6)
    box(B / 2, y, H / 2, B, 1.2, H)
    box(W - B / 2, y, H / 2, B, 1.2, H)
    box(W / 2, y, B / 2, W, 1.2, B)
    box(W / 2, y, H - B / 2, W, 1.2, B)
    # pencere cercevesi
    fw = 3.0
    box(W / 2, y, WZ0 - fw / 2, WX1 - WX0 + 2 * fw, 1.2, fw)
    box(W / 2, y, WZ1 + fw / 2, WX1 - WX0 + 2 * fw, 1.2, fw)
    box(WX0 - fw / 2, y, (WZ0 + WZ1) / 2, fw, 1.2, WZ1 - WZ0)
    box(WX1 + fw / 2, y, (WZ0 + WZ1) / 2, fw, 1.2, WZ1 - WZ0)

# ---- yatay kayislar (strap) ----
STRAPS = [22.0, 70.0, 118.0, 196.0]
for zc in STRAPS:
    for s in (1, -1):
        box(W / 2, s * (PL / 2 + 0.9), zc, W - 2 * B, 1.8, 8.0)

# ---- dikey takviye seritleri (alt levhada) ----
for xc in (W * 0.30, W * 0.50, W * 0.70):
    for s in (1, -1):
        box(xc, s * (PL / 2 + 0.5), (STRAPS[0] + STRAPS[2]) / 2 + 2, 4.0, 1.0, STRAPS[2] - STRAPS[0] - 8.0)

# ---- parmakliklar (yuvarlak cubuk, kalinlik ortasinda) ----
nb = 7
for i in range(nb):
    x = WX0 + (WX1 - WX0) * (i + 0.5) / nb
    cyl(x, 0, (WZ0 + WZ1) / 2, 1.05, WZ1 - WZ0 + 2.0, 'z', seg=10)
for zh in (WZ0 + 14.0, WZ1 - 14.0):
    box((WX0 + WX1) / 2, 0, zh, WX1 - WX0 + 2.0, 1.6, 2.4)

# ---- perçinler ----
for zc in STRAPS:
    for i in range(6):
        x = B + 6 + (W - 2 * B - 12) * i / 5.0
        for s in (1, -1):
            rivet(x, s * (PL / 2 + 1.8 + 0.2), zc + 2.8, 0.85)
            rivet(x, s * (PL / 2 + 1.8 + 0.2), zc - 2.8, 0.85)
for z in range(12, 205, 20):                            # kenar perçin sirasi
    for s in (1, -1):
        rivet(B / 2 + 0.1, s * (PL / 2 + 1.2 + 0.1), z, 0.8)
        rivet(W - B / 2 - 0.1, s * (PL / 2 + 1.2 + 0.1), z, 0.8)

# ---- kilit kutusu + anahtar deligi + cekme halkasi ----
KX, KZ = W - 17.0, 100.0
for s in (1, -1):
    box(KX, s * (PL / 2 + 1.4 + 1.6), KZ, 14.0, 3.2, 22.0)               # kilit govdesi
    cyl(KX, s * (PL / 2 + 1.4 + 3.2 + 0.2), KZ + 4.0, 1.6, 0.5, 'y', seg=12)   # anahtar deligi halkasi
    box(KX, s * (PL / 2 + 1.4 + 3.2 + 0.2), KZ + 1.4, 0.7, 0.5, 3.0)           # delik yarigi
    cyl(KX - 3.0, s * (PL / 2 + 1.4 + 3.2 + 3.0), KZ - 6.0, 1.1, 6.0, 'y', seg=10)  # halka tutacagi dikmesi
    box(KX - 3.0, s * (PL / 2 + 1.4 + 3.2 + 6.0), KZ - 6.0, 2.0, 2.0, 16.0)   # dikey cekme kolu
# kilit dili (serbest kenar)
box(W - 0.4, 0, KZ, 0.8, 3.2, 14.0)

# ---- surgu (sürgü) kolu, dikey kilit cubugu ----
for s in (1, -1):
    y = s * (PL / 2 + 1.8 + 1.2)
    box(W - 8.0, y, 40.0, 2.0, 2.4, 60.0)
    for zz in (18.0, 62.0):
        box(W - 8.0, y, zz, 7.0, 2.8, 4.0)

# ---- mentese kayislari (kalin) ----
for zh in (26.0, 104.0, 182.0):
    cyl(0.6, 0, zh, 1.7, 14.0, 'z', seg=12)
    for s in (1, -1):
        box(14.0, s * (PL / 2 + 1.8 + 0.4), zh, 28.0, 2.4, 9.0)
        rivet(26.0, s * (PL / 2 + 1.8 + 1.6), zh, 1.1)
        rivet(18.0, s * (PL / 2 + 1.8 + 1.6), zh, 1.1)

mat = bpy.data.materials.get("Demir") or bpy.data.materials.new("Demir")
me1 = bpy.data.meshes.new("Kapi_Demir")
bm.to_mesh(me1); bm.free()
me2 = bpy.data.meshes.new("Kapi_Demir_Yuvarlak")
bmr.to_mesh(me2); bmr.free()
for m_ in (me1, me2):
    m_.materials.append(mat)
ob = bpy.data.objects.new("Door", me1)
ob2 = bpy.data.objects.new("Door_r", me2)
for o_ in (ob, ob2):
    bpy.context.scene.collection.objects.link(o_)
bpy.context.view_layer.objects.active = ob
ob.select_set(True)
mod = ob.modifiers.new("Bv", 'BEVEL')
mod.width = 0.25
mod.segments = 1
mod.limit_method = 'ANGLE'
mod.angle_limit = math.radians(35)
bpy.ops.object.modifier_apply(modifier="Bv")
bpy.ops.object.select_all(action='DESELECT')
ob.select_set(True); ob2.select_set(True)
bpy.context.view_layer.objects.active = ob
bpy.ops.object.join()
bpy.ops.object.shade_smooth()
try:
    bpy.ops.object.shade_auto_smooth(angle=math.radians(40))
except Exception:
    pass

# ---- UV (kutu projeksiyonu, 1/80) + AO benzeri renk ----
bmj = bmesh.new(); bmj.from_mesh(ob.data)
uv = bmj.loops.layers.uv.get("UVMap") or bmj.loops.layers.uv.new("UVMap")
col = bmj.loops.layers.float_color.new("Col")
bmj.faces.ensure_lookup_table()
for f in bmj.faces:
    n = f.normal
    ax = max(range(3), key=lambda i: abs(n[i]))
    for l in f.loops:
        c = l.vert.co
        a, b = (c.y, c.z) if ax == 0 else (c.x, c.z) if ax == 1 else (c.x, c.y)
        l[uv].uv = (a / 80.0, b / 80.0)
        d = min(1.0, abs(c.y) / 5.0)
        ao = 0.55 + 0.45 * d
        l[col] = (ao, ao, ao, 1.0)
bmj.to_mesh(ob.data); bmj.free()

# dunya cm -> yerel (aktor olcegi tersi), metre; kalinlik merkezi orijinal kapiyla ayni (+5 cm yerel)
me = ob.data
for v in me.vertices:
    v.co = Vector((v.co.x / SX / 100.0, v.co.y / SY / 100.0 - 5.0 / 100.0, v.co.z / SZ / 100.0))
me.update()
xs = [v.co.x for v in me.vertices]; ys = [v.co.y for v in me.vertices]; zs_ = [v.co.z for v in me.vertices]
print("BOUNDS m  x", min(xs), max(xs), " y", min(ys), max(ys), " z", min(zs_), max(zs_),
      " tris", sum(len(p.vertices) - 2 for p in me.polygons))
bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, "Door_Demir.fbx"), use_selection=True, object_types={'MESH'},
                         use_mesh_modifiers=False, mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False,
                         colors_type='LINEAR')
print("FBX tamam")
