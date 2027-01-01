"""Mahzen dis mekan kiti. blender --background --python kit.py
Tum olculer UE santimetresi ve UE eksenleriyle yazilir; V() Blender'a cevirir.
"Dunya" mesleri (cephe, cati, veranda, yol) gercek harita koordinatindadir, UE'de (0,0,0)'a konur."""
import math
import os
import random
import bpy
import bmesh
from mathutils import Vector, Matrix

CIKTI = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "Saved", "DisMekanKit", "fbx"))
os.makedirs(CIKTI, exist_ok=True)

DOSEME = {"MD_Siding": 220.0, "MD_Planks": 150.0, "MD_Deck": 180.0, "MD_Roof": 260.0, "MD_Bark": 90.0,
          "MD_Path": 260.0, "MD_Stone": 160.0, "MD_Rust": 130.0, "MD_Hay": 90.0, "MD_Trim": 120.0}


def V(p):
    return Vector((p[0] / 100.0, -p[1] / 100.0, p[2] / 100.0))


class Ag:
    """Bir mes: UE uzayinda yuzler toplanir, sonda tek nesne olur."""

    def __init__(self):
        self.yuzler = []   # (malzeme, [UE noktalar])

    def yuz(self, m, pts):
        self.yuzler.append((m, [Vector(p) for p in pts]))

    def kati(self, m, koseler, yuz_idx):
        merkez = sum(koseler, Vector()) / len(koseler)
        for f in yuz_idx:
            p = [koseler[i] for i in f]
            n = (p[1] - p[0]).cross(p[2] - p[0])
            om = sum(p, Vector()) / len(p)
            if n.dot(om - merkez) < 0:
                p.reverse()
            self.yuz(m, p)

    def kutu(self, m, c, s, yaw=0.0, pitch=0.0, roll=0.0):
        R = (Matrix.Rotation(math.radians(yaw), 3, "Z") @ Matrix.Rotation(math.radians(pitch), 3, "Y")
             @ Matrix.Rotation(math.radians(roll), 3, "X"))
        k = []
        for dx in (-0.5, 0.5):
            for dy in (-0.5, 0.5):
                for dz in (-0.5, 0.5):
                    k.append(Vector(c) + R @ Vector((dx * s[0], dy * s[1], dz * s[2])))
        self.kati(m, k, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)])

    def ara(self, m, x0, x1, y0, y1, z0, z1):
        self.kutu(m, ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2), (x1 - x0, y1 - y0, z1 - z0))

    def silindir(self, m, p0, p1, r0, r1, n=8, kapak=True):
        p0, p1 = Vector(p0), Vector(p1)
        e = (p1 - p0).normalized()
        a = e.orthogonal().normalized()
        b = e.cross(a)
        h0 = [p0 + (a * math.cos(2 * math.pi * i / n) + b * math.sin(2 * math.pi * i / n)) * r0 for i in range(n)]
        h1 = [p1 + (a * math.cos(2 * math.pi * i / n) + b * math.sin(2 * math.pi * i / n)) * r1 for i in range(n)]
        k = h0 + h1
        f = [(i, (i + 1) % n, (i + 1) % n + n, i + n) for i in range(n)]
        if kapak:
            f.append(tuple(range(n)))
            f.append(tuple(range(n, 2 * n)))
        self.kati(m, k, f)

    def yaz(self, ad):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        mesh = bpy.data.meshes.new(ad)
        bm = bmesh.new()
        uvk = bm.loops.layers.uv.new("UVMap")
        mats = []
        for m, pts in self.yuzler:
            if m not in mats:
                mats.append(m)
            n = (pts[1] - pts[0]).cross(pts[2] - pts[0])
            if n.length < 1e-6:
                continue
            n.normalize()
            vs = [bm.verts.new(V(p)) for p in pts]
            # UE -> Blender aynalamasi yuz yonunu cevirir: sirayi ters al
            vs.reverse()
            pts2 = list(reversed(pts))
            f = bm.faces.new(vs)
            f.material_index = mats.index(m)
            d = DOSEME.get(m, 100.0)
            ax, ay, az = abs(n.x), abs(n.y), abs(n.z)
            for l, p in zip(f.loops, pts2):
                if az >= ax and az >= ay:
                    uv = (p.x / d, p.y / d)
                elif ax >= ay:
                    uv = (p.y / d, p.z / d)
                else:
                    uv = (p.x / d, p.z / d)
                l[uvk].uv = uv
        bm.to_mesh(mesh)
        bm.free()
        ob = bpy.data.objects.new(ad, mesh)
        bpy.context.collection.objects.link(ob)
        for m in mats:
            mesh.materials.append(bpy.data.materials.new(m))
        bpy.ops.export_scene.fbx(filepath=os.path.join(CIKTI, ad + ".fbx"), use_selection=False,
                                 mesh_smooth_type="FACE", add_leaf_bones=False)
        print("KIT", ad, len(mesh.polygons))


