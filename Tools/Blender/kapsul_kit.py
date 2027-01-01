"""Duvara monte cam anahtar kapsulu (siyah metal cerceve + cam, ustte mentese kapak). 18.12.
Calistir:  blender --background --python kapsul_kit.py
Cikti:  Tools/Blender/kapsul/SM_Kapsul_Govde.fbx , SM_Kapsul_Kapak.fbx , Kapsul.blend , onizleme.png
Olcu metre. Arka duvar yuzu y=0; kapsul on yuzu Blender -Y yonunde (FBX -> UE'de +Y beklenir, UE'de bounds ile dogrulanir).
Govde orijini: arka yuzun merkezi, kutunun dikey ortasi (z=0). Kapak orijini: mentese ekseni (kapagin arka alt kenari).
Materyal slotlari her iki mesh'te ayni sirayla: 0 = Metal_Siyah, 1 = Cam.
"""
import bpy, bmesh, math, os
from mathutils import Matrix, Vector

OUT = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/kapsul"
os.makedirs(OUT, exist_ok=True)
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete()

# ---- olculer (m) ----
W, D, H = 0.340, 0.220, 0.230       # genislik, derinlik, yukseklik
R = 0.042                            # on koselerin yuvarlama yaricapi
RAY = 0.010                          # cerceve kalinligi
BAND = 0.011                         # alt ray yuksekligi
KAPAK_H = 0.022                      # kapak cercevesinin yuksekligi
CAM_T = 0.0030
ZB, ZT = -H / 2, H / 2 - KAPAK_H     # govde alt / ust (kapak tabani)
ZTOP = H / 2

mat_metal = bpy.data.materials.new("Metal_Siyah")
mat_metal.use_nodes = True
pb = mat_metal.node_tree.nodes["Principled BSDF"]
pb.inputs["Base Color"].default_value = (0.012, 0.012, 0.014, 1)
pb.inputs["Metallic"].default_value = 0.65
pb.inputs["Roughness"].default_value = 0.42
mat_cam = bpy.data.materials.new("Cam")
mat_cam.use_nodes = True
pc = mat_cam.node_tree.nodes["Principled BSDF"]
pc.inputs["Base Color"].default_value = (0.85, 0.95, 0.92, 1)
pc.inputs["Roughness"].default_value = 0.03
for ad in ("Transmission Weight", "Transmission"):
    if ad in pc.inputs:
        pc.inputs[ad].default_value = 1.0
        break
if "IOR" in pc.inputs:
    pc.inputs["IOR"].default_value = 1.45
mat_cam.blend_method = 'BLEND' if hasattr(mat_cam, 'blend_method') else None


def footprint(xl, xr, yb, yf, r, seg=7):
    """Arka kenar yb, on kenar yf (yf < yb). Ust gorunumde SAAT YONU TERSI. Yalniz on koseler yuvarlak.
    Acik cizgi: arka-sol -> on-sol koseden -> on -> sag koseden -> arka-sag."""
    p = [Vector((xl, yb, 0))]
    cx, cy = xl + r, yf + r
    for i in range(seg + 1):
        a = math.pi + (math.pi / 2) * i / seg          # 180 -> 270 derece
        p.append(Vector((cx + r * math.cos(a), cy + r * math.sin(a), 0)))
    cx = xr - r
    for i in range(seg + 1):
        a = math.pi * 1.5 + (math.pi / 2) * i / seg    # 270 -> 360
        p.append(Vector((cx + r * math.cos(a), cy + r * math.sin(a), 0)))
    p.append(Vector((xr, yb, 0)))
    return p


def normals2d(pts, closed):
    n = len(pts)
    seg = []
    rng = range(n) if closed else range(n - 1)
    for i in rng:
        d = (pts[(i + 1) % n] - pts[i]).normalized()
        seg.append(Vector((d.y, -d.x, 0)))
    out = []
    for i in range(n):
        if closed:
            a, b = seg[(i - 1) % n], seg[i % n]
        else:
            a = seg[max(i - 1, 0)]
            b = seg[min(i, n - 2)]
        v = (a + b)
        v = v.normalized() if v.length > 1e-6 else b
        d = max(0.5, v.dot(b))
        out.append((v, d))
    return out


def shell(bm, pts, z0, z1, t, closed, mat):
    """Cizgi boyunca duvar (kalinlik t, merkezden icerye/disariya t/2). closed: halka; degilse uc kapakli serit."""
    n = len(pts)
    nm = normals2d(pts, closed)
    ot, ob, it, ib = [], [], [], []
    for p, (v, d) in zip(pts, nm):
        o = p + v * (t / 2 / d)
        i = p - v * (t / 2 / d)
        ot.append(bm.verts.new((o.x, o.y, z1)))
        ob.append(bm.verts.new((o.x, o.y, z0)))
        it.append(bm.verts.new((i.x, i.y, z1)))
        ib.append(bm.verts.new((i.x, i.y, z0)))
    fs = []
    rng = range(n) if closed else range(n - 1)
    for i in rng:
        j = (i + 1) % n
        fs.append(bm.faces.new((ob[i], ob[j], ot[j], ot[i])))     # dis
        fs.append(bm.faces.new((ib[j], ib[i], it[i], it[j])))     # ic
        fs.append(bm.faces.new((ot[i], ot[j], it[j], it[i])))     # ust
        fs.append(bm.faces.new((ob[j], ob[i], ib[i], ib[j])))     # alt
    if not closed:
        fs.append(bm.faces.new((ob[0], ib[0], it[0], ot[0])))
        fs.append(bm.faces.new((ib[-1], ob[-1], ot[-1], it[-1])))
    for f in fs:
        f.material_index = mat
    bmesh.ops.recalc_face_normals(bm, faces=fs)


