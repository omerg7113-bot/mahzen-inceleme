"""Lanet Buhurdani v2 (14.12): gotik tutsuluk. Kaideli kase, gotik pencereli kubbe, 3 yan zincir + ortada kapak zinciri, perçinler, ritüel baklavalar.
Calistir:  blender --background --python buhurdan_kit.py            (asili hali, FBX: SM_Buhurdan.fbx)
           ESYA=1 blender --background --python buhurdan_kit.py     (yerde duran esya, FBX: SM_Buhurdan_Esya.fbx)
           ONIZLE=1 ...                                              (PNG onizleme: buhurdan/onizleme_*.png)
Olcu: Blender metre (FBX -> UE 100 cm/m). Orijin = ust halkanin merkezi (askiya takilan), govde asagida sarkar.
Materyal slotlari: 0 Pirinc (kararmis metal), 1 Kor (govde icindeki kizgin komur, emissive).
"""
import bpy, bmesh, math, os
from mathutils import Matrix, Vector

bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete()
OUT = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/buhurdan"
os.makedirs(OUT, exist_ok=True)

ESYA = os.environ.get('ESYA') == '1'
ONIZLE = os.environ.get('ONIZLE') == '1'
H = 0.12 if ESYA else 0.22            # ust halka merkezinden kapak kenarina (zincir yuksekligi)
SEG = 24                               # kase/kubbe dilim sayisi
KASE_H = 0.094                         # kase yuksekligi (kaide dahil)
ZL = -H                                # kapak kenari z (kase agzi)
ZB = ZL - KASE_H                       # kaidenin tabani


def yeni_obj(ad, bm, mat_adlari):
    me = bpy.data.meshes.new(ad)
    bm.to_mesh(me)
    bm.free()
    ob = bpy.data.objects.new(ad, me)
    bpy.context.collection.objects.link(ob)
    for m in mat_adlari:
        ob.data.materials.append(m)
    return ob


def lathe(bm, profil, seg, z0, silinecek=None):
    """profil [(r,z)] ters cevrilmis dilimler. Yuzleri [halka][dilim] olarak dondurur."""
    halkalar = []
    for (r, z) in profil:
        satir = []
        for j in range(seg):
            a = 2 * math.pi * j / seg
            satir.append(bm.verts.new((r * math.cos(a), r * math.sin(a), z0 + z)))
        halkalar.append(satir)
    yuzler = []
    for i in range(len(profil) - 1):
        sat = []
        for j in range(seg):
            j2 = (j + 1) % seg
            try:
                f = bm.faces.new((halkalar[i][j], halkalar[i][j2], halkalar[i + 1][j2], halkalar[i + 1][j]))
            except ValueError:
                f = None
            sat.append(f)
        yuzler.append(sat)
    return halkalar, yuzler


def katilastir(ob, kalinlik, offset=-1.0):
    bpy.ops.object.select_all(action='DESELECT')
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    for p in ob.data.polygons:
        p.use_smooth = True
    m = ob.modifiers.new("kalin", 'SOLIDIFY')
    m.thickness = kalinlik
    m.offset = offset
    bpy.ops.object.modifier_apply(modifier=m.name)


def halka_tup(bm, c, d, n, a, b, r, s1=12, s2=5):
    """Oval halka (zincir baglantisi): d=zincir yonu, n=halka duzleminde dik yon. a,b elips yari eksenleri, r tup yaricapi."""
    ax = d.cross(n).normalized()
    pts = []
    for i in range(s1):
        t = 2 * math.pi * i / s1
        P = c + d * (a * math.cos(t)) + n * (b * math.sin(t))
        N = (P - c).normalized()
        satir = []
        for j in range(s2):
            u = 2 * math.pi * j / s2
            satir.append(bm.verts.new(P + (N * math.cos(u) + ax * math.sin(u)) * r))
        pts.append(satir)
    for i in range(s1):
        for j in range(s2):
            bm.faces.new((pts[i][j], pts[i][(j + 1) % s2], pts[(i + 1) % s1][(j + 1) % s2], pts[(i + 1) % s1][j]))