# ------------------------------------------------------------------ EV DISI
# 04.12: dis duvar 100 -> 20 cm (dis 80 cm kesildi, pencere_sahne.py HALKA). Dis yuzler 80 cm iceri.
DUVARLAR = [  # (eksen, sabit, a0, a1, dis_yon)
    ("x", 2591, 540, 3860, 1), ("y", 540, 47, 2591, -1),
    ("x", 47, 540, 3437, -1), ("y", 3437, -193, 47, -1), ("x", -193, 3437, 4340, -1),
    ("y", 4340, -193, 690, 1), ("x", 690, 4100, 4340, 1), ("y", 4100, 690, 1837, 1),
    ("x", 1837, 3860, 4100, 1), ("y", 3860, 1837, 2591, 1)]
KAPI = (1970, 2130, 591)


def panel(g, m, eksen, sabit, yon, a0, a1, z0, z1, kal, ofs=0.0):
    s0, s1 = sorted((sabit + yon * ofs, sabit + yon * (ofs + kal)))
    if eksen == "x":
        g.ara(m, s0, s1, a0, a1, z0, z1)
    else:
        g.ara(m, a0, a1, s0, s1, z0, z1)


# 04.12: acilabilen ic pencerelerin arkasi gercekten acik olsun: (eksen, sabit, yanal orta, z orta). Kaplama bu dikdortgenlerden kesilir,
# dis cam levhasi cizilmez (kafes citalar ve kepenkler kalir). Aciklik 96 x 128 cm.
# her pencere (pencere_sahne.py PENCERELER ile ayni): kaplamada delik, dis cam yok -> goz gercekten disari bakar
_PEN = {("x", 2591): [(1150, 492), (1150, 790), (1600, 492), (1600, 790), (2050, 790), (2560, 492), (2560, 790),
                      (3090, 492), (3090, 790), (3520, 492), (3520, 790)],
        ("y", 540): [(900, 492), (1500, 492)],
        ("x", 47): [(1800, 492), (1800, 790), (2700, 492), (2700, 790)],
        ("y", 4340): [(200, 790)], ("y", 4100): [(1340, 790)]}
DELIKLER = [(e, s, o, z) for (e, s), l in _PEN.items() for o, z in l]
DELIK_W, DELIK_H = 96.0, 128.0


def _delikler(eksen, sabit):
    return [(o - DELIK_W / 2, o + DELIK_W / 2, z - DELIK_H / 2, z + DELIK_H / 2) for e, s, o, z in DELIKLER if e == eksen and s == sabit]


def panel_kes(g, m, eksen, sabit, yon, a0, a1, z0, z1, kal, ofs=0.0):
    """panel() gibi; ama o duvardaki deliklerle kesisen kisimlari atlar."""
    parcalar = [(a0, a1, z0, z1)]
    for h0, h1, hz0, hz1 in _delikler(eksen, sabit):
        yeni = []
        for p0, p1, q0, q1 in parcalar:
            if p1 <= h0 or p0 >= h1 or q1 <= hz0 or q0 >= hz1:
                yeni.append((p0, p1, q0, q1))
                continue
            if h0 > p0:
                yeni.append((p0, h0, q0, q1))
            if p1 > h1:
                yeni.append((h1, p1, q0, q1))
            c0, c1 = max(p0, h0), min(p1, h1)
            if hz0 > q0:
                yeni.append((c0, c1, q0, hz0))
            if q1 > hz1:
                yeni.append((c0, c1, hz1, q1))
        parcalar = yeni
    for p0, p1, q0, q1 in parcalar:
        panel(g, m, eksen, sabit, yon, p0, p1, q0, q1, kal, ofs)


