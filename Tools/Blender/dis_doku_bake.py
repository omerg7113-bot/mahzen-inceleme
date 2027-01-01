"""Protez icin gercekci doku bake eder: sararmis/kararmis mine + koyu dis eti.

Paket dokusuz geldigi icin doku prosedurel kuruluyor ve UV'ye bake ediliyor:
  T_Disler_BC.png   taban renk (sari mine, dis etine dogru kahverengi, lekeler)
  T_Disler_N.png    normal (ince gozenek/leke kabartmasi)
  T_Disler_ORM.png  R=AO(1), G=purr, B=metalik(0)  -> UE'de tek doku
Dis/dis eti ayrimi geometriden: isirma duzlemine yakin = dis tacÄ±, uzak = dis eti.
Bu maske vertex color katmanina yazilip shader'da kullaniliyor.
"""
import bpy, bmesh, os, sys, math, random
from mathutils import Vector
sys.path.append(r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender")
import kafa_render as kr

DISLER = os.path.join(kr.K, "disler.fbx")
DIS_SAG_SINIR = 0.15
COZ = 1024

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=DISLER)
dis = max([x for x in bpy.data.objects if x.type == 'MESH'], key=lambda x: len(x.data.vertices))
dme = dis.data

# --- en sagdaki varyant, sergi ayagi haric ---
bd = bmesh.new(); bd.from_mesh(dme)
bd.verts.ensure_lookup_table(); bd.faces.ensure_lookup_table()
text_slot = [i for i, m in enumerate(dme.materials) if m and "Text" in m.name]
bmesh.ops.delete(bd, geom=[f for f in bd.faces if f.material_index in text_slot], context='FACES')
bmesh.ops.delete(bd, geom=[v for v in bd.verts if not v.link_faces], context='VERTS')
dmw = dis.matrix_world
kalan = set(bd.verts); parcalar = []
while kalan:
    t = kalan.pop(); grup = {t}; yigin = [t]
    while yigin:
        v = yigin.pop()
        for e in v.link_edges:
            w = e.other_vert(v)
            if w not in grup:
                grup.add(w); yigin.append(w)
    kalan -= grup
    parcalar.append(grup)
sag = sorted([g for g in parcalar if min((dmw @ v.co).x for v in g) > DIS_SAG_SINIR], key=len, reverse=True)
tut = set().union(*sag[:2])
bmesh.ops.delete(bd, geom=[v for v in bd.verts if v not in tut], context='VERTS')
bd.to_mesh(dme); bd.free(); dme.update()
print("protez vertex:", len(dme.vertices))

bpy.ops.object.select_all(action='DESELECT')
dis.select_set(True)
bpy.context.view_layer.objects.active = dis
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

# --- dis / dis eti maskesi (vertex color) ---
P = [v.co for v in dme.vertices]
zmin, zmax = min(p.z for p in P), max(p.z for p in P)
orta = (zmin + zmax) / 2.0
yari = (zmax - zmin) / 2.0
print("protez z:", round(zmin, 4), round(zmax, 4), "orta", round(orta, 4))

if not dme.vertex_colors:
    dme.vertex_colors.new(name="MASKE")
vcol = dme.vertex_colors["MASKE"]
random.seed(7)
# vertex basina maske: 1 = dis taci (isirma duzlemine yakin), 0 = dis eti
mask_v = []
for v in dme.vertices:
    d = abs(v.co.z - orta) / max(1e-6, yari)       # 0 ortada (dis uclari), 1 uclarda (dis eti)
    t = max(0.0, min(1.0, 1.0 - (d - 0.12) / 0.45))
    mask_v.append(t)
for poly in dme.polygons:
    for li in poly.loop_indices:
        vi = dme.loops[li].vertex_index
        m = mask_v[vi]
        vcol.data[li].color = (m, m, m, 1.0)
print("maske yazildi; dis orani %.2f" % (sum(1 for m in mask_v if m > 0.5) / len(mask_v)))

# --- UV ---
bpy.ops.object.mode_set(mode='EDIT')
bpy.ops.mesh.select_all(action='SELECT')
bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.012)
bpy.ops.object.mode_set(mode='OBJECT')
dme.uv_layers[0].name = "UVMap"
print("uv katmani:", [l.name for l in dme.uv_layers])

# --- prosedurel materyal ---
mat = bpy.data.materials.new("M_Dis_Prosedurel")
mat.use_nodes = True
nt = mat.node_tree
for n in list(nt.nodes):
    if n.type != 'OUTPUT_MATERIAL':
        nt.nodes.remove(n)
cikis = next(n for n in nt.nodes if n.type == 'OUTPUT_MATERIAL')
bsdf = nt.nodes.new("ShaderNodeBsdfPrincipled")
nt.links.new(bsdf.outputs['BSDF'], cikis.inputs['Surface'])

attr = nt.nodes.new("ShaderNodeAttribute")
attr.attribute_name = "MASKE"

