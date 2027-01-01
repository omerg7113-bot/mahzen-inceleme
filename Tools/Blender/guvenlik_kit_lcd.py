"""Guvenlik odasi kiti (referans: Left Alone guvenlik odasi, Unreal guvenlik odasi, CRT duvar).
Metre. Orijin: arka-orta-alt; on yuz -Y (UE'de yaw 0 -> +Y'ye bakar).
Calistir: blender --background --python guvenlik_kit.py
"""
import bpy, bmesh, math, os
from mathutils import Matrix, Vector

OUT = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/guvenlik_kit"
os.makedirs(OUT, exist_ok=True)
MATS = ["Ahsap", "Metal", "Koyu", "Ekran", "Kagit", "Karton", "Kirmizi", "Sari", "Mavi"]


class B:
    def __init__(self, name):
        self.name = name
        self.bm = bmesh.new()
        self.mi = {m: i for i, m in enumerate(MATS)}

    def _tag(self, n0, mat):
        self.bm.faces.ensure_lookup_table()
        for f in self.bm.faces[n0:]:
            f.material_index = self.mi[mat]

    def box(self, cx, cy, cz, sx, sy, sz, mat, rx=0.0, rz=0.0):
        n0 = len(self.bm.faces)
        m = Matrix.Translation((cx, cy, cz)) @ Matrix.Rotation(rz, 4, 'Z') @ Matrix.Rotation(rx, 4, 'X') @ Matrix.Diagonal((sx, sy, sz, 1.0))
        bmesh.ops.create_cube(self.bm, size=1.0, matrix=m)
        self._tag(n0, mat)

    def cyl(self, cx, cy, cz, r, h, mat, axis='z', seg=18):
        n0 = len(self.bm.faces)
        rot = {'z': Matrix.Identity(4), 'y': Matrix.Rotation(math.pi / 2, 4, 'X'), 'x': Matrix.Rotation(math.pi / 2, 4, 'Y')}[axis]
        bmesh.ops.create_cone(self.bm, cap_ends=True, cap_tris=False, segments=seg, radius1=r, radius2=r, depth=h,
                              matrix=Matrix.Translation((cx, cy, cz)) @ rot)
        self._tag(n0, mat)

    def finish(self):
        bm = self.bm
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        uv = bm.loops.layers.uv.new("UVMap")
        for f in bm.faces:
            n = f.normal
            ax = max(range(3), key=lambda i: abs(n[i]))
            for l in f.loops:
                c = l.vert.co
                l[uv].uv = ((c.y, c.z) if ax == 0 else (c.x, c.z) if ax == 1 else (c.x, c.y))
        me = bpy.data.meshes.new(self.name)
        bm.to_mesh(me)
        bm.free()
        for m in MATS:
            me.materials.append(bpy.data.materials.get(m) or bpy.data.materials.new(m))
        ob = bpy.data.objects.new(self.name, me)
        bpy.context.scene.collection.objects.link(ob)
        bpy.context.view_layer.objects.active = ob
        for o in bpy.context.scene.objects:
            o.select_set(False)
        ob.select_set(True)
        try:
            mod = ob.modifiers.new("Bv", 'BEVEL')
            mod.width = 0.0035
            mod.segments = 2
            mod.limit_method = 'ANGLE'
            mod.angle_limit = math.radians(40)
            mod.harden_normals = False
            bpy.ops.object.modifier_apply(modifier="Bv")
        except Exception as e:
            print("BEVEL HATA", e)
        try:
            bpy.ops.object.shade_auto_smooth(angle=math.radians(35))
        except Exception as e:
            try:
                bpy.ops.object.shade_smooth()
            except Exception:
                pass
        return ob


def export(ob):
    for o in bpy.context.scene.objects:
        o.select_set(False)
    ob.select_set(True)
    bpy.context.view_layer.objects.active = ob
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, ob.name + ".fbx"), use_selection=True, object_types={'MESH'},
                             use_mesh_modifiers=False, mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False)
    ob.select_set(False)