def cephe():
    g = Ag()
    rnd = random.Random(7)
    for eksen, sabit, a0, a1, yon in DUVARLAR:
        dogu = eksen == "x" and sabit == 2591
        parcalar = [(a0, KAPI[0], 350, 950), (KAPI[1], a1, 350, 950), (KAPI[0], KAPI[1], KAPI[2], 950)] if dogu else [(a0, a1, 350, 950)]
        for p0, p1, z0, z1 in parcalar:
            panel_kes(g, "MD_Siding", eksen, sabit, yon, p0, p1, z0, z1, 6)
            # bindirme tahta cizgileri: golge veren gercek kabartma
            z = max(z0, 430)
            while z < z1 - 10:
                panel_kes(g, "MD_Siding", eksen, sabit, yon, p0, p1, z, z + 3, 4, 6)
                z += 24
            if z0 < 400:
                panel(g, "MD_Stone", eksen, sabit, yon, p0, p1, 350, 418, 14)
        for kose in (a0, a1):
            panel(g, "MD_Trim", eksen, sabit, yon, kose - 9, kose + 9, 350, 950, 14)
        if dogu:
            panel(g, "MD_Trim", eksen, sabit, yon, a0, KAPI[0], 636, 656, 14)
            panel(g, "MD_Trim", eksen, sabit, yon, KAPI[1], a1, 636, 656, 14)
        else:
            panel(g, "MD_Trim", eksen, sabit, yon, a0, a1, 636, 656, 14)
        panel(g, "MD_Trim", eksen, sabit, yon, a0, a1, 930, 952, 18)
    # kapi pervazi
    g.ara("MD_Trim", 2591, 2610, KAPI[0] - 18, KAPI[0], 350, 605)
    g.ara("MD_Trim", 2591, 2610, KAPI[1], KAPI[1] + 18, 350, 605)
    g.ara("MD_Trim", 2591, 2614, KAPI[0] - 26, KAPI[1] + 26, 591, 614)
    # kapi bosludunun ic kaplamasi ve esik
    g.ara("MD_Deck", 2566, 2610, KAPI[0], KAPI[1], 340, 352)
    g.yaz("DM_Cephe")


def pencere(g, eksen, sabit, yon, orta, z, cam="MD_Glass", tahta=False, kepenk=True, rnd=None):
    w, h = 96, 128
    if (eksen, sabit, orta, z) not in DELIKLER:   # acilabilir pencerelerde dis cam yok: arkasi acik
        panel(g, cam, eksen, sabit, yon, orta - w / 2, orta + w / 2, z - h / 2, z + h / 2, 3, 11)
    for a, b, c, d in ((-w / 2 - 10, -w / 2, -h / 2 - 10, h / 2 + 10), (w / 2, w / 2 + 10, -h / 2 - 10, h / 2 + 10),
                       (-w / 2, w / 2, h / 2, h / 2 + 10), (-3, 3, -h / 2, h / 2), (-w / 2, w / 2, -3, 3)):
        panel(g, "MD_Trim", eksen, sabit, yon, orta + a, orta + b, z + c, z + d, 8, 12)
    panel(g, "MD_Trim", eksen, sabit, yon, orta - w / 2 - 20, orta + w / 2 + 20, z - h / 2 - 20, z - h / 2 - 8, 24, 6)  # pervaz
    panel(g, "MD_Trim", eksen, sabit, yon, orta - w / 2 - 18, orta + w / 2 + 18, z + h / 2 + 10, z + h / 2 + 22, 18, 6)
    if kepenk:
        for s in (-1, 1):
            m = orta + s * (w / 2 + 34)
            panel(g, "MD_Planks", eksen, sabit, yon, m - 20, m + 20, z - h / 2 - 4, z + h / 2 + 4, 5, 11)
            for dz in (-40, 40):
                panel(g, "MD_Rust", eksen, sabit, yon, m - 20, m + 20, z + dz - 3, z + dz + 3, 3, 16)
    if tahta:
        for dz, egim in ((-30, 9), (22, -7)):
            if eksen == "x":
                g.kutu("MD_Planks", (sabit + yon * 24, orta, z + dz), (5, w + 34, 17), roll=egim)
            else:
                g.kutu("MD_Planks", (orta, sabit + yon * 24, z + dz), (w + 34, 5, 17), pitch=egim)


def pencereler():
    g = Ag()
    rnd = random.Random(11)
    for y in (700, 1150, 1600, 2560, 3090, 3520):
        pencere(g, "x", 2591, 1, y, 492, tahta=y in (700, 3090, 3520))
    for y in (700, 1600, 2050, 2560, 3090, 3520):
        pencere(g, "x", 2591, 1, y, 790, tahta=y in (3520, 700))
    pencere(g, "x", 2591, 1, 1150, 790, cam="MD_GlassLit")
    for x in (350, 900, 1500, 2100):
        pencere(g, "y", 540, -1, x, 492, tahta=x in (350, 900, 2100))
        pencere(g, "y", 540, -1, x, 790, tahta=x in (350, 900, 1500, 2100))
    for y in (1000, 1800, 2700):
        pencere(g, "x", 47, -1, y, 492, tahta=True)
        pencere(g, "x", 47, -1, y, 790, tahta=y == 1000)
    for x in (200, 1340):
        pencere(g, "y", 4340 if x < 770 else 4100, 1, x, 790)
    g.yaz("DM_Pencereler")


