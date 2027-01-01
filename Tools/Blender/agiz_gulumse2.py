"""Jumpscare agzi v2: referansa gore SIFIRDAN diş sıraları (RE7 sırıtışı).

Eski diş paketi (sivri, 9764 vertex) atılır; yerine el yapımı, yuvarlatılmış, küçük, düzgün sıralı iki sıra diş
(üst/alt 10'ar adet, hafif boy/eğim sapması, aralarında dar boşluk) üretilir. Alt sıra AgizAcik ve CeneKayma
shape key'lerine eski paketten kestirilen rijit dönüşümle bağlanır.

Zincir: kiz_jumpscare_v1_yedek.blend -> (bu dosya: yarık + yeni dişler + shape key'ler) -> yuz_morph.py -> el_cevir.py
Kullanim: set YUZ_OUT=<klasor>; blender -b kiz_jumpscare_v1_yedek.blend --python agiz_gulumse2.py
"""
import bpy, bmesh, os, sys, math, random
import numpy as np
from mathutils import Vector, Matrix

K = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender"
OUT = os.environ.get("YUZ_OUT", K)
SZ = float(os.environ.get("AGIZ_SZ", 0.38))
EGRI = float(os.environ.get("AGIZ_EGRI", 0.028))
N_DIS = int(os.environ.get("DIS_ADET", 10))
CENE_KAYMA_X = 0.016
rnd = random.Random(1310)


def calistir(ad):
    exec(compile(open(os.path.join(K, ad), encoding="utf-8").read(), ad, "exec"), globals())


mesh = max([o for o in bpy.data.objects if o.type == 'MESH'], key=lambda o: len(o.data.vertices))
me = mesh.data
mw = mesh.matrix_world
mwi = mw.inverted()
dis_slot = next(i for i, m in enumerate(me.materials) if m and m.name.startswith("Tooth_M"))
agiz_slot = next(i for i, m in enumerate(me.materials) if m and m.name.startswith("M_Agiz_Ici"))
n0 = len(me.vertices)
anah = me.shape_keys.key_blocks
taban = anah["Basis"]
sk_agiz = anah["AgizAcik"]

# ---------- 0) eski alt-sira donusumu (AgizAcik: taban -> anahtar, yz duzleminde rijit) ----------
dis_v = np.array(sorted({v for p in me.polygons if p.material_index == dis_slot for v in p.vertices}))
Wb = np.array([tuple(mw @ taban.data[i].co) for i in dis_v])
Wk = np.array([tuple(mw @ sk_agiz.data[i].co) for i in dis_v])
alt = np.linalg.norm(Wk - Wb, axis=1) > 1e-5
Pb, Pk = Wb[alt][:, 1:3], Wk[alt][:, 1:3]
cb, ck = Pb.mean(0), Pk.mean(0)
Uu, Ss, Vt = np.linalg.svd((Pb - cb).T @ (Pk - ck))
R = Vt.T @ Uu.T
if np.linalg.det(R) < 0:
    Vt[-1] *= -1
    R = Vt.T @ Uu.T
tx = float(np.mean(Wk[alt][:, 0] - Wb[alt][:, 0]))
print("GD2 alt sira donusumu: %.2f derece, eski dis vertex %d" % (math.degrees(math.atan2(R[1, 0], R[0, 0])), len(dis_v)))

# CeneKayma anahtari (yoksa), yeni dislerden once
cene = anah.get("CeneKayma") or mesh.shape_key_add(name="CeneKayma", from_mix=False)

# ---------- 1) agiz yarigi (deri + bosluk), dis HARIC ----------
Wt = np.array([tuple(mw @ taban.data[i].co) for i in range(n0)])
x, y, z = Wt[:, 0], Wt[:, 1], Wt[:, 2]
MX, MZ, RX, RZ = -0.005, 3.4685, 0.056, 0.064
boslukta = np.zeros(n0, bool)
dista = np.zeros(n0, bool)
for p in me.polygons:
    if p.material_index == agiz_slot:
        for v in p.vertices:
            boslukta[v] = True
    elif p.material_index == dis_slot:
        for v in p.vertices:
            dista[v] = True
