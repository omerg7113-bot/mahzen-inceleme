"""Boğma pozu: kollar ve parmaklar OYUNCUNUN boynunu tutar. Bone-animasyonu (1 kare) olarak FBX'e yazılır.

Kullanım: blender -b kiz_jumpscare_v7.blend --python bogma_pozu.py -- <cikti.fbx> [onizleme_klasoru]
Koordinatlar: UE (cm, aktör orijini) -> Blender (m): B = (x/100, -y/100, z/100). Yüz UE'de +Y'ye bakar.
Oyuncu kamerası kafa kemiğinden 70 cm önde (UE +Y), boyun kameranın ~16 cm altında ve ~8 cm gerisinde.
"""
import bpy, sys, os, math
from mathutils import Vector, Quaternion, Euler

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
CIKTI = argv[0] if argv else r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/kiz_bogma_anim.fbx"
ONIZ = argv[1] if len(argv) > 1 else None

arm = [o for o in bpy.data.objects if o.type == 'ARMATURE'][0]
bpy.context.view_layer.objects.active = arm
bpy.ops.object.mode_set(mode='POSE')
pb = arm.pose.bones
aw = arm.matrix_world


def dunya(ad):
    return aw @ pb[ad].head


def ue(v):   # blender dunya -> UE cm
    return (round(v.x * 100, 1), round(-v.y * 100, 1), round(v.z * 100, 1))


for ad in ("head", "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l", "middle_01_l", "hand_r"):
    print("BP", ad, ue(dunya(ad)))

# ---- hedefler (UE cm) ----
KAMERA = Vector((0.0, -5.4 + 70.0, 347.8))
BOYUN = Vector((0.0, KAMERA.y + float(os.environ.get("B_GERI", 6.0)), KAMERA.z - float(os.environ.get("B_ASAGI", 16.0))))
YAN = float(os.environ.get("B_YAN", 8.5))
ON = float(os.environ.get("B_ON", -3.0))   # bilek boynun önünde (kıza doğru = -y)


def bl(x, y, z):
    return Vector((x / 100.0, -y / 100.0, z / 100.0))


hedefler = {"l": bl(YAN, BOYUN.y + ON, BOYUN.z), "r": bl(-YAN, BOYUN.y + ON, BOYUN.z)}
print("BP hedefler", {k: ue(v) for k, v in hedefler.items()})

# ---- iki kemikli analitik IK: omuz-dirsek-bilek (kisitsiz, kalici poz) ----
def eksen_dondur(ad, eski_hedef, yeni_hedef):
    """Kemigi, basi etrafinda, ucu eski_hedef'ten yeni_hedef'e bakacak sekilde doner (dunya uzayi)."""
    b = pb[ad]
    bas = aw @ b.head
    q = (eski_hedef - bas).normalized().rotation_difference((yeni_hedef - bas).normalized())
    T = __import__("mathutils").Matrix.Translation(bas)
    b.matrix = aw.inverted() @ (T @ q.to_matrix().to_4x4() @ T.inverted() @ (aw @ b.matrix))
    bpy.context.view_layer.update()


for t in ("l", "r"):
    S = aw @ pb["upperarm_" + t].head
    E0 = aw @ pb["lowerarm_" + t].head
    W0 = aw @ pb["hand_" + t].head
    a, bb = (E0 - S).length, (W0 - E0).length
    H = hedefler[t]
    d = min((H - S).length, a + bb - 0.001)
    ekseni = (H - S).normalized()
    x = (d * d + a * a - bb * bb) / (2 * d)
    h = math.sqrt(max(a * a - x * x, 0.0))
    pole = Vector((0.35 if t == "l" else -0.35, 0.0, -1.0))
    pole = (pole - ekseni * pole.dot(ekseni)).normalized()
    E1 = S + ekseni * x + pole * h
    W1 = S + ekseni * d
    print("BP ik", t, "dirsek", ue(E1), "bilek", ue(W1), "uzunluk", round(a * 100, 1), round(bb * 100, 1))
    eksen_dondur("upperarm_" + t, E0, E1)
    # alt kol: upperarm dondukten sonra dirsegin yeni yeri E1, bilegin guncel yeri okunur
    Wsimdi = aw @ pb["hand_" + t].head
    eksen_dondur("lowerarm_" + t, Wsimdi, W1)
    print("BP ik sonuc", t, "dirsek", ue(aw @ pb["lowerarm_" + t].head), "bilek", ue(aw @ pb["hand_" + t].head))
    # el yonu: parmaklar boynun yanindan ARKAYA dogru uzansin (hafif asagi, iceri)
    uc0 = aw @ pb["middle_03_" + t].tail
    L = (uc0 - W1).length
    D = Vector((-(1 if t == "l" else -1) * float(os.environ.get("B_DX", 0.55)), -float(os.environ.get("B_DY", 0.75)), float(os.environ.get("B_DZ", -0.35)))).normalized()
    eksen_dondur("hand_" + t, uc0, W1 + D * L)
    print("BP el", t, "parmak ucu", ue(aw @ pb["middle_03_" + t].tail))
