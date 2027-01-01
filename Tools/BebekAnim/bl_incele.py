"""Blender: cursed_doll.fbx'i incele ve onizleme render'i al.  blender -b --python bl_incele.py"""
import bpy, os, math, mathutils
D = r"C:\Users\KULLANICI\Documents\Unreal Projects\anaoyun\SourceAssets\BebekAnim"
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=os.path.join(D, 'cursed_doll.fbx'))
for o in [o for o in bpy.data.objects if o.name.startswith('UCX_')]: bpy.data.objects.remove(o, do_unlink=True)
meshler = [o for o in bpy.data.objects if o.type == 'MESH']
for o in meshler:
    bb = [o.matrix_world @ mathutils.Vector(c) for c in o.bound_box]
    mn = [min(v[i] for v in bb) for i in range(3)]; mx = [max(v[i] for v in bb) for i in range(3)]
    print('OBJE', o.name, 'tris', sum(len(p.vertices) - 2 for p in o.data.polygons), 'verts', len(o.data.vertices),
          'min', [round(x, 1) for x in mn], 'max', [round(x, 1) for x in mx], 'mat', [s.material.name if s.material else None for s in o.material_slots],
          'scale', tuple(round(x, 3) for x in o.scale), 'rot', tuple(round(x, 2) for x in o.rotation_euler))
RENK = {'Body': (0.9, 0.8, 0.7, 1), 'Hair': (0.1, 0.1, 0.9, 1), 'Asobige': (0.0, 1, 1, 1), 'Ribbon_Pink': (1, 0.1, 0.8, 1),
        'RosePink': (1, 0.0, 0.0, 1), 'Cloth': (0.2, 0.8, 0.2, 1), 'Decoration': (1, 0.9, 0.0, 1)}
for m in bpy.data.materials:
    m.diffuse_color = RENK.get(m.name.split('.')[0], (0.5, 0.5, 0.5, 1))
# render
sc = bpy.context.scene
sc.render.engine = 'BLENDER_WORKBENCH'
sc.display.shading.light = 'STUDIO'; sc.display.shading.color_type = 'MATERIAL'
sc.render.resolution_x, sc.render.resolution_y = 700, 800
allbb = [o.matrix_world @ mathutils.Vector(c) for o in meshler for c in o.bound_box]
mn = mathutils.Vector([min(v[i] for v in allbb) for i in range(3)]); mx = mathutils.Vector([max(v[i] for v in allbb) for i in range(3)])
mid = (mn + mx) / 2; boy = max(mx - mn)
cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); sc.camera = cam
cam.data.type = 'ORTHO'; cam.data.ortho_scale = boy * 1.15
for ad, yon in (('on', (0, -1, 0)), ('yan', (1, 0, 0)), ('arka', (0, 1, 0))):
    d = mathutils.Vector(yon)
    cam.location = mid + d * boy * 3
    cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    sc.render.filepath = os.path.join(D, 'cd_%s.png' % ad)
    bpy.ops.render.render(write_still=True)
print('BITTI')