def konsol(w=2.0):
    """Egimli panelli kontrol masasi: ustte 3 ekran, dugme siralari (referans 1)."""
    b = B("G_Konsol%d" % int(w * 100))
    D, H = 0.78, 0.76
    b.box(0, -D / 2, H - 0.02, w, D, 0.04, 'Ahsap')                                  # tabla
    b.box(0, -D / 2 + 0.04, 0.34, w - 0.06, D - 0.16, 0.68, 'Koyu')                  # govde (alt)
    b.box(-w / 2 + 0.03, -D / 2, 0.34, 0.04, D - 0.04, 0.68, 'Koyu')
    b.box(w / 2 - 0.03, -D / 2, 0.34, 0.04, D - 0.04, 0.68, 'Koyu')
    # yukselen egimli panel (arka kisim)
    b.box(0, -0.16, H + 0.18, w - 0.10, 0.26, 0.36, 'Koyu', rx=math.radians(-18))
    n = 3 if w > 1.6 else 2
    sw = (w - 0.30) / n
    for i in range(n):
        x = -w / 2 + 0.15 + sw * (i + 0.5)
        b.box(x, -0.285, H + 0.20, sw - 0.06, 0.03, 0.26, 'Metal', rx=math.radians(-18))     # ekran cercevesi
        b.box(x, -0.300, H + 0.20, sw - 0.12, 0.012, 0.20, 'Ekran', rx=math.radians(-18))    # ekran
        b.box(x - sw / 2 + 0.07, -0.30, H + 0.06, 0.07, 0.025, 0.018, 'Kagit')              # CAM etiketi
        for k in range(6):
            b.box(x - sw / 2 + 0.11 + k * 0.035, -0.28, H + 0.045, 0.02, 0.018, 0.02, 'Metal')  # dugmeler
    b.box(0, -D + 0.12, H + 0.012, 0.42, 0.14, 0.022, 'Koyu')                        # klavye
    b.box(0.55 if w > 1.5 else 0.3, -D + 0.10, H + 0.02, 0.10, 0.08, 0.04, 'Kirmizi')  # kirmizi buton
    return b.finish()


def ekran_duvar(cols=5, rows=2):
    """Duvara monte CRT/LCD izleme izgarasi (referans 1+3)."""
    b = B("G_EkranDuvar")
    cw, ch, gap = 0.44, 0.34, 0.06
    W = cols * (cw + gap) + gap
    H = rows * (ch + gap + 0.05) + gap
    b.box(0, -0.03, H / 2, W, 0.06, H, 'Koyu')
    b.box(0, -0.05, H + 0.02, W + 0.06, 0.10, 0.04, 'Metal')
    for r in range(rows):
        for c in range(cols):
            x = -W / 2 + gap + cw / 2 + c * (cw + gap)
            z = gap + ch / 2 + 0.05 + r * (ch + gap + 0.05)
            b.box(x, -0.075, z, cw + 0.02, 0.05, ch + 0.02, 'Metal')
            b.box(x, -0.103, z, cw - 0.05, 0.012, ch - 0.06, 'Ekran')
            b.box(x - cw / 2 + 0.07, -0.085, z - ch / 2 - 0.03, 0.10, 0.012, 0.03, 'Kagit')
    return b.finish()


def dolap():
    b = B("G_Dolap")
    w, d, h = 0.52, 0.52, 1.85
    b.box(0, -d / 2, h / 2, w, d, h, 'Metal')
    b.box(-w / 4 + 0.005, -d - 0.006, h / 2, w / 2 - 0.016, 0.014, h - 0.06, 'Koyu')
    b.box(w / 4 - 0.005, -d - 0.006, h / 2, w / 2 - 0.016, 0.014, h - 0.06, 'Koyu')
    for k in range(5):
        for s in (-1, 1):
            b.box(s * w / 4, -d - 0.016, 1.55 + k * 0.03, 0.18, 0.006, 0.012, 'Metal')
    for s in (-1, 1):
        b.box(s * 0.04, -d - 0.025, 0.95, 0.016, 0.02, 0.12, 'Metal')
    b.box(0, -d / 2, h + 0.01, w + 0.02, d + 0.02, 0.02, 'Koyu')
    return b.finish()


def flor():
    b = B("G_FlorLamba")
    b.box(0, 0, 0, 1.22, 0.10, 0.05, 'Metal')
    b.cyl(0, 0, -0.035, 0.018, 1.14, 'Ekran', axis='x', seg=10)
    b.box(-0.55, 0, 0.045, 0.02, 0.02, 0.05, 'Koyu')
    b.box(0.55, 0, 0.045, 0.02, 0.02, 0.05, 'Koyu')
    return b.finish()


