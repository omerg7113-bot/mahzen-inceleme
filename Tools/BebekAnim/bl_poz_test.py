"""cursed_rig.blend'e test pozu ver ve render al: blender -b cursed_rig.blend --python bl_poz_test.py"""
import bpy, os, math, mathutils
D = r"C:\Users\KULLANICI\Documents\Unreal Projects\anaoyun\SourceAssets\BebekAnim"
bpy.ops.wm.open_mainfile(filepath=os.path.join(D, 'cursed_rig.blend'))
ao = bpy.data.objects['Armature']
bpy.context.view_layer.objects.active = ao
bpy.ops.object.mode_set(mode='POSE')
def rot(ad, x=0, y=0, z=0):
    pb = ao.pose.bones[ad]; pb.rotation_mode = 'XYZ'; pb.rotation_euler = (math.radians(x), math.radians(y), math.radians(z))
rot('upperarm_r', 0, 0, 100)      # sag kol yana/yukari
rot('lowerarm_r', 0, 0, 0)
rot('upperarm_l', 90, 0, 0)       # sol kol one
rot('head', 0, 0, 0); rot('neck_02', 25, 0, 40)
rot('spine_03', 20, 0, 0); rot('spine_01', 10, 0, 0)
rot('thigh_r', -40, 0, 0); rot('thigh_l', 30, 0, 0)
bpy.ops.object.mode_set(mode='OBJECT')
RENK = {'Body': (0.9, 0.8, 0.7, 1), 'Hair': (0.1, 0.1, 0.9, 1), 'Asobige': (0.0, 1, 1, 1), 'Ribbon_Pink': (1, 0.1, 0.8, 1),
        'RosePink': (1, 0.0, 0.0, 1), 'Cloth': (0.2, 0.8, 0.2, 1), 'Decoration': (1, 0.9, 0.0, 1)}
for m in bpy.data.materials: m.diffuse_color = RENK.get(m.name.split('.')[0], (0.5, 0.5, 0.5, 1))
sc = bpy.context.scene; sc.render.engine = 'BLENDER_WORKBENCH'
sc.display.shading.light = 'STUDIO'; sc.display.shading.color_type = 'MATERIAL'
sc.render.resolution_x, sc.render.resolution_y = 700, 800
cam = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); sc.collection.objects.link(cam); sc.camera = cam
cam.data.type = 'ORTHO'; cam.data.ortho_scale = 3.3
mid = mathutils.Vector((-0.2, 0, 1.35))
for ad, yon in (('on', (0, -1, 0)), ('yan', (1, 0, 0))):
    d = mathutils.Vector(yon); cam.location = mid + d * 8; cam.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
    sc.render.filepath = os.path.join(D, 'poz_%s.png' % ad); bpy.ops.render.render(write_still=True)
print('POZ_BITTI')
