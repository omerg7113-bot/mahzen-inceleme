"""Blender: cursed_doll'u Mannequin adli sade iskeletle riglar ve FBX'e aktarir.
blender -b --python bl_rig.py            (cikti: SourceAssets/BebekAnim/cursed_rig.fbx + rig_ozet.json)
Eksenler (Blender): bebek -Y'ye bakar, sag taraf = -X. UE'ye aktarilinca ileri +Y, sag -X olur (Mannequin ile ayni)."""
import bpy, bmesh, os, math, json, mathutils
import numpy as np

D = r"C:\Users\KULLANICI\Documents\Unreal Projects\anaoyun\SourceAssets\BebekAnim"
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=os.path.join(D, 'cursed_doll.fbx'))
for o in [o for o in bpy.data.objects if o.name.startswith('UCX_')]:
    bpy.data.objects.remove(o, do_unlink=True)
mesh_o = [o for o in bpy.data.objects if o.type == 'MESH'][0]
bpy.context.view_layer.objects.active = mesh_o
mesh_o.select_set(True)
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
me = mesh_o.data
N = len(me.vertices)
P = np.empty(N * 3, dtype=np.float64); me.vertices.foreach_get('co', P); P = P.reshape(N, 3)
# ayak tabanini z=0'a oturt (ayakkabi bolgesi: one, alcak)
on = P[:, 1] < -0.40
dz = -float(P[on][:, 2].min())
P[:, 2] += dz
me.vertices.foreach_set('co', P.ravel()); me.update()
print('DZ', dz, 'sinir', P.min(0), P.max(0))

# ---- yuzey materyali basina vertex etiketi
mat_ad = [s.material.name.split('.')[0] if s.material else '' for s in mesh_o.material_slots]
pm = np.empty(len(me.polygons), dtype=np.int32); me.polygons.foreach_get('material_index', pm)
vmat = np.full(N, -1, dtype=np.int32)
loops_v = np.empty(len(me.loops), dtype=np.int32); me.loops.foreach_get('vertex_index', loops_v)
ls = np.empty(len(me.polygons), dtype=np.int32); lt = np.empty(len(me.polygons), dtype=np.int32)
me.polygons.foreach_get('loop_start', ls); me.polygons.foreach_get('loop_total', lt)
pidx = np.repeat(np.arange(len(me.polygons)), lt)
vmat[loops_v] = pm[pidx]            # son yazan kazanir (sinirda onemsiz)
vm_ad = np.array([mat_ad[i] if i >= 0 else '' for i in vmat])

# ---- iskelet tanimi (Blender metre, z=0 zemin)
CX = 0.0
def R(x): return CX - x
def L(x): return CX + x
KEMIK = {}   # ad -> (ebeveyn, bas, kuyruk)
def k(ad, par, b, t): KEMIK[ad] = (par, np.array(b, float), np.array(t, float))
k('root', None, (CX, 0, 0), (CX, 0, 0.10))
k('pelvis', 'root', (CX, 0, 0.84), (CX, 0, 0.88))
z_sp = [0.88, 0.96, 1.04, 1.11, 1.18]
for i, z in enumerate(z_sp):
    k('spine_0%d' % (i + 1), 'pelvis' if i == 0 else 'spine_0%d' % i, (CX, 0, z), (CX, 0, z_sp[i + 1] if i < 4 else 1.26))
