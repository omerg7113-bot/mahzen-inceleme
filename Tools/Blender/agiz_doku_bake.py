"""Agiz boslugu (M_Agiz_Ici) icin et dokusu bake eder ve FBX'i gunceller.

Adimlar:
  1) kiz_jumpscare.blend acilir (kullanicinin elle duzenledigi hali korunur)
  2) SADECE agiz boslugu poligonlarina smart UV acilir (diger slotlara dokunulmaz)
  3) bake icin gecici bir kopya nesne uretilir (sadece bosluk poligonlari kalir),
     boylece govde/dis poligonlari ayni dokuyu ezmez
  4) prosedurel et shader'i (derinlik kararmasi + damar + nem) BC/R/N olarak bake edilir
  5) gecici nesne silinir, blend ve FBX yeniden yazilir
"""
import bpy, bmesh, os, sys, math
from mathutils import Vector

K = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender"
COZ = 512
SLOT_ADI = "M_Agiz_Ici"

mesh = max([o for o in bpy.data.objects if o.type == 'MESH'], key=lambda o: len(o.data.vertices))
me = mesh.data
slot = next(i for i, m in enumerate(me.materials) if m and m.name.startswith(SLOT_ADI))
print("agiz slotu:", slot, me.materials[slot].name)

# ---- 1) sadece bosluk poligonlarina UV ----
bpy.context.view_layer.objects.active = mesh
bpy.ops.object.mode_set(mode='EDIT')
bpy.ops.mesh.select_all(action='DESELECT')
bpy.ops.object.mode_set(mode='OBJECT')
for p in me.polygons:
    p.select = (p.material_index == slot)
bpy.ops.object.mode_set(mode='EDIT')
bpy.ops.mesh.select_mode(type='FACE')
bpy.ops.uv.smart_project(angle_limit=math.radians(70), island_margin=0.02)
bpy.ops.object.mode_set(mode='OBJECT')
print("bosluk poligonu:", sum(1 for p in me.polygons if p.material_index == slot))

# ---- 2) bake icin gecici kopya ----
kopya = mesh.copy()
kopya.data = me.copy()
bpy.context.scene.collection.objects.link(kopya)
km = kopya.data
bm = bmesh.new(); bm.from_mesh(km)
bmesh.ops.delete(bm, geom=[f for f in bm.faces if f.material_index != slot], context='FACES')
bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces], context='VERTS')
bm.to_mesh(km); bm.free(); km.update()
if km.shape_keys:
    kopya.shape_key_clear()
for m in list(kopya.modifiers):
    kopya.modifiers.remove(m)
print("kopya poligon:", len(km.polygons))

# ---- 3) prosedurel et shader'i ----
mat = bpy.data.materials.new("M_Et_Prosedurel")
mat.use_nodes = True
nt = mat.node_tree
for n in list(nt.nodes):
    if n.type != 'OUTPUT_MATERIAL':
        nt.nodes.remove(n)
cikis = next(n for n in nt.nodes if n.type == 'OUTPUT_MATERIAL')
bsdf = nt.nodes.new("ShaderNodeBsdfPrincipled")
nt.links.new(bsdf.outputs['BSDF'], cikis.inputs['Surface'])
koord = nt.nodes.new("ShaderNodeTexCoord")

# derinlik: nesne uzayinda y (-0.211 dudak -> -0.076 dip) ; ayirip 0..1'e tasi
ayir = nt.nodes.new("ShaderNodeSeparateXYZ")
nt.links.new(koord.outputs['Object'], ayir.inputs['Vector'])
harita = nt.nodes.new("ShaderNodeMapRange")
harita.inputs['From Min'].default_value = -0.211
harita.inputs['From Max'].default_value = -0.076
harita.inputs['To Min'].default_value = 0.0
harita.inputs['To Max'].default_value = 1.0
harita.clamp = True
nt.links.new(ayir.outputs['Y'], harita.inputs['Value'])

