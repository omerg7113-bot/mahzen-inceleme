"""Dis mekanin bitkilerini projedeki gercekci modellerle (Fishermans_Cabin, Nanite) degistirir.
Editor icinde; yerlestir.py'den sonra calisir. Tekrar calistirilabilir."""
import json
import math
import random
import traceback
import unreal as u

F = "/Game/Fishermans_Cabin/Meshes/Foliage"
sub = u.get_editor_subsystem(u.EditorActorSubsystem)
rnd = random.Random(41)
R = {}


def mesh(yol):
    m = u.load_asset(F + "/" + yol if not yol.startswith("../") else F.rsplit("/", 1)[0] + "/" + yol[3:])
    assert m, yol
    return m


def koy(m, ad, x, y, olcek, z=348.0, golge=False, carpisma=False):
    d = u.Rotator()
    d.yaw = rnd.uniform(0, 360)
    a = sub.spawn_actor_from_class(u.StaticMeshActor, u.Vector(x, y, z), d)
    a.modify()
    a.set_actor_label(ad)
    a.set_folder_path("DisMekan/Bitki")
    try:
        a.set_editor_property("is_spatially_loaded", False)
    except Exception:
        pass
    c = a.static_mesh_component
    c.modify()
    c.set_static_mesh(m)
    a.set_actor_scale3d(u.Vector(olcek, olcek, olcek))
    if not carpisma:
        c.set_collision_profile_name("NoCollision")
    c.set_editor_property("cast_shadow", golge)
    c.set_editor_property("can_ever_affect_navigation", False)
    c.set_editor_property("receives_decals", False)
    c.set_lighting_channels(True, True, False)
    return a


