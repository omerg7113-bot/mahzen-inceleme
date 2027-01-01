"""Havada asili kalan ve ic ice gecen eşya analizi (17.11). Editor ACIK, PIE KAPALI iken MCP'den:
  exec(open(r'<bu dosya>', encoding='utf-8').read()); sonuc = analiz()
Salt okur: hicbir sey degistirmez. Kat bilgisi: z<600 kat1, digeri kat2.
"""
import re
import unreal as u

YASAK_AD = re.compile(r"wall|floor|ceiling|door|doorframe|rug|carpet|duvar|zemin|tavan|hali|decal|stair|merdiven|cube|plane|beam|pillar|column|arch", re.I)
PARCA_AD = re.compile(r"_drawer_|_door_|_lid|_top$|door\d", re.I)
DUVAR_ASILI = re.compile(r"lamp|lantern|chandelier|picture|frame|clock|shelf|cabinet|mirror|sconce|chain|banner|painting|tablo|hang|wall|fener|tv|poster|sign|vent|pipe", re.I)


def _s():
    return u.get_editor_subsystem(u.EditorActorSubsystem)


def adaylar():
    out = []
    for a in _s().get_all_level_actors():
        if not isinstance(a, u.StaticMeshActor):
            continue
        c = a.static_mesh_component
        if not c.static_mesh:
            continue
        n = c.static_mesh.get_name()
        o, e, _ = u.SystemLibrary.get_component_bounds(c)
        boy = (e.x * 2, e.y * 2, e.z * 2)
        if max(boy) > 420 or min(boy) < 1.0 or YASAK_AD.search(n) or YASAK_AD.search(a.get_actor_label()):
            continue
        out.append((a, n, o, e))
    return out


def _iz(w, bas, son, yoksay):
    return u.SystemLibrary.line_trace_single(w, bas, son, u.TraceTypeQuery.TRACE_TYPE_QUERY1, False, yoksay, u.DrawDebugTrace.NONE, True)


def analiz(limit=40):
    w = u.EditorLevelLibrary.get_editor_world()
    havada, ic_ice = [], []
    adlar = adaylar()
    print("aday", len(adlar))
    for a, n, o, e in adlar:
        yoksay = [a]
        g = _gap(w, o, e, yoksay)
        if g is None:
            continue
        if g > 2.5 and not _temas(w, o, e, yoksay) and not DUVAR_ASILI.search(n):
            havada.append((g, n, a.get_actor_label(), round(o.x), round(o.y), round(o.z)))
    havada.sort(reverse=True)
    print("HAVADA (asili sayilan, gap>2.5cm, yan/ust temas yok):", len(havada))
    for r in havada[:limit]:
        print("  gap %5.1f  %-34s %-30s (%d,%d,%d)" % r)
    return {"havada": havada}


def _gap(w, o, e, yoksay):
    alt = o.z - e.z
    en = None
    for dx, dy in ((0, 0), (.7, .7), (.7, -.7), (-.7, .7), (-.7, -.7)):
        p = u.Vector(o.x + e.x * dx, o.y + e.y * dy, alt + 1.0)
        r = u.SystemLibrary.line_trace_single(w, p, p - u.Vector(0, 0, 300), u.TraceTypeQuery.TRACE_TYPE_QUERY1, False, yoksay, u.DrawDebugTrace.NONE, True)
        if r:
            d = r.to_tuple()[3] - 1.0
            en = d if en is None else min(en, d)
    return en


def _temas(w, o, e, yoksay):
    """Yan / ust yuzlerde 3 cm icinde baska yuzey var mi (duvara/tavana monteli)."""
    for d, ex in ((u.Vector(1, 0, 0), e.x), (u.Vector(-1, 0, 0), e.x), (u.Vector(0, 1, 0), e.y), (u.Vector(0, -1, 0), e.y), (u.Vector(0, 0, 1), e.z)):
        p = o + d * (ex - 1.0)
        r = u.SystemLibrary.line_trace_single(w, p, p + d * 4.0, u.TraceTypeQuery.TRACE_TYPE_QUERY1, False, yoksay, u.DrawDebugTrace.NONE, True)
        if r:
            return True
    return False
