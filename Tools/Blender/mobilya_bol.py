"""Tek parca mobilya mesh'lerini GOVDE + hareketli PARCALAR olarak boler (17.11).
Girdi : SourceAssets/MobilyaBolme/<ad>.fbx  (UE'den cikarilmis; mobilya_analiz.py ile parca numaralari)
Cikti : SourceAssets/MobilyaBolme/out/<ad>_Govde.fbx , <ad>_door_NN.fbx , <ad>_drawer_NN.fbx
Orijin hepsinde ayni (orijinal mesh orijini) -> parca aktoru govde aktoruyle ayni transform.
blender --background --python mobilya_bol.py -- tv_stand banyo
"""
import bpy, bmesh, math, os, sys
from mathutils import Vector, Matrix

KOK = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/SourceAssets/MobilyaBolme"
OUT = KOK + "/out"
os.makedirs(OUT, exist_ok=True)
UCX = set()
ADLAR = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []


def yukle(ad):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=KOK + "/" + ad + ".fbx")
    meshler = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    for o in bpy.context.scene.objects:
        o.select_set(False)
    for o in meshler:
        o.select_set(True)
    bpy.context.view_layer.objects.active = meshler[0]
    if len(meshler) > 1:
        bpy.ops.object.join()
    ob = bpy.context.view_layer.objects.active
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    bpy.context.view_layer.objects.active = ob
    ob.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.separate(type="LOOSE")
    bpy.ops.object.mode_set(mode="OBJECT")
    parcalar = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    ks = [o.matrix_world @ Vector(c) for o in parcalar for c in o.bound_box]
    gmn = Vector((min(k.x for k in ks), min(k.y for k in ks), min(k.z for k in ks)))
    gmx = Vector((max(k.x for k in ks), max(k.y for k in ks), max(k.z for k in ks)))
    global UCX
    UCX = set()
    for i, p in enumerate(parcalar):
        b = [p.matrix_world @ Vector(c) for c in p.bound_box]
        mn = Vector((min(k.x for k in b), min(k.y for k in b), min(k.z for k in b)))
        mx = Vector((max(k.x for k in b), max(k.y for k in b), max(k.z for k in b)))
        if all((mx[k] - mn[k]) >= (gmx[k] - gmn[k]) * 0.97 for k in range(3)) and len(p.data.polygons) < 100:
            UCX.add(i)   # UE basit carpisma govdesi (UCX): gorsel degil
    return parcalar


def birlestir(parcalar, idx, ad):
    objs = [parcalar[i] for i in idx]
    for o in bpy.context.scene.objects:
        o.select_set(False)
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    if len(objs) > 1:
        bpy.ops.object.join()
    ob = bpy.context.view_layer.objects.active
    ob.name = ad
    ob.data.name = ad
    return ob


def dondur(ob, pivot_cm, aci_derece):
    """Z ekseni etrafinda, pivot (cm, x,y) noktasi merkezli dondur (Blender olcegi: metre)."""
    p = Vector((pivot_cm[0] / 100.0, pivot_cm[1] / 100.0, 0))
    M = Matrix.Translation(p) @ Matrix.Rotation(math.radians(aci_derece), 4, "Z") @ Matrix.Translation(-p)
    ob.data.transform(M)


def disa_aktar(ob):
    for o in bpy.context.scene.objects:
        o.select_set(False)
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=OUT + "/" + ob.name + ".fbx", use_selection=True, object_types={"MESH"},
                             use_mesh_modifiers=False, add_leaf_bones=False, bake_anim=False, path_mode="AUTO")
    print("CIKTI", ob.name, len(ob.data.polygons), "poly")


def tumu_disa(parcalar, gruplar, govde_ad):
    """gruplar: {ad: [idx]}; kalan her sey govde."""
    kullanilan = set(i for l in gruplar.values() for i in l)
    kalan = [i for i in range(len(parcalar)) if i not in kullanilan and i not in UCX]
    # onemli: birlestirmeden once indeksleri sabit tutmak icin nesneleri once listede topla
    objs = {}
    for ad, idx in gruplar.items():
        objs[ad] = [parcalar[i] for i in idx]
    govde_objs = [parcalar[i] for i in kalan]
    return objs, govde_objs