def cati():
    g = Ag()
    x0, x1, y0, y1, ze, zr, xr = -330, 2762, 330, 4470, 946, 1640, 1215
    for ax, bx in ((x0, xr), (x1, xr)):
        egim = math.atan2(zr - ze, bx - ax)
        a, b = Vector((ax, 0, ze)), Vector((bx, 0, zr))
        k = []
        for p in (a, b):
            for y in (y0, y1):
                for dz in (0, 22):
                    k.append(Vector((p.x, y, p.z + dz)))
        g.kati("MD_Roof", k, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)])
    for y in (372, 4428):
        k = [Vector((x0 + 40, y - 6, ze)), Vector((x1 - 80, y - 6, ze)), Vector((xr, y - 6, zr - 4)),
             Vector((x0 + 40, y + 6, ze)), Vector((x1 - 80, y + 6, ze)), Vector((xr, y + 6, zr - 4))]
        g.kati("MD_Siding", k, [(0, 1, 2), (3, 5, 4), (0, 3, 4, 1), (1, 4, 5, 2), (2, 5, 3, 0)])
    g.ara("MD_Rust", xr - 14, xr + 14, y0, y1, zr + 10, zr + 34)
    g.ara("MD_Planks", x1 - 6, x1 + 8, y0, y1, ze - 22, ze + 4)          # sacak alin tahtasi
    # girisin ustunde one bakan alinlik
    gx, gw, gz, gt = 2706, 430, 950, 1405
    k = [Vector((gx - 10, 2050 - gw, gz)), Vector((gx - 10, 2050 + gw, gz)), Vector((gx - 10, 2050, gt)),
         Vector((gx, 2050 - gw, gz)), Vector((gx, 2050 + gw, gz)), Vector((gx, 2050, gt))]
    g.kati("MD_Siding", k, [(0, 1, 2), (3, 5, 4), (0, 3, 4, 1), (1, 4, 5, 2), (2, 5, 3, 0)])
    for s in (-1, 1):
        a, b = Vector((0, 2050 + s * (gw + 55), gz - 55)), Vector((0, 2050, gt + 4))
        k = []
        for p in (a, b):
            for x in (1900, 2790):
                for dz in (0, 20):
                    k.append(Vector((x, p.y, p.z + dz)))
        g.kati("MD_Roof", k, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)])
        egim = math.degrees(math.atan2(gt - gz + 59, gw + 55))
        g.kutu("MD_Planks", (2792, 2050 + s * (gw + 55) / 2, (gz - 55 + gt + 4) / 2 + 2), (12, math.hypot(gw + 55, gt - gz + 59), 26), roll=-s * egim)
    g.silindir("MD_Trim", (2704, 2050, 1130), (2716, 2050, 1130), 72, 72, 16)
    g.silindir("MD_Glass", (2704, 2050, 1130), (2719, 2050, 1130), 56, 56, 16)
    g.ara("MD_Trim", 2716, 2723, 2046, 2054, 1074, 1186)
    g.ara("MD_Trim", 2716, 2723, 1994, 2106, 1126, 1134)
    for cx, cy in ((1800, 1200), (600, 3300)):
        g.ara("MD_Stone", cx - 55, cx + 55, cy - 45, cy + 45, 1100, 1760)
        g.ara("MD_Stone", cx - 68, cx + 68, cy - 58, cy + 58, 1760, 1790)
    g.yaz("DM_Cati")


def veranda():
    g = Ag()
    g.ara("MD_Deck", 2591, 2975, 1740, 2360, 340, 356)
    for y in (1755, 1915, 2185, 2345):
        g.ara("MD_Trim", 2945, 2963, y - 9, y + 9, 356, 622)
        g.ara("MD_Stone", 2938, 2970, y - 16, y + 16, 356, 372)
        g.kutu("MD_Trim", (2930, y, 592), (60, 8, 8), pitch=40)
    for a, b in ((1755, 1915), (2185, 2345)):
        for z in (430, 452):
            g.ara("MD_Trim", 2948, 2960, a, b, z, z + 7)
        for i in range(1, 6):
            y = a + (b - a) * i / 6
            if not (a > 2000 and i == 3):      # kirik parmaklik
                g.ara("MD_Trim", 2950, 2957, y - 3, y + 3, 356, 436)
    for y in (1755, 2345):
        g.ara("MD_Trim", 2591, 2955, y - 4, y + 4, 444, 452)
        for x in (2740, 2800, 2860, 2915):
            g.ara("MD_Trim", x - 3, x + 3, y - 3, y + 3, 356, 446)
    g.ara("MD_Trim", 2945, 2963, 1745, 2355, 604, 624)
    egim = math.degrees(math.atan2(60, 330))
    g.kutu("MD_Roof", (2845, 2050, 652), (350, 700, 10), pitch=egim)
    g.ara("MD_Deck", 2975, 3010, 1930, 2170, 338, 353)
    g.yaz("DM_Veranda")


