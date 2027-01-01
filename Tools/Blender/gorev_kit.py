"""Oda gorevleri mekanizma kiti (kadran, kol, dugme, sigorta yuvasi, vana, ip, basinc plakasi).
Metre. Orijin: ARKA yuz merkezi (duvar yuzeyi); on yuz -Y (UE'de +Y'ye bakar). Hareketli parcalar (topuz, kol, dugme, vana) AYRI mesh ve
orijinleri donus eksenindedir (Y ekseni = duvara dik).
Calistir: blender --background --python gorev_kit.py
"""
import bpy, bmesh, math, os
from mathutils import Matrix

OUT = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/gorev_kit"
os.makedirs(OUT, exist_ok=True)
MATS = ["Koyu", "Metal", "Pirinc", "Kirmizi", "Mavi", "Sari", "Seramik", "Ahsap"]


class B:
    def __init__(self, name):
        self.name = name
        self.bm = bmesh.new()
        self.mi = {m: i for i, m in enumerate(MATS)}

    def _tag(self, n0, mat):
        self.bm.faces.ensure_lookup_table()
        for f in self.bm.faces[n0:]:
            f.material_index = self.mi[mat]

    def box(self, cx, cy, cz, sx, sy, sz, mat, rx=0.0, ry=0.0, rz=0.0):
        n0 = len(self.bm.faces)
        m = (Matrix.Translation((cx, cy, cz)) @ Matrix.Rotation(rz, 4, 'Z') @ Matrix.Rotation(ry, 4, 'Y') @ Matrix.Rotation(rx, 4, 'X')
             @ Matrix.Diagonal((sx, sy, sz, 1.0)))
        bmesh.ops.create_cube(self.bm, size=1.0, matrix=m)
        self._tag(n0, mat)

    def cyl(self, cx, cy, cz, r, h, mat, axis='y', seg=28, r2=None):
        n0 = len(self.bm.faces)
        rot = {'z': Matrix.Identity(4), 'y': Matrix.Rotation(math.pi / 2, 4, 'X'), 'x': Matrix.Rotation(math.pi / 2, 4, 'Y')}[axis]
        bmesh.ops.create_cone(self.bm, cap_ends=True, cap_tris=False, segments=seg, radius1=r, radius2=(r if r2 is None else r2), depth=h,
                              matrix=Matrix.Translation((cx, cy, cz)) @ rot)
        self._tag(n0, mat)

    def sphere(self, cx, cy, cz, r, mat):
        n0 = len(self.bm.faces)
        bmesh.ops.create_uvsphere(self.bm, u_segments=20, v_segments=12, radius=r, matrix=Matrix.Translation((cx, cy, cz)))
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
            mod.width = 0.0025
            mod.segments = 2
            mod.limit_method = 'ANGLE'
            mod.angle_limit = math.radians(40)
            bpy.ops.object.modifier_apply(modifier="Bv")
        except Exception as e:
            print("BEVEL HATA", e)
        try:
            bpy.ops.object.shade_auto_smooth(angle=math.radians(35))
        except Exception:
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


FR = -1.0   # on yuz yonu (Blender -Y)


def kadran_plaka():
    b = B("GK_KadranPlaka")
    b.cyl(0, 0.006 * FR * -1, 0, 0.095, 0.012, 'Koyu')                      # arka disk (duvara oturur: y 0..+0.012 ... on -Y)
    b.cyl(0, -0.004, 0, 0.088, 0.012, 'Metal')                              # on levha
    b.cyl(0, -0.011, 0, 0.060, 0.008, 'Koyu')                               # topuz yuvasi girintisi
    for i in range(10):                                                     # skala cizgileri
        a = math.radians(36 * i)
        x, z = math.sin(a) * 0.074, math.cos(a) * 0.074
        b.box(x, -0.011, z, 0.006, 0.004, 0.014, 'Pirinc', ry=-a)
    return b.finish()


def kadran_topuz():
    b = B("GK_KadranTopuz")
    b.cyl(0, -0.020, 0, 0.044, 0.026, 'Pirinc', r2=0.040)                   # govde
    b.cyl(0, -0.036, 0, 0.034, 0.008, 'Metal')                              # tepe
    for i in range(12):                                                     # tirtik
        a = math.radians(30 * i)
        b.box(math.sin(a) * 0.044, -0.020, math.cos(a) * 0.044, 0.006, 0.026, 0.006, 'Pirinc', ry=-a)
    b.box(0, -0.0405, 0.028, 0.008, 0.006, 0.034, 'Kirmizi')                # isaretci
    return b.finish()


def kol_plaka():
    b = B("GK_KolPlaka")
    b.box(0, -0.006, 0, 0.10, 0.012, 0.24, 'Koyu')
    b.box(0, -0.014, 0, 0.086, 0.006, 0.226, 'Metal')
    b.box(0, -0.020, 0.055, 0.016, 0.006, 0.150, 'Koyu')                    # kol yuvasi (yarik)
    b.cyl(0, -0.020, 0, 0.026, 0.012, 'Pirinc')                             # eksen yuvasi
    b.box(0.030, -0.018, 0.100, 0.014, 0.004, 0.010, 'Sari')                # isaret
    b.box(0.030, -0.018, -0.100, 0.014, 0.004, 0.010, 'Kirmizi')
    return b.finish()


def kol_tutacak():
    b = B("GK_KolTutacak")                                                  # eksen merkezde, kol +Z yukari
    b.cyl(0, -0.028, 0, 0.020, 0.020, 'Pirinc')
    b.box(0, -0.030, 0.095, 0.014, 0.012, 0.190, 'Metal')
    b.sphere(0, -0.030, 0.205, 0.026, 'Kirmizi')
    return b.finish()


