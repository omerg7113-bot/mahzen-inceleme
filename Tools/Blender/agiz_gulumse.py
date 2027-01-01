"""Jumpscare agzi: yuvarlak delik + sivri disler yerine GENIS SIRITIS (referans: RE7 tarzi, ince kuru dudaklar,
yanak yanaga kivrilan yarik, icinde iki sira kucuk, duzgun, sararmis dis).

Zincir (tek Blender oturumunda, kiz_jumpscare_v1_yedek.blend uzerinde):
  1) yuz_gelistir.py  : disler DUZGUN (boy +/-%10, egim ~0, sivri yok) + CeneKayma
  2) bu dosya         : agiz deligini yarik + gulumse egrisine cevir (kenar derisi yumusak uyum), dis kemerini egriye oturt
  3) yuz_morph.py     : yanak/kas/burun/sac morph'lari
  4) el_cevir.py      : eller bilek ekseninde 180 derece
  5) yakin onizleme   : kapali + hafif acik

Kullanim:
  set YUZ_OUT=<cikti klasoru>
  blender -b kiz_jumpscare_v1_yedek.blend --python agiz_gulumse.py
"""
import bpy, os, sys, math
import numpy as np
from mathutils import Vector

K = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender"
OUT = os.environ.get("YUZ_OUT", K)
SZ = float(os.environ.get("AGIZ_SZ", 0.40))       # yarigin dikey boyutu (1 = eski yuvarlak delik)
EGRI = float(os.environ.get("AGIZ_EGRI", 0.022))  # koselerin yukari kivrilmasi


def calistir(ad):
    kod = open(os.path.join(K, ad), encoding="utf-8").read()
    exec(compile(kod, ad, "exec"), globals())


# ---------- 1) duzgun disler ----------
os.environ["YUZ_SADE"] = "1"
os.environ["YUZ_BOY"] = "0.10"
os.environ["YUZ_EGIM"] = "0.002"
os.environ["YUZ_SIVRI"] = "0.0"
calistir("yuz_gelistir.py")

# ---------- 2) agiz yarigi + gulumse ----------
mesh = max([o for o in bpy.data.objects if o.type == 'MESH'], key=lambda o: len(o.data.vertices))
me = mesh.data
mw = mesh.matrix_world
mwi = mw.inverted()
n = len(me.vertices)
anahtarlar = me.shape_keys.key_blocks
taban = anahtarlar["Basis"]
Wt = np.array([tuple(mw @ taban.data[i].co) for i in range(n)])
x, y, z = Wt[:, 0], Wt[:, 1], Wt[:, 2]

MX, MZ, RX, RZ = -0.005, 3.4685, 0.056, 0.064
agiz_slot = next(i for i, m in enumerate(me.materials) if m and m.name.startswith("M_Agiz_Ici"))
dis_slot = next(i for i, m in enumerate(me.materials) if m and m.name.startswith("Tooth_M"))
boslukta = np.zeros(n, bool)
dista = np.zeros(n, bool)
for p in me.polygons:
    if p.material_index == agiz_slot:
        for v in p.vertices:
            boslukta[v] = True
    elif p.material_index == dis_slot:
        for v in p.vertices:
            dista[v] = True

u = (x - MX) / RX
vv = (z - MZ) / RZ
R = np.sqrt(u * u + vv * vv)


def yumusak(a):
    a = np.clip(a, 0, 1)
    return a * a * (3 - 2 * a)


deri = (~boslukta) & (~dista) & (np.abs(x) < 0.066) & (y > -0.26) & (y < -0.03) & (R < 2.6)
w = np.zeros(n)
w[deri] = 1.0 - yumusak((R[deri] - 1.0) / 1.6)
w[boslukta] = 1.0
egri_z = EGRI * np.minimum(u * u, 1.4) - EGRI * 0.5
dz = np.zeros(n)
# deri + bosluk: dikey sikistir + egri
sec = deri | boslukta
# ağız içi huni: ön kenarda yarık (SZ), derinlerde sıkışma kalkar (aksi hâlde duvarlar üst dişleri örter)
derinlik = np.clip((y - (-0.211)) / 0.145, 0.0, 1.0)
SZv = np.full(n, SZ)   # gevşetme denendi, deriyi kırıştırıp dişleri örttü: sabit sıkıştırma
dz[sec] = (z[sec] - MZ) * (SZv[sec] - 1.0) * w[sec] + w[sec] * egri_z[sec]
# dis kemeri: sikistirma yok, yalniz gulumse egrisi
dsec = dista & (np.abs(u) < 1.35)
# ısırma düzlemi (üst sıra uçları ile alt sıra uçları arası) yarığın ortasına (MZ) gelsin: iki sıra da görünür
zb = 0.5 * (float(Yeni[ust, 2].min()) + float(Yeni[alt, 2].max()))
kayma = MZ - zb if abs(MZ - zb) < 0.05 else 0.0
print("GUL isirma duzlemi z=%.4f, yarik merkezi %.4f, dis kaymasi %.4f" % (zb, MZ, kayma))
dz[dsec] = egri_z[dsec] + kayma
etk = np.where(np.abs(dz) > 1e-9)[0]
print("GUL etkilenen vertex: %d (deri %d, bosluk %d, dis %d)" % (len(etk), int(deri.sum()), int(boslukta.sum()), int(dsec.sum())))
for kb in anahtarlar:
    for i in etk:
        c = kb.data[i].co
        kb.data[i].co = mwi @ (mw @ c + Vector((0.0, 0.0, dz[i])))
for i in etk:
    me.vertices[i].co = taban.data[i].co.copy()
me.update()

# ---------- 3) yuz morph'lari ----------
os.environ["YUZ_SADE"] = "1"
calistir("yuz_morph.py")

# ---------- 4) eller (kendi onizleme + FBX + blend ciktisi) ----------
os.environ.pop("YUZ_SADE", None)
calistir("el_cevir.py")

# ---------- 5) yakin agiz onizlemesi ----------
sys.path.append(K)
import kafa_render as kr
kr.sahne_kur(900)
sc = bpy.context.scene
sc.display.shading.color_type = 'TEXTURE'
sc.display.shading.light = 'FLAT'
kam = bpy.data.objects.get("OYUNCU_KAM")
kam.data.angle = math.radians(60)
kp = Vector((0.0, 0.054 - 0.42, 3.50))
kam.location = kp
kam.rotation_euler = (Vector((0.0, 0.054, 3.50)) - kp).normalized().to_track_quat('-Z', 'Y').to_euler()
sc.camera = kam
sc.render.resolution_x, sc.render.resolution_y = 1000, 560
kb = me.shape_keys.key_blocks
for ad, deger in (("kapali", 0.0), ("hafif", 0.5)):
    kb["AgizAcik"].value = deger
    sc.render.filepath = os.path.join(OUT, "agiz_" + ad)
    bpy.ops.render.render(write_still=True)
kb["AgizAcik"].value = 0.0
print("GUL bitti")