u = (x - MX) / RX
vv = (z - MZ) / RZ
Rr = np.sqrt(u * u + vv * vv)


def yumusak(a):
    a = np.clip(a, 0, 1)
    return a * a * (3 - 2 * a)


deri = (~boslukta) & (~dista) & (np.abs(x) < 0.066) & (y > -0.26) & (y < -0.03) & (Rr < 2.6)
w = np.zeros(n0)
w[deri] = 1.0 - yumusak((Rr[deri] - 1.0) / 1.6)
w[boslukta] = 1.0
egri_z = EGRI * np.minimum(u * u, 1.4) - EGRI * 0.5
sec = deri | boslukta
dz = np.zeros(n0)
dz[sec] = (z[sec] - MZ) * (SZ - 1.0) * w[sec] + w[sec] * egri_z[sec]
etk = np.where(np.abs(dz) > 1e-9)[0]
for kb in anah:
    for i in etk:
        kb.data[i].co = mwi @ (mw @ kb.data[i].co + Vector((0.0, 0.0, dz[i])))
for i in etk:
    me.vertices[i].co = taban.data[i].co.copy()
me.update()
print("GD2 yarik: %d vertex etkilendi" % len(etk))

# ---------- 2) eski disleri sil + yeni dis siralari ----------
bm = bmesh.new()
bm.from_mesh(me)
bm.verts.ensure_lookup_table(); bm.faces.ensure_lookup_table()
eski = [f for f in bm.faces if f.material_index == dis_slot]
bmesh.ops.delete(bm, geom=eski, context='FACES')
bmesh.ops.delete(bm, geom=[v for v in bm.verts if not v.link_faces and v.index >= 0 and not v.link_edges], context='VERTS')
kalan_v = len(bm.verts)
shape_katmanlar = {k: bm.verts.layers.shape.get(k) for k in [kb.name for kb in anah]}
deform = bm.verts.layers.deform.active
head_idx = mesh.vertex_groups["head"].index
uv_lay = bm.loops.layers.uv.active


def dis_uret(merkez, yaw, genislik, derinlik, boy, ust_mu, egim):
    """Yuvarlatilmis kutu dis. merkez: dunya konumu. Ön yüz -y yönünde."""
    ret = bmesh.ops.create_cube(bm, size=1.0)
    verts = ret["verts"]
    S = Matrix.Diagonal((genislik, derinlik, boy, 1.0))
    # alt dislerde uc yukari, ust dislerde uc asagi: kutunun ucunu hafif daralt
    for v in verts:
        t = (v.co.z + 0.5)           # 0 alt, 1 ust (kutu uzayi)
        uca = (1.0 - t) if ust_mu else t   # ust disin ucu asagida, alt disin ucu yukarida
        v.co.x *= 1.0 - 0.18 * uca
        v.co.y *= 1.0 - 0.25 * uca
    Rz = Matrix.Rotation(yaw, 4, 'Z') @ Matrix.Rotation(egim, 4, 'X')
    T = Matrix.Translation(merkez)
    for v in verts:
        v.co = T @ Rz @ S @ v.co
        v.co = mwi @ v.co
    kenarlar = list({e for v in verts for e in v.link_edges})
    try:
        bmesh.ops.bevel(bm, geom=kenarlar, offset=0.0013, segments=2, affect='EDGES')
    except Exception as ex:
        print("GD2 bevel atlandi:", ex)
    return verts