# ------------------------------------------------------------------ yardimcilar (kutu, bant kesme)
def uv_sabit(ob):
    """Nesnenin ilk yuzunun UV ortalamasi: yeni uretilen geometri bu noktayi ornekler (duz ahsap rengi)."""
    bm = bmesh.new()
    bm.from_mesh(ob.data)
    uvl = bm.loops.layers.uv.active
    bm.faces.ensure_lookup_table()
    f = bm.faces[0]
    u = sum(l[uvl].uv.x for l in f.loops) / len(f.loops)
    v = sum(l[uvl].uv.y for l in f.loops) / len(f.loops)
    bm.free()
    return (u, v)


def kutu_ob(ad, x0, x1, y0, y1, z0, z1, mat, uv, acik_ust=True, kal=1.5):
    """Acik ustlu cekmece kutusu: taban + 4 yan (cm). Blender metre."""
    me = bpy.data.meshes.new(ad)
    bm = bmesh.new()
    s = 0.01
    t = kal * s

    def kutu(ax0, ax1, ay0, ay1, az0, az1):
        cx, cy, cz = (ax0 + ax1) / 2 * s, (ay0 + ay1) / 2 * s, (az0 + az1) / 2 * s
        m = Matrix.Translation((cx, cy, cz)) @ Matrix.Diagonal(((ax1 - ax0) * s, (ay1 - ay0) * s, (az1 - az0) * s, 1.0))
        bmesh.ops.create_cube(bm, size=1.0, matrix=m)

    kutu(x0, x1, y0, y1, z0, z0 + kal)                 # taban
    kutu(x0, x0 + kal, y0, y1, z0, z1)                 # yan -x
    kutu(x1 - kal, x1, y0, y1, z0, z1)                 # yan +x
    kutu(x0, x1, y0, y0 + kal, z0, z1)                 # on/arka y0
    kutu(x0, x1, y1 - kal, y1, z0, z1)                 # on/arka y1
    uvl = bm.loops.layers.uv.new("UVMap")
    for f in bm.faces:
        for l in f.loops:
            l[uvl].uv = uv
    bm.to_mesh(me)
    bm.free()
    me.materials.append(mat)
    ob = bpy.data.objects.new(ad, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def plaka_ob(ad, x0, x1, y0, y1, z0, z1, mat, uv):
    """Tek dolu kutu (cm)."""
    me = bpy.data.meshes.new(ad)
    bm = bmesh.new()
    s = 0.01
    m = Matrix.Translation(((x0 + x1) / 2 * s, (y0 + y1) / 2 * s, (z0 + z1) / 2 * s)) @ Matrix.Diagonal(((x1 - x0) * s, (y1 - y0) * s, (z1 - z0) * s, 1.0))
    bmesh.ops.create_cube(bm, size=1.0, matrix=m)
    uvl = bm.loops.layers.uv.new("UVMap")
    for f in bm.faces:
        for l in f.loops:
            l[uvl].uv = uv
    bm.to_mesh(me)
    bm.free()
    me.materials.append(mat)
    ob = bpy.data.objects.new(ad, me)
    bpy.context.scene.collection.objects.link(ob)
    return ob


def bant_kes(ob, z0_cm, z1_cm, ad):
    """ob'un z0..z1 (cm) arasindaki parcasini yeni nesne olarak dondurur (ob korunur)."""
    me = ob.data.copy()
    bm = bmesh.new()
    bm.from_mesh(me)
    s = 0.01
    bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=(0, 0, z0_cm * s), plane_no=(0, 0, 1),
                           clear_inner=True, clear_outer=False)
    bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=(0, 0, z1_cm * s), plane_no=(0, 0, 1),
                           clear_inner=False, clear_outer=True)
    bm.to_mesh(me)
    bm.free()
    yeni = bpy.data.objects.new(ad, me)
    bpy.context.scene.collection.objects.link(yeni)
    return yeni


