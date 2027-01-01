"""Paslı sanayi/hapis kapısı (taranmış kanat dokusuyla). 05.12.
Calistir: blender --background --python kapi_pas_kit.py
Doku: Tools/Kapi/T_Kapi_Pas_BC.png (Dirty_plaster_wall_with_rusty_door atlasindan sol kanat, 1024x2048).
Olcu/orijin kapi_kit.py ile ayni: dunya cm (aktor olcegi 0.45/0.40/0.38), mentese-alt kose orijin, Y kalinlik merkezli, +5 cm yerel ofset.
Hafif: ~1.5k ucgen, tek materyal slotu "Pas".
UV: on yuz (x/W, z/H); arka yuz aynali (1-x/W); kenarlar kanat kenar seridi (u=0.012).
"""
import bpy, bmesh, math, os
from mathutils import Matrix, Vector

bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete()
OUT = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/kapi"
os.makedirs(OUT, exist_ok=True)
SX, SY, SZ = 0.45, 0.40, 0.38
W, H, T = 103.0, 209.0, 5.0
half = T / 2.0

bm = bmesh.new()    # kutular (pah)
bmr = bmesh.new()   # silindirler (pahsiz)


def box(cx, cy, cz, sx, sy, sz):
    bmesh.ops.create_cube(bm, size=1.0, matrix=Matrix.Translation((cx, cy, cz)) @ Matrix.Diagonal((sx, sy, sz, 1.0)))


def cyl(cx, cy, cz, r, h, axis, seg=12):
    rot = {'z': Matrix.Identity(4), 'y': Matrix.Rotation(math.pi / 2, 4, 'X'), 'x': Matrix.Rotation(math.pi / 2, 4, 'Y')}[axis]
    bmesh.ops.create_cone(bmr, cap_ends=True, cap_tris=False, segments=seg, radius1=r, radius2=r, depth=h,
                          matrix=Matrix.Translation((cx, cy, cz)) @ rot)


# ---- levha ----
box(W / 2, 0, H / 2, W, T, H)

# ---- cikinti: kenar cercevesi + panel ara kayislari (dokudaki dikisle ayni yerde) ----
PR = 0.5                                   # cikinti miktari (cm)
RZ = [46.4, 126.2]                         # panel ara kayislari (atlas dikey ters: dokudaki dikisle ayni yer)
for s in (1, -1):
    y = s * (half + PR / 2)
    for z in RZ:
        box(W / 2, y, z, W - 4.0, PR, 2.4)
    box(2.0, y, H / 2, 3.0, PR, H - 2.0)
    box(W - 2.0, y, H / 2, 3.0, PR, H - 2.0)
    box(W / 2, y, 3.0, W - 2.0, PR, 4.0)
    box(W / 2, y, H - 2.0, W - 2.0, PR, 3.0)

# ---- kulp (dikey tutacak, iki yuzde) + kilit plakasi ----
KX = W - 11.0
for s in (1, -1):
    yb = s * (half + PR)
    box(KX, yb + s * 0.6, 100.0, 7.0, 1.2, 22.0)               # plaka
    box(KX, yb + s * 3.2, 100.0, 2.4, 2.4, 20.0)               # tutacak
    box(KX, yb + s * 1.4, 92.0, 2.4, 2.4, 4.0)
    box(KX, yb + s * 1.4, 108.0, 2.4, 2.4, 4.0)
box(W - 0.4, 0, 100.0, 0.8, 3.2, 14.0)                          # dil (serbest kenar)

# ---- menteseler ----
for zh in (26.0, 104.0, 182.0):
    cyl(0.6, 0, zh, 1.7, 14.0, 'z')
    for s in (1, -1):
        box(9.0, s * (half + PR + 0.5), zh, 18.0, 1.0, 8.0)

# ---- birlestir ----
mat = bpy.data.materials.get("Pas") or bpy.data.materials.new("Pas")
me1 = bpy.data.meshes.new("Kapi_Pas"); bm.to_mesh(me1); bm.free()
me2 = bpy.data.meshes.new("Kapi_Pas_r"); bmr.to_mesh(me2); bmr.free()
for m_ in (me1, me2):
    m_.materials.append(mat)
ob = bpy.data.objects.new("Door", me1)
ob2 = bpy.data.objects.new("Door_r", me2)
for o_ in (ob, ob2):
    bpy.context.scene.collection.objects.link(o_)
bpy.context.view_layer.objects.active = ob
ob.select_set(True)
mod = ob.modifiers.new("Bv", 'BEVEL')
mod.width = 0.3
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

# ---- UV ----
bmj = bmesh.new(); bmj.from_mesh(ob.data)
uv = bmj.loops.layers.uv.get("UVMap") or bmj.loops.layers.uv.new("UVMap")
bmj.faces.ensure_lookup_table()
for f in bmj.faces:
    n = f.normal
    ay = abs(n.y)
    for l in f.loops:
        c = l.vert.co
        v = 1.0 - max(0.0, min(1.0, c.z / H))      # atlas dikey ters saklaniyor: orijinalde 33'lu acik paneller USTTE
        if ay > 0.6:
            u_ = c.x / W
            if n.y > 0:          # +Y yuzu disaridan bakinca x ters akar: aynala (stensil yazisi dogru okunsun)
                u_ = 1.0 - u_
            l[uv].uv = (max(0.0, min(1.0, u_)), v)
        else:
            l[uv].uv = (0.012, v)
bmj.to_mesh(ob.data); bmj.free()

# ---- dunya cm -> yerel, metre; kalinlik merkezi orijinal kapiyla ayni ----
me = ob.data
for v in me.vertices:
    v.co = Vector((v.co.x / SX / 100.0, v.co.y / SY / 100.0 - 5.0 / 100.0, v.co.z / SZ / 100.0))
me.update()
xs = [v.co.x for v in me.vertices]; ys = [v.co.y for v in me.vertices]; zs_ = [v.co.z for v in me.vertices]
print("BOUNDS m  x", min(xs), max(xs), " y", min(ys), max(ys), " z", min(zs_), max(zs_),
      " tris", sum(len(p.vertices) - 2 for p in me.polygons))
bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, "Door_Pas.fbx"), use_selection=True, object_types={'MESH'},
                         use_mesh_modifiers=False, mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False,
                         colors_type='LINEAR')
print("FBX tamam")