yeni_ust, yeni_alt = [], []
for ust_mu in (True, False):
    for i in range(N_DIS):
        t = (i - (N_DIS - 1) / 2.0) / ((N_DIS - 1) / 2.0)    # -1..1
        xi = MX + t * 0.050 + rnd.uniform(-0.0005, 0.0005)
        ui = (xi - MX) / RX
        yf = -0.196 + 0.012 * ui * ui + rnd.uniform(-0.0008, 0.0008)
        zb = MZ + EGRI * min(ui * ui, 1.4) - EGRI * 0.5
        egim_y = math.atan(0.012 * 2.0 * ui / RX) if abs(ui) < 1.4 else 0.0
        gen = (0.0108 if ust_mu else 0.0092) * rnd.uniform(0.86, 1.14)
        boy = (0.0265 if ust_mu else 0.0150) * rnd.uniform(0.84, 1.16)
        merkez = Vector((xi, yf + rnd.uniform(-0.0012, 0.0012), zb + rnd.uniform(-0.0014, 0.0014) + (0.0012 + boy / 2 if ust_mu else -(0.0012 + boy / 2))))
        verts = dis_uret(merkez, -egim_y + math.radians(rnd.uniform(-6.0, 6.0)), gen, 0.0075, boy, ust_mu,
                         math.radians(rnd.uniform(-4.5, 4.5)))
        (yeni_ust if ust_mu else yeni_alt).extend(verts)

# bevel sonrasi bu dislerin tum vertex'leri: v.index >= kalan_v
bm.verts.ensure_lookup_table()
yeni = [v for v in bm.verts if v.index >= kalan_v]
alt_kume = {v for v in yeni_alt}
# bevel yeni vertex uretir; yuz-kumesi icin baglantili parcalara gore alt/ust ayrimi: z'ye gore (dunya)
for v in yeni:
    wz = (mw @ v.co)
    wc = np.array([wz.y, wz.z])
    is_alt = wz.z < (MZ + EGRI * min(((wz.x - MX) / RX) ** 2, 1.4) - EGRI * 0.5)
    if deform is not None:
        v[deform][head_idx] = 1.0
    for ad, kat in shape_katmanlar.items():
        if kat is None:
            continue
        if ad == "AgizAcik" and is_alt:
            q = (np.array([wz.y, wz.z]) - cb) @ R.T + ck
            v[kat] = mwi @ Vector((wz.x + tx, q[0], q[1]))
        elif ad == "CeneKayma" and is_alt:
            v[kat] = mwi @ Vector((wz.x + CENE_KAYMA_X, wz.y, wz.z))
        else:
            v[kat] = v.co.copy()
for f in bm.faces:
    if all(v.index >= kalan_v for v in f.verts):
        f.material_index = dis_slot
        f.smooth = True
        if uv_lay is not None:
            for l in f.loops:
                l[uv_lay].uv = (0.5, 0.5)
bm.to_mesh(me)
bm.free()
me.update()
print("GD2 yeni dis vertex: %d (once %d)" % (len(me.vertices) - kalan_v, n0))
print("GD2 shape keys:", [k.name for k in me.shape_keys.key_blocks])

# ---------- 3) yuz morph'lari + eller ----------
os.environ["YUZ_SADE"] = "1"
calistir("yuz_morph.py")
os.environ.pop("YUZ_SADE", None)
calistir("el_cevir.py")

# ---------- 4) yakin onizleme ----------
sys.path.append(K)
import kafa_render as kr
kr.sahne_kur(900)
sc = bpy.context.scene
sc.display.shading.color_type = 'SINGLE'
sc.display.shading.single_color = (0.86, 0.76, 0.40)
sc.display.shading.light = 'STUDIO'
kam = bpy.data.objects.get("OYUNCU_KAM")
kam.data.angle = math.radians(45)
kp = Vector((0.0, 0.054 - 0.40, 3.485))
kam.location = kp
kam.rotation_euler = (Vector((0.0, 0.054, 3.485)) - kp).normalized().to_track_quat('-Z', 'Y').to_euler()
sc.camera = kam
sc.render.resolution_x, sc.render.resolution_y = 1000, 560
kb = me.shape_keys.key_blocks
for ad, deger in (("kapali", 0.0), ("hafif", 0.3)):
    kb["AgizAcik"].value = deger
    sc.render.filepath = os.path.join(OUT, "dis2_" + ad)
    bpy.ops.render.render(write_still=True)
kb["AgizAcik"].value = 0.0
print("GD2 bitti")
