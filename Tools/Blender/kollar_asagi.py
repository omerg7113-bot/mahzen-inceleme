"""Normal duruş: kollar yanda aşağı sarkar, eller gevşek. Tek karelik animasyon FBX'i üretir.

Kullanım: blender -b kiz_jumpscare_v7.blend --python kollar_asagi.py -- <cikti.fbx> [onizleme_klasoru]
Koordinatlar: Blender dünya = UE aktör-göreli cm / 100 (y ters). Yüz UE'de +Y (Blender -Y).
bogma_pozu.py ile aynı yöntem: kısıtsız, kemik başını eksen alıp ucunu hedefe döndürme.
"""
import bpy, sys, os, math
from mathutils import Vector, Matrix

argv = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
CIKTI = argv[0] if argv else r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/kiz_normal_anim.fbx"
ONIZ = argv[1] if len(argv) > 1 else None
DIS = float(os.environ.get("N_DIS", 0.14))      # kolun gövdeden dışa açısı (tan)
ON = float(os.environ.get("N_ON", 0.05))        # öne (kıza doğru değil, UE +Y) hafif sarkma
KIVRIM = math.radians(float(os.environ.get("N_KIVRIM", 25)))

arm = [o for o in bpy.data.objects if o.type == 'ARMATURE'][0]
bpy.context.view_layer.objects.active = arm
bpy.ops.object.mode_set(mode='POSE')
pb = arm.pose.bones
aw = arm.matrix_world


def dondur(ad, eski_hedef, yeni_hedef):
    b = pb[ad]
    bas = aw @ b.head
    q = (eski_hedef - bas).normalized().rotation_difference((yeni_hedef - bas).normalized())
    T = Matrix.Translation(bas)
    b.matrix = aw.inverted() @ (T @ q.to_matrix().to_4x4() @ T.inverted() @ (aw @ b.matrix))
    bpy.context.view_layer.update()


for t in ("l", "r"):
    s = 1.0 if t == "l" else -1.0
    S = aw @ pb["upperarm_" + t].head
    E0 = aw @ pb["lowerarm_" + t].head
    W0 = aw @ pb["hand_" + t].head
    a, b = (E0 - S).length, (W0 - E0).length
    E1 = S + Vector((s * DIS, -ON, -1.0)).normalized() * a
    W1 = E1 + Vector((s * DIS * 0.4, -ON * 1.5, -1.0)).normalized() * b
    dondur("upperarm_" + t, E0, E1)
    dondur("lowerarm_" + t, aw @ pb["hand_" + t].head, W1)
    uc0 = aw @ pb["middle_03_" + t].tail
    L = (uc0 - W1).length
    dondur("hand_" + t, uc0, W1 + Vector((s * 0.05, -0.15, -1.0)).normalized() * L)
    for f in ("index", "middle", "ring", "pinky"):
        for k, oran in (("01", 0.6), ("02", 1.0), ("03", 0.8)):
            pk = pb.get("%s_%s_%s" % (f, k, t))
            if pk:
                pk.rotation_mode = 'XYZ'
                pk.rotation_euler = (0.0, 0.0, KIVRIM * oran)
    for k, oran in (("01", 0.3), ("02", 0.4), ("03", 0.3)):
        pk = pb.get("thumb_%s_%s" % (k, t))
        if pk:
            pk.rotation_mode = 'XYZ'
            pk.rotation_euler = (0.0, 0.0, KIVRIM * oran)
    print("NP", t, "dirsek", tuple(round(c * 100, 1) for c in (aw @ pb["lowerarm_" + t].head)),
          "bilek", tuple(round(c * 100, 1) for c in (aw @ pb["hand_" + t].head)))
bpy.context.view_layer.update()

arm.animation_data_create()
act = bpy.data.actions.new("KollarAsagi")
arm.animation_data.action = act
bpy.context.scene.frame_start, bpy.context.scene.frame_end = 1, 2
for fr in (1, 2):
    for b in pb:
        b.keyframe_insert("location", frame=fr, group=b.name)
        b.keyframe_insert("rotation_quaternion" if b.rotation_mode == 'QUATERNION' else "rotation_euler", frame=fr, group=b.name)
        b.keyframe_insert("scale", frame=fr, group=b.name)

if ONIZ:
    sys.path.append(r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender")
    import kafa_render as kr
    kr.sahne_kur(900)
    sc = bpy.context.scene
    sc.display.shading.color_type = 'SINGLE'
    sc.display.shading.single_color = (0.8, 0.75, 0.6)
    kam = bpy.data.objects.get("OYUNCU_KAM")
    sc.camera = kam
    kam.data.angle = math.radians(55)
    os.makedirs(ONIZ, exist_ok=True)
    sc.render.resolution_x, sc.render.resolution_y = 700, 800
    for ad, kp, hd in (("on", Vector((0, -6.0, 2.2)), Vector((0, 0, 2.2))), ("yan", Vector((6.0, 0, 2.2)), Vector((0, 0, 2.2)))):
        kam.location = kp
        kam.rotation_euler = (hd - kp).normalized().to_track_quat('-Z', 'Y').to_euler()
        sc.render.filepath = os.path.join(ONIZ, "normal_" + ad)
        bpy.ops.render.render(write_still=True)
else:
    for o in bpy.data.objects:
        o.select_set(o.type == 'ARMATURE')
    bpy.ops.export_scene.fbx(filepath=CIKTI, use_selection=True, object_types={'ARMATURE'},
                             add_leaf_bones=False, bake_anim=True, bake_anim_use_all_actions=False,
                             bake_anim_use_nla_strips=False, bake_anim_force_startend_keying=True,
                             bake_anim_step=1.0, path_mode='AUTO')
    print("NP FBX ->", CIKTI)