def dugme_plaka():
    b = B("GK_DugmePlaka")
    b.box(0, -0.006, 0, 0.10, 0.012, 0.10, 'Koyu')
    b.box(0, -0.014, 0, 0.084, 0.006, 0.084, 'Metal')
    b.cyl(0, -0.018, 0, 0.034, 0.008, 'Koyu')
    return b.finish()


def dugme():
    b = B("GK_Dugme")
    b.cyl(0, -0.026, 0, 0.026, 0.018, 'Kirmizi', r2=0.024)
    b.cyl(0, -0.036, 0, 0.020, 0.004, 'Kirmizi')
    return b.finish()


def yuva_plaka():
    b = B("GK_YuvaPlaka")
    b.box(0, -0.006, 0, 0.08, 0.012, 0.19, 'Koyu')
    b.box(0, -0.014, 0, 0.066, 0.006, 0.176, 'Metal')
    b.cyl(0, -0.024, 0.045, 0.016, 0.014, 'Koyu', axis='y')                 # yuva girintileri (sigorta ayaklari)
    b.cyl(0, -0.024, -0.045, 0.016, 0.014, 'Koyu', axis='y')
    b.box(0.026, -0.022, 0, 0.010, 0.014, 0.16, 'Pirinc')                   # kelepceler
    b.box(-0.026, -0.022, 0, 0.010, 0.014, 0.16, 'Pirinc')
    return b.finish()


def sigorta(ad, bant):
    b = B("GK_Sigorta" + ad)                                                # dikey (Z), orijin alt uc, on -Y ters yok
    b.cyl(0, 0, 0.030, 0.011, 0.060, 'Seramik', axis='z')
    b.cyl(0, 0, 0.003, 0.0125, 0.012, 'Pirinc', axis='z')
    b.cyl(0, 0, 0.057, 0.0125, 0.012, 'Pirinc', axis='z')
    b.cyl(0, 0, 0.030, 0.0118, 0.012, bant, axis='z')
    return b.finish()


def vana():
    b = B("GK_Vana")                                                        # eksen Y, merkez orijin
    b.cyl(0, -0.012, 0, 0.012, 0.030, 'Pirinc')
    for i in range(3):
        a = math.radians(60 * i)
        b.box(0, -0.020, 0, 0.012, 0.012, 0.118, 'Metal', ry=a)
    b.cyl(0, -0.020, 0, 0.064, 0.012, 'Metal', r2=0.064)                    # halka (dolu disk degil: ince)
    b.cyl(0, -0.020, 0, 0.052, 0.014, 'Koyu')                               # ic bosluk gorunumu
    for i in range(3):
        a = math.radians(60 * i)
        b.box(0, -0.020, 0, 0.012, 0.014, 0.100, 'Pirinc', ry=a)
    b.cyl(0, -0.030, 0, 0.018, 0.020, 'Pirinc')
    return b.finish()


def vana_govde():
    b = B("GK_VanaGovde")                                                   # boru + flans, orijin duvarda
    b.cyl(0, -0.04, 0, 0.030, 0.08, 'Koyu')
    b.cyl(0, -0.010, 0, 0.055, 0.020, 'Metal')
    b.cyl(0, 0, -0.12, 0.030, 0.24, 'Koyu', axis='z')
    return b.finish()


def ip():
    b = B("GK_Ip")                                                          # orijin ust (kanca), asagi sarkar
    b.cyl(0, -0.01, -0.12, 0.004, 0.24, 'Ahsap', axis='z', seg=10)
    b.box(0, -0.01, -0.255, 0.050, 0.014, 0.030, 'Ahsap')                   # tutamak
    b.sphere(0, -0.01, 0.0, 0.010, 'Pirinc')
    return b.finish()


def basinc_plakasi():
    b = B("GK_BasincPlakasi")                                               # zemin plakasi 60x60
    b.box(0, 0, 0.012, 0.60, 0.60, 0.024, 'Metal')
    b.box(0, 0, 0.026, 0.54, 0.54, 0.008, 'Koyu')
    for sx in (-1, 1):
        for sy in (-1, 1):
            b.cyl(sx * 0.26, sy * 0.26, 0.032, 0.020, 0.012, 'Pirinc', axis='z')
    return b.finish()


def tuslu():
    b = B("GK_Tuslu")                                                       # duvar tuslu sifre paneli 18x28 cm, on -Y
    b.box(0, -0.007, 0, 0.18, 0.014, 0.28, 'Koyu')
    b.box(0, -0.016, 0, 0.165, 0.006, 0.265, 'Metal')
    b.box(0, -0.021, 0.095, 0.130, 0.006, 0.050, 'Koyu')                    # ekran girintisi
    b.box(0, -0.025, 0.095, 0.112, 0.003, 0.034, 'Kirmizi')                 # LED ekran
    for r in range(4):
        for c in range(3):
            x, z = (c - 1) * 0.044, 0.030 - r * 0.044
            b.box(x, -0.022, z, 0.034, 0.010, 0.034, 'Pirinc')              # tus
            b.box(x, -0.0285, z, 0.022, 0.003, 0.022, 'Seramik')            # tus ustu
    b.cyl(0.074, -0.018, 0.122, 0.006, 0.006, 'Kirmizi')                    # LED
    return b.finish()


def main():
    for f in (kadran_plaka, kadran_topuz, kol_plaka, kol_tutacak, dugme_plaka, dugme, yuva_plaka, vana, vana_govde, ip, basinc_plakasi):
        export(f())
    export(sigorta("K", 'Kirmizi'))
    export(sigorta("M", 'Mavi'))
    export(sigorta("S", 'Sari'))
    export(tuslu())
    print("GOREV_KIT: tamam")


main()
