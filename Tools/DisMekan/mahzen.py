"""Evin altindaki mahzen kati: disaridan inen merdiven + kapak, 8 bolum (ana oda, atolye, kazan dairesi, kiler,
koridor, Elif'in odasi, ayin odasi, depo) ve hole cikan acik merdiven.
Editor icinde calisir; tekrar calistirilabilir (MZ_ aktorlerini silip yeniden kurar). yerlestir.py yeniden calisirsa bunu da tekrar calistir.
IZLE=True: ust katlar gecici gizlenir, kamera yukaridan bakar ve parcalar tek tek kurulur."""
import builtins
import json
import math
import re
import time
import traceback
import unreal as u

IZLE = globals().get("IZLE", True)
ARALIK = 0.16          # iki parca arasi (sn)
BASLAMA = 10.0         # izleyici editore gecsin diye bekleme (sn)

sub = u.get_editor_subsystem(u.EditorActorSubsystem)
ues = u.get_editor_subsystem(u.UnrealEditorSubsystem)
H = "/Game/Mahzen/DisMekan"
TAS = "/Game/Mahzen/Materyal/MI_Mahzen_Duvar_Tas_A"
TUGLA = "/Game/Mahzen/Materyal/MI_Mahzen_Duvar_Tugla_B"
PLAKA = "/Game/Mahzen/Materyal/MI_Mahzen_Zemin_TasPlaka_A"
AHSAP = H + "/Materyal/MI_Planks"
PAS = H + "/Materyal/MI_Rust"
KIRMIZI = H + "/Materyal/MI_Red"
R = {"yok": []}
KUYRUK = []
INDEKS = {}


def V(x, y, z):
    return u.Vector(x, y, z)


def Rt(yaw=0.0, pitch=0.0, roll=0.0):
    r = u.Rotator()
    r.yaw, r.pitch, r.roll = yaw, pitch, roll
    return r


def ortak(a, ad):
    a.modify()
    a.set_actor_label(ad)
    a.set_folder_path("Mahzen_Alt")
    try:
        a.set_editor_property("is_spatially_loaded", False)
    except Exception:
        pass


def _mes(yol, ad, yer, rot=None, olcek=(1, 1, 1), mat=None, kanal=(True, False, True), carp=True, golge=True, etiket=None, oynar=False, nav=True, gizle=False):
    sm = u.load_asset(yol)
    assert sm, yol
    a = sub.spawn_actor_from_class(u.StaticMeshActor, yer, rot or Rt())
    ortak(a, ad)
    c = a.static_mesh_component
    c.modify()
    if oynar:
        c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_static_mesh(sm)
    a.set_actor_scale3d(V(*olcek))
    if mat:
        m = u.load_asset(mat)
        for i in range(c.get_num_materials()):
            c.set_material(i, m)
    if not carp:
        c.set_collision_profile_name("NoCollision")
    c.set_editor_property("cast_shadow", golge)
    c.set_editor_property("can_ever_affect_navigation", nav and carp)
    c.set_lighting_channels(*kanal)
    if etiket:
        a.set_editor_property("tags", [u.Name(etiket)])
    if gizle and IZLE:
        a.set_is_temporarily_hidden_in_editor(True)
        builtins.mz_gizli.append(a)
    return a


def mes(*p, **k):
    KUYRUK.append(lambda: _mes(*p, **k))


def kutu(ad, x0, x1, y0, y1, z0, z1, mat, **kw):
    mes("/Engine/BasicShapes/Cube", ad, V((x0 + x1) / 2.0, (y0 + y1) / 2.0, (z0 + z1) / 2.0),
        olcek=((x1 - x0) / 100.0, (y1 - y0) / 100.0, (z1 - z0) / 100.0), mat=mat, **kw)


def silindir(ad, x, y, z0, z1, cap, mat, **kw):
    mes("/Engine/BasicShapes/Cylinder", ad, V(x, y, (z0 + z1) / 2.0), olcek=(cap / 100.0, cap / 100.0, (z1 - z0) / 100.0), mat=mat, **kw)


def koy(ad, isim, x, y, yaw=0.0, s=1.0, z=40.0, carp=True, golge=True, tavandan=False):
    """Mesh'i adindan bulur; x,y = sinir kutusu merkezi, z = alt yuzu (tavandan=True ise ust yuzu)."""
    def yap():
        yol = INDEKS.get(isim) or INDEKS.get("SM_" + isim)
        if not yol:
            R["yok"].append(isim)
            return
        sm = u.load_asset(yol)
        bb = sm.get_bounding_box()
        cx, cy = (bb.min.x + bb.max.x) * 0.5 * s, (bb.min.y + bb.max.y) * 0.5 * s
        c, sn = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        zz = z - (bb.max.z if tavandan else bb.min.z) * s
        _mes(yol, ad, V(x - (cx * c - cy * sn), y - (cx * sn + cy * c), zz), Rt(yaw), olcek=(s, s, s), carp=carp, golge=golge)
    KUYRUK.append(yap)


def _lamba(ad, yer, siddet, renk, yaricap, golge, etiket):
    a = sub.spawn_actor_from_class(u.PointLight, yer, Rt())
    ortak(a, ad)
    c = a.point_light_component
    c.modify()
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_editor_property("intensity_units", u.LightUnits.CANDELAS)
    c.set_intensity(siddet)
    c.set_light_color(u.LinearColor(renk[0], renk[1], renk[2], 1))
    c.set_attenuation_radius(yaricap)
    c.set_cast_shadows(golge)
    c.set_editor_property("volumetric_scattering_intensity", 0.15)
    c.set_lighting_channels(False, False, True)     # yalniz mahzen mesleri: tavandan hole sizmaz
    if etiket:
        a.set_editor_property("tags", [u.Name(etiket)])


