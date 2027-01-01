"""Referans mutfak (Hemraj / korku mutfagi) icin modullu mobilya + esya seti.
Olcu metre. Her nesnenin orijini: arka-orta-alt; on yuz -Y (UE'de +X'e bakar).
Calistir: blender --background --python mutfak_kit.py
"""
import bpy, bmesh, math, os
from mathutils import Matrix, Vector

OUT = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/mutfak_kit"
os.makedirs(OUT, exist_ok=True)

MATS = ["Ahsap", "Metal", "Emaye", "Seramik", "Koyu", "Cam", "Pirinc"]


class B:
    def __init__(self, name):
        self.name = name
        self.bm = bmesh.new()
        self.mi = {m: i for i, m in enumerate(MATS)}

    def _tag(self, n0, mat):
        self.bm.faces.ensure_lookup_table()
        for f in self.bm.faces[n0:]:
            f.material_index = self.mi[mat]

    def box(self, cx, cy, cz, sx, sy, sz, mat, rz=0.0):
        n0 = len(self.bm.faces)
        m = Matrix.Translation((cx, cy, cz)) @ Matrix.Rotation(rz, 4, 'Z') @ Matrix.Diagonal((sx, sy, sz, 1.0))
        bmesh.ops.create_cube(self.bm, size=1.0, matrix=m)
        self._tag(n0, mat)

    def cyl(self, cx, cy, cz, r, h, mat, axis='z', seg=20, r2=None):
        n0 = len(self.bm.faces)
        rot = {'z': Matrix.Identity(4), 'y': Matrix.Rotation(math.pi / 2, 4, 'X'), 'x': Matrix.Rotation(math.pi / 2, 4, 'Y')}[axis]
        m = Matrix.Translation((cx, cy, cz)) @ rot
        bmesh.ops.create_cone(self.bm, cap_ends=True, cap_tris=False, segments=seg,
                              radius1=r, radius2=(r if r2 is None else r2), depth=h, matrix=m)
        self._tag(n0, mat)

    def lathe(self, cx, cy, z0, prof, mat, seg=28, sx=1.0, sy=1.0):
        """prof: [(r,z),...] kapali profil (r=0 uclari kapatir)."""
        n0 = len(self.bm.faces)
        rings = []
        for r, z in prof:
            ring = []
            for k in range(seg):
                a = 2 * math.pi * k / seg
                ring.append(self.bm.verts.new((cx + math.cos(a) * r * sx, cy + math.sin(a) * r * sy, z0 + z)))
            rings.append(ring)
        for i in range(len(rings) - 1):
            for k in range(seg):
                a, b = rings[i][k], rings[i][(k + 1) % seg]
                c, d = rings[i + 1][(k + 1) % seg], rings[i + 1][k]
                try:
                    self.bm.faces.new((a, b, c, d))
                except ValueError:
                    pass
        for ring in (rings[0], rings[-1]):
            if prof[0][0] > 1e-6 and ring is rings[0] or prof[-1][0] > 1e-6 and ring is rings[-1]:
                try:
                    self.bm.faces.new(ring)
                except ValueError:
                    pass
        self._tag(n0, mat)

    def sweep(self, pts, r, mat, seg=10):
        """Noktalar boyunca boru (gooseneck, sap)."""
        n0 = len(self.bm.faces)
        rings = []
        for i, p in enumerate(pts):
            p = Vector(p)
            t = (Vector(pts[min(i + 1, len(pts) - 1)]) - Vector(pts[max(i - 1, 0)])).normalized()
            up = Vector((0, 0, 1)) if abs(t.z) < 0.9 else Vector((1, 0, 0))
            u = t.cross(up).normalized(); v = t.cross(u).normalized()
            ring = [self.bm.verts.new(p + (u * math.cos(2 * math.pi * k / seg) + v * math.sin(2 * math.pi * k / seg)) * r) for k in range(seg)]
            rings.append(ring)
        for i in range(len(rings) - 1):
            for k in range(seg):
                try:
                    self.bm.faces.new((rings[i][k], rings[i][(k + 1) % seg], rings[i + 1][(k + 1) % seg], rings[i + 1][k]))
                except ValueError:
                    pass
        for ring in (rings[0], rings[-1]):
            try:
                self.bm.faces.new(ring)
            except ValueError:
                pass
        self._tag(n0, mat)

    # --- ortak parcalar
    def shaker(self, cx, cz, w, h, yf, mat, knob=True, knob_side=0, fr=0.055):
        """Raised-panel (shaker) kapak. on yuz y=yf (negatif), disari -Y."""
        self.box(cx, yf - 0.006, cz, w - 0.004, 0.012, h - 0.004, mat)          # ic panel / levha
        t = 0.02
        yc = yf - 0.012 - t / 2
        self.box(cx - (w / 2 - fr / 2), yc, cz, fr, t, h, mat)
        self.box(cx + (w / 2 - fr / 2), yc, cz, fr, t, h, mat)
        self.box(cx, yc, cz + (h / 2 - fr / 2), w - 2 * fr, t, fr, mat)
        self.box(cx, yc, cz - (h / 2 - fr / 2), w - 2 * fr, t, fr, mat)
        if knob:
            kx = cx + knob_side * (w / 2 - 0.07)
            self.cyl(kx, yf - 0.032 - 0.012, cz + (h / 2 - 0.09 if knob_side else 0.0), 0.012, 0.024, 'Metal', axis='y', seg=14)
            self.cyl(kx, yf - 0.032 - 0.032, cz + (h / 2 - 0.09 if knob_side else 0.0), 0.019, 0.016, 'Metal', axis='y', seg=14)

    def finish(self, uvscale=1.0):
        bm = self.bm
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        uv = bm.loops.layers.uv.new("UVMap")
        for f in bm.faces:
            n = f.normal
            ax = max(range(3), key=lambda i: abs(n[i]))
            for l in f.loops:
                c = l.vert.co
                if ax == 0:
                    l[uv].uv = (c.y * uvscale, c.z * uvscale)
                elif ax == 1:
                    l[uv].uv = (c.x * uvscale, c.z * uvscale)
                else:
                    l[uv].uv = (c.x * uvscale, c.y * uvscale)
        me = bpy.data.meshes.new(self.name)
        bm.to_mesh(me)
        bm.free()
        for m in MATS:
            me.materials.append(bpy.data.materials.get(m) or bpy.data.materials.new(m))
        me.polygons.foreach_set("use_smooth", [False] * len(me.polygons))
        ob = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(ob)
        return ob


