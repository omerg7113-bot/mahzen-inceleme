# Memur Selim'i oyuna hazirlar: doku pisirir, oturtur, mimikleri (shape key) ekler, FBX yazar.
# blender -b Saved/Karakol/memur/memur_selim_renkli.blend -P Tools/Blender/memur_oyun.py -- <cikti klasoru>
# Asil .blend dosyasina YAZMAZ.
import bpy, sys, math, os, time
import numpy as np
from mathutils import Vector as V, Matrix
CIK = os.path.abspath(sys.argv[sys.argv.index('--') + 1]).replace(chr(92), '/'); os.makedirs(CIK, exist_ok=True); T0 = time.time()
def son(ad): print('SELIM %5.1fs %s' % (time.time() - T0, ad), flush=True)
OLCEK = .1105            # model birimi -> metre (boy 1.82 m)
KALCA, OTURMA = -7.4, .567   # kalca yuksekligi (model), oturunca yerden yukseklik (m)
sc = bpy.context.scene
for o in list(bpy.data.objects):
    if o.type in ('CAMERA', 'LIGHT') or o.name.startswith('Plane'): bpy.data.objects.remove(o)
def sec(L):
    bpy.ops.object.select_all(action='DESELECT')
    for o in L: o.select_set(True)
    bpy.context.view_layer.objects.active = L[0]
H = [o for o in bpy.data.objects if o.type in ('MESH', 'FONT')]
for o in H: o.data = o.data.copy()
sec(H); bpy.ops.object.convert(target='MESH')
H = [o for o in bpy.data.objects if o.type == 'MESH']
def orta(o): P = [o.matrix_world @ V(k) for k in o.bound_box]; return sum(P, V()) / 8
KAFA_AD = ('Kafa', 'Kulak', 'Biyik', 'Kas', 'Torba', 'Yara', 'Sapka', 'SapkaBant', 'Siper')
yuz = [o for o in H if (o.name.split('.')[0] in KAFA_AD) or orta(o).z > -1.5]
yuz = [o for o in yuz if o.name.split('.')[0] not in ('GomlekYaka', 'Apolet')]
govde = [o for o in H if o not in yuz]
# --- doku pisirme (Object koordinatli dokular bozulmasin diye pozdan ONCE)
sc.render.engine = 'CYCLES'; sc.cycles.samples = 4; sc.cycles.device = 'CPU'; sc.render.bake.margin = 8
sc.render.bake.use_pass_direct = False; sc.render.bake.use_pass_indirect = False; sc.render.bake.use_pass_color = True
for grup, ad in ((yuz, 'Yuz'), (govde, 'Govde')):
    for o in grup:
        while o.data.uv_layers: o.data.uv_layers.remove(o.data.uv_layers[0])
        o.data.uv_layers.new(name='UV')
        for i, m in enumerate(o.data.materials):      # iki grup ayni malzemeyi paylasmasin: hedef resim farkli
            y = bpy.data.materials.get(m.name.split('.')[0] + '_' + ad) or m.copy(); y.name = m.name.split('.')[0] + '_' + ad; o.data.materials[i] = y
    sec(grup); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=1.15, island_margin=.002); bpy.ops.object.mode_set(mode='OBJECT'); son('uv ' + ad)
    M = {m for o in grup for m in o.data.materials}
    for tip, ek, renk in (('DIFFUSE', 'D', True), ('NORMAL', 'N', False), ('ROUGHNESS', 'R', False)):
        yol = '%s/T_Selim_%s_%s.png' % (CIK, ad, ek)
        if os.path.exists(yol) and '--yeniden' not in sys.argv: r = bpy.data.images.load(yol); r.name = 'T_Selim_%s_%s' % (ad, ek); continue   # UV hep ayni cikar
        r = bpy.data.images.new('T_Selim_%s_%s' % (ad, ek), 2048, 2048); r.colorspace_settings.name = 'sRGB' if renk else 'Non-Color'
        eski = {}
        for m in M:
            N = m.node_tree.nodes; n = N.get('HEDEF') or N.new('ShaderNodeTexImage'); n.name = 'HEDEF'; n.image = r; N.active = n
            if tip == 'DIFFUSE':                       # metalik yuzeylerin rengi DIFFUSE'ta siyah cikar
                for b in N:
                    if b.type == 'BSDF_PRINCIPLED':
                        g = b.inputs['Metallic']; eski[b] = (g.default_value, [l.from_socket for l in g.links])
                        for l in list(g.links): m.node_tree.links.remove(l)
                        g.default_value = 0
        sec(grup); bpy.ops.object.bake(type=tip, normal_g='NEG_Y') if tip == 'NORMAL' else bpy.ops.object.bake(type=tip)
        for b, (d, L) in eski.items():
            b.inputs['Metallic'].default_value = d
        r.filepath_raw = '%s/%s.png' % (CIK, r.name); r.file_format = 'PNG'; r.save(); son(r.name)