def lamba(ad, yer, siddet, renk=(1.0, 0.55, 0.22), yaricap=520.0, golge=False, etiket=None):
    KUYRUK.append(lambda: _lamba(ad, yer, siddet, renk, yaricap, golge, etiket))


def fener(ad, x, y, siddet=5.0, renk=(1.0, 0.58, 0.26), yaricap=560.0, golge=False):
    mes(H + "/Mesh/DM_Lamba", ad + "_Govde", V(x, y, 300), carp=False, golge=False)
    lamba(ad, V(x, y, 255), siddet, renk, yaricap, golge)


def duvar(ad, eksen, sabit, a, b, acikliklar=(), mat=TUGLA):
    """eksen 'x': x boyunca uzanir, y=sabit..sabit+22. eksen 'y': tersi. Aciklik ustune ahsap lento."""
    uclar = [a]
    for p, q in acikliklar:
        uclar += [p, q]
    uclar.append(b)
    for i in range(0, len(uclar), 2):
        p, q = uclar[i], uclar[i + 1]
        if eksen == "x":
            kutu("%s_%d" % (ad, i // 2), p, q, sabit, sabit + 22, 18, 300, mat)
        else:
            kutu("%s_%d" % (ad, i // 2), sabit, sabit + 22, p, q, 18, 300, mat)
    for i, (p, q) in enumerate(acikliklar):
        if eksen == "x":
            kutu("%s_Lento%d" % (ad, i), p - 8, q + 8, sabit - 3, sabit + 25, 262, 300, AHSAP)
        else:
            kutu("%s_Lento%d" % (ad, i), sabit - 3, sabit + 25, p - 8, q + 8, 262, 300, AHSAP)


def korkuluk(ad, x0, x1, y0, y1):
    """zemin katta duvara yasli merdiven boslugu: guney yani + dogu ucu (bati ucu = merdivenin basi, acik)."""
    for i, (a, b, c, d) in enumerate(((x0, x1 + 8, y0 - 8, y0), (x1, x1 + 8, y0, y1))):
        kutu("%s_Ust%d" % (ad, i), a, b, c, d, 436, 446, AHSAP, kanal=(True, False, False))
        kutu("%s_Orta%d" % (ad, i), a, b, c + 2, d - 2, 394, 399, AHSAP, kanal=(True, False, False), carp=False)
    dikmeler = [(x, y0 - 4) for x in (x0 + 4, x0 + (x1 - x0) * 0.34, x0 + (x1 - x0) * 0.67, x1 + 4)] + [(x1 + 4, (y0 + y1) / 2.0), (x1 + 4, y1 - 4)]
    for i, (x, y) in enumerate(dikmeler):
        kutu("%s_Dikme%d" % (ad, i), x - 4, x + 4, y - 4, y + 4, 350, 446, AHSAP, kanal=(True, False, False))


# =================================================================================================== hazirlik (aninda)
def hazirlik():
    assert "FirstPersonMap" in ues.get_editor_world().get_path_name()
    n = 0
    for a in sub.get_all_level_actors():
        if a.get_actor_label().startswith("MZ_"):
            sub.destroy_actor(a)
            n += 1
    R["silinen"] = n
    hepsi = {a.get_actor_label(): a for a in sub.get_all_level_actors()}
    for eski in ("DM_DuvarDogu_0", "SM_Cube8"):
        if eski in hepsi:
            sub.destroy_actor(hepsi[eski])
    # evin altinda kalmis eski bos bloklar: oyunda gorunmez ve carpismaz yap (silinmiyor)
    eski_blok = []
    for a in sub.get_all_level_actors():
        if a.get_class().get_name() != "StaticMeshActor" or not a.get_actor_label().startswith("SM_"):
            continue
        o, e = a.get_actor_bounds(False)
        if o.z + e.z <= 215 and o.z - e.z >= -5 and e.x < 600 and 700 < o.x < 2570 and 560 < o.y < 3350:
            a.modify()
            a.set_actor_hidden_in_game(True)
            a.static_mesh_component.modify()
            a.static_mesh_component.set_collision_profile_name("NoCollision")
            a.static_mesh_component.set_editor_property("can_ever_affect_navigation", False)
            if IZLE:
                a.set_is_temporarily_hidden_in_editor(True)
            eski_blok.append(a.get_actor_label())
    R["eski_blok"] = eski_blok
    for a in u.AssetRegistryHelpers.get_asset_registry().get_assets_by_path("/Game", True):
        if str(a.asset_class_path.asset_name) == "StaticMesh":
            INDEKS.setdefault(str(a.asset_name), str(a.package_name))
            INDEKS.setdefault(re.sub(r"_\d+k", "", str(a.asset_name)), str(a.package_name))
    # duz kagit materyali (cizimlerin zemini)
    kagit = H + "/MZ_M_Kagit"
    if not u.EditorAssetLibrary.does_asset_exist(kagit):
        km = u.AssetToolsHelpers.get_asset_tools().create_asset("MZ_M_Kagit", H, u.Material, u.MaterialFactoryNew())
        MEL = u.MaterialEditingLibrary
        renk_n = MEL.create_material_expression(km, u.MaterialExpressionConstant3Vector, -400, 0)
        renk_n.set_editor_property("constant", u.LinearColor(0.10, 0.072, 0.038, 1))
        MEL.connect_material_property(renk_n, "", u.MaterialProperty.MP_BASE_COLOR)
        MEL.recompile_material(km)
        u.EditorAssetLibrary.save_asset(kagit)
    mesale = hepsi.get("Mesale_010")     # merdivenin ustunde kalan duvar mesalesi: kafaya carpmasin, yol bulmayi kesmesin
    if mesale:
        for c in mesale.get_components_by_class(u.PrimitiveComponent):
            c.modify()
            c.set_collision_profile_name("NoCollision")
            c.set_editor_property("can_ever_affect_navigation", False)
    y = hepsi.get("DM_Yonetici")
    if y:
        y.modify()
        y.set_editor_property("kiz_bekleme_sn", 75.0)
    return hepsi


# =================================================================================================== plan (kuyruga)
def plan(hepsi):
    # ---------------- taban
    for i, (x0, x1, y0, y1) in enumerate(((1250, 2570, 1180, 2280), (700, 1250, 1180, 2280), (700, 1611, 678, 1180), (1611, 2570, 678, 1180),
                                          (700, 2570, 2280, 2662), (700, 1311, 2662, 3352), (1311, 1961, 2662, 3352), (1961, 2570, 2662, 3352))):
        kutu("MZ_Taban_%d" % i, x0, x1, y0, y1, 18, 40, PLAKA)

    # ---------------- dis ve ic duvarlar
    duvar("MZ_Dis_B", "y", 700, 678, 3352, mat=TAS)
    duvar("MZ_Dis_G", "x", 678, 722, 2570, mat=TAS)
    duvar("MZ_Dis_K", "x", 3330, 722, 2570, mat=TAS)
    duvar("MZ_P1", "x", 1158, 722, 2570, ((960, 1140), (2110, 2290)))
    duvar("MZ_P2", "y", 1228, 1180, 2280, ((1670, 1850),))
    duvar("MZ_P3", "x", 2280, 722, 2570, ((880, 1060), (1275, 1465)))
    duvar("MZ_P4", "x", 2640, 722, 2570, ((880, 1060), (1750, 1930), (2200, 2380)))
    duvar("MZ_PKazan", "y", 1600, 700, 1158, ((840, 1020),))
    duvar("MZ_P5", "y", 1300, 2662, 3330, ((2900, 3080),))
    duvar("MZ_P6", "y", 1950, 2662, 3330, ((2900, 3080),))

    # ---------------- dogu duvari (disaridan giris agzi) ve bahce cukuru
    for i, (y0, y1, z0, z1) in enumerate(((379, 1360, 0, 950), (1540, 1970, 0, 950), (1360, 1540, 300, 950), (1360, 1540, 0, 40))):
        kutu("MZ_DuvarDogu_%d" % i, 2570, 2671, y0, y1, z0, z1, TAS, kanal=(True, False, True))
    if "DisZemin_4" in hepsi:
        a = hepsi["DisZemin_4"]
        a.modify()
        a.static_mesh_component.modify()
        a.set_actor_location(V((3190 + 9200) / 2.0, (379 + 3942) / 2.0, 350), False, False)
        a.set_actor_scale3d(V((9200 - 3190) / 100.0, (3942 - 379) / 100.0, 1))
    zm = hepsi["DisZemin_0"].static_mesh_component.get_material(0)
    for i, (x0, x1, y0, y1) in enumerate(((2671, 3190, 379, 1360), (2671, 3190, 1540, 3942), (2671, 2757, 1360, 1540))):
        def zemin(i=i, x0=x0, x1=x1, y0=y0, y1=y1):
            a = _mes("/Engine/BasicShapes/Plane", "MZ_Zemin_%d" % i, V((x0 + x1) / 2.0, (y0 + y1) / 2.0, 350),
                     olcek=((x1 - x0) / 100.0, (y1 - y0) / 100.0, 1), kanal=(True, True, False), golge=False)
            a.static_mesh_component.set_material(0, zm)
            a.static_mesh_component.set_editor_property("receives_decals", False)
        KUYRUK.append(zemin)
    for i in range(14):
        x1 = 3190 - i * 37.9
        kutu("MZ_DisBasamak_%d" % i, x1 - 38.5, x1, 1360, 1540, 18, 350 - (i + 1) * 22.1, TAS, kanal=(True, True, True))
    kutu("MZ_Gecit", 2540, 2662, 1360, 1540, 18, 40, PLAKA)
    kutu("MZ_KuyuDuvar_G", 2671, 3190, 1338, 1360, 18, 350, TAS, kanal=(True, True, True))
    kutu("MZ_KuyuDuvar_K", 2671, 3190, 1540, 1562, 18, 350, TAS, kanal=(True, True, True))
    kutu("MZ_KuyuDuvar_D", 3190, 3212, 1338, 1562, 18, 327, TAS, kanal=(True, True, True))
    kutu("MZ_Bordur_G", 2685, 3212, 1336, 1358, 350, 366, TAS, kanal=(True, True, False))
    kutu("MZ_Bordur_K", 2685, 3212, 1542, 1564, 350, 366, TAS, kanal=(True, True, False))
    for ad, y0, y1 in (("MZ_HatchSol", 1360, 1450), ("MZ_HatchSag", 1450, 1540)):
        kutu(ad, 2762, 3200, y0, y1, 362, 370, AHSAP, kanal=(True, True, False), etiket=ad, oynar=True, nav=False)
    for ad, y in (("MZ_KolSol", 1428), ("MZ_KolSag", 1472)):
        kutu(ad, 3120, 3160, y - 4, y + 4, 370, 375, PAS, kanal=(True, True, False), etiket=ad, oynar=True, carp=False)
    lamba("MZ_KuyuIsik", V(2800, 1450, 255), 4.0, yaricap=420)

    # ---------------- hole cikan merdiven (hep acik, kuzey duvarina yasli, batiya dogru yukselir)
    for i in range(14):
        x1 = 2060 - i * 37.15
        kutu("MZ_UstBasamak_%d" % i, x1 - 37.8, x1, 2126, 2250, 40, 40 + (i + 1) * 22.2, AHSAP)
    mes("/Engine/BasicShapes/Cube", "MZ_Tirabzan", V(1919, 2119, 214), Rt(0, -30.8), olcek=(3.28, 0.07, 0.09), mat=AHSAP, carp=False)

    # ================= ANA ODA: pano, deneme kasasi, teyp, cizimler, raf, kopek yatagi
    kutu("MZ_Pano", 1700, 2060, 1180, 1186, 120, 265, AHSAP)
    notlar = ("Not_03_BabaArastirma", "Not_04_AyinSayfasi", "Not_01_AnneGunluk", "Not_02_CocukDefteri", "Not_07_AnneSonNot", "Not_08_YirtikSayfa")
    yerler = ((1750, 222, 5), (1850, 215, -4), (1958, 224, 3), (1762, 156, -6), (1878, 160, 4), (2000, 158, -3))
    for i, (ad, (x, z, egim)) in enumerate(zip(notlar, yerler)):
        mes("/Engine/BasicShapes/Plane", "MZ_PanoNot_%d" % i, V(x, 1187.2, z), u.Rotator(roll=-90.0, pitch=egim, yaw=0.0), olcek=(0.46, -0.60, 1),
            mat="/Game/assetler/Notlar/MI_" + ad, carp=False, golge=False)
    for i, (a, b) in enumerate(((0, 1), (1, 2), (1, 4), (3, 4), (4, 5))):
        ax, az = yerler[a][0], yerler[a][1] + 22
        bx, bz = yerler[b][0], yerler[b][1] + 22
        mes("/Engine/BasicShapes/Cube", "MZ_Ip_%d" % i, V((ax + bx) / 2.0, 1188.6, (az + bz) / 2.0), Rt(0, math.degrees(math.atan2(bz - az, bx - ax))),
            olcek=(math.hypot(bx - ax, bz - az) / 100.0, 0.004, 0.004), mat=KIRMIZI, carp=False, golge=False)
    lamba("MZ_PanoIsik", V(1880, 1300, 262), 7.0, yaricap=380)
    mes(H + "/Mesh/DM_Masa", "MZ_KasaMasa", V(1330, 1560, 40), Rt(90), olcek=(1.6, 1.4, 1.1))
    kutu("MZ_Kasa", 1305, 1355, 1520, 1578, 124, 176, PAS)
    mes("/Engine/BasicShapes/Cylinder", "MZ_KasaKadran", V(1357, 1549, 150), u.Rotator(roll=0.0, pitch=90.0, yaw=0.0), olcek=(0.17, 0.17, 0.035), mat=H + "/Materyal/MI_Brass", carp=False)
    mes(H + "/Mesh/DM_Anahtar", "MZ_KasaAnahtar", V(1362, 1612, 124), Rt(35), olcek=(1.4, 1.4, 1.4), carp=False)
    lamba("MZ_KasaIsik", V(1450, 1580, 245), 6.0, yaricap=330)
    mes(H + "/Mesh/DM_Masa", "MZ_TeypMasa", V(1420, 1250, 40), olcek=(1.7, 1.3, 1.1))
    telsiz = "/Game/PolyHaven/Ev/vintage_radio_transceiver/vintage_radio_transceiver_1k/StaticMeshes/vintage_radio_transceiver"
    for ek in ("", "_dial", "_speaker", "_cables", "_microphone", "_microphone_plug", "_speaker_plug"):
        mes(telsiz + ek, "MZ_Teyp" + ek, V(1405, 1240, 124), Rt(0), olcek=(1.15, 1.15, 1.15), carp=False)
    mes("/Game/PolyHaven/Tapinak/vintage_oil_lamp/vintage_oil_lamp_2k/StaticMeshes/vintage_oil_lamp", "MZ_TeypLamba", V(1480, 1235, 123), carp=False)
    lamba("MZ_TeypIsik", V(1478, 1285, 195), 2.2, yaricap=360, etiket="MZ_TeypIsik")
    kagit = H + "/MZ_M_Kagit"
    for i, (x, ad, renk) in enumerate(((2450, "SOLUK", (165, 190, 225)), (2300, "GÖZCÜ", (235, 185, 105)), (2150, "KIZIL", (210, 15, 5)))):
        kutu("MZ_Cizim_%d" % i, x - 52, x + 52, 2275, 2280, 118, 252, kagit, carp=False)
        mes(H + "/Mesh/DM_Siluet", "MZ_CizimKiz_%d" % i, V(x, 2273.5, 196), Rt(-90), olcek=(1.0, 0.85, 0.8), mat=H + "/Materyal/MI_Black", carp=False, golge=False)

        def yazi(i=i, x=x, ad=ad, renk=renk):
            t = sub.spawn_actor_from_class(u.TextRenderActor, V(x, 2272.5, 133), Rt(-90))
            ortak(t, "MZ_CizimYazi_%d" % i)
            tc = t.get_component_by_class(u.TextRenderComponent)
            tc.modify()
            tc.set_text(u.Text(ad))
            tc.set_editor_property("world_size", 19.0)
            tc.set_editor_property("horizontal_alignment", u.HorizTextAligment.EHTA_CENTER)
            tc.set_editor_property("vertical_alignment", u.VerticalTextAligment.EVRTA_TEXT_CENTER)
            tc.set_text_render_color(u.Color(r=renk[0], g=renk[1], b=renk[2], a=255))
            tc.set_lighting_channels(True, False, True)
        KUYRUK.append(yazi)
        for dx in (-15, 15):
            if i:
                mes("/Engine/BasicShapes/Sphere", "MZ_CizimGoz_%d_%d" % (i, dx), V(x + dx * 0.4, 2272, 226), olcek=(0.025, 0.01, 0.025),
                    mat="/Game/Hayvanlar/" + ("MI_Goz_Kizil" if i == 2 else "MI_Goz_Sari"), carp=False, golge=False)
    lamba("MZ_CizimIsik", V(2300, 2140, 250), 4.0, renk=(1.0, 0.45, 0.2), yaricap=380)
    for z in (95, 150, 205):
        kutu("MZ_Raf_%d" % z, 2540, 2570, 1640, 1900, z, z + 6, AHSAP, carp=False)
    for i, (m, y, z, s) in enumerate((("wooden_lantern_01", 1680, 101, 1.0), ("Candles_Holder_05", 1760, 156, 1.1),
                                      ("brass_candleholder_01", 1850, 156, 1.0), ("wooden_lantern_01", 1840, 211, 0.8))):
        koy("MZ_RafEsya_%d" % i, m, 2553, y, 180 + i * 25, s, z, carp=False)
    lamba("MZ_RafIsik", V(2450, 1770, 255), 4.0, yaricap=300)
    mes("/Game/PolyHaven/Ev/throw_pillows_01/throw_pillows_01_1k/StaticMeshes/throw_pillows_01_pillow01", "MZ_KopekYatak", V(2420, 1240, 44), u.Rotator(roll=82.0, pitch=0.0, yaw=20.0), olcek=(1.7, 1.5, 1.7), carp=False)
    mes("/Game/Dungeon/Meshes/Props/SM_Dungeon_bowl", "MZ_KopekKap", V(2350, 1270, 40), olcek=(0.8, 0.8, 0.8), carp=False)
    for i, (x, y, z, yaw) in enumerate(((2505, 1222, 40, 20), (2505, 2220, 40, -10), (2505, 2215, 96, 25))):
        mes(H + "/Mesh/DM_Sandik", "MZ_Sandik_%d" % i, V(x, y, z), Rt(yaw))
    for i, (x, y) in enumerate(((1295, 2000), (1295, 1920), (2520, 1320))):
        mes(H + "/Mesh/DM_Fici", "MZ_Fici_%d" % i, V(x, y, 40), Rt(i * 40))
    for i, x in enumerate((1420, 1760, 2100, 2420)):
        kutu("MZ_Kiris_%d" % i, x - 9, x + 9, 1180, 2116 if 1520 < x < 2075 else 2280, 281, 300, AHSAP, carp=False)
    for i, (x, y) in enumerate(((1430, 1500), (2080, 1500), (2420, 1850))):
        kutu("MZ_Direk_%d" % i, x - 11, x + 11, y - 11, y + 11, 40, 300, AHSAP)
    lamba("MZ_OdaIsik", V(1900, 1700, 278), 5.0, renk=(1.0, 0.62, 0.3), yaricap=700, golge=True, etiket="MZ_OdaIsik")
    lamba("MZ_MerdivenIsik", V(1490, 2170, 280), 3.5, yaricap=420)
    mes(H + "/Mesh/DM_Lamba", "MZ_OdaLamba", V(1900, 1700, 300), carp=False, golge=False)

    # ================= ATOLYE (bati orta)
    koy("MZ_At_Tezgah", "painted_wooden_table_2k", 790, 1560, 90)
    koy("MZ_At_Takim", "metal_toolbox", 790, 1500, 75, 1.2, 137, carp=False)
    koy("MZ_At_Ibrik", "metal_jug_1k", 780, 1640, 20, 1.0, 137, carp=False)
    koy("MZ_At_Lamba", "vintage_oil_lamp", 775, 1580, 0, 1.0, 137, carp=False)
    koy("MZ_At_Tabure", "metal_stool_02_1k", 905, 1610, 15)
    koy("MZ_At_Merdiven", "Ladder_011", 752, 2060, 0, 0.95)
    koy("MZ_At_Raf", "steel_frame_shelves_02_1k", 756, 1290, 0)
    koy("MZ_At_Sandik", "wooden_military_crate", 1165, 1330, 90)
    koy("MZ_At_SandikK", "wooden_military_crate_lid", 1165, 1330, 74, 1.0, 83)
    for i, (x, y, yaw) in enumerate(((1175, 2220, 12), (1105, 2225, -20))):
        koy("MZ_At_Koli_%d" % i, "cardboard_box_01_1k", x, y, yaw, 1.25)
    koy("MZ_At_Koli_2", "Cardboard_Boxes_04", 1150, 2222, 30, 1.1, 84)
    for i, (x, y) in enumerate(((1010, 1420), (1080, 2050), (880, 1930))):
        koy("MZ_At_Zincir_%d" % i, "Torture_Devices_Chains", x, y, i * 50, 1.0, 300, carp=False, tavandan=True)
    koy("MZ_At_Bidon", "metal_jerrycan_1k", 760, 1830, 80, 1.1)
    fener("MZ_At_Fener", 930, 1600, 6.0, golge=True)
    lamba("MZ_At_Isik2", V(980, 2100, 262), 3.0, yaricap=380)

    # ================= KAZAN DAIRESI (guneybati)
    silindir("MZ_Kz_Kazan", 880, 860, 62, 238, 190, PAS)
    silindir("MZ_Kz_Taban", 880, 860, 40, 62, 214, TAS)
    silindir("MZ_Kz_Bilezik1", 880, 860, 100, 108, 198, H + "/Materyal/MI_Brass", carp=False)
    silindir("MZ_Kz_Bilezik2", 880, 860, 196, 204, 198, H + "/Materyal/MI_Brass", carp=False)
    silindir("MZ_Kz_Baca", 880, 860, 238, 300, 46, PAS, carp=False)
    kutu("MZ_Kz_Agiz", 965, 978, 832, 888, 82, 126, "/Game/Hayvanlar/MI_Goz_Sari", carp=False, golge=False)
    for i, y in enumerate((724, 760, 796)):
        silindir("MZ_Kz_Boru_%d" % i, 735, y, 40, 300, 17 + i * 4, PAS)
    mes("/Engine/BasicShapes/Cylinder", "MZ_Kz_YatayBoru", V(1160, 722, 262), u.Rotator(roll=0.0, pitch=90.0, yaw=0.0), olcek=(0.2, 0.2, 8.7), mat=PAS, carp=False)
    koy("MZ_Kz_Soba", "barrel_stove_1k", 1520, 760, 90)
    koy("MZ_Kz_Fici1", "Barrel_01_1k", 760, 1100, 0)
    koy("MZ_Kz_Fici2", "Barrel_02_1k", 822, 1108, 35)
    koy("MZ_Kz_Cop", "metal_trash_can_rust", 1545, 1105, 10)
    koy("MZ_Kz_Bidon1", "metal_jerrycan_1k", 1190, 720, 5, 1.2)
    koy("MZ_Kz_Bidon2", "metal_jerrycan_1k", 1235, 722, -12, 1.2)
    koy("MZ_Kz_Tabure", "metal_stool_01_1k", 1240, 960, 30)
    lamba("MZ_Kz_Ates", V(1000, 862, 110), 5.0, renk=(1.0, 0.28, 0.05), yaricap=430, golge=True)
    fener("MZ_Kz_Fener", 1300, 930, 4.0)

    # ================= KILER (guneydogu)
    for i, y in enumerate((860, 1050)):
        koy("MZ_Kl_RafD_%d" % i, "worn_metal_rack_2k", 2535, y, 90)
    koy("MZ_Kl_BuyukRaf", "steel_frame_shelves_03", 2300, 722, 0)
    for i, x in enumerate((1680, 1775, 1870)):
        koy("MZ_Kl_Sarap_%d" % i, "wine_barrel_01", x, 748, i * 25)
    koy("MZ_Kl_SarapUst", "wine_barrel_01", 1728, 748, 60, 0.95, 135)
    for i, x in enumerate((1665, 1740)):
        koy("MZ_Kl_Fici_%d" % i, "Barrel_03", x, 1112, i * 55)
    for i in range(10):
        koy("MZ_Kl_Sise_%d" % i, ("wine_bottles_01_bordeaux", "wine_bottles_01_burgundy", "wine_bottles_01_champagne")[i % 3],
            2210 + i * 21 + (i % 3) * 4, 722 + (i % 2) * 8, i * 37, 1.0, 40 + 117, carp=False)
    for i, (ad, y, z) in enumerate((("long_life_food_beans", 830, 40 + 96), ("long_life_food_tomatoes", 860, 40 + 96), ("long_life_food_milk", 895, 40 + 96),
                                    ("ceramic_pot_2k", 1040, 40 + 96), ("long_life_food_beans", 1085, 40 + 96))):
        koy("MZ_Kl_Konserve_%d" % i, ad, 2528, y, i * 40, 1.0 if i != 3 else 0.6, z, carp=False)
    koy("MZ_Kl_Koli1", "Cardboard_Boxes_05", 1985, 730, 8, 1.2)
    koy("MZ_Kl_Koli2", "Cardboard_Boxes_03", 2050, 735, -25, 1.2)
    fener("MZ_Kl_Fener", 2080, 920, 4.5, golge=False)

    # ================= KORIDOR
    koy("MZ_Kr_Bank", "Dungeon_bench", 1180, 2325, 0)
    koy("MZ_Kr_Fici1", "DM_Fici", 755, 2335, 0)
    koy("MZ_Kr_Fici2", "DM_Fici", 755, 2605, 45)
    koy("MZ_Kr_Sandik", "DM_Sandik", 2520, 2605, 15)
    koy("MZ_Kr_Sandik2", "DM_Sandik", 2525, 2335, -30)
    for i, (x, y) in enumerate(((1150, 2540), (2080, 2380), (2460, 2500))):
        koy("MZ_Kr_Zincir_%d" % i, "Torture_Devices_Chains", x, y, i * 70, 0.9, 300, carp=False, tavandan=True)
    koy("MZ_Kr_Kafatasi", "Skull_01", 1120, 2325, 70, 1.0, 91, carp=False)
    fener("MZ_Kr_Fener1", 980, 2470, 3.5, yaricap=480.0)
    fener("MZ_Kr_Fener2", 2180, 2470, 3.5, yaricap=480.0)
    lamba("MZ_Kr_ArkaIsik", V(1800, 2480, 270), 2.5, yaricap=360)

    # ================= ELIF'IN ODASI (kuzeybati)
    koy("MZ_El_Yatak", "old_bed_frame_1k", 790, 3190, 0)
    koy("MZ_El_Yastik", "throw_pillows_01_pillow02", 785, 3260, 15, 0.9, 92, carp=False)
    koy("MZ_El_Komodin", "painted_wooden_nightstand", 905, 3300, 180)
    koy("MZ_El_GazLambasi", "vintage_oil_lamp", 905, 3298, 0, 0.8, 102, carp=False)
    koy("MZ_El_Sandalye", "Rockingchair_01_2k", 1190, 3210, 35)
    koy("MZ_El_Puf", "Ottoman_01_1k", 760, 2720, 15)
    koy("MZ_El_Ordek", "rubber_duck_toy_2k", 1040, 3010, -60, 1.0, 40, carp=False)
    koy("MZ_El_Kucuk", "painted_wooden_chair_01_2k", 1230, 2730, -135)
    for i, (x, z, e) in enumerate(((990, 205, 7), (1075, 175, -9), (1160, 214, 4))):
        mes("/Engine/BasicShapes/Plane", "MZ_El_Resim_%d" % i, V(x, 3328.5, z), u.Rotator(roll=-90.0, pitch=e, yaw=180.0), olcek=(0.46, -0.60, 1),
            mat="/Game/assetler/Notlar/MI_Not_02_CocukDefteri", carp=False, golge=False)
    koy("MZ_El_Mum", "Candles_Holder_02", 1255, 3300, 0, 1.2, 40, carp=False)
    fener("MZ_El_Fener", 1010, 2990, 4.0, renk=(1.0, 0.52, 0.38))
    lamba("MZ_El_Isik2", V(905, 3270, 165), 1.4, renk=(1.0, 0.5, 0.2), yaricap=240)

    # ================= AYIN ODASI (kuzey orta)
    mx, my = 1636.0, 2990.0
    for i in range(20):
        a = math.radians(i * 18.0)
        mes("/Engine/BasicShapes/Cube", "MZ_Ay_Halka_%d" % i, V(mx + 145 * math.cos(a), my + 145 * math.sin(a), 40.6), Rt(i * 18.0 + 90.0),
            olcek=(0.47, 0.05, 0.006), mat=KIRMIZI, carp=False, golge=False)
    for i in range(5):
        a, b = math.radians(i * 144.0 - 90.0), math.radians((i + 1) * 144.0 - 90.0)
        ax, ay, bx, by = mx + 142 * math.cos(a), my + 142 * math.sin(a), mx + 142 * math.cos(b), my + 142 * math.sin(b)
        mes("/Engine/BasicShapes/Cube", "MZ_Ay_Yildiz_%d" % i, V((ax + bx) / 2, (ay + by) / 2, 40.8), Rt(math.degrees(math.atan2(by - ay, bx - ax))),
            olcek=(math.hypot(bx - ax, by - ay) / 100.0, 0.035, 0.006), mat=KIRMIZI, carp=False, golge=False)
    for i in range(10):
        a = math.radians(i * 36.0 - 90.0)
        koy("MZ_Ay_Mum_%d" % i, "Candle_Melted_%02d" % (i % 9 + 1), mx + 160 * math.cos(a), my + 160 * math.sin(a), i * 53, 1.4, 40, carp=False, golge=False)
    koy("MZ_Ay_Heykel", "gothic_statue_2k", mx, 3245, 180, 1.0)
    koy("MZ_Ay_SamdanSol", "brass_candleholder_03", 1385, 3280, 0, 1.3)
    koy("MZ_Ay_SamdanSag", "brass_candleholder_03", 1885, 3280, 180, 1.3)
    koy("MZ_Ay_Kafatasi", "Skull_01", mx, my, 20, 1.6, 41, carp=False)
    koy("MZ_Ay_Kitaplik", "bookshelf_short_lowpoly", 1337, 2740, 0)
    koy("MZ_Ay_Iskelet", "Skeleton_Pile_04", 1880, 2730, 40, 0.8, 40, carp=False)
    lamba("MZ_Ay_Kizil", V(mx, my, 235), 5.0, renk=(1.0, 0.09, 0.04), yaricap=520, golge=True)
    lamba("MZ_Ay_Mumisik", V(mx, 3170, 105), 2.0, renk=(1.0, 0.42, 0.12), yaricap=330)

    # ================= DEPO (kuzeydogu)
    gotik = "GothicCabinet_01"
    for ek in ("_cabinet", "_door1", "_door2", "_door3", "_door4"):
        def dolap(ek=ek):
            yol = INDEKS.get(gotik + ek) or INDEKS.get("SM_" + gotik + ek)
            if yol:
                _mes(yol, "MZ_Dp_Dolap" + ek, V(2080, 3270, 40), Rt(180))
            else:
                R["yok"].append(gotik + ek)
        KUYRUK.append(dolap)
    koy("MZ_Dp_Koltuk", "Sofa_01_1k", 2380, 3280, 180)
    koy("MZ_Dp_Kafes", "Torture_Devices_Cage", 2495, 2720, 0, 0.9)
    koy("MZ_Dp_Raf", "Shelf_01", 2525, 3030, 90)
    for i, (ad, x, y, yaw, z) in enumerate((("Cardboard_Boxes_05", 2020, 2710, 5, 40), ("Cardboard_Boxes_03", 2085, 2712, -18, 40),
                                            ("cardboard_box_01_1k", 2030, 2712, 40, 105), ("Wooden_Crates_01", 2025, 2785, 12, 40))):
        koy("MZ_Dp_Koli_%d" % i, ad, x, y, yaw, 1.15, z)
    koy("MZ_Dp_Ayna", "ornate_mirror_01_2k", 2230, 3326, 180, 1.5, 120, carp=False)
    koy("MZ_Dp_Sandik", "treasure_chest_bottom", 2020, 3050, 80)
    fener("MZ_Dp_Fener", 2250, 2980, 3.5)

    # ================= hol: korkuluklar ve surgulu on kapi
    korkuluk("MZ_Kor", 1540, 2060, 2124, 2252)
    for i, (z, roll) in enumerate(((420, 9), (505, -11), (468, 1))):
        mes("/Engine/BasicShapes/Cube", "MZ_KapiTahta_%d" % i, V(2693, 2050, z), u.Rotator(roll=float(roll), pitch=0.0, yaw=0.0),
            olcek=(0.05, 2.05, 0.15), mat=AHSAP, kanal=(True, True, False))

    # ================= tavan (= zemin kat dosemesi), merdiven deligiyle
    for i, (x0, x1, y0, y1) in enumerate(((-43, 1540, 463, 3863), (1540, 2060, 463, 2124), (1540, 2060, 2252, 3863), (2060, 2757, 463, 3863))):
        kutu("MZ_Doseme_%d" % i, x0, x1, y0, y1, 300, 350, PLAKA, kanal=(True, False, True), gizle=True)


# =================================================================================================== calistir
def ust_katlari_gizle():
    n = 0
    for a in sub.get_all_level_actors():
        ad, sinif = a.get_actor_label(), a.get_class().get_name()
        if ad.startswith("MZ_"):
            continue
        o, e = a.get_actor_bounds(False)
        if (o.z > 296 and o.x < 2760) or ad.startswith(("DM_Cati", "DM_Cephe", "DM_Pencere", "DM_Veranda")) or sinif.startswith(("BP_DekorISM", "BP_DuvarSupurge", "LocalFogVolume")):
            if not a.is_temporarily_hidden_in_editor():
                a.set_is_temporarily_hidden_in_editor(True)
                builtins.mz_gizli.append(a)
                n += 1
    R["gizlenen"] = n


def gorunum(mod, oyun):
    for f in (lambda: u.AutomationLibrary.set_editor_viewport_view_mode(mod),
              lambda: u.get_editor_subsystem(u.LevelEditorSubsystem).editor_set_viewport_realtime(True),
              lambda: u.get_editor_subsystem(u.LevelEditorSubsystem).editor_set_game_view(oyun)):
        try:
            f()
        except Exception as h:
            R.setdefault("gorunum", []).append(str(h)[:80])


def bitir():
    for a in builtins.mz_gizli:
        try:
            a.set_is_temporarily_hidden_in_editor(False)
        except Exception:
            pass
    builtins.mz_gizli = []
    if IZLE:
        gorunum(u.ViewModeIndex.VMI_LIT, False)
        ues.set_level_viewport_camera_info(V(2500, 1260, 225), Rt(146, -12))
    R["kayit"] = u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    R["mz"] = len([a for a in sub.get_all_level_actors() if a.get_actor_label().startswith("MZ_")])
    u.log("MZRAPOR " + json.dumps(R))


try:
    builtins.mz_gizli = []
    hepsi = hazirlik()
    plan(hepsi)
    R["parca"] = len(KUYRUK)
    if not IZLE:
        for is_ in KUYRUK:
            is_()
        bitir()
    else:
        ust_katlari_gizle()
        gorunum(u.ViewModeIndex.VMI_UNLIT, True)
        ues.set_level_viewport_camera_info(V(1650, -250, 2150), Rt(90, -43))
        DURUM = {"i": 0, "t": time.time() + BASLAMA}

        def tik(dt):
            try:
                if time.time() < DURUM["t"]:
                    return
                DURUM["t"] = time.time() + ARALIK
                if DURUM["i"] < len(KUYRUK):
                    KUYRUK[DURUM["i"]]()
                    DURUM["i"] += 1
                    sub.set_selected_level_actors([])
                else:
                    u.unregister_slate_post_tick_callback(DURUM["h"])
                    bitir()
            except Exception:
                u.unregister_slate_post_tick_callback(DURUM["h"])
                R["hata"] = "parca %d: %s" % (DURUM["i"], traceback.format_exc()[-700:])
                bitir()

        DURUM["h"] = u.register_slate_post_tick_callback(tik)
except Exception:
    R["hata"] = traceback.format_exc()[-900:]
    u.log("MZRAPOR " + json.dumps(R))
print(json.dumps(R))