def yol():
    g = Ag()
    rnd = random.Random(3)
    x = 5600.0
    onceki = None
    while x >= 3000:
        orta = 2050 + 55 * math.sin(x / 330.0) * min(1.0, (x - 3000) / 600.0)
        gen = 95 + rnd.uniform(-14, 18)
        sira = (Vector((x, orta - gen, 350.8)), Vector((x, orta + gen, 350.8)))
        if onceki:
            g.yuz("MD_Path", [onceki[0], onceki[1], sira[1], sira[0]]) if False else \
                g.yuz("MD_Path", [sira[0], onceki[0], onceki[1], sira[1]])
        onceki = sira
        x -= 80
    for i in range(70):
        px = rnd.uniform(3000, 5550)
        py = 2050 + 55 * math.sin(px / 330.0) + rnd.choice((-1, 1)) * rnd.uniform(70, 130)
        r = rnd.uniform(4, 11)
        g.silindir("MD_Stone", (px, py, 348), (px + rnd.uniform(-3, 3), py, 350 + r * 0.7), r, r * 0.45, 6)
    g.yaz("DM_Yol")


# ------------------------------------------------------------------ NESNELER (orijinde)
def kuru_agac(ad, tohum, boy):
    g = Ag()
    rnd = random.Random(tohum)

    def dal(p, yon, uz, r, derinlik):
        uc = p + yon.normalized() * uz
        g.silindir("MD_Bark", p, uc, r, r * 0.62, 8 if derinlik > 2 else 5, kapak=False)
        if derinlik <= 0:
            return
        for i in range(rnd.randint(2, 3)):
            sap = Vector((rnd.uniform(-1, 1), rnd.uniform(-1, 1), rnd.uniform(-0.15, 0.9)))
            yeni = (yon.normalized() * 0.75 + sap * 0.85)
            bas = p.lerp(uc, rnd.uniform(0.65, 1.0))
            dal(bas, yeni, uz * rnd.uniform(0.62, 0.8), r * 0.55, derinlik - 1)

    dal(Vector((0, 0, -10)), Vector((rnd.uniform(-.08, .08), rnd.uniform(-.08, .08), 1)), boy, boy * 0.085, 4)
    for i in range(5):
        a = i * 1.26 + rnd.random()
        g.silindir("MD_Bark", (0, 0, 28), (math.cos(a) * boy * 0.24, math.sin(a) * boy * 0.24, -6), boy * 0.05, 3, 5)
    g.yaz(ad)


def cam_agaci(ad, tohum, boy):
    g = Ag()
    rnd = random.Random(tohum)
    g.silindir("MD_Bark", (0, 0, -10), (0, 0, boy * 0.96), boy * 0.028, 3, 7)
    kat = 15
    for k in range(kat):
        t = k / float(kat - 1)
        z = boy * (0.17 + 0.8 * t)
        yar = boy * 0.23 * (1 - t) + 18
        n = 11
        faz = rnd.uniform(0, 6.3)
        for i in range(n):
            a = faz + i * 2 * math.pi / n + rnd.uniform(-.18, .18)
            r = yar * rnd.uniform(0.7, 1.15)
            y = Vector((math.cos(a), math.sin(a), 0))
            s = Vector((-y.y, y.x, 0))
            kok = Vector((0, 0, z + 16))
            orta = y * r * 0.55 + Vector((0, 0, z - r * 0.12))
            uc = y * r + Vector((0, 0, z - r * 0.36))
            g.yuz("MD_Needle", [kok, orta + s * r * 0.24, uc])
            g.yuz("MD_Needle", [kok, uc, orta - s * r * 0.24])
            g.yuz("MD_Needle", [kok + Vector((0, 0, -30)), orta + s * r * 0.15 + Vector((0, 0, -22)), uc])
    g.yuz("MD_Needle", [(-14, 0, boy * 0.93), (14, 0, boy * 0.93), (0, 0, boy * 1.05)])
    g.yaz(ad)


def ot():
    g = Ag()
    rnd = random.Random(5)
    for i in range(26):
        a = rnd.uniform(0, 6.3)
        p = Vector((rnd.uniform(-22, 22), rnd.uniform(-22, 22), -2))
        s = Vector((math.cos(a), math.sin(a), 0)) * rnd.uniform(1.0, 2.1)
        egik = Vector((rnd.uniform(-16, 16), rnd.uniform(-16, 16), rnd.uniform(18, 46)))
        g.yuz("MD_Grass", [p - s, p + s, p + egik])
    g.yaz("DM_Ot")


