"""Oda/koridor temizligi (17.11): kullanici "karakter sikisiyor, gereksiz esyalari sil, gecis ac" dedi.
MCP'den: exec(open(r'<bu dosya>', encoding='utf-8').read()); plan = kuru_calistir(); uygula(plan)
Her silinen aktor Saved/OdaTemizlik_yedek_17_11.json'a yedeklenir (geri yukleme: geri_yukle()).
Kat 2 ikizi: ayni mesh + ayni XY + z+293.
"""
import json
import re
import unreal as u

FZ = 350.5
YEDEK = u.SystemLibrary.get_project_directory() + "Saved/OdaTemizlik_yedek_17_11.json"
ODALAR = {
    "Tapinak": (774, 1589, 3473, 4110),
    "Cocuk": (1918, 2408, 3306, 3618),
    "Mutfak": (-173, 515, 3332, 4046),
    "Salon": (67, 549, 1560, 3110),
}


def _s():
    return u.get_editor_subsystem(u.EditorActorSubsystem)


def _mesh(a):
    c = a.get_component_by_class(u.StaticMeshComponent)
    return c.static_mesh.get_name() if c and c.static_mesh else ""


def _sinir(a):
    c = a.get_component_by_class(u.StaticMeshComponent)
    if not c or not c.static_mesh:
        return None
    o, e, _ = u.SystemLibrary.get_component_bounds(c)
    return o, e


def _odada(a, oda, pay=25):
    sb = _sinir(a)
    if not sb:
        return False
    o, _ = sb
    x0, x1, y0, y1 = ODALAR[oda]
    return x0 - pay <= o.x <= x1 + pay and y0 - pay <= o.y <= y1 + pay


def _alt(a):
    sb = _sinir(a)
    z = sb[0].z - sb[1].z
    return z - (350.5 if sb[0].z < 600 else 643.8)


def _kat1(a):
    sb = _sinir(a)
    return bool(sb)   # artik iki kati da kapsar


def _ikiz(a, tum):
    """kat-1 aktorunun kat-2 ikizi (ayni mesh, ayni XY, z+293)."""
    sb = _sinir(a)
    if not sb:
        return None
    o, _ = sb
    m = _mesh(a)
    for b in tum:
        if b is a or _mesh(b) != m:
            continue
        sb2 = _sinir(b)
        if sb2 and abs(sb2[0].x - o.x) < 3 and abs(sb2[0].y - o.y) < 3 and abs(sb2[0].z - (o.z + 293)) < 4:
            return b
    return None