# --- tek nesne
yeni = {}
for ad in ('Yuz', 'Govde'):
    m = bpy.data.materials.new('M_' + ad); m.use_nodes = True; N = m.node_tree.nodes; L = m.node_tree.links; b = next(n for n in N if n.type == 'BSDF_PRINCIPLED')
    t = N.new('ShaderNodeTexImage'); t.image = bpy.data.images['T_Selim_%s_D' % ad]; L.new(t.outputs[0], b.inputs['Base Color'])
    t = N.new('ShaderNodeTexImage'); t.image = bpy.data.images['T_Selim_%s_R' % ad]; L.new(t.outputs[0], b.inputs['Roughness']); yeni[ad] = m
PARCA = []
for grup, ad in ((yuz, 'Yuz'), (govde, 'Govde')):
    for o in grup:
        if ad == 'Govde' and len(o.data.polygons) > 1500:
            x = o.modifiers.new('d', 'DECIMATE'); x.ratio = .35 if o.name.split('.')[0] != 'El' else .6; sec([o]); bpy.ops.object.modifier_apply(modifier=x.name)
        o.data.materials.clear(); o.data.materials.append(yeni[ad])
        a = o.data.attributes.new('parca', 'INT', 'POINT'); a.data.foreach_set('value', np.full(len(o.data.vertices), len(PARCA), dtype=np.int32)); PARCA.append(o.name)
# ag icin: dudaklarin arasindaki karanlik (agiz acilinca gorunur)
d1, d2 = sorted([o for o in yuz if o.name in ('Sphere.008', 'Sphere.009')], key=lambda o: -orta(o).z)
ust, alt = orta(d1), orta(d2); AD1, AD2 = d1.name, d2.name; NYUZ = len(yuz)
bpy.ops.mesh.primitive_uv_sphere_add(segments=32, ring_count=16, location=(ust + alt) / 2 + V((0, .045, 0))); ag = bpy.context.object; ag.name = 'AgizIci'; ag.scale = (.165, .035, .010)
m = bpy.data.materials.new('M_Agiz'); m.use_nodes = True; next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED').inputs['Base Color'].default_value = (.012, .004, .004, 1); ag.data.materials.append(m)
while ag.data.uv_layers: ag.data.uv_layers.remove(ag.data.uv_layers[0])
ag.data.uv_layers.new(name='UV'); a = ag.data.attributes.new('parca', 'INT', 'POINT'); a.data.foreach_set('value', np.full(len(ag.data.vertices), len(PARCA), dtype=np.int32)); PARCA.append('AgizIci')
# sigara + kor + cakmak + alev: yerleri asagida el pozundan hesaplanir; oyunda ayri ayri gizlenir
ek = []
def parca(ad, renk, isik=0):
    o = bpy.context.object; o.name = ad; bpy.ops.object.transform_apply(location=True, rotation=True, scale=True); m = bpy.data.materials.new('M_' + ad); m.use_nodes = True; b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'); b.inputs['Base Color'].default_value = (*renk, 1)
    if isik: b.inputs['Emission Color'].default_value = (*renk, 1); b.inputs['Emission Strength'].default_value = isik
    o.data.materials.append(m)
    while o.data.uv_layers: o.data.uv_layers.remove(o.data.uv_layers[0])
    o.data.uv_layers.new(name='UV'); a = o.data.attributes.new('parca', 'INT', 'POINT'); a.data.foreach_set('value', np.full(len(o.data.vertices), len(PARCA), dtype=np.int32)); PARCA.append(ad); ek.append(o)
