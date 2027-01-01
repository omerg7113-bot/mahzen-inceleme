"""Kiz jumpscare mesh'i: KOLLAR KUCAKLAMA POZUNDA + agiz/disler.

Sira onemli: once kollar poz verilip poz REST POZA uygulanir (shape key varken
armature modifier uygulanamaz), sonra agiz ameliyati yapilir. Kol pozu yuz
bolgesine dokunmadigi icin agiz olculeri gecerli kalir.

Oyuncunun kamerasindan (perspektif, FOV 90) render alir: jumpscare'de gercekte
ne gorunecsekse o.
"""
import bpy, bmesh, os, sys, math
from mathutils import Vector, Matrix
sys.path.append(r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender")
import kafa_render as kr

KIZ = r"C:/Users/KULLANICI/walk-relaxed-loop-378936.fbx"
DISLER = os.path.join(kr.K, "disler.fbx")
DOKU = r"C:/Users/KULLANICI/Downloads/horror-ghost-character-blood-stained-spirit/textures/tripo_image_2d99349c_0.jpeg"
CIKTI = os.path.join(kr.K, "kiz_final.fbx")

# ---- agiz (B varyanti; 23_iki_varyant.py'den) ----
MX, DUDAK_Z = -0.005, 3.5171
DELIK_RX, DELIK_RZ, DELIK_MZ = 0.056, 0.064, 3.4685
YUZ_Y, ON_SINIR = -0.211, -0.05
# PROTEZ_ON_Y: protezin en on noktasi. Yuz yuzeyi -0.211; -0.203 ile disler
# agiz bosluguna gommek yerine havada asili duruyordu, 0.017 daha geri cekildi.
PROTEZ_GEN, PROTEZ_ON_Y, UST_UC_Z = 0.095, -0.186, 3.5151
ACI_DERECE = 13.0
MENTESE = Vector((0.0, 0.030, 3.560))
DIS_SAG_SINIR = 0.15

# ---- kol pozu (dunya uzayi hedefleri) ----
# Kamera jumpscare'de kafa kemiginin ~0.46 onunde duracak (46 uu).
KAMERA = Vector((0.0, 0.054 - 0.54, 3.478))
# 90 derece FOV'da kamera cok yakin oldugu icin gorus konisi dar: d mesafede
# yatayda sadece |x| < d gorunur. Omuzlar (|x|=0.33, d=0.41) yatayda sinirda ama
# dikeyde kadrajin 0.58 altinda kaliyor. Bu yuzden kollar KAFA HIZASINA
# kaldiriliyor: dirsek kadrajin sag/sol kenarinda, on kol lense dogru geliyor.
# Kamera 0.54'e cekilince gorus konisi genisledi; dirsekler kadrajin icine
# girsin diye daha dar aci: kameradan 0.30 mesafede |x| 0.24 (yari genislik 0.30).
DIRSEK_HEDEF = Vector((0.24, -0.19, 3.47))   # kadrajin kenarindan ICERIDE
EL_HEDEF = Vector((0.19, -0.57, 3.45))       # kamerayi iki yandan gecip arkada kaliyor


def aim(arm, kemik, cocuk, hedef):
    """Kemigi, COCUK EKLEMI hedefe bakacak sekilde dondur.

    Kemigin head->tail yonu bu FBX'te gercek uzuv yonu DEGIL (otomatik kemik
    yonlendirmesi olmadan import edildi), damped track da yerel Y eksenine
    baktigi icin kolu ters yone cevirmisti. Dogru olcut: head -> cocugun head'i.
    """
    pb = arm.pose.bones[kemik]
    aw = arm.matrix_world
    h = aw @ pb.head
    d = (aw @ arm.pose.bones[cocuk].head) - h
    if d.length < 1e-9:
        return
    q = d.normalized().rotation_difference((hedef - h).normalized())
    Rw = q.to_matrix().to_4x4()
    pb.matrix = (aw.inverted() @ Matrix.Translation(h) @ Rw @ Matrix.Translation(-h) @ aw) @ pb.matrix
    bpy.context.view_layer.update()


def iki_kemik_ik(S, T, l1, l2, kutup):
    """Analitik 2 kemik IK: omuz S, el hedefi T, uzunluklar l1/l2.
    Dirsegi 'kutup' yonune dogru disa kavislendirir. Dirsek konumunu dondurur."""
    v = T - S
    d = max(abs(l1 - l2) + 1e-4, min(v.length, l1 + l2 - 1e-4))
    eksen = v.normalized()
    a = (l1 * l1 - l2 * l2 + d * d) / (2.0 * d)
    h = math.sqrt(max(0.0, l1 * l1 - a * a))
    dik = (kutup - eksen * kutup.dot(eksen))
    if dik.length < 1e-6:
        dik = Vector((0, 0, -1)) - eksen * eksen.z * -1
    dik.normalize()
    return S + eksen * a + dik * h


def kollari_pozla(arm):
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode='POSE')
    aw = arm.matrix_world
    for taraf, isaret in (("l", 1.0), ("r", -1.0)):
        ust, alt, el = "upperarm_" + taraf, "lowerarm_" + taraf, "hand_" + taraf
        D = Vector((DIRSEK_HEDEF.x * isaret, DIRSEK_HEDEF.y, DIRSEK_HEDEF.z))
        T = Vector((EL_HEDEF.x * isaret, EL_HEDEF.y, EL_HEDEF.z))
        aim(arm, ust, alt, D)
        aim(arm, alt, el, T)
        d = aw @ arm.pose.bones[alt].head
        h = aw @ arm.pose.bones[el].head
        print("   %s dirsek %s (kameradan %.3f, |x| %.3f) el %s" %
              (taraf, [round(c, 3) for c in d], d.y - KAMERA.y, abs(d.x), [round(c, 3) for c in h]))
    for ad in ("upperarm_l", "lowerarm_l", "hand_l", "upperarm_r", "lowerarm_r", "hand_r"):
        pb = arm.pose.bones[ad]
        p = arm.matrix_world @ pb.head
        print("   poz %-12s -> %s" % (ad, [round(c, 3) for c in p]))
    bpy.ops.object.mode_set(mode='OBJECT')


