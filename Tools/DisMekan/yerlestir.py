"""Dis mekani FirstPersonMap'e kurar (editor icinde calistir). Tekrar calistirilabilir: DM_ aktorlerini silip yeniden kurar.
exec(open(r'.../Tools/DisMekan/yerlestir.py', encoding='utf-8').read())"""
import json
import math
import traceback
import unreal as u

H = "/Game/Mahzen/DisMekan"
sub = u.get_editor_subsystem(u.EditorActorSubsystem)
RAPOR = {}


def V(x, y, z):
    return u.Vector(x, y, z)


def R(yaw=0.0, pitch=0.0, roll=0.0):
    r = u.Rotator()
    r.yaw, r.pitch, r.roll = yaw, pitch, roll
    return r


def ortak(a, ad):
    a.modify()
    a.set_actor_label(ad)
    a.set_folder_path("DisMekan")
    try:
        a.set_editor_property("is_spatially_loaded", False)
    except Exception:
        pass


def kanallar(c):
    c.set_lighting_channels(True, True, False)


def koy(mesh, ad, yer, yaw=0.0, olcek=1.0, etiket=None, oynar=False, carpisma=True, golge=True, malzeme=None):
    sm = u.load_asset(mesh if mesh.startswith("/") else H + "/Mesh/" + mesh)
    a = sub.spawn_actor_from_class(u.StaticMeshActor, yer, R(yaw))
    ortak(a, ad)
    c = a.static_mesh_component
    c.modify()
    if oynar:
        c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_static_mesh(sm)
    a.set_actor_scale3d(V(*olcek) if isinstance(olcek, tuple) else V(olcek, olcek, olcek))
    if malzeme:
        c.set_material(0, u.load_asset(malzeme))
    if not carpisma:
        c.set_collision_profile_name("NoCollision")   # yalniz set_collision_enabled kayitta kalmiyor
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    c.set_editor_property("cast_shadow", golge)
    c.set_editor_property("can_ever_affect_navigation", False)
    c.set_editor_property("receives_decals", False)
    kanallar(c)
    if etiket:
        a.set_editor_property("tags", [u.Name(etiket)])
    return a


def isik(ad, yer, siddet, renk, yaricap, hedef=None, koni=60.0, etiket=None, hacim=0.2):
    sinif = u.SpotLight if hedef else u.PointLight
    a = sub.spawn_actor_from_class(sinif, yer, R())
    ortak(a, ad)
    if hedef:
        a.set_actor_rotation(u.MathLibrary.find_look_at_rotation(yer, hedef), False)
    c = a.get_component_by_class(u.LocalLightComponent)
    c.modify()
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_editor_property("intensity_units", u.LightUnits.CANDELAS)
    c.set_intensity(siddet)
    c.set_light_color(u.LinearColor(renk[0], renk[1], renk[2], 1.0))
    c.set_attenuation_radius(yaricap)
    c.set_cast_shadows(False)
    c.set_editor_property("volumetric_scattering_intensity", hacim)
    c.set_lighting_channels(False, True, False)          # yalniz dis mekan mesleri: duvardan ice sizmaz
    if hedef:
        c.set_editor_property("inner_cone_angle", koni * 0.5)
        c.set_editor_property("outer_cone_angle", koni)
    c.set_editor_property("source_radius", 12.0)
    if etiket:
        a.set_editor_property("tags", [u.Name(etiket)])
    return a