def tabure():
    b = B("G_Tabure")
    b.cyl(0, -0.16, 0.66, 0.16, 0.04, 'Ahsap', seg=20)
    for sx in (-1, 1):
        for sy in (-1, 1):
            b.cyl(sx * 0.11, -0.16 + sy * 0.11, 0.33, 0.012, 0.66, 'Koyu', seg=8)
    b.cyl(0, -0.16, 0.22, 0.12, 0.012, 'Koyu', seg=16)
    return b.finish()


def poster(w=0.42, h=0.60, nm="G_Poster"):
    b = B(nm)
    b.box(0, -0.004, h / 2, w, 0.008, h, 'Kagit')
    for i in range(6):
        b.box(0, -0.0095, h - 0.07 - i * (h - 0.14) / 6, w - 0.08, 0.003, 0.012, 'Koyu')
    b.box(-w / 2 + 0.02, -0.01, h - 0.02, 0.014, 0.012, 0.014, 'Kirmizi')
    b.box(w / 2 - 0.02, -0.01, h - 0.02, 0.014, 0.012, 0.014, 'Kirmizi')
    return b.finish()


def klasorler():
    b = B("G_Klasorler")
    for i in range(5):
        b.box(-0.10 + i * 0.045, -0.15, 0.16, 0.036, 0.22, 0.32, 'Kagit' if i % 2 == 0 else 'Koyu')
        b.box(-0.10 + i * 0.045, -0.04, 0.16, 0.036, 0.01, 0.16, 'Kirmizi' if i == 2 else 'Metal')
    return b.finish()


def kutu(w=0.42, d=0.32, h=0.30, nm="G_Kutu"):
    b = B(nm)
    b.box(0, -d / 2, h / 2, w, d, h, 'Karton')
    b.box(0, -d / 2, h + 0.004, w + 0.01, 0.06, 0.012, 'Kagit')
    return b.finish()


def crt():
    b = B("G_CRT")
    b.box(0, -0.20, 0.14, 0.34, 0.36, 0.28, 'Koyu')
    b.box(0, -0.40, 0.14, 0.30, 0.04, 0.24, 'Metal')
    b.box(0, -0.425, 0.14, 0.26, 0.012, 0.20, 'Ekran')
    b.box(0, -0.18, 0.015, 0.12, 0.14, 0.03, 'Koyu')
    return b.finish()


def alarm():
    b = B("G_Alarm")
    b.box(0, -0.03, 0, 0.12, 0.06, 0.08, 'Koyu')
    b.cyl(0, -0.075, 0, 0.028, 0.03, 'Kirmizi', axis='y', seg=14)
    return b.finish()


def kamera():
    b = B("G_Kamera")
    b.box(0, -0.02, 0.0, 0.07, 0.04, 0.07, 'Koyu')
    b.box(0, -0.15, -0.03, 0.08, 0.26, 0.08, 'Metal')
    b.cyl(0, -0.29, -0.03, 0.035, 0.04, 'Koyu', axis='y', seg=14)
    b.cyl(0, -0.312, -0.03, 0.022, 0.012, 'Kirmizi', axis='y', seg=10)
    return b.finish()




def izleme_kirisi(n=9):
    """Agir koyu kiris uzerinde n adet CRT penceresi + CAM etiketleri (Left Alone, ust sira)."""
    b = B("G_IzlemeKirisi")
    cw, ch, g = 0.40, 0.31, 0.10
    W = n * (cw + g) + g
    H = ch + 0.30
    b.box(0, -0.06, H / 2, W, 0.12, H, 'Koyu')                                   # ana kiris
    b.box(0, -0.125, H + 0.01, W + 0.06, 0.05, 0.03, 'Metal')                     # ust gerdirme
    for i in range(n):
        x = -W / 2 + g + cw / 2 + i * (cw + g)
        b.box(x, -0.13, 0.17 + ch / 2, cw + 0.05, 0.04, ch + 0.05, 'Metal')      # cerceve
        b.box(x, -0.152, 0.17 + ch / 2, cw - 0.04, 0.012, ch - 0.05, 'Ekran')     # ekran
        b.box(x, -0.135, 0.12, 0.22, 0.012, 0.045, 'Kagit')                       # CAM-C0x etiketi
        b.box(x, -0.141, 0.12, 0.17, 0.004, 0.012, 'Koyu')
    for sx in (-W / 2 + 0.05, 0, W / 2 - 0.05):
        b.box(sx, -0.03, 0.02, 0.06, 0.06, 0.20, 'Metal', rx=0.0)                 # destek ayaklari
    return b.finish()