def zincir(bm, A, B):
    """A'dan B'ye ic ice gecmis halkalar."""
    d = (B - A)
    L = d.length
    d.normalize()
    ref = Vector((0, 0, 1)) if abs(d.z) < 0.9 else Vector((1, 0, 0))
    u = d.cross(ref).normalized()
    v = d.cross(u).normalized()
    a, b, r = 0.0125, 0.0085, 0.0029
    adim = 2 * (a - r) - 0.0008
    n = max(2, int(L / adim))
    pay = (L - (n - 1) * adim) / 2
    for k in range(n):
        c = A + d * (pay + k * adim)
        halka_tup(bm, c, d, u if k % 2 == 0 else v, a, b, r)


def kure(bm, c, r, alt=2):
    bmesh.ops.create_icosphere(bm, subdivisions=alt, radius=r, matrix=Matrix.Translation(c))


# ============================ KASE (kaide + govde) ============================
bm = bmesh.new()
kase_profil = [(0.0004, 0.000), (0.033, 0.000), (0.037, 0.005), (0.032, 0.011), (0.018, 0.017), (0.014, 0.026),
               (0.019, 0.034), (0.040, 0.043), (0.060, 0.056), (0.074, 0.072), (0.081, 0.086), (0.084, 0.092), (0.080, 0.094)]
lathe(bm, kase_profil, SEG, ZB)
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
kase = yeni_obj("kase", bm, [])
katilastir(kase, 0.0032, 1.0)

# ============================ KAPAK (gotik pencereli kubbe) ============================
bm = bmesh.new()
kapak_profil = [(0.088, 0.000), (0.087, 0.007), (0.082, 0.016), (0.075, 0.032), (0.066, 0.050), (0.054, 0.067),
                (0.040, 0.082), (0.028, 0.095), (0.018, 0.106), (0.012, 0.118), (0.008, 0.130), (0.0004, 0.158)]
_, yz = lathe(bm, kapak_profil, SEG, ZL)
sil = []
for i in (2, 3, 4, 5):                      # pencere sirasi
    for j in range(SEG):
        k = j % 3                           # 0 = kaburga, 1-2 = pencere
        if k == 0:
            continue
        # ust siralarda pencere sivrilir (gotik kemer): ust sirada yalniz orta dilim
        if i == 5 and k != 1:
            continue
        if yz[i][j] is not None:
            sil.append(yz[i][j])
bmesh.ops.delete(bm, geom=sil, context='FACES')
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
kapak = yeni_obj("kapak", bm, [])
katilastir(kapak, 0.0035, -1.0)

# ============================ EKLER (bantlar, perçin, baklava, halka, kulak) ============================
bm = bmesh.new()


def bant(z, r, h, rad_in=0.0, seg=SEG):
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=seg, radius1=r, radius2=r, depth=h,
                          matrix=Matrix.Translation((0, 0, z)))


bant(ZL + 0.002, 0.0905, 0.007)              # kapak kenar bandi
bant(ZL - 0.003, 0.0865, 0.006)              # kase agzi bandi
bant(ZL + 0.0155, 0.0835, 0.0045)            # pencere alti bant
bant(ZL + 0.083, 0.0395, 0.0045)             # pencere ustu bant
bant(ZB + 0.052, 0.0585, 0.006, seg=SEG)     # kase karin bandi
# sivri uc: kule + top
bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=8, radius1=0.014, radius2=0.004, depth=0.030,
                      matrix=Matrix.Translation((0, 0, ZL + 0.168)))
kure(bm, Vector((0, 0, ZL + 0.190)), 0.0085, 2)
# perçinler (kapak kenari, 24 adet)
for j in range(SEG):
    a = 2 * math.pi * (j + 0.5) / SEG
    kure(bm, Vector((0.0925 * math.cos(a), 0.0925 * math.sin(a), ZL + 0.002)), 0.0026, 1)