try:
    for a in sub.get_all_level_actors():
        if a.get_actor_label().startswith("DM_Bitki"):
            sub.destroy_actor(a)
    y = [a for a in sub.get_all_level_actors() if a.get_actor_label() == "DM_Yonetici"][0]
    y.modify()
    y.uret()     # ornek donusumleri sifirdan
    plan = (("cam1", "Tree/SM_Fir_Tree_01", 0.95), ("cam2", "Tree/SM_Fir_Tree_08", 0.68), ("otlar", "Grass/SM_Grass_01", 0.52),
            ("taslar", "../Small_Rocks/SM_Small_Rocks_02", 1.6), ("cakillar", "../Small_Rocks/SM_Small_Rocks_04", 1.0))
    for ozellik, yol, carpan in plan:
        c = y.get_editor_property(ozellik)
        c.modify()
        m = mesh(yol)
        c.set_static_mesh(m)
        c.set_editor_property("override_materials", [])
        n = c.get_instance_count()
        for i in range(n):
            t = c.get_instance_transform(i, True)
            s = t.scale3d
            t.scale3d = u.Vector(s.x * carpan, s.y * carpan, s.z * carpan * (rnd.uniform(0.6, 1.0) if ozellik == "otlar" else 1.0))
            c.update_instance_transform(i, t, True, False, True)
        c.set_lighting_channels(True, True, False)
        R[ozellik] = n

    def ev_ici(x, yy, pay):
        return -280 - pay < x < 2760 + pay and 370 - pay < yy < 4430 + pay

    # citin hemen disinda cesitli camlar
    agaclar = [mesh("Tree/SM_Fir_Tree_0%d" % i) for i in (2, 3, 4, 5, 6, 7)]
    k = 0
    for x0, y0, x1, y1 in ((2900, 330, 5800, 330), (2900, 3880, 5800, 3880), (5850, 330, 5850, 1650), (5850, 2450, 5850, 3880)):
        boy = math.hypot(x1 - x0, y1 - y0)
        s = 0.0
        while s < boy:
            t = s / boy
            px, py = x0 + (x1 - x0) * t + rnd.uniform(-70, 70), y0 + (y1 - y0) * t + rnd.uniform(-70, 70)
            koy(rnd.choice(agaclar), "DM_Bitki_Cam_%d" % k, px, py, rnd.uniform(0.6, 0.95))
            k += 1
            s += rnd.uniform(260, 420)
    R["yakin_cam"] = k
    # calilar: cit boyu, ev dibi, agac altlari
    calilar = [mesh("Bush/SM_Bush_%02d" % i) for i in range(1, 11)]
    n = 0
    noktalar = []
    for x in range(2850, 5600, 230):
        noktalar += [(x, 655), (x, 3545)]
    noktalar += [(5530, yy) for yy in range(750, 1600, 220)] + [(5530, yy) for yy in range(2900, 3500, 220)]
    noktalar += [(2740, yy) for yy in (520, 760, 1020, 1400, 2650, 3000, 3420)]
    for px, py in noktalar:
        if rnd.random() < 0.28 or (abs(px - 3500) < 260 and py > 2950):
            continue
        koy(rnd.choice(calilar), "DM_Bitki_Cali_%d" % n, px + rnd.uniform(-45, 45), py + rnd.uniform(-30, 30), rnd.uniform(0.35, 0.72))
        n += 1
    while n < 230:
        px, py = rnd.uniform(-1900, 7400), rnd.uniform(-2000, 6600)
        if ev_ici(px, py, 130) or (2600 < px < 5800 and 450 < py < 3750):
            continue
        koy(rnd.choice(calilar), "DM_Bitki_Cali_%d" % n, px, py, rnd.uniform(0.5, 1.15))
        n += 1
    R["cali"] = n
    # bahcede iri ot obekleri
    obek = [mesh("Grass/SM_Grass_0%d" % i) for i in (2, 3, 4, 5)]
    n = 0
    while n < 90:
        px, py = rnd.uniform(2750, 5560), rnd.uniform(640, 3560)
        if abs(py - 2050) < 250 or (px < 3050 and 1650 < py < 2450) or (abs(px - 3500) < 260 and abs(py - 3250) < 260):
            continue
        koy(rnd.choice(obek), "DM_Bitki_Ot_%d" % n, px, py, rnd.uniform(0.45, 0.9), z=349.0)
        n += 1
    R["obek"] = n
    # gece tonlari: koyu cam yapragi, kurumus soluk cim
    M = u.MaterialEditingLibrary

    def ton(ad, ana, vekt, say):
        yol = "/Game/Mahzen/DisMekan/" + ad
        mi = u.load_asset(yol) if u.EditorAssetLibrary.does_asset_exist(yol) else \
            u.AssetToolsHelpers.get_asset_tools().create_asset(ad, "/Game/Mahzen/DisMekan", u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
        M.set_material_instance_parent(mi, u.load_asset("/Game/Fishermans_Cabin/Materials/Material_Instances/Foliage/" + ana))
        for k, v in vekt.items():
            M.set_material_instance_vector_parameter_value(mi, k, u.LinearColor(v[0], v[1], v[2], 1))
        for k, v in say.items():
            M.set_material_instance_scalar_parameter_value(mi, k, v)
        M.update_material_instance(mi)
        mi.modify()
        u.EditorLoadingAndSavingUtils.save_packages([mi.get_outermost()], False)
        return mi

    yaprak = ton("MI_DM_Yaprak", "MI_Tree_Leaves", {"Color Multiply": (0.42, 0.50, 0.36), "Vertex [R] Color": (0.55, 0.55, 0.35), "Color Variation": (0.6, 0.1, 0.35)},
                 {"Saturation": 0.55, "SSS Global Amount": 0.15})
    cim = ton("MI_DM_Cim", "MI_Ground_Cover", {"Color Multiply": (0.36, 0.30, 0.18), "Color Variation": (0.09, 0.07, 0.025)},
              {"Saturation": 0.72, "SSS Global Amount": 0.08})
    y.modify()
    for oz, mi, slot in (("cam1", yaprak, 1), ("cam2", yaprak, 1), ("otlar", cim, 0)):
        c = y.get_editor_property(oz)
        c.modify()
        c.set_material(slot, mi)
    for a in sub.get_all_level_actors():
        l = a.get_actor_label()
        if l.startswith(("DM_Bitki_Cam", "DM_Bitki_Ot")):
            a.modify()
            a.static_mesh_component.modify()
            a.static_mesh_component.set_material(1 if "Cam" in l else 0, yaprak if "Cam" in l else cim)
    tasmi = u.load_asset("/Game/Mahzen/DisMekan/Materyal/MI_Stone")
    for oz in ("cakillar", "taslar"):
        y.get_editor_property(oz).modify()
        y.get_editor_property(oz).set_material(0, tasmi)
    R["cakil"] = y.get_editor_property("cakillar").get_instance_count()
    u.log("DMBITKI " + str(R))
    R["kayit"] = u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
except Exception:
    R["hata"] = traceback.format_exc()
    u.log("DMBITKI HATA " + R["hata"])
print(json.dumps(R))