k('neck_01', 'spine_05', (CX, 0, 1.26), (CX, 0, 1.33))
k('neck_02', 'neck_01', (CX, 0, 1.33), (CX, 0, 1.40))
k('head', 'neck_02', (CX, 0, 1.40), (CX, 0, 2.40))
for s, f in (('r', -1), ('l', 1)):
    sh = (CX + f * 0.37, 0.0, 1.20); el = (CX + f * 0.50, 0.0, 0.93); wr = (CX + f * 0.64, 0.0, 0.72); tip = (CX + f * 0.72, 0.0, 0.62)
    k('clavicle_' + s, 'spine_05', (CX, 0, 1.18), (CX + f * 0.20, 0, 1.21))
    k('upperarm_' + s, 'clavicle_' + s, sh, el)
    k('lowerarm_' + s, 'upperarm_' + s, el, wr)
    k('hand_' + s, 'lowerarm_' + s, wr, tip)
    hip = (CX + f * 0.15, -0.05, 0.80); kn = (CX + f * 0.16, -0.30, 0.42); an = (CX + f * 0.16, -0.50, 0.18); ba = (CX + f * 0.16, -0.72, 0.08); to = (CX + f * 0.16, -0.80, 0.05)
    k('thigh_' + s, 'pelvis', hip, kn)
    k('calf_' + s, 'thigh_' + s, kn, an)
    k('foot_' + s, 'calf_' + s, an, ba)
    k('ball_' + s, 'foot_' + s, ba, to)

# ---- armature nesnesi
bpy.ops.object.select_all(action='DESELECT')
ad = bpy.data.armatures.new('Armature'); ao = bpy.data.objects.new('Armature', ad)
bpy.context.scene.collection.objects.link(ao)
bpy.context.view_layer.objects.active = ao; ao.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
eb = {}
for ad_, (par, b, t) in KEMIK.items():
    e = ad.edit_bones.new(ad_); e.head = mathutils.Vector(b); e.tail = mathutils.Vector(t); eb[ad_] = e
for ad_, (par, b, t) in KEMIK.items():
    if par: eb[ad_].parent = eb[par]; eb[ad_].use_connect = False
bpy.ops.object.mode_set(mode='OBJECT')

# ---- agirliklar
def smooth(x): x = np.clip(x, 0, 1); return x * x * (3 - 2 * x)
def seg_d(P_, a, b):
    ab = b - a; t = np.clip(((P_ - a) @ ab) / (ab @ ab + 1e-12), 0, 1)
    return np.linalg.norm(P_ - (a + t[:, None] * ab), axis=1)

ADLAR = [a for a in KEMIK if a != 'root']
IDX = {a: i for i, a in enumerate(ADLAR)}
W = np.zeros((N, len(ADLAR)), dtype=np.float32)
x, y, z = P[:, 0], P[:, 1], P[:, 2]
# 1) govde: z'ye gore hat agirliklari
dugum = [('pelvis', 0.84), ('spine_01', 0.88), ('spine_02', 0.96), ('spine_03', 1.04), ('spine_04', 1.11), ('spine_05', 1.18),
         ('neck_01', 1.26), ('neck_02', 1.33), ('head', 1.40)]
T = np.zeros((N, len(ADLAR)), dtype=np.float32)
T[z <= dugum[0][1], IDX['pelvis']] = 1
T[z >= dugum[-1][1], IDX['head']] = 1
for (a0, z0), (a1, z1) in zip(dugum[:-1], dugum[1:]):
    m = (z > z0) & (z < z1)
    t = ((z[m] - z0) / (z1 - z0)).astype(np.float32)
    T[m, IDX[a0]] = 1 - t; T[m, IDX[a1]] = t
Wv = T.copy()
# 2) kollar: kol eksenine yakinlik + yanal uzaklik
for s, f in (('r', -1), ('l', 1)):
    sg = [(n, KEMIK[n][1], KEMIK[n][2]) for n in ('upperarm_' + s, 'lowerarm_' + s, 'hand_' + s)]
    d = np.stack([seg_d(P, a, b) for _, a, b in sg], axis=1)                  # N x 3
    dmin = d.min(1)
    yan = (x * f)                                                             # kol tarafina dogru yanal uzaklik
    a_ = smooth((yan - 0.30) / 0.12) * (1 - smooth((dmin - 0.13) / 0.08)) * (z > 0.45)
    a_ = a_ * np.where(vm_ad == 'Body', 1.0, smooth((z - 0.86) / 0.06))          # etek kumasi kola karismasin (cilt/el serbest)
    wk = 1.0 / (d + 0.02) ** 3; wk /= wk.sum(1, keepdims=True)
    arm = np.zeros_like(W)
    for j, (n, _, _) in enumerate(sg): arm[:, IDX[n]] = wk[:, j]
    Wv = Wv * (1 - a_[:, None]) + arm * a_[:, None]
