"""Eşyaları PIE'de fizikle oturtup son konumlarını haritaya yazar (17.11).
Akış (editor acik):
  1) EDITOR dunyasinda:  exec(open(...).read()); ADAY = aday_sec()     -> aday adlari Saved/FizikAday.json
  2) PIE baslat, ~20 sn bekle; PIE'de:  exec(open(...).read()); baslat()   (fizigi acar, ilk konumlari kaydeder)
  3) ~8 sn bekle; PIE'de: bitir()  -> Saved/FizikSonuc.json (hareket olcumu)
  4) PIE'yi durdur; EDITOR'de: uygula()  -> yedek Saved/FizikYedek.json + guvenli olanlari yazar + kaydeder
  Geri alma: geri_al()
"""
import json
import re
import unreal as u

PROJE = u.SystemLibrary.get_project_directory() + "Saved/"
ADAY_J, ILK_J, SONUC_J, YEDEK_J = PROJE + "FizikAday.json", PROJE + "FizikIlk.json", PROJE + "FizikSonuc.json", PROJE + "FizikYedek.json"

YASAK = re.compile(r"wall|floor|ceiling|door|rug|carpet|duvar|zemin|tavan|hali|decal|stair|merdiven|cube|plane|beam|pillar|column|arch|cobweb|orumcek|spider", re.I)
PARCA = re.compile(r"_drawer_|_door_|_lid|_top$|door\d|_govde|_Govde", re.I)
ASILI = re.compile(r"lamp|lantern|chandelier|picture|frame|clock|mirror|sconce|chain|banner|painting|tablo|hang|fener|poster|sign|vent|pipe|curtain|hook|rack|sphere|torch|candelabra|skeleton|skull|bone|rope|cloth|paper|blood|note|sticky|notepad", re.I)
MOBILYA = re.compile(r"bed|desk|table|cabinet|shelf|bookcase|bookshelf|sofa|couch|counter|stove|kitchen|^k_|sink|fridge|locker|commode|console|wardrobe|dresser|stand|crate|chest|barrel|sandik|dolap|banyo|tv_|bath|toilet|mirror|piano", re.I)


def _s():
    return u.get_editor_subsystem(u.EditorActorSubsystem)


def _dunya_editor():
    return u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()


def _temas(w, o, e, a):
    """Yan/ust yuzlerde 4 cm icinde baska yuzey: duvara/tavana monteli (oturtulmaz)."""
    for d, ex in ((u.Vector(1, 0, 0), e.x), (u.Vector(-1, 0, 0), e.x), (u.Vector(0, 1, 0), e.y), (u.Vector(0, -1, 0), e.y), (u.Vector(0, 0, 1), e.z)):
        p = o + d * (ex - 1.0)
        if u.SystemLibrary.line_trace_single(w, p, p + d * 4.0, u.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [a], u.DrawDebugTrace.NONE, True):
            return True
    return False


def _alt_bosluk(w, o, e, a):
    """En alt noktalarin asagidaki ilk yuzeye uzakligi (cm); yuzey yoksa None."""
    en = None
    for dx, dy in ((0, 0), (.7, .7), (.7, -.7), (-.7, .7), (-.7, -.7)):
        p = u.Vector(o.x + e.x * dx, o.y + e.y * dy, o.z - e.z + 1.0)
        r = u.SystemLibrary.line_trace_single(w, p, p - u.Vector(0, 0, 400), u.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [a], u.DrawDebugTrace.NONE, True)
        if r:
            d = r.to_tuple()[3] - 1.0
            en = d if en is None else min(en, d)
    return en


def _sekil_sayisi(s):
    bs = s.get_editor_property("body_setup")
    if not bs:
        return 0
    g = bs.get_editor_property("agg_geom")
    return len(g.get_editor_property("convex_elems")) + len(g.get_editor_property("box_elems")) + len(g.get_editor_property("sphere_elems")) + len(g.get_editor_property("sphyl_elems"))


def aday_sec():
    w = _dunya_editor()
    ada, elenen = [], {"sekil_yok": 0, "asili": 0, "mobilya": 0, "yapi": 0, "temas": 0, "buyuk": 0}
    for a in _s().get_all_level_actors():
        if not isinstance(a, u.StaticMeshActor):
            continue
        c = a.static_mesh_component
        s = c.static_mesh
        if not s:
            continue
        n = s.get_name()
        lab = a.get_actor_label()
        if YASAK.search(n) or YASAK.search(lab) or PARCA.search(n) or PARCA.search(lab):
            elenen["yapi"] += 1
            continue
        o, e, _ = u.SystemLibrary.get_component_bounds(c)
        if max(e.x, e.y, e.z) * 2 > 160 or min(e.x, e.y, e.z) * 2 < 0.8:
            elenen["buyuk"] += 1
            continue
        if ASILI.search(n) or ASILI.search(lab):
            elenen["asili"] += 1
            continue
        if MOBILYA.search(n) or MOBILYA.search(lab):
            elenen["mobilya"] += 1
            continue
        if c.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION or _sekil_sayisi(s) == 0:
            elenen["sekil_yok"] += 1
            continue
        if (_alt_bosluk(w, o, e, a) is None or _alt_bosluk(w, o, e, a) > 3.0) and _temas(w, o, e, a):
            elenen["temas"] += 1   # altindan desteksiz + yan/ust temasli = duvara/tavana monteli
            continue
        ada.append(a.get_name())
    json.dump(ada, open(ADAY_J, "w"))
    print("FIZIK aday", len(ada), "elenen", elenen)
    return ada