def export(ob):
    for o in bpy.context.scene.objects:
        o.select_set(False)
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, ob.name + ".fbx"), use_selection=True,
                             object_types={'MESH'}, use_mesh_modifiers=False, mesh_smooth_type='FACE',
                             add_leaf_bones=False, bake_anim=False, path_mode='AUTO')
    ob.select_set(False)


D = 0.60       # govde derinligi
HB = 0.86      # alt dolap govde yuksekligi
FY = -D        # kapak yuzu


def alt_govde(b, w):
    b.box(0, -D / 2, 0.09 + (HB - 0.09) / 2, w, D, HB - 0.09, 'Ahsap')      # ana govde
    b.box(0, -D / 2 + 0.04, 0.045, w - 0.02, D - 0.10, 0.09, 'Koyu')        # ayaklik


def alt_kapi(w, nm):
    b = B(nm)
    alt_govde(b, w)
    if w > 0.8:
        hw = w / 2
        b.shaker(-hw / 2, 0.09 + (HB - 0.09) / 2, hw - 0.004, HB - 0.10, FY, 'Ahsap', knob_side=1)
        b.shaker(hw / 2, 0.09 + (HB - 0.09) / 2, hw - 0.004, HB - 0.10, FY, 'Ahsap', knob_side=-1)
    else:
        b.shaker(0, 0.09 + (HB - 0.09) / 2, w - 0.004, HB - 0.10, FY, 'Ahsap', knob_side=1)
    return b.finish()