def secim(tum):
    """(silinecek_aktor, neden) listesi (yalniz kat-1; ikizleri uygula() ekler)."""
    kural = []
    L = lambda a: a.get_actor_label()

    def al(neden, f):
        for a in tum:
            if isinstance(a, u.StaticMeshActor) and _kat1(a) and f(a):
                kural.append((a, neden))

    # --- Cocuk odasi
    al("Cocuk: ortadaki okul sirasi/sandalyesi", lambda a: re.fullmatch(r"Dekor_Cocuk_(Sira1|Sira2|Sandalye1)(_2)?", L(a)) is not None)
    al("Cocuk: bas hizasinda sarkan fener/zincir", lambda a: _odada(a, "Cocuk") and L(a).startswith("Dk_Mahzen_TavanDekor") and _alt(a) < 190 and ("Lantern" in _mesh(a) or "Chain" in _mesh(a)))
    # --- Tapinak yer dagiligi
    al("Tapinak: yerdeki mum/kagit/kafatasi/iskelet", lambda a: re.match(r"Dk_Tap_(Eriyik|Mum|Kagit|Kafa|Iskelet)", L(a)) is not None)
    al("Tapinak: yerdeki vazo", lambda a: re.fullmatch(r"Dekor_Tapinak_Vazo[12](_2)?", L(a)) is not None)
    # --- Mutfak yer dagiligi
    al("Mutfak: yerdeki sandik/sandalye/kova/supurge/fare", lambda a: re.match(r"Dk_Mut_(Kasa\d|Sandalye\d|Kova|Supurge|Fare)", L(a)) is not None)
    al("Mutfak: sarkan zincir", lambda a: _odada(a, "Mutfak") and "Torture_Devices_Chain" in _mesh(a))
    # --- Salon
    al("Salon: masa ortusu (masayi 60 cm'e kadar daraltiyor)", lambda a: L(a) in ("Dekor_Salon_YemekMasasi_ortu", "Dekor_Salon_YemekMasasi_2_ortu"))
    # --- Koridor / genel
    al("Koridor: devrilen/duran varil-sandik-sandalye", lambda a: L(a).startswith("Dk_Devrilir_"))
    al("Koridor: yerdeki salincakli sandalye", lambda a: L(a).startswith("Dk_Koridor_TEHLIKELI_"))
    al("Koridor: yerdeki yemek sandalyesi", lambda a: L(a).startswith("Dk_Koridor_ANA_H") and "dining_chair" in _mesh(a))
    al("Koridor: yerdeki fener", lambda a: L(a).startswith("Dk_Koridor_SERVIS_D") and _mesh(a) == "Lantern_01")
    al("Koridor/oda: bas hizasinda sarkan zincir", lambda a: "Torture_Devices_Chain" in _mesh(a) and _alt(a) < 190 and _alt(a) > 20)
    al("Koridor: bas hizasina sarkan sanayi lambasi govdesi", lambda a: "hanging_industrial_lamp" in _mesh(a) and _alt(a) < 190 and not _odada(a, "Mutfak"))
    # ISM (toplu) sandalyeler: aktor tek, iki kati da icerir
    for a in tum:
        if a.get_actor_label() == "Dekor_ISM_Salon_dining_chair_02_2k":
            kural.append((a, "Salon: dagilmis yemek sandalyeleri (ISM, iki kat)"))
    # tekrarlari ayikla
    gor, son = set(), []
    for a, n in kural:
        if a.get_name() not in gor:
            gor.add(a.get_name())
            son.append((a, n))
    return son


def tasima(tum):
    """Tapinak altar masasi grubunu dolaptan uzaklastir. (aktor, delta) listesi (kat-1 + ikizleri)."""
    masa = next((a for a in tum if a.get_actor_label() == "Tapinak_SunakMasasi"), None)
    if not masa:
        return []
    o, e = _sinir(masa)
    taban = o.z - e.z
    ust = o.z + e.z
    x0, x1, y0, y1 = o.x - e.x - 20, o.x + e.x + 20, o.y - e.y - 15, o.y + e.y + 15
    grup = []
    for a in tum:
        if a is masa or not _kat1(a):
            continue
        sb = _sinir(a)
        if not sb:
            continue
        ao, ae = sb
        if x0 <= ao.x <= x1 and y0 <= ao.y <= y1 and (ao.z - ae.z) >= ust - 8:
            grup.append(a)          # masanin ustundeki + masanin ustunde asili her sey
    return [masa] + grup


def kuru_calistir():
    tum = _s().get_all_level_actors()
    sec = secim(tum)
    ozet = {}
    toplam = 0
    for a, n in sec:
        ozet.setdefault(n, []).append(a.get_actor_label())
    for n, l in ozet.items():
        print("%-62s kat1: %3d  %s" % (n, len(l), ", ".join(sorted(l))[:110]))
    tm = tasima(tum)
    print("TASINACAK (altar masasi grubu, -Y 130): %d aktor: %s" % (len(tm), ", ".join(a.get_actor_label()[:22] for a in tm)))
    return sec


