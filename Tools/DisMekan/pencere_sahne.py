"""Tum cephe pencerelerinin ic karsiliklarini kurar (04.12). Editor ACIKKEN MCP'den:
  exec(open(r'<bu dosya>', encoding='utf-8').read())
Her pencere icin 100 cm'lik duvar kupu (mesh adi 'Cube') delinir: kutu cikarma ile parcalara bolunur. Idempotent:
once Saved/PencereDuvar.json kaydina gore bolunmus duvarlari eski haline getirir, PN_* aktorlerini siler.
Tipler: ac (acilabilir), sabit (gosterme), tahta (sabit + onune tahta cakili).
"""
import json
import math
import traceback
import unreal as u

W, H = 96.0, 128.0
PN = "/Game/Pencere/"
KAYIT = u.SystemLibrary.get_project_directory() + "Saved/PencereDuvar.json"

DUVAR = {   # ek: duvarin dis yon ekseni; isaret: dis yon; yuz: oda yuzu koordinati; yaw: yerel +Y -> dis yon
    "D": dict(ek="x", isaret=1, yuz=2570.0, yaw=-90.0),
    "G": dict(ek="y", isaret=-1, yuz=560.0, yaw=180.0),
    "B": dict(ek="x", isaret=-1, yuz=67.0, yaw=90.0),
    "K": dict(ek="y", isaret=1, yuz=4320.0, yaw=0.0),
    "KT": dict(ek="y", isaret=1, yuz=4080.0, yaw=0.0),
}
# (etiket, duvar, yanal orta, z orta, tip)
PENCERELER = [
    ("Ofis1", "D", 1150.0, 492.0, "tahta"), ("Ofis2", "D", 1150.0, 790.0, "sabit"),
    ("Ofis3", "D", 1600.0, 492.0, "ac"), ("Ofis4", "D", 1600.0, 790.0, "sabit"),
    ("Hol2", "D", 2050.0, 790.0, "sabit"),
    ("Yatak1", "D", 2560.0, 492.0, "ac"), ("Yatak2", "D", 2560.0, 790.0, "ac"),
    ("Koridor1", "D", 3090.0, 492.0, "tahta"), ("Koridor2", "D", 3090.0, 790.0, "sabit"),
    ("Cocuk1", "D", 3520.0, 492.0, "tahta"), ("Cocuk2", "D", 3520.0, 790.0, "tahta"),
    ("Merdiven1", "G", 900.0, 492.0, "tahta"),
    ("Hol3", "G", 1500.0, 492.0, "sabit"),   # 2. katta guney duvarin 48 cm onunde KrokiDuvar var: x 900/1500 f2 penceresiz (disi tahtali)
    ("Salon1", "B", 1800.0, 492.0, "tahta"), ("Salon2", "B", 1800.0, 790.0, "ac"),
    ("Salon3", "B", 2700.0, 492.0, "tahta"), ("Salon4", "B", 2700.0, 790.0, "sabit"),
    ("Mutfak2", "K", 200.0, 790.0, "sabit"), ("Tapinak2", "KT", 1340.0, 790.0, "sabit"),
]
ESKI_DOGU = ("DM_DuvarDogu_1", (2620.5, 3004.5, 475.0), (1.01, 17.49, 9.5))

AX = {"x": 0, "y": 1, "z": 2}


def vek(a):
    return [a.x, a.y, a.z]


# dis duvar halkasi: dis kabuk poligonu ile 80 cm iceri kaydirilmis poligon arasi (z 350+), duvar 100 -> 20 cm
DIS_POLI = [(2671, 379), (2671, 3940), (1917, 3940), (1917, 4180), (770, 4180), (770, 4420), (-273, 4420), (-273, 3357),
            (-33, 3357), (-33, 460), (2570, 460), (2570, 379)]
IC_POLI = [(2591, 540), (2591, 3860), (1837, 3860), (1837, 4100), (690, 4100), (690, 4340), (-193, 4340), (-193, 3437),
           (47, 3437), (47, 540)]


def poli_icinde(poli, x, y):
    ic = False
    for i in range(len(poli)):
        (x0, y0), (x1, y1) = poli[i], poli[(i + 1) % len(poli)]
        if (y0 > y) != (y1 > y) and x < x0 + (y - y0) * (x1 - x0) / float(y1 - y0):
            ic = not ic
    return ic