def alt_cekmece(w, nm, n=5):
    b = B(nm)
    alt_govde(b, w)
    top, bot = HB - 0.02, 0.10
    hs = [0.14] + [(top - bot - 0.14) / (n - 1)] * (n - 1)
    z = top
    for i, h in enumerate(hs):
        zc = z - h / 2
        b.shaker(0, zc, w - 0.004, h - 0.006, FY, 'Ahsap', knob=False, fr=0.04)
        b.cyl(0, FY - 0.032 - 0.012, zc, 0.012, 0.024, 'Metal', axis='y', seg=14)
        b.cyl(0, FY - 0.032 - 0.032, zc, 0.019, 0.016, 'Metal', axis='y', seg=14)
        z -= h
    return b.finish()


def tezgah(w, nm, evye=False):
    b = B(nm)
    th = 0.04
    if not evye:
        b.box(0, -D / 2 - 0.015, HB + th / 2, w, D + 0.03, th, 'Koyu')
    else:
        ew, ed = 0.56, 0.40
        yc = -D / 2 - 0.015 + 0.02
        # tezgah: evye acikligi cevresinde 4 parca
        yb0, yb1 = -D - 0.03, 0.0
        b.box(0, (yb0 + (yc - ed / 2)) / 2, HB + th / 2, w, (yc - ed / 2) - yb0, th, 'Koyu')
        b.box(0, ((yc + ed / 2) + yb1) / 2, HB + th / 2, w, yb1 - (yc + ed / 2), th, 'Koyu')
        b.box(-(w / 2 + ew / 2) / 2 - 0.0 + 0.0, yc, HB + th / 2, (w - ew) / 2, ed, th, 'Koyu')
        b.box((w / 2 + ew / 2) / 2, yc, HB + th / 2, (w - ew) / 2, ed, th, 'Koyu')
        # evye hazne (bakir/paslı)
        b.box(0, yc, HB - 0.10, ew, ed, 0.01, 'Pirinc')
        b.box(0, yc - ed / 2 + 0.004, HB - 0.05 + 0.0, ew, 0.008, 0.10, 'Pirinc')
        b.box(0, yc + ed / 2 - 0.004, HB - 0.05, ew, 0.008, 0.10, 'Pirinc')
        b.box(-ew / 2 + 0.004, yc, HB - 0.05, 0.008, ed, 0.10, 'Pirinc')
        b.box(ew / 2 - 0.004, yc, HB - 0.05, 0.008, ed, 0.10, 'Pirinc')
        b.cyl(0.0, yc, HB - 0.095, 0.035, 0.012, 'Koyu', seg=16)
    return b.finish()


def musluk():
    b = B("K_Musluk")
    b.cyl(0, 0, 0.0, 0.03, 0.03, 'Metal', seg=16)
    b.cyl(0, 0, 0.12, 0.014, 0.24, 'Metal', seg=12)
    pts = []
    for i in range(0, 17):
        a = math.pi * i / 16 * 0.95
        pts.append((0.0, -0.17 + 0.17 * math.cos(a) + 0.17, 0.24 + 0.17 * math.sin(a)))
    pts = [(0, p[1] - 0.17 + 0.0, p[2]) for p in pts]
    b.sweep(pts, 0.013, 'Metal')
    b.cyl(0.0, pts[-1][1], pts[-1][2] - 0.02, 0.018, 0.04, 'Metal', seg=12)
    b.box(0.045, 0.0, 0.05, 0.04, 0.012, 0.012, 'Metal')
    return b.finish()


