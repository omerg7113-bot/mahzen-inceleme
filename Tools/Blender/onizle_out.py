"""out/ klasorundeki parcalari tek sahnede (parca basina renk) cizer. blender -b -P onizle_out.py -- banyo"""
import bpy, os, sys, glob, colorsys
from mathutils import Vector
KOK = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/SourceAssets/MobilyaBolme"
ad = sys.argv[sys.argv.index("--") + 1]
bpy.ops.wm.read_factory_settings(use_empty=True)
objs = []
for i, f in enumerate(sorted(glob.glob(KOK + "/out/" + ad + "_*.fbx"))):
    bpy.ops.import_scene.fbx(filepath=f)
    yeni = [o for o in bpy.context.selected_objects if o.type == "MESH"]
    for o in yeni:
        r, g, b = colorsys.hsv_to_rgb((i * 0.31) % 1, 0.7, 0.95)
        m = bpy.data.materials.new("m%d" % i); m.diffuse_color = (r, g, b, 1)
        o.data.materials.clear(); o.data.materials.append(m)
        objs.append(o)
ks = [o.matrix_world @ Vector(c) for o in objs for c in o.bound_box]
mn = Vector((min(k.x for k in ks), min(k.y for k in ks), min(k.z for k in ks)))
mx = Vector((max(k.x for k in ks), max(k.y for k in ks), max(k.z for k in ks)))
mer = (mn + mx) / 2; yar = (mx - mn).length / 2
sc = bpy.context.scene
sc.render.engine = "BLENDER_WORKBENCH"; sc.display.shading.color_type = "MATERIAL"; sc.display.shading.light = "STUDIO"
sc.render.resolution_x, sc.render.resolution_y = 900, 700
sc.world = bpy.data.worlds.new("w"); sc.world.color = (0.2, 0.2, 0.22)
for gad, yon in (("capraz", (1, -1, 0.7)), ("capraz2", (1, 1, 0.7)), ("on", (1, 0, 0.1))):
    cam = bpy.data.cameras.new("c"); cam.type = "ORTHO"; cam.ortho_scale = yar * 2.3
    co = bpy.data.objects.new("c", cam); sc.collection.objects.link(co)
    d = Vector(yon).normalized(); co.location = mer + d * yar * 6
    co.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler(); sc.camera = co
    sc.render.filepath = "%s/onizleme/out_%s_%s.png" % (KOK, ad, gad)
    bpy.ops.render.render(write_still=True); bpy.data.objects.remove(co)