def perspektif_render(ad, kamera_konum, bak_hedef, fov=90.0, res=(900, 506)):
    sc = bpy.context.scene
    kam = bpy.data.objects.get("OYUNCU_KAM")
    if kam is None:
        kam = bpy.data.objects.new("OYUNCU_KAM", bpy.data.cameras.new("OYUNCU_KAM"))
        sc.collection.objects.link(kam)
    kam.data.type = 'PERSP'
    kam.data.lens_unit = 'FOV'
    kam.data.angle = math.radians(fov)
    kam.data.clip_start = 0.02
    kam.location = kamera_konum
    yon = (bak_hedef - kamera_konum).normalized()
    kam.rotation_euler = yon.to_track_quat('-Z', 'Y').to_euler()
    sc.camera = kam
    sc.render.resolution_x, sc.render.resolution_y = res
    sc.render.filepath = os.path.join(kr.K, ad)
    bpy.ops.render.render(write_still=True)
    print("render ->", ad)


# ================= 1) KIZ + KOL POZU =================
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=KIZ)
kiz = max([x for x in bpy.data.objects if x.type == 'MESH'], key=lambda x: len(x.data.vertices))
arm = [x for x in bpy.data.objects if x.type == 'ARMATURE'][0]
# Kaynak mesh'te Tripo/CC'den gelen shape key'ler var; armature modifier
# shape key'li mesh'e uygulanamadigi icin once siliniyorlar (jumpscare mesh'inde
# kullanilmiyorlar, zaten yuz kemiklerinde agirlik yok).
if kiz.data.shape_keys:
    print("mevcut shape key'ler:", [k.name for k in kiz.data.shape_keys.key_blocks][:8],
          "toplam", len(kiz.data.shape_keys.key_blocks))
    kiz.shape_key_clear()

print("kol pozu veriliyor...")
kollari_pozla(arm)

# pozu mesh'e pisir, sonra rest poz yap
bpy.ops.object.select_all(action='DESELECT')
kiz.select_set(True)
bpy.context.view_layer.objects.active = kiz
mod = next((m for m in kiz.modifiers if m.type == 'ARMATURE'), None)
bpy.ops.object.modifier_apply(modifier=mod.name)
bpy.context.view_layer.objects.active = arm
bpy.ops.object.mode_set(mode='POSE')
bpy.ops.pose.armature_apply()
bpy.ops.object.mode_set(mode='OBJECT')
bpy.context.view_layer.objects.active = kiz
yeni_mod = kiz.modifiers.new("Armature", 'ARMATURE')
yeni_mod.object = arm
print("poz rest poza uygulandi")