def ocak():
    b = B("K_Ocak")
    w, h = 0.60, 0.88
    b.box(0, -D / 2, h / 2 - 0.0, w, D, h - 0.06, 'Emaye')
    b.box(0, -D / 2, h - 0.03, w + 0.01, D + 0.01, 0.025, 'Koyu')                   # tabla
    # firin kapagi + cam + tutamak
    b.box(0, FY - 0.01, 0.34, w - 0.04, 0.024, 0.48, 'Metal')
    b.box(0, FY - 0.024, 0.33, w - 0.17, 0.006, 0.30, 'Cam')
    b.cyl(0, FY - 0.045, 0.62, 0.012, w - 0.12, 'Metal', axis='x', seg=12)
    b.box(-(w / 2 - 0.04), FY - 0.032, 0.62, 0.016, 0.03, 0.016, 'Metal')
    b.box((w / 2 - 0.04), FY - 0.032, 0.62, 0.016, 0.03, 0.016, 'Metal')
    # kontrol paneli + dugmeler
    b.box(0, FY - 0.012, 0.77, w - 0.02, 0.026, 0.12, 'Metal')
    for i in range(6):
        x = -0.25 + i * 0.10
        b.cyl(x, FY - 0.03, 0.77, 0.022, 0.03, 'Koyu', axis='y', seg=14)
    # ocak gozleri + izgara
    for sx in (-0.15, 0.15):
        for sy in (-0.18, -0.44):
            b.cyl(sx, sy, h - 0.012, 0.062, 0.012, 'Koyu', seg=18)
            b.cyl(sx, sy, h - 0.004, 0.032, 0.016, 'Metal', seg=14)
    # arka paneli
    b.box(0, -0.03, h + 0.07, w, 0.05, 0.14, 'Emaye')
    return b.finish()


def davlumbaz():
    b = B("K_Davlumbaz")
    w = 0.60
    b.box(0, -0.12, 0.22, w, 0.24, 0.10, 'Metal')           # govde
    b.box(0, -0.30, 0.13, w, 0.08, 0.04, 'Metal')           # on kanat
    b.box(0, -0.29, 0.07, w, 0.04, 0.06, 'Metal')           # on kenar
    b.box(0, -0.05, 0.36, 0.20, 0.10, 0.20, 'Metal')        # baca
    return b.finish()


def bulasik():
    b = B("K_Bulasik")
    w, h = 0.60, 0.86
    b.box(0, -D / 2, h / 2, w, D, h, 'Koyu')
    b.box(0, FY - 0.012, h / 2 - 0.01, w - 0.01, 0.024, h - 0.03, 'Metal')
    b.box(0, FY - 0.027, 0.78, w - 0.06, 0.012, 0.045, 'Koyu')
    b.cyl(0, FY - 0.045, 0.70, 0.01, w - 0.14, 'Metal', axis='x', seg=10)
    return b.finish()


def ust_kapi(w, nm, acik=False):
    b = B(nm)
    H, Dp = 0.70, 0.33
    if not acik:
        b.box(0, -Dp / 2, H / 2, w, Dp, H, 'Ahsap')
        if w > 0.7:
            hw = w / 2
            b.shaker(-hw / 2, H / 2, hw - 0.004, H - 0.01, -Dp, 'Ahsap', knob_side=1)
            b.shaker(hw / 2, H / 2, hw - 0.004, H - 0.01, -Dp, 'Ahsap', knob_side=-1)
        else:
            b.shaker(0, H / 2, w - 0.004, H - 0.01, -Dp, 'Ahsap', knob_side=1)
    else:
        t = 0.02
        b.box(-w / 2 + t / 2, -Dp / 2, H / 2, t, Dp, H, 'Ahsap')
        b.box(w / 2 - t / 2, -Dp / 2, H / 2, t, Dp, H, 'Ahsap')
        b.box(0, -Dp / 2, t / 2, w, Dp, t, 'Ahsap')
        b.box(0, -Dp / 2, H - t / 2, w, Dp, t, 'Ahsap')
        b.box(0, -0.01, H / 2, w, 0.02, H, 'Ahsap')
        for z in (0.24, 0.47):
            b.box(0, -Dp / 2, z, w - 0.04, Dp - 0.02, 0.015, 'Ahsap')
    return b.finish()


