"""Elle duzenlenmis kiz_jumpscare.blend dosyasindan kiz_final.fbx uretir
ve oyuncu kamerasindan onizleme render'i alir."""
import bpy, os, sys, math
from mathutils import Vector

K = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender"
sys.path.append(K)
import kafa_render as kr

mesh = max([o for o in bpy.data.objects if o.type == 'MESH'], key=lambda o: len(o.data.vertices))
mw = mesh.matrix_world
print("NESNE:", mesh.name, len(mesh.data.vertices), "vertex", len(mesh.data.polygons), "poly")

# slot bazli olcu: agiz parcalari nereye gitmis
for i, m in enumerate(mesh.data.materials):
    idx = [p for p in mesh.data.polygons if p.material_index == i]
    if not idx:
        continue
    vs = {v for p in idx for v in p.vertices}
    P = [mw @ mesh.data.vertices[v].co for v in vs]
    mn = Vector((min(p.x for p in P), min(p.y for p in P), min(p.z for p in P)))
    mx = Vector((max(p.x for p in P), max(p.y for p in P), max(p.z for p in P)))
    print("SLOT %d %-26s poly %5d  x[%.3f..%.3f] y[%.3f..%.3f] z[%.3f..%.3f]" %
          (i, m.name if m else "-", len(idx), mn.x, mx.x, mn.y, mx.y, mn.z, mx.z))

sk = mesh.data.shape_keys.key_blocks.get("AgizAcik") if mesh.data.shape_keys else None
if sk:
    # morph gercekten hareket ediyor mu
    fark = max(((sk.data[i].co - mesh.data.vertices[i].co).length for i in range(len(mesh.data.vertices))), default=0.0)
    print("SHAPE KEY AgizAcik: en buyuk kayma %.4f" % fark)

# render
kr.sahne_kur(900)
bpy.context.scene.display.shading.color_type = 'TEXTURE'
if sk:
    sk.value = 1.0
kam_konum = Vector((0.0, 0.054 - 0.54, 3.478))
sc = bpy.context.scene
kam = bpy.data.objects.get("OYUNCU_KAM")
if kam is None:
    kam = bpy.data.objects.new("OYUNCU_KAM", bpy.data.cameras.new("OYUNCU_KAM"))
    sc.collection.objects.link(kam)
kam.data.type = 'PERSP'
kam.data.lens_unit = 'FOV'
kam.data.angle = math.radians(90)
kam.data.clip_start = 0.02
kam.location = kam_konum
kam.rotation_euler = (Vector((0.0, 0.054, 3.478)) - kam_konum).normalized().to_track_quat('-Z', 'Y').to_euler()
sc.camera = kam
sc.render.resolution_x, sc.render.resolution_y = 900, 506
sc.render.filepath = os.path.join(K, "elle_54")
bpy.ops.render.render(write_still=True)
print("render -> elle_54.png")
if sk:
    sk.value = 0.0

bpy.ops.export_scene.fbx(filepath=os.path.join(K, "kiz_final.fbx"), use_selection=False,
                         object_types={'ARMATURE', 'MESH'}, use_mesh_modifiers=False,
                         mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False,
                         path_mode='AUTO')
print("FBX ->", os.path.getsize(os.path.join(K, "kiz_final.fbx")))