# ritüel baklavalar (kase karni, 8 adet): disa dogru cikinti
for j in range(8):
    a = 2 * math.pi * j / 8
    zc = ZB + 0.045
    rc = 0.0505
    res = bmesh.ops.create_cube(bm, size=1.0)
    M = (Matrix.Translation((rc * math.cos(a), rc * math.sin(a), zc))
         @ Matrix.Rotation(a, 4, 'Z') @ Matrix.Rotation(math.pi / 4, 4, 'Y') @ Matrix.Diagonal((0.006, 0.010, 0.010, 1.0)))
    bmesh.ops.transform(bm, matrix=M, verts=res['verts'])
# kulaklar (kapak kenarinda 3 adet) ve ust halka
KULAK = []
for k in range(3):
    a = math.radians(90 + 120 * k)
    KULAK.append(Vector((0.0905 * math.cos(a), 0.0905 * math.sin(a), ZL + 0.010)))
    n = Vector((math.cos(a), math.sin(a), 0))
    halka_tup(bm, KULAK[-1], Vector((0, 0, 1)), n, 0.0090, 0.0065, 0.0026, s1=12, s2=5)
# ust halka (asma halkasi) ve zincir toplayicisi
halka_tup(bm, Vector((0, 0, 0)), Vector((0, 0, 1)), Vector((1, 0, 0)), 0.026, 0.020, 0.0046, s1=16, s2=6)
halka_tup(bm, Vector((0, 0, -0.030)), Vector((0, 0, 1)), Vector((0, 1, 0)), 0.014, 0.011, 0.0030, s1=12, s2=5)
for k in range(3):
    zincir(bm, KULAK[k] + Vector((0, 0, 0.005)), Vector((0.006 * math.cos(math.radians(90 + 120 * k)),
                                                          0.006 * math.sin(math.radians(90 + 120 * k)), -0.036)))
zincir(bm, Vector((0, 0, -0.040)), Vector((0, 0, ZL + 0.200)))        # ortadaki kapak zinciri
ekler = yeni_obj("ekler", bm, [])
for p in ekler.data.polygons:
    p.use_smooth = True

# ============================ KOR (komur) ============================
# ---- mum (balmumu govdesi + fitil), kasenin boynunda ----
bm = bmesh.new()
MUM_ZB = ZB + 0.036
lathe(bm, [(0.0003, 0.0), (0.0165, 0.0), (0.0170, 0.026), (0.0160, 0.050), (0.0125, 0.056), (0.0003, 0.056)], 14, MUM_ZB)   # damlali ust
bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=6, radius1=0.0013, radius2=0.0010, depth=0.011,
                      matrix=Matrix.Translation((0, 0, MUM_ZB + 0.056 + 0.0045)))   # fitil
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
mum = yeni_obj("mum", bm, [])
for p in mum.data.polygons:
    p.use_smooth = True

# ---- alev (emissive damla), fitilin ucunda: pencerelerden gorunur ----
bm = bmesh.new()
ALEV_Z = MUM_ZB + 0.056 + 0.008
lathe(bm, [(0.0003, 0.0), (0.0068, 0.006), (0.0092, 0.015), (0.0068, 0.029), (0.0030, 0.041), (0.0003, 0.049)], 10, ALEV_Z)
bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
kor = yeni_obj("kor", bm, [])
for p in kor.data.polygons:
    p.use_smooth = True

# ============================ MATERYALLER ============================
pirinc = bpy.data.materials.new("Pirinc")
kor_m = bpy.data.materials.new("Kor")
mum_m = bpy.data.materials.new("Mum")
mum_m.use_nodes = True
mum_m.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.62, 0.55, 0.38, 1)
mum_m.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value = 0.55
pirinc.use_nodes = True
pb = pirinc.node_tree.nodes["Principled BSDF"]
pb.inputs["Base Color"].default_value = (0.10, 0.075, 0.04, 1)
pb.inputs["Metallic"].default_value = 1.0
pb.inputs["Roughness"].default_value = 0.42
kor_m.use_nodes = True
kb = kor_m.node_tree.nodes["Principled BSDF"]
kb.inputs["Base Color"].default_value = (1.0, 0.25, 0.04, 1)
kb.inputs["Emission Color"].default_value = (1.0, 0.28, 0.04, 1)
kb.inputs["Emission Strength"].default_value = 6.0
for ob in (kase, kapak, ekler):
    ob.data.materials.append(pirinc)