def ray():
    b = B("K_UstensilRayi")
    b.cyl(0, -0.05, 0.0, 0.006, 0.34, 'Koyu', axis='x', seg=8)
    b.box(-0.17, -0.025, 0.0, 0.012, 0.05, 0.012, 'Koyu')
    b.box(0.17, -0.025, 0.0, 0.012, 0.05, 0.012, 'Koyu')
    for i, x in enumerate((-0.10, 0.0, 0.10)):
        b.box(x, -0.052, -0.012, 0.006, 0.006, 0.02, 'Koyu')
        b.box(x, -0.052, -0.17, 0.008, 0.008, 0.30, 'Koyu')
        if i == 0:
            b.lathe(x, -0.052, -0.38, [(0, 0), (0.03, 0.01), (0.032, 0.03), (0.02, 0.06), (0.0, 0.06)], 'Koyu', seg=14)
        elif i == 1:
            b.box(x, -0.052, -0.37, 0.05, 0.006, 0.08, 'Koyu')
        else:
            b.lathe(x, -0.052, -0.36, [(0, 0), (0.022, 0.012), (0.026, 0.035), (0.014, 0.06), (0.0, 0.06)], 'Koyu', seg=14, sy=0.5)
    return b.finish()


def tabak(n=4):
    b = B("K_TabakYigin")
    z = 0.0
    for i in range(n):
        prof = [(0, 0.0), (0.075, 0.0), (0.12, 0.014), (0.12, 0.018), (0.07, 0.006), (0, 0.006)]
        b.lathe(0, 0, z, prof, 'Seramik', seg=26)
        z += 0.012
    return b.finish()


def kase():
    b = B("K_Kase")
    prof = [(0, 0.0), (0.04, 0.0), (0.075, 0.03), (0.085, 0.065), (0.078, 0.065), (0.07, 0.034), (0.0, 0.008)]
    b.lathe(0, 0, 0.0, prof, 'Seramik', seg=24)
    return b.finish()


def kupa():
    b = B("K_Kupa")
    b.lathe(0, 0, 0.0, [(0, 0), (0.038, 0), (0.042, 0.095), (0.036, 0.095), (0.0, 0.01)], 'Koyu', seg=20)
    b.sweep([(0.042, 0, 0.075), (0.07, 0, 0.07), (0.07, 0, 0.03), (0.04, 0, 0.022)], 0.007, 'Koyu')
    return b.finish()


def tencere():
    b = B("K_Tencere")
    b.lathe(0, 0, 0.0, [(0, 0), (0.105, 0), (0.115, 0.01), (0.115, 0.15), (0.108, 0.15), (0.108, 0.02), (0, 0.012)], 'Koyu', seg=26)
    b.lathe(0, 0, 0.15, [(0, 0.012), (0.118, 0.0), (0.118, 0.006), (0.04, 0.03), (0.0, 0.034)], 'Koyu', seg=26)
    b.box(0.17, 0, 0.12, 0.07, 0.025, 0.012, 'Koyu')
    b.box(-0.17, 0, 0.12, 0.07, 0.025, 0.012, 'Koyu')
    b.cyl(0, 0, 0.19, 0.012, 0.03, 'Koyu', seg=10)
    return b.finish()


def tava():
    b = B("K_Tava")
    b.lathe(0, 0, 0.0, [(0, 0), (0.09, 0), (0.125, 0.035), (0.121, 0.035), (0.086, 0.006), (0, 0.006)], 'Koyu', seg=26)
    b.box(0.26, 0, 0.034, 0.26, 0.024, 0.012, 'Koyu')
    return b.finish()