def sinir_cm(ob):
    ks = [ob.matrix_world @ Vector(c) for c in ob.bound_box]
    return (Vector((min(k.x for k in ks), min(k.y for k in ks), min(k.z for k in ks))) * 100,
            Vector((max(k.x for k in ks), max(k.y for k in ks), max(k.z for k in ks))) * 100)


def malzeme(ob):
    return ob.data.materials[0]


def birlestir_listesi(objs, ad):
    for o in bpy.context.scene.objects:
        o.select_set(False)
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    if len(objs) > 1:
        bpy.ops.object.join()
    ob = bpy.context.view_layer.objects.active
    ob.name = ad
    ob.data.name = ad
    return ob


def rustic_bol(parcalar):
    """Sag/on yuz +Y. P00 = uc cekmece onunu iceren tek levha; P02/P05/P04 = ustten alta topuzlar. Levha z=67 ve z=39'dan kesilir."""
    mat = malzeme(parcalar[0])
    uv = uv_sabit(parcalar[0])
    plaka = parcalar[0]
    bantlar = [(67, 100), (39, 67), (0, 39)]       # ust, orta, alt
    topuz = [2, 5, 4]
    gruplar = {}
    for k, ((a, b), tz) in enumerate(zip(bantlar, topuz), 1):
        parca = bant_kes(plaka, a, b, "rustic_desk_drawer_%02d_on" % k)
        kutu = kutu_ob("kutu%d" % k, -81, -33, -34, 38, a + 3 if a > 0 else 12, b - 4 if b < 100 else 93, mat, uv)
        gruplar["rustic_desk_drawer_%02d" % k] = [parca, parcalar[tz], kutu]
    plaka_kullanildi = True
    return gruplar, [0] + topuz     # kullanilan orijinal indeksler (plaka dahil: kesilmis kopyalar kullanildi, orijinal silinir)


def antique_bol(parcalar):
    """On yuz -Y. Cekmece yuvalari (x0,x1,z0,z1) on panellerden; yuvaya tamamen sigan on tarafli (y<-26) kucuk parcalar kulplardir."""
    mat = malzeme(parcalar[137])
    uv = uv_sabit(parcalar[137])
    yuvalar = {
        "R1": (43, 75, 66, 76, 64, 134), "R2": (43, 75, 47, 61, 19, None), "R3": (43, 75, 32, 45, 21, None), "R4": (43, 75, 12, 30, 23, None),
        "L1": (-75, -43, 66, 76, 69, 135), "L2": (-75, -43, 47, 61, 20, None), "L3": (-75, -43, 32, 45, 22, None), "L4": (-75, -43, 12, 30, 24, None),
        "C1": (-37, 37, 66, 76, 55, 133),
    }
    ad_sirasi = ["C1", "L1", "L2", "L3", "L4", "R1", "R2", "R3", "R4"]
    gruplar = {}
    kullanilan = set()
    for n, k in enumerate(ad_sirasi, 1):
        x0, x1, z0, z1, panel, kutu_i = yuvalar[k]
        idx = [panel] + ([kutu_i] if kutu_i is not None else [])
        # kulplar: yuvanin icine tamamen sigan, on yuzdeki kucuk parcalar
        for i, p in enumerate(parcalar):
            if i in idx or i in kullanilan or i == 175:
                continue
            mn, mx = sinir_cm(p)
            if mn.x >= x0 - 1 and mx.x <= x1 + 1 and mn.z >= z0 - 1 and mx.z <= z1 + 1 and mx.y <= -26 and (mx.x - mn.x) < 30 and (mx.z - mn.z) < 12:
                idx.append(i)
        objs = [parcalar[i] for i in idx]
        kullanilan.update(idx)
        if kutu_i is None:
            objs.append(kutu_ob("kutu_" + k, x0 + 2, x1 - 2, -28, 2, z0 + 1, z1 - 1, mat, uv))
        gruplar["antique_desk_drawer_%02d" % n] = objs
    return gruplar, sorted(kullanilan)