def tas():
    g = Ag()
    rnd = random.Random(9)
    n = 7
    alt = [Vector((math.cos(i * 6.283 / n) * rnd.uniform(22, 34), math.sin(i * 6.283 / n) * rnd.uniform(16, 28), -4)) for i in range(n)]
    ust = [Vector((p.x * rnd.uniform(.4, .7), p.y * rnd.uniform(.4, .7), rnd.uniform(14, 24))) for p in alt]
    f = [(i, (i + 1) % n, (i + 1) % n + n, i + n) for i in range(n)] + [tuple(range(n)), tuple(range(n, 2 * n))]
    g.kati("MD_Stone", alt + ust, f)
    g.yaz("DM_Tas")


def cit():
    g = Ag()
    rnd = random.Random(13)
    for x in (0,):
        g.ara("MD_Planks", -7, 7, -7, 7, -10, 165)
    for z in (48, 112):
        g.kutu("MD_Planks", (100, -5, z), (204, 5, 11), pitch=rnd.uniform(-1, 1))
    x = 16
    while x < 196:
        h = rnd.uniform(122, 158)
        if rnd.random() > 0.08:
            g.kutu("MD_Planks", (x, 0, h / 2 - 4 + rnd.uniform(-3, 3)), (14, 4, h), pitch=rnd.uniform(-3.5, 3.5))
        x += 18.5
    g.yaz("DM_Cit")


def bahce_kapisi():
    g = Ag()
    for y in range(8, 150, 20):
        h = 140 + 26 * math.sin(math.pi * y / 300.0)
        g.ara("MD_Planks", -3, 3, y - 7, y + 7, 12, h)
    for z in (36, 112):
        g.ara("MD_Rust", 3, 7, 0, 148, z, z + 9)
    g.kutu("MD_Rust", (6, 74, 78), (4, 160, 7), roll=27)
    g.yaz("DM_BahceKanat")
    g = Ag()
    g.ara("MD_Planks", -12, 12, -12, 12, -10, 205)
    g.silindir("MD_Rust", (0, 0, 205), (0, 0, 224), 15, 3, 8)
    g.yaz("DM_Direk")


def giris_kapisi():
    g = Ag()
    g.ara("MD_Planks", -4, 4, 0, 79, 0, 238)
    for z0, z1 in ((20, 82), (98, 160), (176, 222)):
        for y0, y1 in ((10, 36), (44, 70)):
            g.ara("MD_Deck", -7, 7, y0, y1, z0, z1)
    g.silindir("MD_Brass", (4, 68, 105), (13, 68, 105), 4, 5, 8)
    g.silindir("MD_Brass", (-4, 68, 105), (-13, 68, 105), 4, 5, 8)
    g.yaz("DM_KapiKanat")


def minibus():
    g = Ag()
    # govde: yan profil (x ileri, z yukari), y boyunca uzatma
    prof = [(-235, 55), (225, 55), (238, 92), (230, 128), (176, 140), (128, 214), (-232, 220), (-242, 120)]
    n = len(prof)
    k = [Vector((x, -98, z)) for x, z in prof] + [Vector((x, 98, z)) for x, z in prof]
    f = [(i, (i + 1) % n, (i + 1) % n + n, i + n) for i in range(n)] + [tuple(range(n)), tuple(range(n, 2 * n))]
    g.kati("MD_Van", k, f)
    for y in (-99.5, 99.5):
        g.ara("MD_Glass", 62, 118, y - 1, y + 1, 142, 196)
        g.yuz("MD_Glass", [(127, y, 196), (172, y, 142), (126, y, 142)])
        g.ara("MD_Black", -40, -36, y - 1.5, y + 1.5, 70, 205)
        g.ara("MD_Black", 56, 59, y - 1.5, y + 1.5, 70, 205)
        g.ara("MD_Black", 20, 44, y - 2, y + 2, 128, 133)
        g.ara("MD_Rust", -235, 228, y - 1.2, y + 1.2, 78, 88)
    g.kutu("MD_Glass", (153, 0, 178), (3, 176, 78), pitch=-35)
    for x in (-150, 158):
        for y in (-86, 86):
            g.silindir("MD_Black", (x, y - 15, 44), (x, y + 15, 44), 45, 45, 16)
            g.silindir("MD_Rust", (x, y - 17, 44), (x, y + 17, 44), 19, 19, 10)
    g.ara("MD_Black", 232, 248, -100, 100, 55, 78)
    g.ara("MD_Black", -252, -236, -100, 100, 55, 78)
    for y in (-68, 68):
        g.silindir("MD_Bulb", (234, y, 100), (241, y, 100), 11, 11, 10)
        g.ara("MD_Red", -245, -240, y - 12, y + 12, 100, 128)
    g.ara("MD_Black", -150, 80, -80, -74, 222, 230)
    g.ara("MD_Black", -150, 80, 74, 80, 222, 230)
    g.yaz("DM_Minibus")