# ================= 2) AGIZ AMELIYATI =================
me = kiz.data
mw, mwi = kiz.matrix_world, kiz.matrix_world.inverted()
m_bosluk = bpy.data.materials.new("M_Agiz_Ici")
m_bosluk.diffuse_color = (0.025, 0.008, 0.008, 1.0)
me.materials.append(m_bosluk)
SLOT_BOSLUK = len(me.materials) - 1


def delik_icinde(p):
    if p.y > ON_SINIR:
        return False
    return ((p.x - MX) / DELIK_RX) ** 2 + ((p.z - DELIK_MZ) / DELIK_RZ) ** 2 <= 1.0


bm = bmesh.new(); bm.from_mesh(me)
kutu = (-0.12, 0.12, -0.30, -0.14, 3.38, 3.60)
x0, x1, y0, y1, z0, z1 = kutu
hedef = [f for f in bm.faces
         if x0 <= (mw @ f.calc_center_median()).x <= x1
         and y0 <= (mw @ f.calc_center_median()).y <= y1
         and z0 <= (mw @ f.calc_center_median()).z <= z1]
bmesh.ops.subdivide_edges(bm, edges=list({e for f in hedef for e in f.edges}), cuts=3, use_grid_fill=True)
bm.verts.ensure_lookup_table(); bm.faces.ensure_lookup_table()
deform = bm.verts.layers.deform.active
kafa_grup = kiz.vertex_groups["head"].index
bmesh.ops.delete(bm, geom=[f for f in bm.faces if delik_icinde(mw @ f.calc_center_median())], context='FACES')


def halka_bul():
    h = []
    for e in bm.edges:
        if len(e.link_faces) != 1:
            continue
        m = mw @ ((e.verts[0].co + e.verts[1].co) / 2.0)
        if m.y > ON_SINIR:
            continue
        if ((m.x - MX) / (DELIK_RX * 1.5)) ** 2 + ((m.z - DELIK_MZ) / (DELIK_RZ * 1.5)) ** 2 <= 1.0:
            h.append(e)
    return h


halka = halka_bul()
bosluk_yuzler = []
for derin, kucult in [(0.035, 0.90), (0.075, 0.62), (0.115, 0.30)]:
    ret = bmesh.ops.extrude_edge_only(bm, edges=halka)
    bosluk_yuzler += [g for g in ret['geom'] if isinstance(g, bmesh.types.BMFace)]
    for v in [g for g in ret['geom'] if isinstance(g, bmesh.types.BMVert)]:
        p = mw @ v.co
        hp = Vector((p.x, p.y + derin, p.z))
        mrk = Vector((MX, hp.y, DELIK_MZ))
        v.co = mwi @ (mrk + (hp - mrk) * kucult)
        if deform is not None:
            v[deform][kafa_grup] = 1.0
    halka = [g for g in ret['geom'] if isinstance(g, bmesh.types.BMEdge) and len(g.link_faces) == 1]
bmesh.ops.pointmerge(bm, verts=list({v for e in halka for v in e.verts}),
                     merge_co=mwi @ Vector((MX, YUZ_Y + 0.145, DELIK_MZ)))
for f in bosluk_yuzler:
    if f.is_valid:
        f.material_index = SLOT_BOSLUK
bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
bm.to_mesh(me); bm.free(); me.update()

# ================= 3) PROTEZ =================
bpy.ops.import_scene.fbx(filepath=DISLER)
dis = max([x for x in bpy.data.objects if x.type == 'MESH' and x is not kiz], key=lambda x: len(x.data.vertices))
dme = dis.data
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
sag = [g for g in parcalar if min((dmw @ v.co).x for v in g) > DIS_SAG_SINIR]
sag.sort(key=len, reverse=True)
tutulacak = set().union(*sag[:2])
bmesh.ops.delete(bd, geom=[v for v in bd.verts if v not in tutulacak], context='VERTS')
bd.to_mesh(dme); bd.free(); dme.update()

bpy.ops.object.select_all(action='DESELECT')
dis.select_set(True); bpy.context.view_layer.objects.active = dis
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

# --- bake edilmis diÅŸ dokusu icin UV (32_dis_doku_bake.py ile ayni smart project) ---
bpy.ops.object.mode_set(mode='EDIT')
bpy.ops.mesh.select_all(action='SELECT')
bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.012)
bpy.ops.object.mode_set(mode='OBJECT')
while len(dme.uv_layers) > 1:
    dme.uv_layers.remove(dme.uv_layers[-1])