# 3) bacak / ayakkabi bolgesi
for s, f in (('r', -1), ('l', 1)):
    sg = [(n, KEMIK[n][1], KEMIK[n][2]) for n in ('thigh_' + s, 'calf_' + s, 'foot_' + s, 'ball_' + s)]
    d = np.stack([seg_d(P, a, b) for _, a, b in sg], axis=1)
    wk = 1.0 / (d + 0.02) ** 3; wk /= wk.sum(1, keepdims=True)
    leg = np.zeros_like(W)
    for j, (n, _, _) in enumerate(sg): leg[:, IDX[n]] = wk[:, j]
    taraf = smooth((x * f + 0.02) / 0.06)                                     # sag/sol ayirimi
    l_ = smooth((-y - 0.40) / 0.08) * smooth((0.27 - z) / 0.06) * taraf
    Wv = Wv * (1 - l_[:, None]) + leg * l_[:, None]
# 4) rijit kafa grubu: sac, asobige, ust/yan kurdele ve guller
bas = (vm_ad == 'Hair') | (vm_ad == 'Asobige') | (np.isin(vm_ad, ['Ribbon_Pink', 'RosePink']) & ((z > 1.30) | (np.abs(x) > 0.42)))
Wv[bas] = 0; Wv[bas, IDX['head']] = 1
# 5) yumusatma (kenar komsulugu)
ed = np.empty(len(me.edges) * 2, dtype=np.int32); me.edges.foreach_get('vertices', ed); ed = ed.reshape(-1, 2)
a_i = np.concatenate([ed[:, 0], ed[:, 1]]); b_i = np.concatenate([ed[:, 1], ed[:, 0]])
deg = np.bincount(a_i, minlength=N).astype(np.float32)
sabit = bas
for _ in range(6):
    acc = np.zeros_like(Wv); np.add.at(acc, a_i, Wv[b_i])
    ort = acc / np.maximum(deg, 1)[:, None]
    yeni = 0.5 * Wv + 0.5 * ort
    yeni[deg == 0] = Wv[deg == 0]
    yeni[sabit] = Wv[sabit]
    Wv = yeni
# 6) ilk 4, kucukleri at, normalle
top = np.argsort(-Wv, axis=1)[:, :4]
Wt = np.zeros_like(Wv); r = np.arange(N)[:, None]; Wt[r, top] = Wv[r, top]
Wt[Wt < 0.02] = 0
Wt /= np.maximum(Wt.sum(1, keepdims=True), 1e-9)

for a_ in ADLAR:
    mesh_o.vertex_groups.new(name=a_)
SEV = 32
for a_, j in IDX.items():
    q = np.rint(Wt[:, j] * SEV).astype(np.int32)
    vg = mesh_o.vertex_groups[a_]
    for lv in range(1, SEV + 1):
        ids = np.nonzero(q == lv)[0]
        if len(ids): vg.add(ids.tolist(), lv / SEV, 'REPLACE')
mesh_o.parent = ao
mod = mesh_o.modifiers.new('Armature', 'ARMATURE'); mod.object = ao
print('AGIRLIK TAMAM; kemik', len(ADLAR))

# ---- FBX
bpy.ops.object.select_all(action='DESELECT'); ao.select_set(True); mesh_o.select_set(True)
bpy.context.view_layer.objects.active = ao
bpy.ops.export_scene.fbx(filepath=os.path.join(D, 'cursed_rig.fbx'), use_selection=True, object_types={'ARMATURE', 'MESH'},
                         add_leaf_bones=False, bake_anim=False, mesh_smooth_type='OFF', primary_bone_axis='Y', secondary_bone_axis='X',
                         apply_scale_options='FBX_SCALE_ALL', global_scale=1.0)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(D, 'cursed_rig.blend'))
json.dump({k_: [list(v[1]), list(v[2]), v[0]] for k_, v in KEMIK.items()}, open(os.path.join(D, 'rig_ozet.json'), 'w'))
print('RIG_BITTI')
