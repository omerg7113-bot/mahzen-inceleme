"""Kapi dis yuzu askiligi (buhurdan askisi). 14.12.
Calistir:  blender --background --python askilik_kit.py     (FBX: buhurdan/SM_Askilik.fbx)
Orijin = arkalik plakasinin merkezi (kapi yuzeyi). Kol, kapidan DISARI dogru Blender -Y yonunde uzanir
(FBX -> UE'de +Y olmasi beklenir; UE'de bounds ile dogrulanir). Buhurdan halkasi kolun y=0.115 m noktasina asilir (z=0).
Olcu: metre -> UE 100 cm/m. Tek materyal slotu: Pirinc (demir/kararmis metal).
"""
import bpy, bmesh, math, os
from mathutils import Matrix, Vector

bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete()
OUT = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/buhurdan"
os.makedirs(OUT, exist_ok=True)
S = -1.0                      # kol yonu (Blender -Y)

bm = bmesh.new()


def kutu(cx, cy, cz, sx, sy, sz):
    r = bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.transform(bm, matrix=Matrix.Translation((cx, cy, cz)) @ Matrix.Diagonal((sx, sy, sz, 1.0)), verts=r['verts'])


def tup(noktalar, r, seg=8):
    """Polyline boyunca tup (kapali uclu)."""
    halka = []
    for i, p in enumerate(noktalar):
        if i == 0:
            t = noktalar[1] - noktalar[0]
        elif i == len(noktalar) - 1:
            t = noktalar[-1] - noktalar[-2]
        else:
            t = noktalar[i + 1] - noktalar[i - 1]
        t.normalize()
        ref = Vector((1, 0, 0)) if abs(t.x) < 0.9 else Vector((0, 0, 1))
        u = t.cross(ref).normalized()
        v = t.cross(u).normalized()
        halka.append([bm.verts.new(p + (u * math.cos(2 * math.pi * j / seg) + v * math.sin(2 * math.pi * j / seg)) * r) for j in range(seg)])
    for i in range(len(halka) - 1):
        for j in range(seg):
            j2 = (j + 1) % seg
            bm.faces.new((halka[i][j], halka[i][j2], halka[i + 1][j2], halka[i + 1][j]))
    for ring in (halka[0], halka[-1]):
        bm.faces.new(ring if ring is halka[0] else list(reversed(ring)))


# arkalik plakasi (kapiya vidali) ve 4 vida basi
kutu(0, S * 0.005, 0, 0.060, 0.010, 0.150)
for sx in (-0.020, 0.020):
    for sz in (-0.055, 0.055):
        r = bmesh.ops.create_uvsphere(bm, u_segments=8, v_segments=5, radius=0.0075,
                                      matrix=Matrix.Translation((sx, S * 0.011, sz)))
# kol: plakadan disari
Y = lambda m: S * m
tup([Vector((0, Y(0.008), 0)), Vector((0, Y(0.060), 0)), Vector((0, Y(0.130), 0))], 0.0058)
# destek (diyagonal): plakanin alt kismindan kolun ortasina
tup([Vector((0, Y(0.008), -0.062)), Vector((0, Y(0.045), -0.040)), Vector((0, Y(0.085), -0.006))], 0.0040)
# uc kivrim: yukari ve geri (kol uzerinde yuzuk durur)
M = 14
yay = []
for i in range(M + 1):
    th = -math.pi / 2 + math.pi * 0.95 * i / M
    yay.append(Vector((0, Y(0.130 + 0.0185 * math.cos(th)), 0.0185 + 0.0185 * math.sin(th))))
tup(yay, 0.0055)
# kivrim ucuna kucuk top
r = bmesh.ops.create_uvsphere(bm, u_segments=8, v_segments=5, radius=0.0085,
                              matrix=Matrix.Translation((0, yay[-1].y, yay[-1].z)))

me = bpy.data.meshes.new("SM_Askilik")
bm.to_mesh(me)
bm.free()
ob = bpy.data.objects.new("SM_Askilik", me)
bpy.context.collection.objects.link(ob)
mat = bpy.data.materials.new("Pirinc")
ob.data.materials.append(mat)
for p in me.polygons:
    p.use_smooth = True
bpy.context.view_layer.objects.active = ob
ob.select_set(True)
ys = [v.co.y for v in me.vertices]
zs = [v.co.z for v in me.vertices]
print("BOUNDS m  y", round(min(ys), 4), round(max(ys), 4), " z", round(min(zs), 4), round(max(zs), 4), " tris", sum(len(p.vertices) - 2 for p in me.polygons))
bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, "SM_Askilik.fbx"), use_selection=True, object_types={'MESH'},
                         use_mesh_modifiers=False, mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False)
print("FBX tamam")