def kulube():
    g = Ag()
    rnd = random.Random(21)
    # on yuz -Y; 320 x 260, ic acik
    g.ara("MD_Deck", -160, 160, -130, 130, -8, 4)

    def duvar(eksen, sabit, a0, a1, ust):
        a = a0
        while a < a1 - 1:
            b = min(a + 22, a1)
            h = ust + rnd.uniform(-4, 4)
            if eksen == "x":
                g.ara("MD_Planks", sabit - 3, sabit + 3, a, b - 1.5, 0, h)
            else:
                g.ara("MD_Planks", a, b - 1.5, sabit - 3, sabit + 3, 0, h)
            a = b
    duvar("x", -157, -130, 130, 235)
    duvar("x", 157, -130, 130, 235)
    duvar("y", 127, -160, 160, 262)
    duvar("y", -127, -160, -62, 222)
    duvar("y", -127, 66, 160, 222)
    g.ara("MD_Planks", -62, 66, -130, -124, 206, 226)
    for x in (-157, 157):
        for y in (-127, 127):
            g.ara("MD_Bark", x - 6, x + 6, y - 6, y + 6, 0, 240)
    g.kutu("MD_RoofRust", (0, 0, 258), (372, 322, 7), roll=-9)
    g.kutu("MD_Planks", (-98, -158, 103), (70, 6, 200), yaw=-62)          # acik kapi
    g.ara("MD_Planks", -150, -60, 80, 122, 120, 126)                        # raf
    for i in range(4):
        g.silindir("MD_Rust", (-138 + i * 22, 100, 126), (-138 + i * 22, 100, 126 + rnd.uniform(14, 30)), 8, 7, 8)
    g.yaz("DM_Kulube")


def masa():
    g = Ag()
    g.ara("MD_Deck", -42, 42, -28, 28, 70, 76)
    for x in (-36, 36):
        for y in (-22, 22):
            g.ara("MD_Planks", x - 3, x + 3, y - 3, y + 3, 0, 70)
    g.yaz("DM_Masa")


def kuyu():
    g = Ag()
    rnd = random.Random(31)
    for sira in range(4):
        n = 14
        for i in range(n):
            a = (i + 0.5 * (sira % 2)) * 360.0 / n
            c = (math.cos(math.radians(a)) * 74, math.sin(math.radians(a)) * 74, 10 + sira * 21)
            g.kutu("MD_Stone", c, (24 + rnd.uniform(-3, 3), 34, 20), yaw=a)
    g.silindir("MD_Black", (0, 0, 4), (0, 0, 8), 64, 64, 14)
    for y in (-80, 80):
        g.ara("MD_Planks", -7, 7, y - 7, y + 7, 0, 220)
    g.silindir("MD_Bark", (0, -80, 168), (0, 80, 168), 8, 8, 8)
    g.silindir("MD_Hay", (0, -4, 168), (0, 4, 168), 11, 11, 8)
    g.silindir("MD_Hay", (10, 0, 168), (10, 0, 108), 1.2, 1.2, 4)
    g.silindir("MD_Rust", (10, 0, 88), (10, 0, 108), 11, 14, 10)
    for s in (-1, 1):
        g.kutu("MD_RoofRust", (s * 42, 0, 236), (98, 196, 6), pitch=s * 30)
    g.yaz("DM_Kuyu")


def salincak():
    g = Ag()
    for y in (-110, 110):
        for s in (-1, 1):
            g.silindir("MD_Bark", (s * 70, y, -8), (0, y, 226), 7, 6, 7)
    g.silindir("MD_Bark", (0, -122, 224), (0, 122, 224), 8, 8, 8)
    g.yaz("DM_SalincakCerceve")
    g = Ag()   # pivot: ust kiris
    for y in (-26, 26):
        g.silindir("MD_Rust", (0, y, 0), (0, y, -176), 1.4, 1.4, 5)
    g.ara("MD_Planks", -13, 13, -31, 31, -182, -176)
    g.yaz("DM_SalincakOturak")


def balya():
    g = Ag()
    rnd = random.Random(41)
    g.ara("MD_Hay", -62, 62, -34, 34, 0, 62)
    for x in (-30, 30):
        g.ara("MD_Rust", x - 1.5, x + 1.5, -35, 35, -0.5, 63)
    for i in range(240):
        p = Vector((rnd.uniform(-62, 62), rnd.uniform(-34, 34), rnd.uniform(4, 62)))
        y = rnd.randint(0, 2)
        if y == 0:
            p.z, d = 62, Vector((rnd.uniform(-9, 9), rnd.uniform(-9, 9), rnd.uniform(2, 9)))
        elif y == 1:
            p.y = 34 if p.y > 0 else -34
            d = Vector((rnd.uniform(-9, 9), math.copysign(rnd.uniform(2, 8), p.y), rnd.uniform(-9, 6)))
        else:
            p.x = 62 if p.x > 0 else -62
            d = Vector((math.copysign(rnd.uniform(2, 8), p.x), rnd.uniform(-9, 9), rnd.uniform(-9, 6)))
        g.yuz("MD_Hay", [p + Vector((-1, 0, 0)), p + Vector((1, 1, 0)), p + d])
    g.yaz("DM_Balya")