def plaka(bm, pts, z0, z1, mat):
    """Kapali cokgen levha (z0..z1)."""
    alt = [bm.verts.new((p.x, p.y, z0)) for p in pts]
    ust = [bm.verts.new((p.x, p.y, z1)) for p in pts]
    fs = [bm.faces.new(list(reversed(alt))), bm.faces.new(ust)]
    n = len(pts)
    for i in range(n):
        j = (i + 1) % n
        fs.append(bm.faces.new((alt[i], alt[j], ust[j], ust[i])))
    for f in fs:
        f.material_index = mat
    bmesh.ops.recalc_face_normals(bm, faces=fs)


def kutu(bm, cx, cy, cz, sx, sy, sz, mat=0, rot=None):
    r = bmesh.ops.create_cube(bm, size=1.0)
    m = Matrix.Translation((cx, cy, cz))
    if rot is not None:
        m = m @ rot
    m = m @ Matrix.Diagonal((sx, sy, sz, 1.0))
    bmesh.ops.transform(bm, matrix=m, verts=r['verts'])
    for f in {f for v in r['verts'] for f in v.link_faces}:
        f.material_index = mat


def silindir(bm, cx, cy, cz, rad, uz, eksen='Z', mat=0, seg=14):
    r = bmesh.ops.create_cone(bm, cap_ends=True, segments=seg, radius1=rad, radius2=rad, depth=uz)
    rot = {'Z': Matrix.Identity(4), 'X': Matrix.Rotation(math.pi / 2, 4, 'Y'), 'Y': Matrix.Rotation(math.pi / 2, 4, 'X')}[eksen]
    bmesh.ops.transform(bm, matrix=Matrix.Translation((cx, cy, cz)) @ rot, verts=r['verts'])
    for f in {f for v in r['verts'] for f in v.link_faces}:
        f.material_index = mat


def mesh_yap(ad, bm, ofset=Vector((0, 0, 0))):
    bmesh.ops.translate(bm, vec=-ofset, verts=bm.verts)
    me = bpy.data.meshes.new(ad)
    bm.to_mesh(me)
    bm.free()
    me.materials.append(mat_metal)
    me.materials.append(mat_cam)
    for p in me.polygons:
        p.use_smooth = True
    ob = bpy.data.objects.new(ad, me)
    bpy.context.collection.objects.link(ob)
    return ob


# ============ GOVDE ============
bm = bmesh.new()
rail_pts = footprint(-W / 2 + RAY / 2, W / 2 - RAY / 2, -RAY / 2, -(D - RAY / 2), R - RAY / 2)
# alt ray (arka kenar dahil kapali halka)
shell(bm, rail_pts, ZB, ZB + BAND, RAY, True, 0)
# cam duvar (acik U serit): ray ortasindan
shell(bm, rail_pts, ZB + BAND, ZT, CAM_T, False, 1)
# alt cam taban
plaka(bm, rail_pts, ZB + BAND, ZB + BAND + CAM_T, 1)
# ust ray: govdenin tepesinde ince cerceve (kapak oturur)
shell(bm, rail_pts, ZT - 0.004, ZT, RAY, True, 0)
# dikey direkler: arka iki kose + on iki yuvarlak kose
hz = (ZT - ZB - BAND)
zc = ZB + BAND + hz / 2
for sx in (-1, 1):
    kutu(bm, sx * (W / 2 - RAY / 2), -RAY / 2, zc, RAY, RAY, hz, 0)
cx_l, cx_r, cy_ = -W / 2 + R, W / 2 - R, -(D - R)
for sx, cx in ((-1, cx_l), (1, cx_r)):
    a = math.radians(45)
    px = cx + sx * (R - RAY / 2) * math.cos(a)
    py = cy_ - (R - RAY / 2) * math.sin(a)
    silindir(bm, px, py, zc, RAY * 0.5, hz, 'Z', 0, 10)
# duvar baglanti kulaklari (yanlarda, duvara vidali): ust ve alt
for sx in (-1, 1):
    for sz in (-1, 1):
        kutu(bm, sx * (W / 2 + 0.010), -0.0015, sz * 0.058, 0.030, 0.003, 0.034, 0)
        silindir(bm, sx * (W / 2 + 0.0135), -0.0042, sz * 0.058, 0.0045, 0.0016, 'Y', 0, 10)