mum.data.materials.append(mum_m)
kor.data.materials.append(kor_m)

# ============================ BIRLESTIR ============================
bpy.ops.object.select_all(action='DESELECT')
for ob in (kase, kapak, ekler, mum, kor):
    ob.select_set(True)
bpy.context.view_layer.objects.active = kase
bpy.ops.object.join()
ob = bpy.context.active_object
ob.name = "SM_Buhurdan"
ob.data.name = "SM_Buhurdan"

bpy.ops.object.mode_set(mode='EDIT')
bpy.ops.mesh.select_all(action='SELECT')
bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.02)
bpy.ops.object.mode_set(mode='OBJECT')

me = ob.data
zs = [v.co.z for v in me.vertices]
xs = [v.co.x for v in me.vertices]
print("BOUNDS m  x", round(min(xs), 4), round(max(xs), 4), " z", round(min(zs), 4), round(max(zs), 4),
      " tris", sum(len(p.vertices) - 2 for p in me.polygons), " mat", [m.name for m in me.materials])
print("PENCERE merkezi z (m):", round(ZL + 0.050, 4), " KOR z (m):", round(ZL - 0.034, 4))

if ONIZLE:
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'
    sc.cycles.samples = 40
    sc.cycles.device = 'CPU'
    sc.render.resolution_x = 760
    sc.render.resolution_y = 760
    w = bpy.data.worlds.new("W")
    sc.world = w
    w.use_nodes = True
    w.node_tree.nodes["Background"].inputs[0].default_value = (0.02, 0.02, 0.025, 1)
    w.node_tree.nodes["Background"].inputs[1].default_value = 1.0
    for ad, konum, guc, boy in (("anahtar", (0.5, -0.6, 0.3), 220, 0.5), ("dolgu", (-0.6, -0.3, -0.5), 60, 0.6)):
        ld = bpy.data.lights.new(ad, 'AREA')
        ld.energy = guc
        ld.size = boy
        lo = bpy.data.objects.new(ad, ld)
        bpy.context.collection.objects.link(lo)
        lo.location = konum
    mid = Vector((0, 0, (min(zs) + max(zs)) / 2))
    for isim, kon in (("on", Vector((0.0, -0.95, 0.0))), ("yan", Vector((0.7, -0.6, 0.1)))):
        cam_d = bpy.data.cameras.new("C" + isim)
        cam_d.lens = 60
        cam = bpy.data.objects.new("C" + isim, cam_d)
        bpy.context.collection.objects.link(cam)
        cam.location = mid + kon
        yon = (mid - cam.location).normalized()
        cam.rotation_euler = yon.to_track_quat('-Z', 'Y').to_euler()
        sc.camera = cam
        sc.render.filepath = os.path.join(OUT, "onizleme_%s.png" % isim)
        bpy.ops.render.render(write_still=True)
        print("ONIZLEME", sc.render.filepath)

if ESYA:
    # Yerde duran esya: taban z=0. BP aktoru 0.03 olcekli oldugundan modeli 1/0.03 buyut (gercek boyut korunur).
    zmin = min(v.co.z for v in me.vertices)
    K = 1.0 / 0.03
    for v in me.vertices:
        v.co = Vector((v.co.x * K, v.co.y * K, (v.co.z - zmin) * K))
    me.update()
    print("ESYA yukseklik (aktor 0.03 ile carpilinca m):", max(v.co.z for v in me.vertices) * 0.03)
bpy.ops.object.select_all(action='DESELECT')
ob.select_set(True)
if not ONIZLE:
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, "SM_Buhurdan_Esya.fbx" if ESYA else "SM_Buhurdan.fbx"), use_selection=True,
                             object_types={'MESH'}, use_mesh_modifiers=False, mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False)
    print("FBX tamam")