SIG = .74; cyl = bpy.ops.mesh.primitive_cylinder_add     # z ekseni boyunca: 0 dudak ucu, SIG yanan uc
cyl(radius=.036, depth=SIG - .05, vertices=14, location=(0, 0, (SIG - .05) / 2)); parca('Sigara', (.62, .58, .50)); cyl(radius=.037, depth=.05, vertices=14, location=(0, 0, SIG - .025)); parca('Kor', (1, .25, .04), 6)
bpy.ops.mesh.primitive_cube_add(size=1); bpy.context.object.scale = (.22, .11, .48); parca('Cakmak', (.30, .28, .24)); bpy.ops.mesh.primitive_uv_sphere_add(segments=12, ring_count=10, location=(0, 0, .36)); bpy.context.object.scale = (.035, .035, .12); parca('Alev', (1, .55, .12), 12)
H = yuz + govde + [ag] + ek; goz = {o.name: np.array(o.matrix_world.translation) for o in yuz if o.name.startswith('Sphere')}
sec(H); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True); bpy.ops.object.join(); S = bpy.context.object; S.name = 'SK_MemurSelim'; son('tek parca %d yuz' % len(S.data.polygons))
n = len(S.data.vertices); P = np.empty(n * 3); S.data.vertices.foreach_get('co', P); P = P.reshape(-1, 3)
K = np.empty(n, dtype=np.int32); S.data.attributes['parca'].data.foreach_get('value', K)
def olan(*ad): return np.isin(K, [i for i, x in enumerate(PARCA) if x.split('.')[0] in ad or x in ad])
tam = lambda *ad: np.isin(K, [i for i, x in enumerate(PARCA) if x in ad])
ss = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
def buk(Q, merkez, aci):   # dikey borulari one (-Y) buker; aci(s): asagi dogru s uzakliginda toplam donus
    s = np.linspace(-3, 12, 3001); A = aci(s); d = s[1] - s[0]; i0 = np.searchsorted(s, 0)
    my = np.cumsum(-np.sin(A)) * d; mz = np.cumsum(-np.cos(A)) * d; my -= my[i0]; mz -= mz[i0]
    t = merkez[1] - Q[:, 2]; a = np.interp(t, s, A); oy = Q[:, 1] - merkez[0]; R = Q.copy()
    R[:, 1] = merkez[0] + np.interp(t, s, my) + oy * np.cos(a); R[:, 2] = merkez[1] + np.interp(t, s, mz) - oy * np.sin(a); return R
D2 = math.pi / 2
ham = P.copy()
b = olan('Pantolon', 'Ayakkabi'); P[b] = buk(P[b], (.06, KALCA), lambda s: D2 * ss(-.5, .9, s) - D2 * ss(2.9, 4.3, s))
kolaci = lambda s: math.radians(27) * ss(-.3, 1.3, s) + math.radians(58) * ss(1.8, 3.0, s)
ax = np.abs(P[:, 0]); u = ss(-2.85, -4.5, P[:, 2]); ic = 1.3 + .3 * u; dis = 1.75 - .03 * u
w = ss(0, 1, (ax - ic) / (dis - ic)) * olan('Ceket'); w[olan('El', 'SaatKayis', 'Cylinder', 'Cizgi')] = 1
kolw = w.copy(); w = w[:, None]; P = P * (1 - w) + buk(P, (.12, -2.85), kolaci) * w
etek = olan('Ceket', 'Dikis') & (P[:, 2] < KALCA + .3) & (ax < 1.7); P[etek, 2] = np.maximum(P[etek, 2], KALCA - .35)   # etek baldira gomulmesin
def don(Q, c, x=0, y=0, z=0):
    Q = Q - c
    for e, (i, j) in ((x, (1, 2)), (y, (2, 0)), (z, (0, 1))):
        if e: a, b2 = Q[:, i].copy(), Q[:, j].copy(); Q[:, i] = a * math.cos(e) - b2 * math.sin(e); Q[:, j] = a * math.sin(e) + b2 * math.cos(e)
    return Q + c
ELM = {}
for yon in (1, -1):        # avuclar masaya baksin, basparmaklar iceri
    m = olan('El') & (P[:, 0] * yon > 0); c = (P[m].min(0) + P[m].max(0)) / 2; P[m] = don(P[m], c, y=-yon * D2); ELM[yon] = c
