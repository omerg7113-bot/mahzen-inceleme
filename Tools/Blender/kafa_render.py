"""Kafayi ortografik olarak render eder; agiz bolgesini gormek icin."""
import bpy, math, os
from mathutils import Vector

K = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender"


def sahne_kur(res=640):
    sc = bpy.context.scene
    sc.render.engine = 'BLENDER_WORKBENCH'
    sc.render.resolution_x = res
    sc.render.resolution_y = res
    sc.render.resolution_percentage = 100
    sc.render.film_transparent = False
    sh = sc.display.shading
    sh.light = 'STUDIO'
    sh.color_type = 'SINGLE'
    sh.single_color = (0.75, 0.72, 0.70)
    sh.show_cavity = True
    sh.cavity_type = 'BOTH'
    sh.curvature_ridge_factor = 1.0
    sh.curvature_valley_factor = 1.0


def render(ad, merkez, yon_deg, olcek=0.30):
    sc = bpy.context.scene
    kam = bpy.data.objects.get("KAM")
    if kam is None:
        cam_data = bpy.data.cameras.new("KAM")
        kam = bpy.data.objects.new("KAM", cam_data)
        sc.collection.objects.link(kam)
    kam.data.type = 'ORTHO'
    kam.data.ortho_scale = olcek
    r = math.radians(yon_deg)
    mesafe = 1.0
    kam.location = Vector(merkez) + Vector((math.sin(r) * mesafe, -math.cos(r) * mesafe, 0.0))
    kam.rotation_euler = (math.radians(90), 0, r)
    sc.camera = kam
    sc.render.filepath = os.path.join(K, ad)
    bpy.ops.render.render(write_still=True)
    print("render ->", sc.render.filepath + ".png")