# ic menteşe yaprakları (govde tarafi): arka ust kenarda iki kucuk plaka
for sx in (-1, 1):
    kutu(bm, sx * 0.105, -0.0015, ZT - 0.012, 0.034, 0.003, 0.026, 0)
govde = mesh_yap("SM_Kapsul_Govde", bm)

# ============ KAPAK ============
bm = bmesh.new()
ox, oy, oz = 0.0, -0.006, ZT                    # kapak orijini = mentese ekseni
shell(bm, rail_pts, ZT, ZTOP, RAY, True, 0)      # kapak cercevesi
plaka(bm, rail_pts, ZT + KAPAK_H / 2 - CAM_T / 2, ZT + KAPAK_H / 2 + CAM_T / 2, 1)   # ust cam
# mentese mafsallari (arka kenarda iki adet)
for sx in (-1, 1):
    silindir(bm, sx * 0.105, oy, ZT + 0.0055, 0.0058, 0.034, 'X', 0, 12)
    kutu(bm, sx * 0.105, -0.0015, ZT + 0.016, 0.034, 0.003, 0.012, 0)
# on kilit dili: kapagin on ortasindan asagi, govde on rayinin onune iner
kutu(bm, 0, -(D + 0.0025), ZTOP - 0.020, 0.050, 0.005, 0.040, 0)
kutu(bm, 0, -(D - 0.002), ZTOP - 0.036, 0.040, 0.014, 0.006, 0)     # dilin geriye kivrilen ucu
# tutma cikintisi (dilin ustunde kucuk tirnak)
kutu(bm, 0, -(D + 0.007), ZTOP - 0.004, 0.026, 0.012, 0.004, 0)
kapak = mesh_yap("SM_Kapsul_Kapak", bm, Vector((ox, oy, oz)))
kapak.location = (ox, oy, oz)                     # sahnede yerinde dursun (orijin = mentese); FBX'e ofsetsiz mesh gider

# ============ onizleme sahnesi ============
duvar = bpy.data.objects.new("Duvar", bpy.data.meshes.new("Duvar"))
bmw = bmesh.new()
kutu(bmw, 0, 0.05, 0, 3.0, 0.1, 2.0, 0)
bmw.to_mesh(duvar.data)
bmw.free()
bpy.context.collection.objects.link(duvar)
dm = bpy.data.materials.new("DuvarMat")
dm.use_nodes = True
dm.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.78, 0.77, 0.74, 1)
dm.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value = 0.9
duvar.data.materials.append(dm)
cam = bpy.data.objects.new("Kamera", bpy.data.cameras.new("Kamera"))
bpy.context.collection.objects.link(cam)
cam.location = (0.62, -0.78, 0.30)
d = Vector((0.0, -0.11, 0.0)) - cam.location
cam.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler()
cam.data.lens = 55
bpy.context.scene.camera = cam
for ad, loc, e in (("L1", (0.5, -1.0, 0.8), 80), ("L2", (-0.8, -0.8, 0.4), 30)):
    l = bpy.data.objects.new(ad, bpy.data.lights.new(ad, 'AREA'))
    l.location = loc
    l.data.energy = e
    l.data.size = 1.0
    l.rotation_euler = (Vector((0, -0.1, 0)) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
    bpy.context.collection.objects.link(l)
sc = bpy.context.scene
sc.render.engine = 'CYCLES'
sc.cycles.device = 'CPU'
sc.cycles.samples = 128
sc.cycles.use_denoising = True
sc.render.resolution_x, sc.render.resolution_y = 640, 460
sc.render.filepath = os.path.join(OUT, "onizleme.png")
sc.world = bpy.data.worlds.new("W")
sc.world.use_nodes = True
sc.world.node_tree.nodes["Background"].inputs[0].default_value = (0.8, 0.8, 0.8, 1)
sc.world.node_tree.nodes["Background"].inputs[1].default_value = 0.6
bpy.ops.render.render(write_still=True)

# ============ FBX ============
for ob, ad in ((govde, "SM_Kapsul_Govde"), (kapak, "SM_Kapsul_Kapak")):
    bpy.ops.object.select_all(action='DESELECT')
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    loc = ob.location.copy()
    ob.location = (0, 0, 0)                      # FBX'e orijinde cikar (mesh zaten menteşe orijinine gore)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, ad + ".fbx"), use_selection=True, object_types={'MESH'},
                             use_mesh_modifiers=False, mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False)
    ob.location = loc
for ob in (govde, kapak):
    ys = [v.co.y for v in ob.data.vertices]
    xs = [v.co.x for v in ob.data.vertices]
    zs = [v.co.z for v in ob.data.vertices]
    print(ob.name, "x", round(min(xs), 4), round(max(xs), 4), "y", round(min(ys), 4), round(max(ys), 4), "z", round(min(zs), 4), round(max(zs), 4),
          "tris", sum(len(p.vertices) - 2 for p in ob.data.polygons))
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, "Kapsul.blend"))
print("KAPSUL TAMAM")