# --- sigara: omuz-dirsek-bilek iki kemik gibi cozulur
bir = lambda v: np.asarray(v, float) / np.linalg.norm(v)
def cati(f, n_): f = bir(f); n_ = bir(np.asarray(n_, float) - f * np.dot(f, n_)); return np.stack([f, n_, np.cross(f, n_)], 1)
def dondur(a, b2): return np.array(V(tuple(a)).rotation_difference(V(tuple(b2))).to_matrix())
AGIZ = np.array([0, -.72, (ust.z + alt.z) / 2 + .01]); YON = bir((-.10, -.98, -.10)); UC = AGIZ + YON * (SIG - .03)
class Kol:
    def __init__(s, y, tut):
        s.y = y; A = np.array([[y * 1.80, .12, -2.85], [y * 2.28, .18, -5.2], [y * 2.36, -.12, -7.25]]); s.S, s.E, s.W = buk(A, (.12, -2.85), kolaci)
        s.tut = don(buk(np.array([tut]), (.12, -2.85), kolaci), ELM[y], y=-y * D2)[0]; s.C0 = cati((0, -.996, -.087), (0, .087, -.996))
    def coz(s, hedef, f, n_): s.RH = cati(f, n_) @ s.C0.T; s.W1 = hedef - s.RH @ (s.tut - s.W); return s
    def eli(s, X): return s.W + (X - s.W1) @ s.RH       # agizdaki yerinden masadaki yerine
    def poz(s, t):                                    # t: 0 masa, 1 agiz
        W1 = s.W + (s.W1 - s.W) * t + np.array([s.y * .25, -.55, .1]) * math.sin(math.pi * t); q = Matrix(np.eye(3).tolist()).to_quaternion().slerp(Matrix(s.RH.tolist()).to_quaternion(), t); RH = np.array(q.to_matrix())
        l1, l2 = np.linalg.norm(s.E - s.S), np.linalg.norm(s.W - s.E); dv = W1 - s.S; u = min(np.linalg.norm(dv), (l1 + l2) * .995); dv = bir(dv); W1 = s.S + dv * u; a = (l1 * l1 - l2 * l2 + u * u) / (2 * u); h = math.sqrt(max(0, l1 * l1 - a * a))
        k0 = bir((s.E - s.S) - dv * np.dot(s.E - s.S, dv)); k1 = np.array([s.y * .7, -.25, -1.]); k1 = bir(k1 - dv * np.dot(k1, dv)); E1 = s.S + dv * a + bir(k0 * (1 - t) + k1 * t) * h
        RU, RF = dondur(s.E - s.S, E1 - s.S), dondur(s.W - s.E, W1 - E1); sk = -2.85 - ham[:, 2]; taraf = (ham[:, 0] * s.y > 0)
        wf = ss(1.75, 3.05, sk) * taraf; wf[olan('SaatKayis', 'Cylinder', 'Cizgi') & taraf] = 1; eld = (olan('El') & taraf) | (olan('Sigara', 'Kor') if s.y < 0 else olan('Cakmak', 'Alev'))
        K1 = s.S + (P - s.S) @ RU.T; K2 = E1 + (P - s.E) @ RF.T; K3 = W1 + (P - s.W) @ RH.T; g = (kolw * taraf)[:, None]
        Q = P * (1 - g) + (K1 * (1 - wf[:, None]) + K2 * wf[:, None]) * g; Q[eld] = K3[eld]; return Q, W1 + RH @ (s.ucu - s.W)
