"""UE'den cikarilan tek-parca mobilya mesh'lerini (SourceAssets/MobilyaBolme/*.fbx) loose-part'lara ayirip raporlar ve
renkli, numarali onizleme PNG'leri cizer. blender --background --python mobilya_analiz.py -- tv_stand nightstand
Cikti: SourceAssets/MobilyaBolme/onizleme/<ad>_<gorunum>.png ve konsola parca listesi (boyutlar cm, FBX yerel uzayi).
"""
import bpy, math, os, sys, colorsys
from mathutils import Vector

KOK = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/SourceAssets/MobilyaBolme"
os.makedirs(KOK + "/onizleme", exist_ok=True)
ADLAR = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else ["tv_stand"]
GORUNUMLER = (("on", (0, -1, 0.0)), ("arka", (0, 1, 0.0)), ("yan", (1, 0, 0.0)), ("ust", (0, 0, 1)), ("capraz", (1, -1, 0.7)), ("capraz2", (-1, -1, 0.7)))


def parcalara_ayir(ob):
    bpy.context.view_layer.objects.active = ob
    ob.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.separate(type="LOOSE")
    bpy.ops.object.mode_set(mode="OBJECT")


def sinir(ob):
    ks = [ob.matrix_world @ Vector(c) for c in ob.bound_box]
    mn = Vector((min(k.x for k in ks), min(k.y for k in ks), min(k.z for k in ks)))
    mx = Vector((max(k.x for k in ks), max(k.y for k in ks), max(k.z for k in ks)))
    return mn, mx


for ad in ADLAR:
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
    parcalara_ayir(ob)
    parcalar = [o for o in bpy.context.scene.objects if o.type == "MESH"]
    gmn = Vector((1e9, 1e9, 1e9)); gmx = Vector((-1e9, -1e9, -1e9))
    for p in parcalar:
        mn, mx = sinir(p)
        gmn = Vector((min(gmn.x, mn.x), min(gmn.y, mn.y), min(gmn.z, mn.z)))
        gmx = Vector((max(gmx.x, mx.x), max(gmx.y, mx.y), max(gmx.z, mx.z)))
    print("=====", ad, "parca", len(parcalar), "genel (cm) x %.0f..%.0f y %.0f..%.0f z %.0f..%.0f" % tuple(
        v * 100 for pair in zip(gmn, gmx) for v in pair))
    gorunur = []
    rows = []
    for i, p in enumerate(parcalar):
        mn, mx = sinir(p)
        boy = (mx - mn)
        dev = all(boy[k] >= (gmx[k] - gmn[k]) * 0.97 for k in range(3)) and len(p.data.polygons) < 100
        rows.append((i, len(p.data.polygons), mn * 100, mx * 100, dev))
        p["idx"] = i
        if not dev:
            gorunur.append(p)
        else:
            p.hide_render = True
    for i, n, mn, mx, dev in sorted(rows, key=lambda r: -r[1]):
        print("  P%02d %5d poly  x %5.0f..%5.0f  y %5.0f..%5.0f  z %5.0f..%5.0f  (%3.0fx%3.0fx%3.0f)%s" % (
            i, n, mn.x, mx.x, mn.y, mx.y, mn.z, mx.z, mx.x - mn.x, mx.y - mn.y, mx.z - mn.z, "  [DEV SINIR KUTUSU: gizli]" if dev else ""))
    for p in parcalar:
        i = p["idx"]
        r, g, b = colorsys.hsv_to_rgb((i * 0.137) % 1.0, 0.8, 0.95)
        m = bpy.data.materials.new("m%d" % i)
        m.diffuse_color = (r, g, b, 1)
        p.data.materials.clear()
        p.data.materials.append(m)
    merkez = (gmn + gmx) / 2
    yar = max((gmx - gmn).length / 2, 0.01)
    # numara etiketleri
    etiketler = []
    for p in gorunur:
        mn, mx = sinir(p)
        c = bpy.data.curves.new("t%d" % p["idx"], "FONT")
        c.body = str(p["idx"])
        c.size = yar * 0.07
        c.align_x = "CENTER"
        t = bpy.data.objects.new("t%d" % p["idx"], c)
        bpy.context.scene.collection.objects.link(t)
        t.location = (mn + mx) / 2
        etiketler.append(t)
    sc = bpy.context.scene
    sc.render.engine = "BLENDER_WORKBENCH"
    sc.display.shading.color_type = "MATERIAL"
    sc.display.shading.light = "STUDIO"
    sc.render.resolution_x, sc.render.resolution_y = 1000, 750
    sc.world = bpy.data.worlds.new("w")
    sc.world.color = (0.2, 0.2, 0.22)
    for ad_g, yon in GORUNUMLER:
        cam = bpy.data.cameras.new("c")
        cam.type = "ORTHO"
        cam.ortho_scale = yar * 2.3
        co = bpy.data.objects.new("c", cam)
        sc.collection.objects.link(co)
        d = Vector(yon).normalized()
        co.location = merkez + d * yar * 6
        co.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
        sc.camera = co
        for t in etiketler:
            t.rotation_euler = co.rotation_euler
            t.location = t.location  # etiketler kameraya doner
        sc.render.filepath = "%s/onizleme/%s_%s.png" % (KOK, ad, ad_g)
        bpy.ops.render.render(write_still=True)
        bpy.data.objects.remove(co)
print("BITTI")