def nightstand_bol(parcalar):
    """17.11: komodinin on yuzu (Blender -Y) acik gozdu; gercek iki cekmece uretilir (on panel + acik kutu + topuz). Sus aprunu govdede kalir."""
    mat, uv = malzeme(parcalar[2]), uv_sabit(parcalar[2])
    gruplar = {}
    for n, (z0, z1) in enumerate(((23, 44), (46, 67)), 1):
        gruplar["nightstand_drawer_%02d" % n] = [
            plaka_ob("pn%d" % n, -21, 21, -20.8, -18.6, z0, z1, mat, uv),
            kutu_ob("kt%d" % n, -19.5, 19.5, -18.6, 16, z0 + 1, z1 - 2, mat, uv, kal=1.2),
            plaka_ob("kp%d" % n, -1.6, 1.6, -22.6, -20.8, (z0 + z1) / 2 - 1.6, (z0 + z1) / 2 + 1.6, mat, uv),
        ]
    return gruplar, []

def dressing_bol(parcalar):
    sol, sag = [15, 16, 1, 2, 9], [13, 14, 12, 23, 24, 8]
    return {"dressing_drawer_01": [parcalar[i] for i in sol], "dressing_drawer_02": [parcalar[i] for i in sag]}, sol + sag


def islem(ad):
    parcalar = yukle(ad)
    print("=====", ad, len(parcalar), "parca")
    if ad in ("rustic_desk", "antique_desk", "nightstand", "dressing"):
        f = {"rustic_desk": rustic_bol, "antique_desk": antique_bol, "nightstand": nightstand_bol, "dressing": dressing_bol}[ad]
        gruplar_obj, kull = f(parcalar)
        govde = [p for i, p in enumerate(parcalar) if i not in kull and i not in UCX]
        disa_aktar(birlestir_listesi(govde, ad + "_Govde"))
        for gad, objs in gruplar_obj.items():
            disa_aktar(birlestir_listesi(objs, gad))
        return
    if ad == "tv_stand":
        gruplar = {"tv_stand_door_01": [11, 9, 5, 6, 1, 2], "tv_stand_door_02": [12, 10, 7, 8, 3, 4]}
        donus = {}
    elif ad == "banyo":
        # acik pozdaki kapaklar KAPALI poza dondurulur
        gruplar = {"banyo_door_01": [0, 11, 12, 2], "banyo_door_02": [1, 16, 17, 3]}
        donus = {"banyo_door_01": ((7.0, -80.0), 90.0), "banyo_door_02": ((7.0, 80.0), -90.0)}
    else:
        print("bilinmeyen", ad)
        return
    objs, govde = tumu_disa(parcalar, gruplar, ad + "_Govde")
    # govdeyi once birlestir/export et, sonra her grubu
    for o in bpy.context.scene.objects:
        o.select_set(False)
    for o in govde:
        o.select_set(True)
    bpy.context.view_layer.objects.active = govde[0]
    if len(govde) > 1:
        bpy.ops.object.join()
    g = bpy.context.view_layer.objects.active
    g.name = ad + "_Govde"
    g.data.name = g.name
    disa_aktar(g)
    for gad, lst in objs.items():
        for o in bpy.context.scene.objects:
            o.select_set(False)
        for o in lst:
            o.select_set(True)
        bpy.context.view_layer.objects.active = lst[0]
        if len(lst) > 1:
            bpy.ops.object.join()
        ob = bpy.context.view_layer.objects.active
        ob.name = gad
        ob.data.name = gad
        if gad in donus:
            dondur(ob, *donus[gad])
        disa_aktar(ob)


for ad in ADLAR:
    islem(ad)
print("BITTI")