def kutuk_fici_sandik():
    g = Ag()
    g.silindir("MD_Bark", (-130, 0, 22), (130, 6, 20), 25, 21, 10)
    g.silindir("MD_Bark", (-30, 0, 30), (-52, 46, 74), 8, 3, 6)
    g.silindir("MD_Bark", (60, 0, 30), (84, -40, 52), 7, 2, 6)
    g.yaz("DM_Kutuk")
    g = Ag()
    for z0, z1, r0, r1 in ((0, 30, 30, 37), (30, 62, 37, 37), (62, 92, 37, 30)):
        g.silindir("MD_Planks", (0, 0, z0), (0, 0, z1), r0, r1, 14)
    for z, r in ((10, 34), (30, 38.2), (62, 38.2), (82, 34)):
        g.silindir("MD_Rust", (0, 0, z - 3), (0, 0, z + 3), r, r, 14, kapak=False)
    g.yaz("DM_Fici")
    g = Ag()
    g.ara("MD_Planks", -30, 30, -30, 30, 0, 56)
    for y in (-31, 31):
        g.kutu("MD_Deck", (0, y, 28), (72, 3, 7), pitch=42)
        for z in (4, 52):
            g.ara("MD_Deck", -32, 32, y - 2, y + 2, z - 4, z + 4)
    g.yaz("DM_Sandik")


def anahtar():
    g = Ag()
    n = 12
    for i in range(n):
        a, b = i * 6.283 / n, (i + 1) * 6.283 / n
        g.silindir("MD_Brass", (math.cos(a) * 7 - 9, math.sin(a) * 7, 1.5), (math.cos(b) * 7 - 9, math.sin(b) * 7, 1.5), 1.6, 1.6, 6)
    g.ara("MD_Brass", -2, 20, -1.6, 1.6, 0, 3)
    g.ara("MD_Brass", 13, 16, 0, 7, 0, 3)
    g.ara("MD_Brass", 18, 20, 0, 5, 0, 3)
    g.yaz("DM_Anahtar")


def fener_ve_tabela():
    g = Ag()   # pivot: aski noktasi
    g.silindir("MD_Rust", (0, 0, 0), (0, 0, -10), 1, 1, 5)
    g.silindir("MD_Rust", (0, 0, -10), (0, 0, -15), 4, 10, 8)
    g.silindir("MD_Bulb", (0, 0, -15), (0, 0, -31), 6.5, 6.5, 8)
    for i in range(4):
        a = i * 1.5708 + 0.785
        g.silindir("MD_Rust", (math.cos(a) * 8, math.sin(a) * 8, -15), (math.cos(a) * 8, math.sin(a) * 8, -31), 1, 1, 4)
    g.silindir("MD_Rust", (0, 0, -31), (0, 0, -35), 10, 8, 8)
    g.yaz("DM_Lamba")
    g = Ag()
    g.ara("MD_Bark", -5, 5, -5, 5, -10, 130)
    g.kutu("MD_Planks", (6, 0, 112), (5, 120, 46), roll=-4)
    g.yaz("DM_Tabela")


def siluet():
    g = Ag()   # pencere onunde ince koyu figur: ayak degil bel hizasindan, +X'e bakar
    def p(pts):
        g.yuz("MD_Black", [Vector((0, y, z)) for y, z in pts])
    p([(-27, -64), (27, -64), (19, 6), (-19, 6)])
    p([(-19, 6), (19, 6), (22, 20), (-22, 20)])
    n = 12
    p([(math.cos(i * 6.283 / n) * 15, 36 + math.sin(i * 6.283 / n) * 18) for i in range(n)])
    p([(-15, 40), (-24, -6), (-12, 12)])
    p([(15, 40), (12, 12), (24, -6)])
    g.yaz("DM_Siluet")


def gok():
    pass


cephe()
pencereler()
cati()
veranda()
yol()
kuru_agac("DM_Agac_Kuru1", 2, 230)
kuru_agac("DM_Agac_Kuru2", 17, 185)
kuru_agac("DM_Agac_Kuru3", 29, 270)
cam_agaci("DM_Cam1", 4, 900)
cam_agaci("DM_Cam2", 8, 650)
ot()
tas()
cit()
bahce_kapisi()
giris_kapisi()
minibus()
kulube()
masa()
kuyu()
salincak()
balya()
kutuk_fici_sandik()
anahtar()
fener_ve_tabela()
siluet()
print("KIT BITTI")