sag = Kol(-1, (-2.34, -.39, -8.66)).coz(AGIZ + YON * .30, (.62, .12, .78), (.25, 1, -.1)); sol = Kol(1, (2.20, -.24, -8.45)).coz(UC + np.array([0, 0, -.42]), (-.85, -.05, .40), (-.1, .75, .6))
cz = cati(YON, (1, 0, 0)); m = olan('Sigara', 'Kor'); P[m] = sag.eli(AGIZ + np.stack([ham[m, 2], ham[m, 0], ham[m, 1]], 1) @ cz.T); m = olan('Cakmak', 'Alev'); P[m] = sol.eli(UC + ham[m] + np.array([0, 0, -.38]))
sag.ucu = sag.eli(UC); sol.ucu = sol.eli(UC)
# --- mimikler
yz = np.isin(K, [i for i, x in enumerate(PARCA) if i < NYUZ or x == 'AgizIci'])
kafa = olan('Kafa'); hz = (ust.z + alt.z) / 2; mimik = {}
Q = P.copy(); k = ss(hz + .01, hz - .09, P[:, 2]) * ss(.45, -.55, P[:, 1]) * kafa * ss(-1.75, -1.35, P[:, 2]); Q[:, 2] -= .085 * k; Q[:, 1] += .02 * k
alt_d = tam(AD2); Q[alt_d, 2] -= .085; Q[alt_d, 1] += .015; ust_d = tam(AD1); Q[ust_d, 2] += .008
a = olan('AgizIci'); Q[a, 2] = hz - .040 + (P[a, 2] - P[a, 2].mean()) * 4.2; Q[a, 1] -= .020; mimik['Agiz'] = Q
Q = P.copy(); dd = tam(AD1, AD2, 'AgizIci'); Q[dd, 0] *= .72; Q[dd, 1] -= .02; mimik['Dudak'] = Q        # o/u sesi
Q = P.copy()
for ad, c in goz.items():
    m = tam(ad)
    if m.sum() > 3000:      # goz kapagi kabugu: ust kenar asagi, alt kenar az yukari
        v = P[m] - c; en = np.arctan2(v[:, 2], np.hypot(v[:, 0], v[:, 1])); boy = np.arctan2(v[:, 0], -v[:, 1]); on = ss(1.25, .85, np.abs(boy)); r = np.linalg.norm(v, axis=1)
        y = np.where(en > -.02, en - .36 * on * ss(1.2, .1, en), en + .17 * on * ss(-1.2, -.1, en)); r = r * (1 + .03 * on * (en > -.02)); cz = np.cos(y)
        Q[m] = np.stack([c[0] + r * cz * np.sin(boy), c[1] - r * cz * np.cos(boy), c[2] + r * np.sin(y)], 1)
mimik['Goz'] = Q
Q = P.copy(); k = olan('Kas'); Q[k, 2] += .055; k = kafa * ss(-.35, -.10, P[:, 2]) * ss(.25, .05, P[:, 2]) * ss(-.3, -.7, P[:, 1]); Q[:, 2] += .03 * k; mimik['Kas'] = Q
akslar = [c for ad, c in goz.items() if tam(ad).sum() > 3000]; iris = [(ad, c) for ad, c in goz.items() if ad in ('Sphere.001', 'Sphere.002', 'Sphere.005', 'Sphere.006')]
Q = P.copy()
for ad, c in iris: m = tam(ad); Q[m] = don(P[m], min(akslar, key=lambda e: abs(e[0] - c[0])), x=.24)
mimik['BakAsagi'] = Q
boyun = np.array([0, .15, -1.55]); k = (yz & (P[:, 2] > -1.2)) | (yz & ~kafa); w = np.where(k, 1., ss(-1.95, -1.2, P[:, 2]) * kafa)[:, None]
for ad, e in (('Egil', dict(x=.40)), ('Sol', dict(z=.30)), ('Sag', dict(z=-.30))): mimik[ad] = P * (1 - w) + don(P, boyun, **e) * w
Q = P.copy(); w = (olan('Ceket', 'El', 'Sigara', 'Kor') * (P[:, 0] < -1.55) * ss(-1.6, -2.6, P[:, 1]))[:, None]; Q = Q + w * np.array([.16, -.05, .0]); mimik['Yaz'] = Q
g = (ss(-4.4, -3.2, P[:, 2]) * (P[:, 1] > -1.6))[:, None]; mimik['Nefes'] = P + g * np.array([0, -.03, .045])
UCLAR = {'masa': sag.ucu}
for ad, kl, t in (('SigOrta', sag, .5), ('SigAgiz', sag, 1), ('AtesOrta', sol, .5), ('AtesAgiz', sol, 1)): mimik[ad], UCLAR[ad] = kl.poz(t)
w = (kolw * ss(1.75, 3.05, -2.85 - ham[:, 2]) * (ham[:, 0] < 0)); w[olan('El') & (ham[:, 0] < 0)] = 1; w[olan('Sigara', 'Kor')] = 1; mimik['SigPaket'] = P + w[:, None] * np.array([.95, -.42, .0])
# --- olcek + sifir: kalcanin yerdeki izdusumu
ofs = np.array([0, .06, KALCA - OTURMA / OLCEK]); UCLAR['agiz'] = AGIZ
for ad, x in UCLAR.items(): y = (x - ofs) * OLCEK * 100; print('UC %s FVector(%.1ff, %.1ff, %.1ff)' % (ad, y[0], -y[1], y[2]))
f = lambda Q: ((Q - ofs) * OLCEK).astype(np.float32).ravel()
S.data.vertices.foreach_set('co', f(P)); S.shape_key_add(name='Basis', from_mix=False)
for ad, Q in mimik.items():
    k = S.shape_key_add(name=ad, from_mix=False); k.data.foreach_set('co', f(Q)); k.value = 0; print('MIMIK', ad, int((np.abs(Q - P).max(1) > 1e-4).sum()), 'en cok %.1f cm' % (np.abs(Q - P).max() * OLCEK * 100))
