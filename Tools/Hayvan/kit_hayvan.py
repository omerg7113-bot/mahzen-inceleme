"""Ucan karga (govde + tek kanat) ve zincir halkasi. blender --background --python kit_hayvan.py
Olculer UE cm; karga +Y'ye bakar (indirilen hayvan modelleriyle ayni)."""
import math
import os
import bpy
import bmesh
from mathutils import Vector

CIKTI = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Saved", "Hayvanlar", "fbx"))
os.makedirs(CIKTI, exist_ok=True)


def yaz(ad, yuzler, mat):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    mesh = bpy.data.meshes.new(ad)
    bm = bmesh.new()
    for pts in yuzler:
        vs = [bm.verts.new((p[0] / 100.0, -p[1] / 100.0, p[2] / 100.0)) for p in pts]
        vs.reverse()
        bm.faces.new(vs)
    bm.to_mesh(mesh)
    bm.free()
    ob = bpy.data.objects.new(ad, mesh)
    bpy.context.collection.objects.link(ob)
    mesh.materials.append(bpy.data.materials.new(mat))
    bpy.ops.export_scene.fbx(filepath=os.path.join(CIKTI, ad + ".fbx"), mesh_smooth_type="FACE", add_leaf_bones=False)
    print("KH", ad, len(mesh.polygons))


def tup(y0, y1, r0, r1, z0, z1, n=8):
    a = [(math.cos(i * 2 * math.pi / n) * r0, y0, z0 + math.sin(i * 2 * math.pi / n) * r0) for i in range(n)]
    b = [(math.cos(i * 2 * math.pi / n) * r1, y1, z1 + math.sin(i * 2 * math.pi / n) * r1) for i in range(n)]
    return [[a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]] for i in range(n)]


# govde: kuyruk -> gogus -> bas -> gaga
g = []
g += tup(-14, -6, 1.2, 5.0, 0, 0)
g += tup(-6, 5, 5.0, 6.0, 0, 0.5)
g += tup(5, 11, 6.0, 3.0, 0.5, 2.0)
g += tup(11, 15, 3.0, 3.8, 2.0, 3.0)
g += tup(15, 18, 3.8, 1.8, 3.0, 3.0)
g += tup(18, 24, 1.8, 0.2, 3.0, 1.8, 5)
g += [[(-2, -12, 0), (-8, -27, -1), (0, -24, -1)], [(-2, -12, 0), (0, -24, -1), (2, -12, 0)], [(2, -12, 0), (0, -24, -1), (8, -27, -1)]]
yaz("DM_KargaGovde", g, "MD_Black")

# sag kanat: kok (0,0,0), +X'e uzanir; kenarda ayrik tuyler
k = [[(0, 6, 0), (16, 8, 0.8), (14, -7, 0.4), (0, -6, 0)],
     [(16, 8, 0.8), (32, 4, 1.0), (28, -8, 0.4), (14, -7, 0.4)]]
for i, (uc, geri) in enumerate(((48, 2), (47, -3), (43, -8), (38, -12), (31, -13))):
    k.append([(30 - i * 3, 4 - i * 3, 0.8), (uc, geri, 0.6), (28 - i * 3, 0.5 - i * 3, 0.6)])
for i in range(6):
    x = 2 + i * 4.4
    k.append([(x, -6 - i * 0.2, 0.2), (x + 5, -13 - i * 0.5, -0.2), (x + 4.6, -6.4, 0.2)])
yaz("DM_KargaKanat", k, "MD_Black")

# zincir halkasi: X boyunca 9 cm uzun oval
h = []
n, m = 12, 5
halka = []
for i in range(n):
    a = i * 2 * math.pi / n
    merkez = Vector((math.cos(a) * 4.4, math.sin(a) * 2.6, 0))
    dis = Vector((math.cos(a), math.sin(a), 0)).normalized()
    halka.append([merkez + dis * math.cos(j * 2 * math.pi / m) * 0.75 + Vector((0, 0, math.sin(j * 2 * math.pi / m) * 0.75)) for j in range(m)])
for i in range(n):
    for j in range(m):
        h.append([tuple(halka[i][j]), tuple(halka[(i + 1) % n][j]), tuple(halka[(i + 1) % n][(j + 1) % m]), tuple(halka[i][(j + 1) % m])])
yaz("DM_Halka", h, "MD_Rust")
print("KH BITTI")
