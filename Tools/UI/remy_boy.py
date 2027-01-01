# Remy portre render (Devour karakter karti): blender -b -P remy_portre.py -- <fbx> <cikti.png>
import bpy, sys, math
from mathutils import Vector
fbx, out = sys.argv[sys.argv.index('--')+1:][:2]
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=fbx)
meshes=[o for o in bpy.data.objects if o.type=='MESH']
arm=[o for o in bpy.data.objects if o.type=='ARMATURE']
# kafa kemigi konumu
bpy.context.scene.frame_set(1)
head=None
if arm:
    pb=arm[0].pose.bones.get('mixamorig:Head') or arm[0].pose.bones.get('Head')
    if pb: head=arm[0].matrix_world @ pb.head
if head is None:
    head=Vector((0,0,1.6))
print('KAFA',head)
sc=bpy.context.scene
# zemin (koyu kirmizi)
w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True
bg=w.node_tree.nodes['Background']; bg.inputs[0].default_value=(0.12,0.010,0.018,1); bg.inputs[1].default_value=1.0
sc.render.engine='BLENDER_EEVEE'
sc.render.resolution_x=700; sc.render.resolution_y=1100
sc.render.film_transparent=True
sc.view_settings.view_transform='Standard'
# kamera
cd=bpy.data.cameras.new('c'); cd.lens=85; cam=bpy.data.objects.new('c',cd); sc.collection.objects.link(cam); sc.camera=cam
import sys as _s
yon=Vector((0,-1,0))   # on yuz -Y'ye bakar varsayimi; asagida duzeltilir
cam.location=head+Vector((0,-11.5,-1.35)); 
d=(head+Vector((0,0,-1.35)))-cam.location
cam.rotation_euler=d.to_track_quat('-Z','Y').to_euler()
# isiklar
def isik(ad,loc,e,renk):
    l=bpy.data.lights.new(ad,'AREA'); l.energy=e; l.color=renk; l.size=1.5
    o=bpy.data.objects.new(ad,l); sc.collection.objects.link(o); o.location=head+Vector(loc)
    dd=head-o.location; o.rotation_euler=dd.to_track_quat('-Z','Y').to_euler()
isik('a',(-1.4,-1.6,0.6),120,(1,0.9,0.78)); isik('b',(1.6,-1.0,0.2),45,(0.8,0.85,1)); isik('c',(0.5,1.5,0.8),70,(1,0.5,0.45))
sc.render.image_settings.color_mode='RGBA'; sc.render.filepath=out; bpy.ops.render.render(write_still=True)