def halka_kutulari(z0=350.0, z1=1000.0):
    xs = sorted(set(v[0] for v in DIS_POLI + IC_POLI))
    ys = sorted(set(v[1] for v in DIS_POLI + IC_POLI))
    satir = {}
    for j in range(len(ys) - 1):
        cy = (ys[j] + ys[j + 1]) / 2.0
        a = []
        for i in range(len(xs) - 1):
            cx = (xs[i] + xs[i + 1]) / 2.0
            if poli_icinde(DIS_POLI, cx, cy) and not poli_icinde(IC_POLI, cx, cy):
                if a and abs(a[-1][1] - xs[i]) < 0.01:
                    a[-1][1] = xs[i + 1]
                else:
                    a.append([xs[i], xs[i + 1]])
        satir[j] = a
    kutular = []
    for j in sorted(satir):   # ayni x araligini alt alta birlestir
        for x0, x1 in satir[j]:
            for k in kutular:
                if abs(k[0][0] - x0) < 0.01 and abs(k[1][0] - x1) < 0.01 and abs(k[1][1] - ys[j]) < 0.01:
                    k[1][1] = ys[j + 1]
                    break
            else:
                kutular.append([[x0, ys[j], z0], [x1, ys[j + 1], z1], -1])
    return [(k[0], k[1], -1) for k in kutular]


def kutu_cikar(p, h):
    """p, h: (min[3], max[3]). p'den h'yi cikarir, kalan kutular listesi."""
    for i in range(3):
        if h[1][i] <= p[0][i] + 0.01 or h[0][i] >= p[1][i] - 0.01:
            return [p]
    sonuc = []
    cur = [list(p[0]), list(p[1])]
    for i in range(3):
        lo, hi = max(h[0][i], cur[0][i]), min(h[1][i], cur[1][i])
        if lo > cur[0][i] + 0.01:
            a, b = list(cur[0]), list(cur[1])
            b[i] = lo
            sonuc.append((a, b))
        if hi < cur[1][i] - 0.01:
            a, b = list(cur[0]), list(cur[1])
            a[i] = hi
            sonuc.append((a, b))
        cur[0][i], cur[1][i] = lo, hi
    return sonuc