def _yedek_kaydi(a):
    c = a.get_component_by_class(u.StaticMeshComponent)
    k = {"etiket": a.get_actor_label(), "sinif": a.get_class().get_path_name(), "klasor": str(a.get_folder_path())}
    if c and c.static_mesh and type(c).__name__ == "StaticMeshComponent":
        l, r, sc = a.get_actor_location(), a.get_actor_rotation(), a.get_actor_scale3d()
        k.update({
            "tur": "StaticMeshActor",
            "mesh": c.static_mesh.get_path_name(),
            "konum": [l.x, l.y, l.z], "donus": [r.roll, r.pitch, r.yaw], "olcek": [sc.x, sc.y, sc.z],
            "materyaller": [(c.get_material(i).get_path_name() if c.get_material(i) else None) for i in range(c.get_num_materials())],
            "hareket": c.mobility.name,
        })
    else:
        ism = a.get_component_by_class(u.InstancedStaticMeshComponent)
        if ism and ism.static_mesh:
            k.update({
                "tur": "ISM",
                "mesh": ism.static_mesh.get_path_name(),
                "materyaller": [(ism.get_material(i).get_path_name() if ism.get_material(i) else None) for i in range(ism.get_num_materials())],
                "ornekler": [[ism.get_instance_transform(i, True).translation.x, ism.get_instance_transform(i, True).translation.y,
                              ism.get_instance_transform(i, True).translation.z,
                              ism.get_instance_transform(i, True).rotation.rotator().yaw] for i in range(ism.get_instance_count())],
            })
    return k


def uygula(sec, tasi=True):
    tum = _s().get_all_level_actors()
    silinecek = []
    gor = set()
    for a, n in sec:
        for b in (a, _ikiz(a, tum)):
            if b and b.get_name() not in gor:
                gor.add(b.get_name())
                silinecek.append((b, n))
    import os
    yedek = json.load(open(YEDEK, encoding="utf-8")) if os.path.exists(YEDEK) else {"silinen": [], "tasinan": []}   # onceki turlarin yedegi korunur
    for a, n in silinecek:
        k = _yedek_kaydi(a)
        k["neden"] = n
        yedek["silinen"].append(k)
    tm = tasima(tum) if tasi else []
    hepsi = []
    gor2 = set()
    for a in tm:
        for b in (a, _ikiz(a, tum)):
            if b and b.get_name() not in gor2:
                gor2.add(b.get_name())
                hepsi.append(b)
    for a in hepsi:
        l = a.get_actor_location()
        yedek["tasinan"].append({"etiket": a.get_actor_label(), "ad": a.get_name(), "eski": [l.x, l.y, l.z]})
    json.dump(yedek, open(YEDEK, "w", encoding="utf-8"), ensure_ascii=False, indent=1)
    print("yedek yazildi:", YEDEK, "silinen", len(yedek["silinen"]), "tasinan", len(yedek["tasinan"]))
    for a in hepsi:
        a.modify()
        a.set_actor_location(a.get_actor_location() + u.Vector(0, -130, 0), False, False)
    sil = [a for a, _ in silinecek]
    _s().destroy_actors(sil) if hasattr(_s(), "destroy_actors") else [_s().destroy_actor(a) for a in sil]
    print("silindi", len(sil), "tasindi", len(hepsi))
    u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    print("kaydedildi")


def geri_yukle():
    y = json.load(open(YEDEK, encoding="utf-8"))
    s = _s()
    n = 0
    for k in y["silinen"]:
        if k.get("tur") != "StaticMeshActor":
            print("ISM geri yuklenmedi (elle):", k["etiket"])
            continue
        a = s.spawn_actor_from_class(u.StaticMeshActor, u.Vector(*k["konum"]), u.Rotator(k["donus"][1], k["donus"][2], k["donus"][0]))
        a.set_actor_scale3d(u.Vector(*k["olcek"]))
        a.static_mesh_component.set_static_mesh(u.load_asset(k["mesh"]))
        for i, m in enumerate(k["materyaller"]):
            if m:
                a.static_mesh_component.set_material(i, u.load_asset(m))
        a.set_actor_label(k["etiket"])
        n += 1
    for t in y["tasinan"]:
        for a in s.get_all_level_actors():
            if a.get_name() == t["ad"]:
                a.set_actor_location(u.Vector(*t["eski"]), False, False)
    print("geri yuklendi", n)