# UV katmani KIZIN katmaniyla AYNI ADI tasimali: Blender birlestirmede katmanlari
# ada gore esliyor; "UVMap" diye sabit ad verince disler ikinci bir kanalda
# kaliyor ve materyal UV0'i ornekledigi icin dokunun bos siyah kosesini cekiyor.
dme.uv_layers[0].name = kiz.data.uv_layers[0].name
print("dis UV katmani ->", dme.uv_layers[0].name, "(kizinki:", kiz.data.uv_layers[0].name, ")")
# materyal adi UE'deki slot adini belirliyor; "Tooth_M" kalsin
dis_mat = bpy.data.materials.new("Tooth_M")
dis_mat.use_nodes = True
dnt = dis_mat.node_tree
dbsdf = next(n for n in dnt.nodes if n.type == 'BSDF_PRINCIPLED')
dtex = dnt.nodes.new("ShaderNodeTexImage")
dtex.image = bpy.data.images.load(os.path.join(kr.K, "T_Disler_BC.png"))
dnt.links.new(dtex.outputs['Color'], dbsdf.inputs['Base Color'])
dme.materials.clear()
dme.materials.append(dis_mat)
print("dis UV + bake dokusu baglandi:", [l.name for l in dme.uv_layers])

P = [v.co for v in dme.vertices]
mn = Vector((min(p.x for p in P), min(p.y for p in P), min(p.z for p in P)))
mx = Vector((max(p.x for p in P), max(p.y for p in P), max(p.z for p in P)))
s = PROTEZ_GEN / (mx.x - mn.x)
orta_z = (mn.z + mx.z) / 2.0
for v in dme.vertices:
    p = v.co
    v.co = Vector((MX + (p.x - (mn.x + mx.x) / 2.0) * s,
                   PROTEZ_ON_Y + (p.y - mn.y) * s,
                   UST_UC_Z + (p.z - mx.z) * s))
ISIRMA_Z = UST_UC_Z + (orta_z - mx.z) * s
g_head = dis.vertex_groups.new(name="head")
g_alt = dis.vertex_groups.new(name="DIS_ALT")
g_head.add(list(range(len(dme.vertices))), 1.0, 'REPLACE')
g_alt.add([i for i, v in enumerate(dme.vertices) if v.co.z < ISIRMA_Z], 1.0, 'REPLACE')

bpy.ops.object.select_all(action='DESELECT')
dis.select_set(True); kiz.select_set(True)
bpy.context.view_layer.objects.active = kiz
bpy.ops.object.join()
me = kiz.data

# ================= 4) shape key =================
alt_grup = kiz.vertex_groups["DIS_ALT"].index
kiz.shape_key_add(name="Basis", from_mix=False)
sk = kiz.shape_key_add(name="AgizAcik", from_mix=False)
R = Matrix.Rotation(math.radians(ACI_DERECE), 4, 'X')
mw, mwi = kiz.matrix_world, kiz.matrix_world.inverted()
for i, v in enumerate(me.vertices):
    if any(g.group == alt_grup and g.weight > 0.5 for g in v.groups):
        p = mw @ v.co
        sk.data[i].co = mwi @ (MENTESE + (R @ (p - MENTESE)))
print("vertex:", len(me.vertices), "poly:", len(me.polygons))

# ================= 5) oyuncu kamerasindan render =================
img = bpy.data.images.load(DOKU)
m0 = me.materials[0]
m0.use_nodes = True
tex = m0.node_tree.nodes.new("ShaderNodeTexImage"); tex.image = img
bsdf = next((x for x in m0.node_tree.nodes if x.type == 'BSDF_PRINCIPLED'), None)
if bsdf:
    m0.node_tree.links.new(tex.outputs['Color'], bsdf.inputs['Base Color'])
kr.sahne_kur(900)
bpy.context.scene.display.shading.color_type = 'TEXTURE'
sk.value = 1.0
for mesafe, ad in [(0.54, "oyuncu_54"), (0.62, "oyuncu_62"), (0.85, "oyuncu_85")]:
    kam = Vector((0.0, 0.054 - mesafe, 3.478))
    perspektif_render(ad, kam, Vector((0.0, 0.054, 3.478)))

bpy.ops.export_scene.fbx(filepath=CIKTI, use_selection=False,
                         object_types={'ARMATURE', 'MESH'}, use_mesh_modifiers=False,
                         mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False,
                         path_mode='AUTO')
print("FBX ->", CIKTI, os.path.getsize(CIKTI))