try:
    dunya = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    assert "FirstPersonMap" in dunya.get_path_name(), dunya.get_path_name()
    hepsi = sub.get_all_level_actors()
    silinen = 0
    for a in hepsi:
        if a.get_actor_label().startswith("DM_"):
            sub.destroy_actor(a)
            silinen += 1
    RAPOR["silinen"] = silinen

    # ------------------------------------------------ dogu duvarinda giris boslugu
    u.log("DMADIM dogu duvarinda giris boslugu")
    eski = [a for a in sub.get_all_level_actors() if a.get_actor_label() == "SM_Cube6"]
    for a in eski:
        sub.destroy_actor(a)
    RAPOR["eski_duvar"] = len(eski)
    TAS = "/Game/Mahzen/Materyal/MI_Mahzen_Duvar_Tas_A"
    for i, (y0, y1, z0, z1) in enumerate(((379, 1970, 0, 950), (2130, 3879, 0, 950), (1970, 2130, 591, 950), (1970, 2130, 0, 350))):
        d = koy("/Engine/BasicShapes/Cube", "DM_DuvarDogu_%d" % i, V(2620.5, (y0 + y1) / 2.0, (z0 + z1) / 2.0),
                olcek=(1.01, (y1 - y0) / 100.0, (z1 - z0) / 100.0), malzeme=TAS)
        d.set_folder_path("DisMekan/Duvar")
        c = d.static_mesh_component
        c.set_lighting_channels(True, False, False)
        c.set_editor_property("receives_decals", True)
        c.set_editor_property("can_ever_affect_navigation", True)

    # ------------------------------------------------ dogu duvarindan disari tasan ic kiris / duvar uclari
    u.log("DMADIM dogu duvarindan disari tasan ic kiris / duvar uclari")
    kirpilan, ism_kirpilan = 0, 0
    for a in sub.get_all_level_actors():
        l = a.get_actor_label()
        if not isinstance(a, u.StaticMeshActor) or l.startswith(("DM_", "DisZemin")) or l == "SM_Cube8":
            continue
        o, e = a.get_actor_bounds(False)
        x0, x1 = o.x - e.x, o.x + e.x
        if not (2672 < x1 < 2820 and x0 < 2560 and o.z + e.z > 352):
            continue
        u.log("DMADIM kirp %s %.0f %.0f %s" % (l, x0, x1, a.get_actor_scale3d()))
        a.modify()
        f = (2660.0 - x0) / (x1 - x0)
        s = a.get_actor_scale3d()
        a.set_actor_scale3d(V(s.x * f, s.y, s.z))
        o2, e2 = a.get_actor_bounds(False)
        if abs(e2.x - e.x) < 1:
            a.set_actor_scale3d(V(s.x, s.y * f, s.z))
            o2, e2 = a.get_actor_bounds(False)
        l = a.get_actor_location()
        a.set_actor_location(V(l.x + (x0 - (o2.x - e2.x)), l.y, l.z), False, False)
        kirpilan += 1
    for a in sub.get_all_level_actors():
        if a.get_actor_label().startswith("DM_"):
            continue
        for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
            if not c.static_mesh:
                continue
            bb = c.static_mesh.get_bounding_box()
            for i in range(c.get_instance_count() - 1, -1, -1):
                tr = c.get_instance_transform(i, True)
                pts = [u.MathLibrary.transform_location(tr, V(x, y, z)) for x in (bb.min.x, bb.max.x) for y in (bb.min.y, bb.max.y) for z in (bb.min.z, bb.max.z)]
                x0, x1 = min(p.x for p in pts), max(p.x for p in pts)
                y0, y1 = min(p.y for p in pts), max(p.y for p in pts)
                if x1 <= 2694 or x0 > 2900 or y1 < 380 or y0 > 3880:
                    continue
                a.modify()
                c.modify()
                if x0 > 2640:
                    c.remove_instance(i)
                else:
                    f = (2660.0 - x0) / (x1 - x0)
                    sc = tr.scale3d
                    ileri = u.MathLibrary.get_forward_vector(tr.rotation.rotator())
                    if abs(ileri.x) > 0.7:
                        tr.scale3d = V(sc.x * f, sc.y, sc.z)
                    else:
                        tr.scale3d = V(sc.x, sc.y * f, sc.z)
                    q = [u.MathLibrary.transform_location(tr, V(x, y, z)) for x in (bb.min.x, bb.max.x) for y in (bb.min.y, bb.max.y) for z in (bb.min.z, bb.max.z)]
                    yer = tr.translation
                    tr.translation = V(yer.x + x0 - min(p.x for p in q), yer.y, yer.z)
                    c.update_instance_transform(i, tr, True, True, True)
                ism_kirpilan += 1
    RAPOR["kirpilan"] = [kirpilan, ism_kirpilan]
    # ------------------------------------------------ zemini buyut
    u.log("DMADIM zemini buyut")
    X0, X1, Y0, Y1, Z = -3600, 9200, -4800, 9400, 350.0
    parcalar = [(X0, X1, Y0, 381), (X0, X1, 4418, Y1), (X0, -33, 379, 3359), (X0, -273, 3357, 4420),
                (2671, X1, 379, 3942), (1917, X1, 3940, 4182), (770, X1, 4180, 4420)]
    n = 0
    for a in sub.get_all_level_actors():
        l = a.get_actor_label()
        if l.startswith("DisZemin_"):
            a0, a1, b0, b1 = parcalar[int(l.split("_")[1])]
            a.modify()
            c = a.static_mesh_component
            c.modify()
            a.set_actor_location(V((a0 + a1) / 2.0, (b0 + b1) / 2.0, Z), False, False)
            a.set_actor_scale3d(V((a1 - a0) / 100.0, (b1 - b0) / 100.0, 1))
            kanallar(c)
            c.set_editor_property("receives_decals", False)
            n += 1
    RAPOR["zemin"] = n
    mi = u.load_asset(H + "/MI_DisZemin")
    u.MaterialEditingLibrary.set_material_instance_vector_parameter_value(mi, "Ton", u.LinearColor(0.78, 0.74, 0.68, 1))
    u.MaterialEditingLibrary.update_material_instance(mi)
    mi.modify()
    u.EditorLoadingAndSavingUtils.save_packages([mi.get_outermost()], False)

    # ------------------------------------------------ ev disi
    u.log("DMADIM ev disi")
    O = V(0, 0, 0)
    koy("DM_Cephe", "DM_Cephe", O)
    koy("DM_Pencereler", "DM_Pencereler", O, carpisma=False, golge=False)
    koy("DM_Cati", "DM_Cati", O, golge=False, carpisma=False)
    koy("DM_Veranda", "DM_Veranda", O)
    koy("DM_KapiKanat", "DM_OnKapi_Sol", V(2640, 1971, 352), 0, etiket="DM_KapiSol", oynar=True)
    koy("DM_KapiKanat", "DM_OnKapi_Sag", V(2640, 2129, 352), 180, etiket="DM_KapiSag", oynar=True)
    koy("DM_Siluet", "DM_Siluet", V(2686.4, 1163, 786), etiket="DM_Siluet", oynar=True, carpisma=False, golge=False)

    # ------------------------------------------------ bahce
    u.log("DMADIM bahce")
    koy("DM_BahceKanat", "DM_BahceKapi_Sol", V(5000, 1895, 350), 0, etiket="DM_BahceSol", oynar=True)
    koy("DM_BahceKanat", "DM_BahceKapi_Sag", V(5000, 2205, 350), 180, etiket="DM_BahceSag", oynar=True)
    koy("DM_Direk", "DM_Direk_0", V(5000, 1882, 350))
    koy("DM_Direk", "DM_Direk_1", V(5000, 2218, 350))
    koy("DM_Minibus", "DM_Minibus", V(5385, 2590, 350), 97)
    koy("DM_Kulube", "DM_Kulube", V(3500, 3250, 354))
    koy("DM_Masa", "DM_Masa_Kulube", V(3465, 3295, 356))
    koy("DM_Masa", "DM_Masa_Veranda", V(2825, 2272, 356))
    koy("DM_Kuyu", "DM_Kuyu", V(4100, 1050, 350), 0)
    koy("DM_SalincakCerceve", "DM_SalincakCerceve", V(3350, 1250, 350))
    koy("DM_SalincakOturak", "DM_SalincakOturak", V(3350, 1250, 573), etiket="DM_Salincak", oynar=True, carpisma=False)
    for i, (x, y, z, yaw) in enumerate(((4415, 2930, 350, 0), (4440, 3012, 350, 14), (4560, 2945, 350, 68), (4550, 2950, 413, 80),
                                        (3950, 1520, 350, -35), (3090, 2800, 350, 100), (5250, 1050, 350, 20), (3015, 2760, 350, 10))):
        koy("DM_Balya", "DM_Balya_%d" % i, V(x, y, z), yaw)
    for i, (x, y, yaw) in enumerate(((4560, 1430, 28), (3880, 2720, -62), (5210, 860, 8), (3250, 2400, 80))):
        koy("DM_Kutuk", "DM_Kutuk_%d" % i, V(x, y, 350), yaw)
    for i, (x, y, yaw) in enumerate(((4955, 2300, 0), (4948, 2380, 33), (3305, 3140, 70), (2745, 1700, 10), (2748, 1625, 50))):
        koy("DM_Fici", "DM_Fici_%d" % i, V(x, y, 350), yaw)
    for i, (x, y, z, yaw) in enumerate(((3720, 3170, 350, 15), (3735, 3245, 350, -8), (3726, 3205, 406, 30), (5215, 2905, 350, 40), (2800, 1815, 356, 12))):
        koy("DM_Sandik", "DM_Sandik_%d" % i, V(x, y, z), yaw)
    for i, (m, x, y, yaw, s) in enumerate((("DM_Agac_Kuru1", 4720, 3300, 20, 1.0), ("DM_Agac_Kuru3", 3130, 820, 140, 1.0),
                                           ("DM_Agac_Kuru2", 4760, 880, 250, 1.05), ("DM_Agac_Kuru2", 4050, 3440, 80, 0.8),
                                           ("DM_Agac_Kuru1", 5430, 1120, 190, 0.9), ("DM_Agac_Kuru3", 2920, 3420, 300, 0.85),
                                           ("DM_Agac_Kuru1", 6050, 1620, 10, 1.3), ("DM_Agac_Kuru3", 6120, 2560, 170, 1.2))):
        koy(m, "DM_KuruAgac_%d" % i, V(x, y, 348), yaw, s)
    koy("DM_Tabela", "DM_Tabela", V(5105, 1760, 350), -8)
    t = sub.spawn_actor_from_class(u.TextRenderActor, V(5115, 1759, 462), R(-8))
    ortak(t, "DM_TabelaYazi")
    tc = t.get_component_by_class(u.TextRenderComponent)
    tc.modify()
    tc.set_text(u.Text("GİRMEYİN"))
    tc.set_editor_property("world_size", 24.0)
    tc.set_editor_property("horizontal_alignment", u.HorizTextAligment.EHTA_CENTER)
    tc.set_editor_property("vertical_alignment", u.VerticalTextAligment.EVRTA_TEXT_CENTER)
    tc.set_text_render_color(u.Color(r=120, g=14, b=10, a=255))
    t.set_actor_rotation(R(-8, 0, -4), False)
    koy("DM_Anahtar", "DM_Anahtar", V(2830, 2265, 436), etiket="DM_Anahtar", olcek=1.5, oynar=True, carpisma=False, golge=False)
    isik("DM_AnahtarIsik", V(2830, 2265, 458), 0.6, (1.0, 0.72, 0.3), 110.0, etiket="DM_AnahtarIsik", hacim=0.0).set_folder_path("DisMekan/Isik")

    # gorunmez sinir
    for i, (x0, x1, y0, y1) in enumerate(((2672, 5630, 575, 600), (2672, 5630, 3600, 3625), (5600, 5630, 600, 3600))):
        b = koy("/Engine/BasicShapes/Cube", "DM_Sinir_%d" % i, V((x0 + x1) / 2.0, (y0 + y1) / 2.0, 600), olcek=((x1 - x0) / 100.0, (y1 - y0) / 100.0, 5.0), golge=False)
        b.static_mesh_component.set_visibility(False)
        b.set_actor_hidden_in_game(True)

    # ------------------------------------------------ gok ve isiklar
    u.log("DMADIM gok ve isiklar")
    g = koy("/Engine/BasicShapes/Sphere", "DM_Gok", V(2600, 2200, 350), olcek=360.0, carpisma=False, golge=False, malzeme=H + "/Materyal/M_DM_Gok")
    g.static_mesh_component.set_editor_property("affect_distance_field_lighting", False)

    AY = (0.40, 0.55, 1.0)
    AY_CARPAN = 0.14
    for i, (yer, hedef, s, koni, yar) in enumerate((
            (V(5900, 150, 2100), V(3700, 2300, 350), 420, 55, 6000),
            (V(5900, 3950, 2100), V(3700, 1800, 350), 300, 55, 6000),
            (V(6400, 1000, 1700), V(2671, 2150, 640), 380, 42, 6500),
            (V(7600, 4200, 3000), V(5600, 1800, 350), 300, 60, 7000),
            (V(4000, -3300, 2800), V(1500, 700, 500), 520, 60, 7500),
            (V(-3200, 2000, 2800), V(0, 2400, 500), 450, 60, 7000),
            (V(2500, 7800, 2800), V(1500, 4200, 500), 450, 60, 7000),
            (V(2700, 2100, 2500), V(7000, 2100, 350), 520, 70, 8000))):
        isik("DM_Ay_%d" % i, yer, s * AY_CARPAN, AY, yar, hedef, koni, hacim=0.0).set_folder_path("DisMekan/Isik")
    sicak = (1.0, 0.58, 0.24)
    for ad, yer, s, yar, et in (("DM_VerandaIsik", V(2868, 1952, 586), 9.0, 650, "DM_VerandaIsik"),
                                ("DM_KapiFeneri", V(5000, 1882, 574), 7.0, 600, None),
                                ("DM_KulubeIsik", V(3555, 3280, 560), 2.2, 330, None),
                                ("DM_PencereIsik", V(2735, 1150, 786), 5.0, 520, "DM_PencereIsik"),
                                ("DM_MinibusIsik", V(5120, 2420, 430), 0.7, 300, None)):
        isik(ad, yer, s * 0.7, sicak, yar, etiket=et, hacim=0.15).set_folder_path("DisMekan/Isik")
    koy("DM_Lamba", "DM_Lamba_Veranda", V(2868, 1952, 614), carpisma=False, golge=False)
    koy("DM_Lamba", "DM_Lamba_Kapi", V(5000, 1882, 610), carpisma=False, golge=False)
    koy("DM_Lamba", "DM_Lamba_Kulube", V(3555, 3280, 590), carpisma=False, golge=False)

    # ------------------------------------------------ yonetici + orman / ot / cit
    u.log("DMADIM yonetici + orman / ot / cit")
    y = sub.spawn_actor_from_class(u.DisMekanYonetici, V(3000, 2050, 420), R())
    ortak(y, "DM_Yonetici")
    for ozellik, mesh in (("cam1", "DM_Cam1"), ("cam2", "DM_Cam2"), ("otlar", "DM_Ot"), ("taslar", "DM_Tas"), ("citler", "DM_Cit"), ("cakillar", "DM_Tas")):
        c = y.get_editor_property(ozellik)
        c.modify()
        c.set_editor_property("static_mesh", u.load_asset(H + "/Mesh/" + mesh))
    y.uret()
    # sonra ayrica calistir: Tools/DisMekan/bitki.py (gercekci cam/cali/cim)
    RAPOR["ornek"] = {o: y.get_editor_property(o).get_instance_count() for o in ("cam1", "cam2", "otlar", "taslar", "citler")}

    RAPOR["kayit"] = u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    RAPOR["kirli"] = len(u.EditorLoadingAndSavingUtils.get_dirty_map_packages())
    RAPOR["dm"] = len([a for a in sub.get_all_level_actors() if a.get_actor_label().startswith("DM_")])
except Exception:
    RAPOR["hata"] = traceback.format_exc()
print(json.dumps(RAPOR))