# damar dokusu
damar = nt.nodes.new("ShaderNodeTexNoise")
damar.inputs['Scale'].default_value = 34.0
damar.inputs['Detail'].default_value = 9.0
damar.inputs['Roughness'].default_value = 0.75
nt.links.new(koord.outputs['Object'], damar.inputs['Vector'])
damar_ramp = nt.nodes.new("ShaderNodeValToRGB")
nt.links.new(damar.outputs['Fac'], damar_ramp.inputs['Fac'])
damar_ramp.color_ramp.elements[0].position = 0.42
damar_ramp.color_ramp.elements[0].color = (0.33, 0.045, 0.035, 1)    # nemli et
damar_ramp.color_ramp.elements[1].position = 0.60
damar_ramp.color_ramp.elements[1].color = (0.10, 0.008, 0.009, 1)    # koyu damar

# derinlige gore karart
dip = nt.nodes.new("ShaderNodeRGB")
dip.outputs[0].default_value = (0.012, 0.002, 0.002, 1)
gecis = nt.nodes.new("ShaderNodeMixRGB")
gecis.blend_type = 'MIX'
nt.links.new(harita.outputs['Result'], gecis.inputs['Fac'])
nt.links.new(damar_ramp.outputs['Color'], gecis.inputs[1])
nt.links.new(dip.outputs[0], gecis.inputs[2])
nt.links.new(gecis.outputs['Color'], bsdf.inputs['Base Color'])

# purruzluluk: kenarda nemli, dipte mat
purr = nt.nodes.new("ShaderNodeMapRange")
purr.inputs['From Min'].default_value = 0.0
purr.inputs['From Max'].default_value = 1.0
purr.inputs['To Min'].default_value = 0.18
purr.inputs['To Max'].default_value = 0.62
nt.links.new(harita.outputs['Result'], purr.inputs['Value'])
nt.links.new(purr.outputs['Result'], bsdf.inputs['Roughness'])

# nem kabartmasi
ince = nt.nodes.new("ShaderNodeTexNoise")
ince.inputs['Scale'].default_value = 160.0
ince.inputs['Detail'].default_value = 6.0
nt.links.new(koord.outputs['Object'], ince.inputs['Vector'])
bump = nt.nodes.new("ShaderNodeBump")
bump.inputs['Strength'].default_value = 0.45
bump.inputs['Distance'].default_value = 0.002
nt.links.new(ince.outputs['Fac'], bump.inputs['Height'])
nt.links.new(bump.outputs['Normal'], bsdf.inputs['Normal'])

km.materials.clear()
km.materials.append(mat)

# ---- 4) bake ----
bpy.ops.object.select_all(action='DESELECT')
kopya.select_set(True)
bpy.context.view_layer.objects.active = kopya
sc = bpy.context.scene
sc.render.engine = 'CYCLES'
sc.cycles.device = 'CPU'
sc.cycles.samples = 24
sc.render.bake.margin = 12
sc.render.bake.use_pass_direct = False
sc.render.bake.use_pass_indirect = False
sc.render.bake.use_pass_color = True


def bake_et(ad, tip, veri, baslangic):
    img = bpy.data.images.new(ad, COZ, COZ, alpha=False, is_data=veri)
    img.generated_color = baslangic
    nod = nt.nodes.new("ShaderNodeTexImage")
    nod.image = img
    nt.nodes.active = nod
    for n in nt.nodes:
        n.select = (n == nod)
    bpy.ops.object.bake(type=tip)
    yol = os.path.join(K, ad + ".png")
    img.filepath_raw = yol
    img.file_format = 'PNG'
    img.save()
    nt.nodes.remove(nod)
    print("bake ->", yol)


bake_et("T_AgizIci_BC", 'DIFFUSE', False, (0, 0, 0, 1))
bake_et("T_AgizIci_R", 'ROUGHNESS', True, (0.5, 0.5, 0.5, 1))
bake_et("T_AgizIci_N", 'NORMAL', True, (0.5, 0.5, 1, 1))

# ---- 5) temizle, kaydet, FBX ----
bpy.data.objects.remove(kopya, do_unlink=True)
bpy.ops.object.select_all(action='DESELECT')
mesh.select_set(True)
bpy.context.view_layer.objects.active = mesh
bpy.ops.wm.save_mainfile()
bpy.ops.export_scene.fbx(filepath=os.path.join(K, "kiz_final.fbx"), use_selection=False,
                         object_types={'ARMATURE', 'MESH'}, use_mesh_modifiers=False,
                         mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False,
                         path_mode='AUTO')
print("FBX ->", os.path.getsize(os.path.join(K, "kiz_final.fbx")))