def tost():
    b = B("K_Tost")
    b.box(0, 0, 0.09, 0.30, 0.17, 0.18, 'Koyu')
    b.box(0, 0, 0.185, 0.26, 0.03, 0.012, 'Metal')
    b.box(0.17, 0, 0.12, 0.03, 0.025, 0.03, 'Koyu')
    return b.finish()


def caydanlik():
    b = B("K_Caydanlik")
    b.lathe(0, 0, 0.0, [(0, 0), (0.07, 0), (0.12, 0.05), (0.125, 0.10), (0.1, 0.15), (0.05, 0.17), (0.0, 0.175)], 'Koyu', seg=26)
    b.sweep([(0.11, 0, 0.06), (0.19, 0, 0.1), (0.21, 0, 0.14), (0.14, 0, 0.165)], 0.011, 'Koyu')
    b.sweep([(-0.1, 0, 0.07), (-0.17, 0, 0.13), (-0.2, 0, 0.17)], 0.012, 'Koyu')
    b.cyl(0, 0, 0.19, 0.018, 0.03, 'Koyu', seg=10)
    return b.finish()


def priz():
    b = B("K_Priz")
    b.box(0, -0.006, 0, 0.08, 0.012, 0.12, 'Emaye')
    b.box(-0.01, -0.013, 0.03, 0.02, 0.004, 0.008, 'Koyu')
    b.box(0.01, -0.013, 0.03, 0.02, 0.004, 0.008, 'Koyu')
    b.box(-0.01, -0.013, -0.03, 0.02, 0.004, 0.008, 'Koyu')
    b.box(0.01, -0.013, -0.03, 0.02, 0.004, 0.008, 'Koyu')
    return b.finish()


def avize():
    b = B("K_Avize")
    b.cyl(0, 0, 0.0, 0.035, 0.05, 'Koyu', seg=12)
    b.cyl(0, 0, -0.28, 0.01, 0.56, 'Koyu', seg=8)
    b.lathe(0, 0, -0.62, [(0, 0), (0.03, 0.0), (0.045, 0.03), (0.02, 0.06), (0.0, 0.07)], 'Koyu', seg=16)
    for k in range(3):
        a = k * 2 * math.pi / 3
        x1, y1 = math.cos(a) * 0.22, math.sin(a) * 0.22
        b.sweep([(0, 0, -0.62), (x1 * 0.5, y1 * 0.5, -0.60), (x1, y1, -0.50)], 0.008, 'Koyu')
        b.lathe(x1, y1, -0.56, [(0.02, 0.0), (0.12, -0.10), (0.125, -0.108), (0.115, -0.108), (0.0, 0.0)], 'Koyu', seg=20)
        b.cyl(x1, y1, -0.52, 0.015, 0.05, 'Cam', seg=10)
    return b.finish()


# --- uret
items = []
items += [alt_kapi(0.60, "K_AltKapi60"), alt_kapi(0.90, "K_AltKapi90"), alt_kapi(0.40, "K_AltKapi40")]
items += [alt_cekmece(0.60, "K_AltCekmece60")]
items += [alt_kapi(0.90, "K_AltEvye90")]
items += [tezgah(0.60, "K_Tezgah60"), tezgah(0.90, "K_Tezgah90"), tezgah(0.40, "K_Tezgah40"), tezgah(0.90, "K_TezgahEvye90", evye=True)]
items += [musluk(), ocak(), davlumbaz(), bulasik()]
items += [ust_kapi(0.60, "K_UstKapi60"), ust_kapi(0.90, "K_UstKapi90"), ust_kapi(0.60, "K_UstAcik60", acik=True)]
items += [ray(), tabak(4), kase(), kupa(), tencere(), tava(), tost(), caydanlik(), priz(), avize()]
for ob in items:
    export(ob)
    print("EXPORT", ob.name, len(ob.data.polygons), "poly")
print("BITTI", len(items))
