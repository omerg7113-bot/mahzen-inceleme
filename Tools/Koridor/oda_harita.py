"""Oda gecis analizi (17.11): oyuncu kapsulunu (r=34, boy 192, basamak 45) GERCEK carpisma sorgusuyla her hucreye koyar.
MCP'den: exec(open(r'<bu dosya>', encoding='utf-8').read()); harita('Cocuk'); darbogaz('Cocuk')
Hucre durumu: '.' rahat (r=45 sigar = >=90 cm)  ',' dar (r=34 sigar, r=45 sigmaz)  '#' gecilemez (engel harfi / '#')  '~' oda disi
Kat 1 zemini 350.5 (kat 2: +293). Kapilar (bp_kapi) ve cerceveleri sayilmaz (acilirlar).
"""
import heapq
import math
import unreal as u

ODALAR = {
    "Tapinak": (774, 1589, 3473, 4110),
    "Cocuk": (1918, 2408, 3306, 3618),
    "Mutfak": (-173, 515, 3332, 4046),
    "Salon": (67, 549, 1560, 3110),
}
ADIM = 10
R_DAR, R_RAHAT = 34.0, 45.0
ADIM_YUKSEKLIK = 46.0      # kapsul tabani: basamak yuksekligi (45) uzeri
KAPSUL_UST = 190.0         # kapsul tavani (boy 192)


def _dunya():
    return u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()


def _yoksay():
    s = u.get_editor_subsystem(u.EditorActorSubsystem)
    liste = []
    for a in s.get_all_level_actors():
        ad = a.get_class().get_name()
        if ad.startswith("bp_kap"):
            liste.append(a)
            continue
        c = a.get_component_by_class(u.StaticMeshComponent)
        if c and c.static_mesh and (c.static_mesh.get_name() == "Door" or "doorframe" in c.static_mesh.get_name().lower()):
            liste.append(a)
    return liste


def _tipler():
    return [u.ObjectTypeQuery.OBJECT_TYPE_QUERY1, u.ObjectTypeQuery.OBJECT_TYPE_QUERY2, u.ObjectTypeQuery.OBJECT_TYPE_QUERY4]


def _sorgu(w, x, y, kat_z, r, yoksay):
    alt = kat_z + ADIM_YUKSEKLIK
    yari = (KAPSUL_UST - ADIM_YUKSEKLIK) / 2.0
    pos = u.Vector(x, y, alt + yari)
    a = u.SystemLibrary.capsule_overlap_actors(w, pos, r, yari, _tipler(), u.StaticMeshActor, yoksay) or []
    # toplu (ISM) dekor aktorleri StaticMeshActor degildir: yalniz WorldStatic nesne turunde ikinci sorgu
    b = u.SystemLibrary.capsule_overlap_actors(w, pos, r, yari, [u.ObjectTypeQuery.OBJECT_TYPE_QUERY1], u.Actor, yoksay) or []
    for k in b:
        if k not in a and k.get_component_by_class(u.InstancedStaticMeshComponent):
            a.append(k)
    return a
def olc(oda, kat=1, kenar=40):
    """Dondurur: (nx, ny, gx0, gy0, durum[j][i], engelleyenler[j][i]); durum: 0 gecilemez 1 dar 2 rahat"""
    x0, x1, y0, y1 = ODALAR[oda]
    kat_z = 350.5 + (293 if kat == 2 else 0)
    w = _dunya()
    yoksay = _yoksay()
    gx0, gy0 = x0 - kenar, y0 - kenar
    nx, ny = int((x1 - x0 + 2 * kenar) / ADIM) + 1, int((y1 - y0 + 2 * kenar) / ADIM) + 1
    durum = [[0] * nx for _ in range(ny)]
    engel = [[None] * nx for _ in range(ny)]
    for j in range(ny):
        for i in range(nx):
            x, y = gx0 + i * ADIM, gy0 + j * ADIM
            a = _sorgu(w, x, y, kat_z, R_DAR, yoksay)
            if a:
                engel[j][i] = a
                continue
            b = _sorgu(w, x, y, kat_z, R_RAHAT, yoksay)
            durum[j][i] = 1 if b else 2
            if b:
                engel[j][i] = b
    return nx, ny, gx0, gy0, durum, engel


def _etiket(a):
    c = a.get_component_by_class(u.StaticMeshComponent)
    if c and c.static_mesh:
        return c.static_mesh.get_name()
    return a.get_class().get_name()