try:
    s = u.get_editor_subsystem(u.EditorActorSubsystem)
    # ---- onceki durumu geri al
    for a in s.get_all_level_actors():
        l = a.get_actor_label()
        if l.startswith("PN_") or l.startswith("PNW_") or l.startswith("DM_DuvarDogu_1_P"):
            s.destroy_actor(a)
    d1 = next((a for a in s.get_all_level_actors() if a.get_actor_label() == ESKI_DOGU[0]), None)
    if d1:
        d1.modify()
        d1.set_actor_location(u.Vector(*ESKI_DOGU[1]), False, False)
        d1.set_actor_scale3d(u.Vector(*ESKI_DOGU[2]))
    try:
        kayit = json.load(open(KAYIT, encoding="utf-8"))
    except Exception:
        kayit = {}
    for kok, v in kayit.items():   # kok = aktor ADI (etiketler benzersiz degil)
        for a in list(s.get_all_level_actors()):
            if a.get_actor_label().startswith("PNW_" + kok + "_"):
                s.destroy_actor(a)
        a = next((x for x in s.get_all_level_actors() if x.get_name() == kok), None)
        if a:
            a.modify()   # modify() olmadan konum/olcek degisikligi kaydedilmiyor (yeniden acilista geri gelir)
            a.set_actor_location(u.Vector(*v["loc"]), False, False)
            a.set_actor_scale3d(u.Vector(*v["scale"]))
    kayit = {}
    tum = s.get_all_level_actors()

    # ---- delik kutulari
    delikler = []
    for et, dk, lat, z, tip in PENCERELER:
        c = DUVAR[dk]
        n = AX[c["ek"]]
        lo, hi = [0.0] * 3, [0.0] * 3
        y0, y1 = (c["yuz"] - 1.0, c["yuz"] + 101.0) if c["isaret"] > 0 else (c["yuz"] - 101.0, c["yuz"] + 1.0)
        lo[n], hi[n] = y0, y1
        lo[1 - n], hi[1 - n] = lat - W / 2, lat + W / 2
        lo[2], hi[2] = z - H / 2, z + H / 2
        delikler.append((lo, hi, n))
    halka = halka_kutulari()
    print("PENCERE_SAHNE halka kutusu:", len(halka))

    # ---- kesilecek duvar kupleri
    kesilen = 0
    for a in tum:
        if not isinstance(a, u.StaticMeshActor) or not a.static_mesh_component.static_mesh:
            continue
        if "cube" not in a.static_mesh_component.static_mesh.get_name().lower():
            continue
        l = a.get_actor_label()
        o, e = a.get_actor_bounds(False)
        bmin, bmax = [vek(o)[i] - vek(e)[i] for i in range(3)], [vek(o)[i] + vek(e)[i] for i in range(3)]
        # yalniz duvar kalinliginda (>=90 cm) kupler: direk, kiris vb. kesilmez (kalinlik = deligin dis yon ekseni boyunca boy)
        carpan = [h for h in delikler + halka if all(h[0][i] < bmax[i] - 0.5 and h[1][i] > bmin[i] + 0.5 for i in range(3))
                  and (h[2] < 0 or (bmax[h[2]] - bmin[h[2]]) >= 90.0)]
        if not carpan:
            continue
        r = a.get_actor_rotation()
        ym = r.yaw % 90.0
        if abs(r.pitch) > 0.5 or abs(r.roll) > 0.5 or min(ym, 90.0 - ym) > 0.5:
            print("PENCERE_SAHNE UYARI eksen hizali degil, atlandi:", l)
            continue
        konum, olcek = a.get_actor_location(), a.get_actor_scale3d()
        kayit[a.get_name()] = {"loc": vek(konum), "scale": vek(olcek), "etiket": l}
        parcalar = [(bmin, bmax)]
        for h in carpan:
            yeni = []
            for p in parcalar:
                yeni.extend(kutu_cikar(p, h))
            parcalar = yeni
        parcalar = [p for p in parcalar if all(p[1][i] - p[0][i] > 0.2 for i in range(3))]
        if not parcalar:   # tamamen halkanin icinde: sakla (kayit geri almada olcegi/konumu duzeltir)
            a.modify()
            a.set_actor_scale3d(u.Vector(0.0001, 0.0001, 0.0001))
            kesilen += 1
            print("PENCERE_SAHNE gizlendi %s" % l)
            continue
        swap = abs(math.sin(math.radians(r.yaw))) > 0.5
        ps = [vek(o)[i] - vek(konum)[i] for i in range(3)]   # pivot ofseti (dunya)
        eboy = [bmax[i] - bmin[i] for i in range(3)]
        for k, (p0, p1) in enumerate(parcalar):
            boy = [p1[i] - p0[i] for i in range(3)]
            oran = [boy[i] / eboy[i] for i in range(3)]
            merkez = [(p0[i] + p1[i]) / 2.0 for i in range(3)]
            yer = [merkez[i] - ps[i] * oran[i] for i in range(3)]
            yo = [oran[1], oran[0], oran[2]] if swap else oran
            yeni_olcek = u.Vector(olcek.x * yo[0], olcek.y * yo[1], olcek.z * yo[2])
            if k == 0:
                p = a
                p.modify()
            else:
                p = s.duplicate_actor(a, None, u.Vector(0, 0, 0))
                p.set_actor_label("PNW_%s_%d" % (a.get_name(), k))
            p.set_actor_location(u.Vector(*yer), False, False)
            p.set_actor_scale3d(yeni_olcek)
        kesilen += 1
        print("PENCERE_SAHNE kesildi %s -> %d parca" % (l, len(parcalar)))
    json.dump(kayit, open(KAYIT, "w", encoding="utf-8"))

    # ---- pencere aktorleri
    def yukle(ad):
        return u.load_asset(PN + ad)
    kasa, k1, k2 = yukle("SM_Pencere_Kasa"), yukle("SM_Pencere_door_01"), yukle("SM_Pencere_door_02")
    sk, sa, sb = yukle("SM_PencereSabit_Kasa"), yukle("SM_PencereSabit_Kanat_A"), yukle("SM_PencereSabit_Kanat_B")
    th = yukle("SM_Pencere_Tahta")
    w = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    for et, dk, lat, z, tip in PENCERELER:
        c = DUVAR[dk]
        n = AX[c["ek"]]
        poz = [0.0, 0.0, z]
        poz[n] = c["yuz"]
        poz[1 - n] = lat
        konum = u.Vector(*poz)
        donus = u.Rotator(roll=0.0, pitch=0.0, yaw=c["yaw"])
        takim = [("Kasa", kasa if tip == "ac" else sk), ("K1", k1 if tip == "ac" else sa), ("K2", k2 if tip == "ac" else sb)]
        if tip == "tahta":
            takim.append(("Tahta", th))
        for ek, msh in takim:
            a = s.spawn_actor_from_class(u.StaticMeshActor, konum, donus)
            cm = a.static_mesh_component
            cm.set_static_mesh(msh)
            cm.set_mobility(u.ComponentMobility.STATIC)
            for i, slot in enumerate(msh.static_materials):
                if slot.material_interface:
                    cm.set_material(i, slot.material_interface)
            cm.set_lighting_channels(True, False, False)
            cm.set_collision_profile_name("BlockAll")
            a.set_actor_label("PN_%s_%s" % (et, ek))
            a.set_folder_path("DisMekan/Pencere")
    # ---- perdeler + ay isigi (04.12): tahtali pencerede yok; sabitlerin yarisi kapali perdeli (isiksiz), digerleri acik perdeli + ay isigi
    perde = {k: yukle(k) for k in ("SM_Perde_Sol", "SM_Perde_Sag", "SM_Perde_Kapali")}
    sabit_say = 0
    for et, dk, lat, z, tip in PENCERELER:
        if tip == "tahta":
            continue
        kapali = False
        if tip == "sabit":
            kapali = (sabit_say % 2 == 1)
            sabit_say += 1
        c = DUVAR[dk]
        n = AX[c["ek"]]
        poz = [0.0, 0.0, z]
        poz[n] = c["yuz"]
        poz[1 - n] = lat
        konum = u.Vector(*poz)
        donus = u.Rotator(roll=0.0, pitch=0.0, yaw=c["yaw"])
        for ek, ad in ((("PerdeK", "SM_Perde_Kapali"),) if kapali else (("PerdeSol", "SM_Perde_Sol"), ("PerdeSag", "SM_Perde_Sag"))):
            a = s.spawn_actor_from_class(u.StaticMeshActor, konum, donus)
            cm = a.static_mesh_component
            cm.set_static_mesh(perde[ad])
            cm.set_mobility(u.ComponentMobility.STATIC)
            for i, slot in enumerate(perde[ad].static_materials):
                if slot.material_interface:
                    cm.set_material(i, slot.material_interface)
            cm.set_lighting_channels(True, False, False)
            cm.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
            a.set_actor_label("PN_%s_%s" % (et, ek))
            a.set_folder_path("DisMekan/Pencere")
        if kapali:
            continue
        # ay isigi: golgesiz, soguk mavi, odanin icine bakar (pencere onu 16 cm iceride)
        ip = list(poz)
        ip[n] = c["yuz"] - c["isaret"] * 16.0
        ip[2] = z + 10.0
        yaw = {(0, 1): 180.0, (0, -1): 0.0, (1, 1): -90.0, (1, -1): 90.0}[(n, int(c["isaret"]))]
        isik = s.spawn_actor_from_class(u.SpotLight, u.Vector(*ip), u.Rotator(roll=0.0, pitch=-14.0, yaw=yaw))
        isik.root_component.set_mobility(u.ComponentMobility.MOVABLE)
        lc = isik.get_component_by_class(u.SpotLightComponent)
        lc.set_editor_property("intensity", 1.7 if tip == "ac" else 1.2)
        lc.set_editor_property("light_color", u.Color(150, 178, 255, 255))
        lc.set_editor_property("attenuation_radius", 420.0)
        lc.set_editor_property("inner_cone_angle", 18.0)
        lc.set_editor_property("outer_cone_angle", 58.0)
        lc.set_editor_property("source_radius", 6.0)
        lc.set_editor_property("cast_shadows", False)
        try:
            lc.set_editor_property("intensity_units", u.LightUnits.CANDELAS)
        except Exception:
            pass
        isik.set_editor_property("tags", [u.Name("AyIsigi"), u.Name("ElektrikDisi"), u.Name("FenerObjesi")])
        isik.set_actor_label("PN_%s_Ay" % et)
        isik.set_folder_path("DisMekan/Pencere")
    # oda tarafi bosluk (mobilya engeli): z orta, 90 cm iceri
    ign = [x for x in s.get_all_level_actors() if x.get_actor_label().startswith("PN_")]
    for et, dk, lat, z, tip in PENCERELER:
        c = DUVAR[dk]
        n = AX[c["ek"]]
        ic = [0.0, 0.0, z]
        ic[n] = c["yuz"] - c["isaret"] * 3.0
        ic[1 - n] = lat
        son = list(ic)
        son[n] = c["yuz"] - c["isaret"] * 90.0
        h = u.SystemLibrary.line_trace_single(w, u.Vector(*ic), u.Vector(*son), u.TraceTypeQuery.TRACE_TYPE_QUERY1, True, ign, u.DrawDebugTrace.NONE, True)
        print("PENCERE_SAHNE %-10s %-6s %s" % (et, tip, ("ENGEL: " + str(h.to_tuple()[9].get_actor_label())) if h else "onu acik"))
    print("PENCERE_SAHNE bitti, kesilen duvar:", kesilen)
except Exception:
    print("PENCERE_SAHNE HATA", traceback.format_exc())