def konsol_crt(w=3.0):
    """Gomulu CRT'li kontrol masasi (Left Alone alt sira): masa + egimli panel + 5 gomulu ekran."""
    b = B("G_KonsolCRT")
    D, H = 0.82, 0.74
    b.box(0, -D / 2, H - 0.02, w, D, 0.045, 'Ahsap')
    b.box(0, -D / 2 + 0.05, 0.36, w - 0.08, D - 0.18, 0.70, 'Koyu')
    for sx in (-w / 2 + 0.04, w / 2 - 0.04, 0):
        b.box(sx, -D / 2 + 0.02, 0.36, 0.05, D - 0.06, 0.70, 'Koyu')
    b.box(0, -0.20, H + 0.25, w - 0.10, 0.34, 0.50, 'Koyu', rx=math.radians(-14))
    n = 5
    sw = (w - 0.20) / n
    for i in range(n):
        x = -w / 2 + 0.10 + sw * (i + 0.5)
        b.box(x, -0.345, H + 0.30, sw - 0.05, 0.03, 0.30, 'Metal', rx=math.radians(-14))
        b.box(x, -0.362, H + 0.305, sw - 0.12, 0.012, 0.23, 'Ekran', rx=math.radians(-14))
        b.box(x, -0.345, H + 0.08, sw - 0.14, 0.018, 0.05, 'Kagit', rx=math.radians(-14))     # CAM-C1x
        for k in range(8):
            b.box(x - sw / 2 + 0.07 + k * (sw - 0.12) / 8, -0.31, H + 0.035, 0.018, 0.02, 0.02, 'Metal' if k % 3 else 'Kirmizi')
    for i in range(3):
        b.box(-w / 2 + 0.6 + i * 1.0, -D + 0.14, H + 0.01, 0.40, 0.14, 0.02, 'Koyu')       # klavyeler
    return b.finish()


def pc_kule():
    b = B("G_PCKule")
    b.box(0, -0.22, 0.21, 0.19, 0.42, 0.42, 'Koyu')
    b.box(0, -0.435, 0.33, 0.15, 0.02, 0.05, 'Metal')
    b.box(0, -0.435, 0.27, 0.15, 0.02, 0.05, 'Metal')
    b.cyl(0.0, -0.438, 0.09, 0.012, 0.012, 'Mavi', axis='y', seg=10)
    b.box(0, -0.435, 0.13, 0.04, 0.012, 0.012, 'Koyu')
    return b.finish()


def lcd():
    b = B("G_LCD")
    b.box(0, -0.12, 0.012, 0.26, 0.18, 0.024, 'Koyu')
    b.box(0, -0.10, 0.12, 0.05, 0.04, 0.21, 'Koyu')
    b.box(0, -0.115, 0.34, 0.58, 0.035, 0.34, 'Koyu')
    b.box(0, -0.134, 0.34, 0.54, 0.008, 0.30, 'Ekran')
    b.box(0, -0.30, 0.012, 0.42, 0.14, 0.022, 'Koyu')
    b.box(0.30, -0.28, 0.012, 0.06, 0.10, 0.022, 'Koyu')
    return b.finish()


def uyari_tabelasi():
    b = B("G_UyariTabela")
    for s in (-1, 1):
        b.box(0, s * 0.10, 0.30, 0.30, 0.012, 0.60, 'Sari', rx=math.radians(-s * 9))
        b.box(0, s * 0.108, 0.30, 0.20, 0.006, 0.30, 'Koyu', rx=math.radians(-s * 9))
    b.box(0, 0, 0.60, 0.30, 0.04, 0.02, 'Sari')
    return b.finish()


