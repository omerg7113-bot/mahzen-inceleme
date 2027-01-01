"""Kapi kasasi (soveli, baslik silmeli, taban bloklu). 03.11.
Calistir: blender --background --python kasa_kit.py
Yerel olcu = StarterContent/SM_DoorFrame ile ayni (x ±12.4 duvar kalinligi, y ±57 genislik, z 0..212; aktor olcegi 0.5/1.1/1.0).
Acik gecis: y ±45, z 0..200 (ayni). Orijin: taban-orta.
"""
import bpy, bmesh, math, os, random
from mathutils import Matrix, Vector

bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete()
OUT = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/kapi"
os.makedirs(OUT, exist_ok=True)
SX, SY, SZ = 0.5, 1.1, 1.0
random.seed(11)
bm = bmesh.new()
meta = []   # (face index, grain, offset)


def box(x0, x1, y0, y1, z0, z1, grain="v"):
    n0 = len(bm.faces)
    cx, cy, cz = (x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2
    m = Matrix.Translation((cx, cy, cz)) @ Matrix.Diagonal((x1 - x0, y1 - y0, z1 - z0, 1.0))
    bmesh.ops.create_cube(bm, size=1.0, matrix=m)
    bm.faces.ensure_lookup_table()
    off = (random.random() * 3.0, random.random() * 3.0)
    for f in bm.faces[n0:]:
        meta.append((f.index, grain, off))


# ---- ic astar (jamb) ----
for s in (-1, 1):
    box(-10.8, 10.8, *sorted((s * 45.0, s * 48.6)), 0.0, 200.0, "v")
box(-10.8, 10.8, -48.6, 48.6, 200.0, 203.6, "h")

for f in (-1, 1):
    def X(a, b): return tuple(sorted((f * a, f * b)))
    for s in (-1, 1):
        # sove: arka bant, orta basamak, dis boncuk
        box(*X(10.8, 11.6), *sorted((s * 46.0, s * 57.0)), 0.0, 200.0, "v")
        box(*X(11.6, 12.1), *sorted((s * 47.6, s * 55.6)), 13.0, 200.0, "v")
        box(*X(12.1, 12.9), *sorted((s * 46.0, s * 48.6)), 13.0, 200.0, "v")
        # taban blogu
        box(*X(10.8, 13.4), *sorted((s * 45.5, s * 57.6)), 0.0, 13.5, "v")
    # basliq (kafa) silmesi
    box(*X(10.8, 11.6), -57.0, 57.0, 200.0, 212.0, "h")
    box(*X(11.6, 12.1), -55.6, 55.6, 201.0, 210.5, "h")
    box(*X(12.1, 12.9), -48.6, 48.6, 200.0, 202.6, "h")
    box(*X(10.8, 13.4), -58.0, 58.0, 210.4, 213.0, "h")      # korniş
    box(*X(12.9, 14.0), -58.4, 58.4, 212.6, 214.0, "h")

uv = bm.loops.layers.uv.new("UVMap")
col = bm.loops.layers.float_color.new("Col")
bm.faces.ensure_lookup_table()
for (fi, grain, off) in meta:
    face = bm.faces[fi]
    n = face.normal
    ax = max(range(3), key=lambda i: abs(n[i]))
    for l in face.loops:
        c = l.vert.co
        wx, wy, wz = c.x * SX, c.y * SY, c.z * SZ           # dunya olcegi
        if grain == 'v':
            a, b = wz, (wx if ax == 1 else wy)
        else:
            a, b = wy, (wz if ax != 2 else wx)
        l[uv].uv = ((a + off[0] * 40) / 80.0, (b + off[1] * 40) / 80.0)
        depth = min(1.0, max(0.0, (abs(c.x) - 10.8) / 2.1))
        ao = 0.55 + 0.45 * depth
        l[col] = (ao, 0.0, 0.0, 1.0)

me = bpy.data.meshes.new("Kasa_Yeni")
bm.to_mesh(me)
bm.free()
me.materials.append(bpy.data.materials.get("Boya") or bpy.data.materials.new("Boya"))
ob = bpy.data.objects.new("SM_DoorFrame", me)
bpy.context.scene.collection.objects.link(ob)
bpy.context.view_layer.objects.active = ob
ob.select_set(True)

mod = ob.modifiers.new("Bv", 'BEVEL')
mod.width = 0.28
mod.segments = 2
mod.limit_method = 'ANGLE'
mod.angle_limit = math.radians(30)
bpy.ops.object.modifier_apply(modifier="Bv")
bpy.ops.object.shade_smooth()

# ---- gercek hasar: siklastir, oyuk/centik, maskeler, UV ----
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hasar
bm2 = bmesh.new(); bm2.from_mesh(ob.data)
hasar.subdiv(bm2, 6.0)
depth = hasar.displace(bm2, seed=5, warp=0.12, dent=0.35, scratch=0.22)
hasar.paint_colors(bm2, depth, lambda c: 0.55 + 0.45 * min(1.0, max(0.0, (abs(c.x) - 10.8) / 2.1)), 40.0, hand=None)
uv2 = bm2.loops.layers.uv.get("UVMap")
for f in bm2.faces:
    n = f.normal
    ax = max(range(3), key=lambda i: abs(n[i]))
    cz = sum(l.vert.co.z for l in f.loops) / len(f.loops)
    for l in f.loops:
        c = l.vert.co
        wx, wy, wz = c.x * SX, c.y * SY, c.z * SZ
        if cz > 200.0:
            a_, b_ = wy, (wz if ax != 2 else wx)
        else:
            a_, b_ = wz, (wx if ax == 1 else wy)
        l[uv2].uv = (a_ / 80.0, b_ / 80.0)
bm2.to_mesh(ob.data); bm2.free()

me = ob.data
for v in me.vertices:
    v.co = Vector((v.co.x / 100.0, v.co.y / 100.0, v.co.z / 100.0))   # cm -> m (UE'de 1:1 cm)
me.update()
xs = [v.co.x for v in me.vertices]; ys = [v.co.y for v in me.vertices]; zs = [v.co.z for v in me.vertices]
print("BOUNDS m x", min(xs), max(xs), "y", min(ys), max(ys), "z", min(zs), max(zs), "tris", sum(len(p.vertices) - 2 for p in me.polygons))
ca = me.color_attributes.get('Col')
print("RENK", [(c.name, c.domain, c.data_type) for c in me.color_attributes])
me.color_attributes.active_color = ca
me.color_attributes.render_color_index = list(me.color_attributes).index(ca)
bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, "SM_DoorFrame.fbx"), use_selection=True, object_types={'MESH'},
                         use_mesh_modifiers=False, mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False,
                         colors_type='LINEAR')
print("FBX tamam")