S.data.update(); R = (P - ofs) * OLCEK; print('SINIR', R.min(0).round(3), R.max(0).round(3)); e = R[olan('El')]; print('EL', e.min(0).round(3), e.max(0).round(3)); e = R[kafa]; print('KAFA', e.min(0).round(3), e.max(0).round(3)); e = R[olan('Ayakkabi')]; print('AYAK', e.min(0).round(3), e.max(0).round(3))
# --- iskelet (tek kemik; butun hareket mimiklerde)
ar = bpy.data.objects.new('Armature', bpy.data.armatures.new('A')); sc.collection.objects.link(ar); sec([ar]); bpy.ops.object.mode_set(mode='EDIT'); kb = ar.data.edit_bones.new('kok'); kb.head = (0, 0, 0); kb.tail = (0, 0, .2); bpy.ops.object.mode_set(mode='OBJECT')
S.vertex_groups.new(name='kok').add(list(range(n)), 1, 'REPLACE'); S.parent = ar; S.modifiers.new('A', 'ARMATURE').object = ar
sec([S, ar]); bpy.ops.export_scene.fbx(filepath=CIK + '/SK_MemurSelim2.fbx', use_selection=True, object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False, bake_anim=False, mesh_smooth_type='FACE', use_mesh_modifiers=False, axis_forward='-Z', axis_up='Y')
bpy.ops.wm.save_as_mainfile(filepath=CIK + '/selim_oyun.blend', copy=True); son('fbx')
# --- onizleme
sc.render.engine = 'BLENDER_EEVEE'; sc.eevee.taa_render_samples = 16; sc.render.resolution_x = 560; sc.render.resolution_y = 560
def isik(k, h, g): d = bpy.data.lights.new('I', 'AREA'); d.energy = g; d.size = .6; o = bpy.data.objects.new('I', d); sc.collection.objects.link(o); o.location = k; o.rotation_euler = (V(h) - V(k)).to_track_quat('-Z', 'Y').to_euler()
isik((-.8, -1.4, 1.9), (0, 0, 1.2), 26); isik((1.2, -1.2, 1.2), (0, 0, 1), 9)
c = bpy.data.cameras.new('c'); co = bpy.data.objects.new('c', c); sc.collection.objects.link(co); sc.camera = co
def cek(ad, yer, hedef, mm, **mim):
    for k in S.data.shape_keys.key_blocks[1:]: k.value = mim.get(k.name, 0)
    c.lens = mm; co.location = yer; co.rotation_euler = (V(hedef) - V(yer)).to_track_quat('-Z', 'Y').to_euler(); sc.render.filepath = '%s/on_%s.png' % (CIK, ad); bpy.ops.render.render(write_still=True)
Y = (.15, -1.9, 1.3); Z = (0, -.1, 1.1)
cek('1', Y, Z, 62); cek('2', Y, Z, 62, SigPaket=1, Egil=.6); cek('3', Y, Z, 62, SigOrta=1); cek('4', Y, Z, 62, SigAgiz=1, AtesOrta=1); cek('5', Y, Z, 62, SigAgiz=1, AtesAgiz=1); cek('6', (1.2, -1.2, 1.3), Z, 62, SigAgiz=1, Dudak=1)
son('SELIM_TAMAM')