koord = nt.nodes.new("ShaderNodeTexCoord")
# kaba lekeler
leke = nt.nodes.new("ShaderNodeTexNoise")
leke.inputs['Scale'].default_value = 26.0
leke.inputs['Detail'].default_value = 8.0
leke.inputs['Roughness'].default_value = 0.7
nt.links.new(koord.outputs['Object'], leke.inputs['Vector'])
# ince gozenek
gzn = nt.nodes.new("ShaderNodeTexNoise")
gzn.inputs['Scale'].default_value = 190.0
gzn.inputs['Detail'].default_value = 6.0
nt.links.new(koord.outputs['Object'], gzn.inputs['Vector'])
# damar/cizgi dokusu (dis etine)
dalga = nt.nodes.new("ShaderNodeTexMusgrave") if hasattr(bpy.types, "ShaderNodeTexMusgrave") else nt.nodes.new("ShaderNodeTexNoise")
try:
    dalga.inputs['Scale'].default_value = 60.0
    nt.links.new(koord.outputs['Object'], dalga.inputs['Vector'])
except Exception:
    pass

# dis rengi: sari mine -> dis etine dogru kahverengi/kararmis
dis_ramp = nt.nodes.new("ShaderNodeValToRGB")
nt.links.new(attr.outputs['Fac'], dis_ramp.inputs['Fac'])
dis_ramp.color_ramp.elements[0].position = 0.05
dis_ramp.color_ramp.elements[0].color = (0.055, 0.013, 0.011, 1)    # dis eti (koyu bordo)
dis_ramp.color_ramp.elements[1].position = 0.72
dis_ramp.color_ramp.elements[1].color = (0.31, 0.235, 0.095, 1)     # sararmis mine
ort = dis_ramp.color_ramp.elements.new(0.38)
ort.color = (0.085, 0.040, 0.016, 1)                                 # dis dibi kararma

# lekeleri karistir (curuk/kir)
leke_ramp = nt.nodes.new("ShaderNodeValToRGB")
nt.links.new(leke.outputs['Fac'], leke_ramp.inputs['Fac'])
leke_ramp.color_ramp.elements[0].position = 0.38
leke_ramp.color_ramp.elements[0].color = (1, 1, 1, 1)
leke_ramp.color_ramp.elements[1].position = 0.62
leke_ramp.color_ramp.elements[1].color = (0.18, 0.12, 0.05, 1)

mix = nt.nodes.new("ShaderNodeMixRGB")
mix.blend_type = 'MULTIPLY'
mix.inputs['Fac'].default_value = 0.85
nt.links.new(dis_ramp.outputs['Color'], mix.inputs[1])
nt.links.new(leke_ramp.outputs['Color'], mix.inputs[2])
nt.links.new(mix.outputs['Color'], bsdf.inputs['Base Color'])

# purruzluluk: dis parlak, dis eti mat, lekeler mat
purr = nt.nodes.new("ShaderNodeMapRange")
purr.inputs['From Min'].default_value = 0.0
purr.inputs['From Max'].default_value = 1.0
purr.inputs['To Min'].default_value = 0.52     # dis eti
purr.inputs['To Max'].default_value = 0.20     # mine
nt.links.new(attr.outputs['Fac'], purr.inputs['Value'])
nt.links.new(purr.outputs['Result'], bsdf.inputs['Roughness'])

# kabartma
bump = nt.nodes.new("ShaderNodeBump")
bump.inputs['Strength'].default_value = 0.35
bump.inputs['Distance'].default_value = 0.0015
nt.links.new(gzn.outputs['Fac'], bump.inputs['Height'])
nt.links.new(bump.outputs['Normal'], bsdf.inputs['Normal'])

dme.materials.clear()
dme.materials.append(mat)

# --- bake ---
sc = bpy.context.scene
sc.render.engine = 'CYCLES'
sc.cycles.device = 'CPU'
sc.cycles.samples = 24
sc.render.bake.margin = 10
sc.render.bake.use_pass_direct = False
sc.render.bake.use_pass_indirect = False
sc.render.bake.use_pass_color = True


def bake_et(ad, tip, renk_uzayi, baslangic):
    img = bpy.data.images.new(ad, COZ, COZ, alpha=False, float_buffer=False,
                              is_data=(renk_uzayi != 'sRGB'))
    img.generated_color = baslangic
    nod = nt.nodes.new("ShaderNodeTexImage")
    nod.image = img
    nt.nodes.active = nod
    for n in nt.nodes:
        n.select = (n == nod)
    bpy.ops.object.bake(type=tip)
    yol = os.path.join(kr.K, ad + ".png")
    img.filepath_raw = yol
    img.file_format = 'PNG'
    img.save()
    nt.nodes.remove(nod)
    print("bake ->", yol)
    return yol


bake_et("T_Disler_BC", 'DIFFUSE', 'sRGB', (0, 0, 0, 1))
bake_et("T_Disler_R", 'ROUGHNESS', 'Linear', (0.5, 0.5, 0.5, 1))
bake_et("T_Disler_N", 'NORMAL', 'Linear', (0.5, 0.5, 1, 1))

# --- kontrol render ---
kr.sahne_kur(700)
sc.render.engine = 'BLENDER_WORKBENCH'
bpy.context.scene.display.shading.color_type = 'TEXTURE'
P = [v.co for v in dme.vertices]
mrk = (sum(p.x for p in P) / len(P), sum(p.y for p in P) / len(P), sum(p.z for p in P) / len(P))
kr.render("dis_doku_on", mrk, 0.0, 0.14)
print("tamam")