def harita(oda, kat=1, yaz=True):
    x0, x1, y0, y1 = ODALAR[oda]
    nx, ny, gx0, gy0, durum, engel = olc(oda, kat)
    harf = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
    lej, li = {}, 0
    sat = []
    for j in range(ny):
        s = ""
        for i in range(nx):
            x, y = gx0 + i * ADIM, gy0 + j * ADIM
            if durum[j][i] == 2:
                s += "."
            elif durum[j][i] == 1:
                s += ","
            else:
                a = _secim(engel[j][i])
                if a is None:
                    s += "#"
                else:
                    n = _etiket(a)
                    big = n.lower().startswith(("boolean", "cube", "sm_wall")) or "wall" in n.lower()
                    if big:
                        s += "#"
                    else:
                        if n not in lej:
                            lej[n] = harf[li % len(harf)]
                            li += 1
                        s += lej[n]
        sat.append(s)
    if yaz:
        rahat = sum(r.count(".") for r in sat)
        dar = sum(r.count(",") for r in sat)
        print("%s kat%d x %d..%d y %d..%d  hucre %d cm  rahat=%d dar=%d" % (oda, kat, x0, x1, y0, y1, ADIM, rahat, dar))
        print("lejant:", {v: k[:24] for k, v in lej.items()})
        for j, s in enumerate(sat):
            print("%4d %s" % (gy0 + j * ADIM, s))
    return sat, lej, (nx, ny, gx0, gy0, durum, engel)


def darbogaz(oda, kat=1, yaz=True, esik=45.0):
    """Kapidan her hucreye en genis yol (maximin). '!' = yol bir yerde 90 cm'den dar; 'x' = ulasilamaz.
    Donus: (dar_hucre, ulasilamaz, {daraltan_engel_etiketi: hucre_sayisi})"""
    x0, x1, y0, y1 = ODALAR[oda]
    sat, lej, (nx, ny, gx0, gy0, durum, engel) = harita(oda, kat, yaz=False)
    kat_z = 350.5 + (293 if kat == 2 else 0)
    s = u.get_editor_subsystem(u.EditorActorSubsystem)
    tohum = []
    for a in s.get_all_level_actors():
        if not a.get_class().get_name().startswith("bp_kap"):
            continue
        l = a.get_actor_location()
        if not (x0 - 60 <= l.x <= x1 + 60 and y0 - 60 <= l.y <= y1 + 60) or abs(l.z - kat_z) > 120:
            continue
        en = None
        for j in range(ny):
            for i in range(nx):
                if durum[j][i] > 0:
                    dd = math.hypot(gx0 + i * ADIM - l.x, gy0 + j * ADIM - l.y)
                    if en is None or dd < en[0]:
                        en = (dd, j, i)
        if en and en[0] < 160:
            tohum.append((en[1], en[2]))

    def gen(j, i):
        return 60.0 if durum[j][i] == 2 else (40.0 if durum[j][i] == 1 else 0.0)

    en_gen = {}
    pq = []
    for j, i in tohum:
        en_gen[(j, i)] = 60.0                # kapi esigi dar olabilir; odanin geri kalani olculur
        heapq.heappush(pq, (-60.0, j, i))
    while pq:
        g, j, i = heapq.heappop(pq)
        g = -g
        if en_gen.get((j, i), -1) > g:
            continue
        for dj, di in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            jj, ii = j + dj, i + di
            if 0 <= jj < ny and 0 <= ii < nx and durum[jj][ii] > 0:
                yeni = min(g, gen(jj, ii))
                if yeni > en_gen.get((jj, ii), -1):
                    en_gen[(jj, ii)] = yeni
                    heapq.heappush(pq, (-yeni, jj, ii))
    cikti = []
    dar = ulas = 0
    sayac = {}
    for j in range(ny):
        r = ""
        for i in range(nx):
            ch = sat[j][i]
            if durum[j][i] > 0:
                g = en_gen.get((j, i))
                if g is None:
                    r += "x"; ulas += 1
                elif g < esik and durum[j][i] == 2:   # yalniz rahat bos hucre: dar bir gecidin ARKASINDA kalmis alan
                    r += "!"; dar += 1
                    for dj in range(-4, 5):
                        for di in range(-4, 5):
                            jj, ii = j + dj, i + di
                            if 0 <= jj < ny and 0 <= ii < nx and engel[jj][ii]:
                                for a in engel[jj][ii]:
                                    n = a.get_actor_label()
                                    sayac[n] = sayac.get(n, 0) + 1
                else:
                    r += ch
            else:
                r += ch
        cikti.append(r)
    if yaz:
        print("%s kat%d darbogaz: tohum=%d dar(!)=%d ulasilamaz(x)=%d" % (oda, kat, len(tohum), dar, ulas))
        print("lejant:", {v: k[:24] for k, v in lej.items()})
        for j, r in enumerate(cikti):
            print("%4d %s" % (gy0 + j * ADIM, r))
    return dar, ulas, dict(sorted(sayac.items(), key=lambda kv: -kv[1])[:25])


def _duvar_mi(a):
    n = _etiket(a).lower()
    return n.startswith(("boolean", "cube", "plane", "sm_wall", "scene")) or "wall" in n


def _secim(liste):
    """Hucrede cakisan aktorlerden duvar olmayani tercih et; hepsi duvarsa None ('#')."""
    if not liste:
        return None
    for a in liste:
        if not _duvar_mi(a):
            return a
    return None