def kafes_dolap():
    b = B("G_KafesDolap")
    w, d, h = 0.9, 0.5, 2.0
    for x in (-w / 2, w / 2):
        for y in (-0.02, -d):
            b.box(x, y, h / 2, 0.035, 0.035, h, 'Metal')
    for z in (0.02, h / 2, h - 0.02):
        b.box(0, -0.02, z, w, 0.03, 0.03, 'Metal'); b.box(0, -d, z, w, 0.03, 0.03, 'Metal')
        b.box(-w / 2, -d / 2, z, 0.03, d, 0.03, 'Metal'); b.box(w / 2, -d / 2, z, 0.03, d, 0.03, 'Metal')
    for i in range(18):
        b.box(-w / 2 + 0.05 + i * (w - 0.1) / 17, -d, h / 2, 0.008, 0.008, h - 0.1, 'Koyu')
    for j in range(24):
        b.box(0, -d, 0.08 + j * (h - 0.16) / 23, w - 0.1, 0.008, 0.008, 'Koyu')
    b.box(0, -d / 2, 0.09, w - 0.1, d - 0.1, 0.02, 'Koyu')
    b.box(0, -d / 2, 1.0, w - 0.1, d - 0.1, 0.02, 'Koyu')
    return b.finish()


def vantilator():
    b = B("G_Vantilator")
    b.cyl(0, -0.12, 0.015, 0.13, 0.03, 'Mavi' if False else 'Koyu', seg=20)
    b.cyl(0, -0.12, 0.17, 0.018, 0.30, 'Metal', seg=8)
    b.cyl(0, -0.20, 0.34, 0.15, 0.012, 'Metal', axis='y', seg=22)
    for k in range(4):
        b.box(0, -0.205, 0.34, 0.06, 0.006, 0.24, 'Koyu', rx=0.0, rz=0.0)
    b.box(0, -0.205, 0.34, 0.24, 0.006, 0.06, 'Koyu')
    b.cyl(0, -0.13, 0.34, 0.035, 0.07, 'Koyu', axis='y', seg=12)
    return b.finish()


def telefon():
    b = B("G_Telefon")
    b.box(0, -0.12, 0.03, 0.22, 0.22, 0.06, 'Koyu')
    b.box(0, -0.06, 0.07, 0.20, 0.06, 0.03, 'Koyu')
    for r in range(4):
        for c in range(3):
            b.box(-0.04 + c * 0.04, -0.17 + r * 0.032, 0.063, 0.028, 0.022, 0.008, 'Metal')
    b.box(0, -0.12, 0.08, 0.06, 0.012, 0.02, 'Ekran')
    return b.finish()


def teneke():
    b = B("G_Teneke")
    b.cyl(0, -0.03, 0.06, 0.033, 0.12, 'Metal', seg=14)
    b.cyl(0, -0.03, 0.121, 0.03, 0.006, 'Kirmizi', seg=14)
    return b.finish()


def yasak_levha():
    b = B("G_YasakLevha")
    b.cyl(0, -0.004, 0.0, 0.14, 0.008, 'Kagit', axis='y', seg=24)
    b.cyl(0, -0.009, 0.0, 0.14, 0.004, 'Kirmizi', axis='y', seg=24)
    b.cyl(0, -0.013, 0.0, 0.11, 0.004, 'Kagit', axis='y', seg=24)
    b.box(0, -0.018, 0.0, 0.20, 0.004, 0.022, 'Kirmizi', rx=0.0, rz=0.0)
    return b.finish()


def kaset():
    b = B("G_Kaset")
    for i in range(3):
        b.box(0.0, -0.06 - i * 0.02, 0.012 + i * 0.026, 0.11, 0.07, 0.022, 'Koyu')
        b.box(0.0, -0.06 - i * 0.02, 0.025 + i * 0.026, 0.08, 0.04, 0.003, 'Kagit')
    return b.finish()