empties = {}
# ---- el: parmaklar boyunu saracak şekilde kıvrılır (eksen/işaret ortam değişkeniyle ayarlanır) ----
KIVRIM = math.radians(float(os.environ.get("B_KIVRIM", 70)))
EKSEN = os.environ.get("B_EKSEN", "X")
ISARET = float(os.environ.get("B_ISARET", 1.0))
EL_ROLL = math.radians(float(os.environ.get("B_ELROLL", 0)))
EL_YAW = math.radians(float(os.environ.get("B_ELYAW", 0)))
for t in ("l", "r"):
    s = 1.0 if t == "l" else float(os.environ.get("B_SAG_ISARET", 1.0))
    for f in ("index", "middle", "ring", "pinky"):
        for k, oran in (("01", 0.8), ("02", 1.0), ("03", 0.8)):
            b = pb.get("%s_%s_%s" % (f, k, t))
            if b is None:
                continue
            b.rotation_mode = 'XYZ'
            idx = "XYZ".index(EKSEN)
            e = [0.0, 0.0, 0.0]
            e[idx] = ISARET * KIVRIM * oran
            b.rotation_euler = Euler(e, 'XYZ')
    for k, oran in (("01", 0.4), ("02", 0.6), ("03", 0.5)):
        b = pb.get("thumb_%s_%s" % (k, t))
        if b is None:
            continue
        b.rotation_mode = 'XYZ'
        idx = "XYZ".index(EKSEN)
        e = [0.0, 0.0, 0.0]
        e[idx] = ISARET * KIVRIM * oran
        b.rotation_euler = Euler(e, 'XYZ')
bpy.context.view_layer.update()

# ---- poz -> tek kare animasyon (IK kısıtları temizlenir) ----
arm.animation_data_create()
act = bpy.data.actions.new("BogmaPozu")
arm.animation_data.action = act
bpy.context.scene.frame_start, bpy.context.scene.frame_end = 1, 2
for fr in (1, 2):
    for b in pb:
        b.keyframe_insert("location", frame=fr, group=b.name)
        b.keyframe_insert("rotation_quaternion" if b.rotation_mode == 'QUATERNION' else "rotation_euler", frame=fr, group=b.name)
        b.keyframe_insert("scale", frame=fr, group=b.name)
for t in empties.values():
    bpy.data.objects.remove(t)
print("BP aksiyon", act.name if act else None)
bpy.context.view_layer.update()
for t in ("l", "r"):
    for ad in ("lowerarm_", "hand_"):
        print("BP son", ad + t, ue(aw @ pb[ad + t].head))
    for ad in ("middle_03_", "index_03_", "thumb_03_"):
        print("BP uc", ad + t, ue(aw @ pb[ad + t].tail))
print("BP boyun merkezi", ue(bl(0, BOYUN.y, BOYUN.z)), "yaricap ~5.5")

if ONIZ:
    import numpy as np
    sys.path.append(r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender")
    import kafa_render as kr
    kr.sahne_kur(900)
    sc = bpy.context.scene
    sc.display.shading.color_type = 'SINGLE'
    sc.display.shading.single_color = (0.8, 0.75, 0.6)
    sc.display.shading.light = 'STUDIO'
    kam = bpy.data.objects.get("OYUNCU_KAM")
    kam.data.angle = math.radians(float(os.environ.get("B_FOV", 75)))
    kp = bl(KAMERA.x, KAMERA.y, KAMERA.z)
    kam.location = kp
    hedef_bak = Vector((0, -(-5.4) / 100.0, 3.478))
    kam.rotation_euler = (hedef_bak - kp).normalized().to_track_quat('-Z', 'Y').to_euler()
    sc.camera = kam
    sc.render.resolution_x, sc.render.resolution_y = 1000, 560
    os.makedirs(ONIZ, exist_ok=True)
    sc.render.filepath = os.path.join(ONIZ, "bogma_on")
    bpy.ops.render.render(write_still=True)
    # oyuncu boynu (silindir) ve kamera işareti
    bpy.ops.mesh.primitive_cylinder_add(radius=0.055, depth=0.16, location=bl(0, BOYUN.y, BOYUN.z))
    boyun = bpy.context.active_object
    boyun.name = "ZZ_boyun"
    for ad, konum, yaricap in (("ZZ_kamera", bl(KAMERA.x, KAMERA.y, KAMERA.z), 0.09),):
        bpy.ops.mesh.primitive_uv_sphere_add(radius=yaricap, location=konum)
        bpy.context.active_object.name = ad
    # yan + üst görünümler
    for ad, kp2, hd in (("yan", bl(260, 30, 335), bl(0, 40, 335)), ("ust", bl(0, 40, 520), bl(0, 40, 330)), ("on2", bl(0, 260, 340), bl(0, 40, 335))):
        kam.location = kp2
        kam.data.angle = math.radians(float(os.environ.get("B_FOV2", 40)))
        kam.rotation_euler = (hd - kp2).normalized().to_track_quat('-Z', 'Y' if ad != "ust" else 'X').to_euler()
        sc.render.filepath = os.path.join(ONIZ, "bogma_" + ad)
        bpy.ops.render.render(write_still=True)

if not os.environ.get("B_FBX_YOK"):
    for o in bpy.data.objects:
        o.select_set(o.type == 'ARMATURE')
    bpy.ops.export_scene.fbx(filepath=CIKTI, use_selection=True, object_types={'ARMATURE'},
                             add_leaf_bones=False, bake_anim=True, bake_anim_use_all_actions=False,
                             bake_anim_use_nla_strips=False, bake_anim_force_startend_keying=True,
                             bake_anim_step=1.0, path_mode='AUTO')
    print("BP FBX ->", CIKTI)



