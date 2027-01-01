"""Cakmak (eski kasa anahtarinin yerini alan kucuk esya). 14.12.
Calistir:  blender --background --python cakmak_kit.py     (FBX: buhurdan/SM_Cakmak.fbx)
Gercek olcu: 3.8 x 1.3 cm taban, 5.7 cm boy (metre). Orijin = taban merkezi, Z yukari. Tek materyal slotu: Pirinc.
Kapali, hafif asinmis klasik benzin cakmagi: govde, mentese silindiri, kapak, ust kose halkasi, fitil bacasi (kapagin ustunden gorunmez, yalniz hacim).
"""
import bpy, bmesh, math, os
from mathutils import Matrix, Vector

bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete()
OUT = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/buhurdan"
os.makedirs(OUT, exist_ok=True)
bm = bmesh.new()


def kutu(cx, cy, cz, sx, sy, sz, bevel=0.0012):
    r = bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.transform(bm, matrix=Matrix.Translation((cx, cy, cz)) @ Matrix.Diagonal((sx, sy, sz, 1.0)), verts=r['verts'])
    if bevel > 0:
        kenarlar = list({e for v in r['verts'] for e in v.link_edges})
        bmesh.ops.bevel(bm, geom=kenarlar, offset=bevel, segments=2, affect='EDGES')


def silindir(cx, cy, cz, r, h, seg=14, eksen='Y'):
    rot = Matrix.Rotation(math.radians(90), 4, 'X') if eksen == 'Y' else Matrix.Identity(4)
    res = bmesh.ops.create_cone(bm, cap_ends=True, segments=seg, radius1=r, radius2=r, depth=h,
                                matrix=Matrix.Translation((cx, cy, cz)) @ rot)
    return res


W, D = 0.038, 0.013
GH, KH = 0.036, 0.021           # govde ve kapak yuksekligi
# govde (alt)
kutu(0, 0, GH / 2, W, D, GH)
# kapak (ust), govdenin ustunde ince bir aralikla
kutu(0, 0, GH + 0.0006 + KH / 2, W - 0.0006, D - 0.0006, KH)
# mentese silindiri (arka, kapak ile govde arasinda)
silindir(-W / 2 + 0.0015, 0, GH + 0.0003, 0.0021, D * 0.86)
# kapak ust ayrintisi: uc cizgi kabartma (yukaridan bakinca kapak ortasi ince bant)
kutu(0, 0, GH + 0.0006 + KH + 0.0003, W * 0.55, D * 0.5, 0.0009, bevel=0.0004)
# govde alt kaide bandi
kutu(0, 0, 0.0035, W + 0.0008, D + 0.0008, 0.0070, bevel=0.0006)

me = bpy.data.meshes.new("SM_Cakmak")
bm.to_mesh(me)
bm.free()
ob = bpy.data.objects.new("SM_Cakmak", me)
bpy.context.collection.objects.link(ob)
mat = bpy.data.materials.new("Pirinc")
ob.data.materials.append(mat)
for p in me.polygons:
    p.use_smooth = False
bpy.context.view_layer.objects.active = ob
ob.select_set(True)
xs = [v.co.x for v in me.vertices]
ys = [v.co.y for v in me.vertices]
zs = [v.co.z for v in me.vertices]
print("BOUNDS m x", round(min(xs), 4), round(max(xs), 4), " y", round(min(ys), 4), round(max(ys), 4),
      " z", round(min(zs), 4), round(max(zs), 4), " tris", sum(len(p.vertices) - 2 for p in me.polygons))
bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, "SM_Cakmak.fbx"), use_selection=True, object_types={'MESH'},
                         use_mesh_modifiers=False, mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False)
print("CAKMAK FBX tamam")