def masa_demir():
    b = B("G_MasaDemir")
    w, d, h = 1.1, 0.58, 0.78
    b.box(0, -d / 2, h - 0.02, w, d, 0.04, 'Ahsap')
    for sx in (-1, 1):
        for sy in (-1, 1):
            b.box(sx * (w / 2 - 0.04), -d / 2 + sy * (d / 2 - 0.04), (h - 0.04) / 2, 0.035, 0.035, h - 0.04, 'Koyu')
    b.box(0, -0.04, 0.45, w - 0.1, 0.02, 0.04, 'Koyu')
    b.box(0, -d + 0.04, 0.45, w - 0.1, 0.02, 0.04, 'Koyu')
    return b.finish()


def raf():
    b = B("G_Raf")
    w, d, h = 1.0, 0.36, 1.9
    for sx in (-1, 1):
        for sy in (-0.02, -d + 0.02):
            b.box(sx * (w / 2 - 0.02), sy, h / 2, 0.035, 0.035, h, 'Metal')
    for k in range(5):
        z = 0.12 + k * 0.42
        b.box(0, -d / 2, z, w, d, 0.02, 'Metal')
        if k < 4:
            for i in range(8):
                b.box(-0.40 + i * 0.105, -d / 2, z + 0.16, 0.055, 0.26, 0.30, ['Kagit', 'Koyu', 'Kirmizi', 'Metal'][(i + k) % 4])
    return b.finish()


def pano():
    b = B("G_Pano")
    w, h = 1.3, 0.85
    b.box(0, -0.012, h / 2, w, 0.024, h, 'Koyu')
    b.box(0, -0.03, h / 2, w - 0.06, 0.012, h - 0.06, 'Karton')
    import random
    rnd = random.Random(7)
    for i in range(9):
        pw, ph = rnd.uniform(0.18, 0.30), rnd.uniform(0.22, 0.36)
        px, pz = -w / 2 + 0.2 + (i % 5) * 0.23 + rnd.uniform(-0.03, 0.03), 0.28 + (i // 5) * 0.34 + rnd.uniform(-0.03, 0.03)
        b.box(px, -0.045 - 0.002 * i, pz, pw, 0.004, ph, 'Kagit', rz=0.0)
        b.box(px, -0.05 - 0.002 * i, pz + ph / 2 - 0.02, 0.012, 0.01, 0.012, 'Kirmizi')
        for k in range(4):
            b.box(px, -0.0515 - 0.002 * i, pz + ph / 2 - 0.06 - k * 0.05, pw - 0.06, 0.002, 0.012, 'Koyu')
    return b.finish()


def lcdtv():
    """Tavan-duvar birlesimine asilan LCD TV. Orijin: duvara degen arka plakanin merkezi; on yuz -Y (UE +Y)."""
    b = B("G_LCDTV")
    W, H, D = 0.80, 0.46, 0.035
    b.box(0, -0.006, 0, 0.22, 0.012, 0.14, 'Metal')                                   # duvar plakasi
    b.box(0, -0.028, 0, 0.12, 0.030, 0.07, 'Koyu')                                    # mafsal
    b.box(0, -0.052, 0, W, D, H, 'Koyu')                                              # govde
    b.box(0, -0.060, -0.012, W - 0.10, 0.030, H - 0.14, 'Koyu')                       # arka kabarti
    fr = 0.011
    for sx in (-1, 1):
        b.box(sx * (W / 2 - fr / 2), -0.0715, 0, fr, 0.004, H, 'Metal')              # yan cerceve seridi
    b.box(0, -0.0715, H / 2 - fr / 2, W, 0.004, fr, 'Metal')
    b.box(0, -0.0715, -H / 2 + fr / 2, W, 0.004, fr, 'Metal')
    b.box(W / 2 - 0.06, -0.0725, -H / 2 + 0.012, 0.012, 0.003, 0.006, 'Mavi')        # durum ledi
    b.box(0, -0.0725, -H / 2 + 0.010, 0.05, 0.003, 0.008, 'Kagit')                    # logo seridi
    for sx in (-1, 1):
        b.box(sx * (W / 2 - 0.05), -0.020, H / 2 - 0.05, 0.016, 0.030, 0.016, 'Metal')  # vida/askı
        b.box(sx * (W / 2 - 0.05), -0.020, -H / 2 + 0.05, 0.016, 0.030, 0.016, 'Metal')
    return b.finish()


items = [lcdtv()]
for ob in items:
    export(ob)
    print("EXPORT", ob.name, len(ob.data.polygons), "poly")
print("BITTI", len(items))