# --- PIE tarafi ------------------------------------------------------------
def _pie_dunya():
    return u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()


def baslat():
    w = _pie_dunya()
    ada = set(json.load(open(ADAY_J)))
    ilk = {}
    n = 0
    u.GameplayStatics.set_global_time_dilation(w, 1.0)
    for a in u.GameplayStatics.get_all_actors_of_class(w, u.StaticMeshActor):
        if a.get_name() not in ada:
            continue
        c = a.static_mesh_component
        t = a.get_actor_transform()
        ilk[a.get_name()] = [t.translation.x, t.translation.y, t.translation.z, t.rotation.rotator().roll, t.rotation.rotator().pitch, t.rotation.rotator().yaw]
        try:
            c.set_mobility(u.ComponentMobility.MOVABLE)
            c.set_linear_damping(1.5)
            c.set_angular_damping(4.0)
            try:
                c.body_instance.set_editor_property("max_depenetration_velocity", 60.0)
            except Exception:
                pass
            c.set_simulate_physics(True)
            n += 1
        except Exception as ex:
            print("HATA", a.get_name(), ex)
    json.dump(ilk, open(ILK_J, "w"))
    print("FIZIK PIE: %d eşya fiziğe alındı" % n)


def bitir():
    w = _pie_dunya()
    ilk = json.load(open(ILK_J))
    sonuc = {}
    for a in u.GameplayStatics.get_all_actors_of_class(w, u.StaticMeshActor):
        k = a.get_name()
        if k not in ilk:
            continue
        t = a.get_actor_transform()
        r = t.rotation.rotator()
        sonuc[k] = {"ilk": ilk[k], "son": [t.translation.x, t.translation.y, t.translation.z, r.roll, r.pitch, r.yaw],
                    "etiket": a.get_actor_label(), "mesh": a.static_mesh_component.static_mesh.get_name()}
    json.dump(sonuc, open(SONUC_J, "w"))
    print("FIZIK PIE: %d sonuc yazildi" % len(sonuc))


# --- editor tarafi ---------------------------------------------------------
def _aci_fark(a, b):
    d = (a - b + 180.0) % 360.0 - 180.0
    return abs(d)


def uygula(maks_yatay=45.0, maks_dusme=150.0, maks_yukselme=25.0, maks_aci=30.0, kuru=False):
    sonuc = json.load(open(SONUC_J))
    yedek, uygulanan, ret = [], [], []
    ad2a = {a.get_name(): a for a in _s().get_all_level_actors() if isinstance(a, u.StaticMeshActor)}
    for k, v in sonuc.items():
        i, s = v["ilk"], v["son"]
        dxy = ((s[0] - i[0]) ** 2 + (s[1] - i[1]) ** 2) ** 0.5
        dz = s[2] - i[2]
        aci = max(_aci_fark(s[3], i[3]), _aci_fark(s[4], i[4]), _aci_fark(s[5], i[5]))
        if dxy < 0.6 and abs(dz) < 0.6 and aci < 1.0:
            continue   # zaten oturuyordu
        neden = None
        if dxy > maks_yatay:
            neden = "yatay %.0f" % dxy
        elif dz < -maks_dusme:
            neden = "dusme %.0f" % -dz
        elif dz > maks_yukselme:
            neden = "yukselme %.0f" % dz
        elif aci > maks_aci:
            neden = "devrildi %.0f derece" % aci
        if neden:
            ret.append((v["etiket"], v["mesh"], neden))
            continue
        uygulanan.append((k, v, dxy, dz, aci))
    print("FIZIK: degisen %d, reddedilen %d" % (len(uygulanan), len(ret)))
    for r in ret[:25]:
        print("  RED", r)
    if kuru:
        for k, v, dxy, dz, aci in sorted(uygulanan, key=lambda x: -abs(x[3]))[:25]:
            print("  UYG %-34s dz %6.1f yatay %5.1f aci %4.1f" % (v["etiket"][:34], dz, dxy, aci))
        return
    for k, v, dxy, dz, aci in uygulanan:
        a = ad2a.get(k)
        if not a:
            continue
        l, r = a.get_actor_location(), a.get_actor_rotation()
        yedek.append({"ad": k, "konum": [l.x, l.y, l.z], "donus": [r.roll, r.pitch, r.yaw]})
        s = v["son"]
        a.modify()
        a.set_actor_location_and_rotation(u.Vector(s[0], s[1], s[2]), u.Rotator(s[3], s[4], s[5]), False, False)
    json.dump(yedek, open(YEDEK_J, "w"))
    u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    print("FIZIK: %d eşya yazildi, yedek %s" % (len(yedek), YEDEK_J))


def geri_al():
    y = json.load(open(YEDEK_J))
    ad2a = {a.get_name(): a for a in _s().get_all_level_actors() if isinstance(a, u.StaticMeshActor)}
    for k in y:
        a = ad2a.get(k["ad"])
        if a:
            a.set_actor_location_and_rotation(u.Vector(*k["konum"]), u.Rotator(k["donus"][0], k["donus"][1], k["donus"][2]), False, False)
    u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    print("FIZIK: geri alindi", len(y))
