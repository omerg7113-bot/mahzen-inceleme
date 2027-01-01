"""Anahtar/kapi/kasa/muhur sistemi denetimi (EDITORDE calisir, salt okunur). Navmesh editor dunyasinda sorgulanir.
  BOLUM = 1..4  (30 sn zaman asimi icin parcali)
  1 = kapi tablosu + oda kutulari + oda-oda kapi testi (C++ KapiGrafi kurali) + anahtar/muhur adi eslesmesi
  2 = kapi iki yaninin navmesh erisimi (oda tarafi icinden, koridor tarafi basliangictan)
  3 = anahtar nokta gruplari (AnahtarKatman|N): kapasite + erisim (grup 1 baslangictan serbest mi, oda gruplari odada mi)
  4 = dagitici algoritmasinin Python kopyasi: N tohum, yerlestirilemeyen/kilitli var mi
Sonuc metni Saved/anahtar_denetim_<bolum>.txt"""
import json, math, random, re, traceback
import unreal as u

try: BOLUM
except NameError: BOLUM = 1
EAS = u.get_editor_subsystem(u.EditorActorSubsystem)
W = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
PROJE = u.SystemLibrary.get_project_directory().replace(chr(92), '/')
NAV = u.NavigationSystemV1
BASLA = (1453.0, 2090.0, 358.0)
ODA_AD = {'depo': 'Depo', 'kütüphane': 'Kutuphane', 'lavabo': 'Lavabo', 'merdiven': 'Merdiven', 'mutfak': 'Mutfak', 'ofis': 'Ofis', 'salon': 'Salon',
          'tapınak': 'Tapinak', 'yatak odası': 'Yatak', 'çocuk odası': 'Cocuk', 'güvenlik odası': 'Guvenlik'}
# GUNCEL oda ic kutulari (cm): ad -> (x0, y0, x1, y1); z'ler kata gore
KUTU = {'Depo': (80, 570, 555, 1300), 'Salon': (80, 1566, 540, 3107), 'Mutfak': (-163, 3367, 514, 4360), 'Kutuphane': (790, 2600, 1590, 3212),
        'Tapinak': (784, 3471, 1590, 4070), 'Cocuk': (1920, 3260, 2630, 3950), 'Yatak': (1895, 2205, 2560, 2990), 'Ofis': (1940, 1040, 2600, 1835),
        'Lavabo': (2040, 660, 2560, 910), 'Merdiven': (900, 488, 1881, 896), 'Guvenlik': (775, 900, 1645, 1845)}


def kat(z): return 1 if z < 620 else 2


def g(a, p, d='?'):
    try: return a.get_editor_property(p)
    except Exception: return d


def oda_of(ad):
    k = ad.lower()
    for s, o in ODA_AD.items():
        if s in k: return o
    return None


def ic(oda, x, y, pay=0.0):
    b = KUTU[oda]; return b[0] - pay <= x <= b[2] + pay and b[1] - pay <= y <= b[3] + pay


def oda_bul(x, y):
    for o in KUTU:
        if ic(o, x, y): return o
    return None


def yol(a, b):
    p = NAV.find_path_to_location_synchronously(W, u.Vector(*a), u.Vector(*b))
    if p is None or not p.is_valid() or len(p.path_points) == 0: return 'yok'
    sonu = p.path_points[len(p.path_points) - 1]
    return 'kismi' if p.is_partial() or (sonu - u.Vector(*b)).length() > 90 else 'tam'


def kapilar():
    r = []
    for a in EAS.get_all_level_actors():
        if a.get_class().get_name().startswith('bp_kap'):
            r.append(a)
    return r


def b1():
    out = []; sorun = []
    K = kapilar()
    out.append('KAPI SAYISI %d' % len(K))
    anah = {str(g(a, 'anahtarısmı')) for a in EAS.get_all_level_actors() if a.get_class().get_name().lower().startswith('bm_key')}
    muhur = {str(g(a, 'anahtarısmı')) for a in EAS.get_all_level_actors() if a.get_class().get_name().lower().startswith('neckale')}
    kasa_k = {str(g(a, 'gerekenanahtar')) for a in EAS.get_all_level_actors() if 'kasa' in a.get_class().get_name().lower()}
    out.append('anahtar %d, muhur %d, kasa %d' % (len(anah), len(muhur), len(kasa_k)))
    muhur_kap = set(); odakap = {}
    for a in K:
        gk = str(g(a, 'gerekenanahtar')); gm = str(g(a, 'GerekliMuhurAdi')); l = a.get_actor_location()
        if gk not in anah: sorun.append('KAPI %s: gerekenanahtar "%s" adli anahtar YOK' % (a.get_actor_label(), gk))
        if gm and gm not in muhur: sorun.append('KAPI %s: muhur "%s" adli neckale YOK' % (a.get_actor_label(), gm))
        if gm: muhur_kap.add(gm)
        if g(a, 'bMuhurlenmis') is True: sorun.append('KAPI %s: bMuhurlenmis=True (baslangicta muhurlu!)' % a.get_actor_label())
        # kapi hangi odanin? (anahtar adindan) ve konumu o odaya komsu mu
        o = oda_of(gk)
        odakap.setdefault((kat(l.z), o), []).append(a)
        if o and o in KUTU:
            c = a.get_actor_location(); f = a.get_actor_forward_vector(); n = math.hypot(f.x, f.y) or 1
            mx, my = c.x + f.x / n * 52, c.y + f.y / n * 52
            d = min(math.hypot(max(abs(mx + dx * 60 - (KUTU[o][0] + KUTU[o][2]) / 2) - (KUTU[o][2] - KUTU[o][0]) / 2, 0), max(abs(my + dy * 60 - (KUTU[o][1] + KUTU[o][3]) / 2) - (KUTU[o][3] - KUTU[o][1]) / 2, 0)) for dx, dy in ((0, 0), (1, 0), (-1, 0), (0, 1), (0, -1)))
            if d > 120: sorun.append('KAPI %s (%s): kapi odaya (%s) bitisik degil (mesafe %d)' % (a.get_actor_label(), gk, o, d))
    for m in muhur - muhur_kap: sorun.append('MUHUR "%s": hicbir kapida GerekliMuhurAdi olarak yok' % m)
    out.append('benzersiz muhur (kapilarda) %d / neckale %d' % (len(muhur_kap), len(muhur)))
    for (kt, o), L in sorted(odakap.items(), key=lambda x: (x[0][0], str(x[0][1]))): out.append('  kat%d %-10s kapi=%d %s' % (kt, o, len(L), [a.get_actor_label() for a in L]))
    # C++ KapiGrafi kurali: oda-oda kapi (kapi baska bir odanin kutusunun 60 cm icinde)
    oo = 0
    for a in K:
        o = oda_of(str(g(a, 'gerekenanahtar')))
        if not o: continue
        l = a.get_actor_location(); kt = kat(l.z)
        for o2 in KUTU:
            if o2 == o: continue
            b = KUTU[o2]
            dx = max(abs(l.x - (b[0] + b[2]) / 2) - (b[2] - b[0]) / 2, 0); dy = max(abs(l.y - (b[1] + b[3]) / 2) - (b[3] - b[1]) / 2, 0)
            if math.hypot(dx, dy) <= 60: oo += 1; sorun.append('ODA-ODA: %s (%s) kapisi %s kutusuna %d cm' % (a.get_actor_label(), o, o2, math.hypot(dx, dy)))
    out.append('ODA-ODA kapi (guncel kutularla): %d' % oo)
    # C++ KapiGrafi'nin gercek kurali: oda kutusu = kapilarin OdaMerkez/OdaYariBoyut'u (oda+kat basina ilk gecerli kapi)
    kut = {}
    for a in K:
        o = oda_of(str(g(a, 'gerekenanahtar'))); om = g(a, 'OdaMerkez'); oy = g(a, 'OdaYariBoyut'); kt = kat(a.get_actor_location().z)
        if o and om != '?' and oy.x > 1.0 and oy.y > 1.0 and (kt, o) not in kut: kut[(kt, o)] = (om.x, om.y, oy.x, oy.y)
    oo2 = 0
    for a in K:
        o = oda_of(str(g(a, 'gerekenanahtar')))
        if not o: continue
        l = a.get_actor_location(); kt = kat(l.z)
        for (k2, o2), (cx, cy, hx, hy) in kut.items():
            if k2 != kt or o2 == o: continue
            dx = max(abs(l.x - cx) - hx, 0); dy = max(abs(l.y - cy) - hy, 0)
            if math.hypot(dx, dy) <= 60: oo2 += 1; sorun.append('C++ ODA-ODA (kapi kutulari): %s (%s) -> %s kutusu %d cm' % (a.get_actor_label(), o, o2, math.hypot(dx, dy)))
    out.append('C++ kurali ile ODA-ODA kapi: %d (kutu sayisi %d)' % (oo2, len(kut)))
    # OdaMerkez/OdaYariBoyut guncel mi
    bayat = 0
    for a in K:
        o = oda_of(str(g(a, 'gerekenanahtar')))
        om = g(a, 'OdaMerkez'); oy = g(a, 'OdaYariBoyut')
        if o in KUTU and om != '?' and oy.x > 1:
            b = KUTU[o]; cx, cy = (b[0] + b[2]) / 2, (b[1] + b[3]) / 2
            if abs(om.x - cx) > 90 or abs(om.y - cy) > 90 or abs(oy.x - (b[2] - b[0]) / 2) > 90 or abs(oy.y - (b[3] - b[1]) / 2) > 90: bayat += 1
    out.append('OdaMerkez/OdaYariBoyut BAYAT kapi: %d' % bayat)
    return out, sorun


def yan_noktalar(a):
    c = a.get_actor_location(); f = a.get_actor_forward_vector(); n = math.hypot(f.x, f.y) or 1
    fx, fy = f.x / n, f.y / n
    mx, my = c.x + fx * 52, c.y + fy * 52
    zz = c.z + 8
    return (mx - fy * 110, my + fx * 110, zz), (mx + fy * 110, my - fx * 110, zz)


def b2():
    out = []; sorun = []
    for a in kapilar():
        s1, s2 = yan_noktalar(a); lab = a.get_actor_label(); gk = str(g(a, 'gerekenanahtar')); o = oda_of(gk)
        l = a.get_actor_location(); kt = kat(l.z)
        if kt == 2: continue                       # iki kat birebir ikiz: 1. kati sinamak yeter (2. kat navmesh'i ayri hesaplanabilir)
        r1 = yol(BASLA, s1); r2 = yol(BASLA, s2)
        in1 = oda_bul(s1[0], s1[1]) == o; in2 = oda_bul(s2[0], s2[1]) == o
        out.append('%-28s %-26s yan1(%s)=%s yan2(%s)=%s' % (lab, o, 'ODA' if in1 else 'kor', r1, 'ODA' if in2 else 'kor', r2))
        if o in KUTU and not (in1 or in2): sorun.append('KAPI %s: iki yani da %s odasi icinde degil' % (lab, o))
        if o in KUTU and in1 and in2: sorun.append('KAPI %s: iki yani da odanin icinde (kapi oda icinde?)' % lab)
        kor_taraf = r2 if in1 else r1
        if o in KUTU and (in1 != in2) and kor_taraf != 'tam': sorun.append('KAPI %s: koridor tarafi baslangictan erisilemiyor (%s)' % (lab, kor_taraf))
        oda_taraf_baslangictan = r1 if in1 else r2
        if o in KUTU and (in1 != in2) and oda_taraf_baslangictan == 'tam': sorun.append('KAPI %s: oda tarafi anahtarsiz erisilebilir (kapi bloklamiyor? bAcik/NavModifier)' % lab)
    return out, sorun


def noktalar():
    G = {}
    for a in EAS.get_all_level_actors():
        if a.get_class().get_name() == 'TargetPoint':
            for t in a.get_editor_property('tags'):
                s = str(t)
                if s.startswith('AnahtarKatman|'):
                    l = a.get_actor_location(); G.setdefault(int(s.split('|')[1]), []).append((l.x, l.y, l.z, a.get_actor_label()))
    return G


def b3():
    out = []; sorun = []
    G = noktalar()
    out.append('GRUPLAR ' + str({k: len(v) for k, v in sorted(G.items())}))
    # grup 1: baslangictan serbest
    ok = 0; kotu = []
    for x, y, z, ad in G.get(1, []):
        r = yol(BASLA, (x, y, z + 6))
        if r == 'tam': ok += 1
        else: kotu.append((ad, int(x), int(y), r))
    out.append('GRUP 1 (serbest): %d/%d baslangictan erisilebilir' % (ok, len(G.get(1, []))))
    if kotu: sorun.append('GRUP 1: %d nokta anahtarsiz ERISILEMIYOR: %s' % (len(kotu), kotu[:8]))
    # oda gruplari 101..110 (kat1) ve 111..120 (kat2): nokta ilgili odanin icinde mi
    SIRA = ['Depo', 'Kutuphane', 'Lavabo', 'Merdiven', 'Mutfak', 'Ofis', 'Salon', 'Tapinak', 'Yatak', 'Cocuk']
    for gi, k0 in ((101, 1), (111, 2)):
        for i, o in enumerate(SIRA):
            L = G.get(gi + i, []); dis = [(ad, int(x), int(y)) for x, y, z, ad in L if not ic(o, x, y, 20)]
            out.append('  grup %d (kat%d %s): %d nokta, odanin disinda %d' % (gi + i, k0, o, len(L), len(dis)))
            if len(L) < 3: sorun.append('GRUP %d (%s kat%d): yalniz %d nokta (kasa+anahtar icin az)' % (gi + i, o, k0, len(L)))
            if dis: sorun.append('GRUP %d (%s kat%d): %d nokta odanin DISINDA: %s' % (gi + i, o, k0, len(dis), dis[:5]))
    for gi in (121, 122, 5, 2, 3, 4):
        if gi in G: out.append('  grup %d: %d nokta (konum ornek %s)' % (gi, len(G[gi]), [(int(x), int(y)) for x, y, z, ad in G[gi][:2]]))
    return out, sorun


def b4():
    """Dagitici algoritmasinin Python kopyasi (KapiGrafi: tum oda kapilari koridora acilir; 2. kat icin iki merdiven anahtari)."""
    out = []; sorun = []
    G = noktalar()
    kap = {i: len(G.get(i, [])) for i in G}
    SIRA = ['Depo', 'Kutuphane', 'Lavabo', 'Merdiven', 'Mutfak', 'Ofis', 'Salon', 'Tapinak', 'Yatak', 'Cocuk']
    odalar = SIRA
    bitmez = 0; yer_yok = 0; N = 3000
    for tohum in range(N):
        rnd = random.Random(tohum)
        kul = {}; var = {(k, o): False for k in (0, 1) for o in odalar}
        kalan = [(k, o) for k in (0, 1) for o in odalar]
        yer = {}
        erisil = lambda: {(k, o): (var[(k, o)]) for k in (0, 1) for o in odalar}
        def odalar_acik():
            # koridor-1 serbest; her oda kendi anahtariyla; 2. kat koridoru icin iki merdiven anahtari (kat1 merdiven odasi acik olmali)
            a = {}
            for k in (0, 1):
                for o in odalar:
                    a[(k, o)] = var[(k, o)] and (k == 0 or (var[(0, 'Merdiven')] and var[(1, 'Merdiven')]))
            return a
        basarisiz = False
        while kalan:
            ac = odalar_acik(); havuz = []
            if kap.get(1, 0) - kul.get(1, 0) > 1: havuz.append((1, 0))
            for k in (0, 1):
                for i, o in enumerate(odalar):
                    gno = (101 if k == 0 else 111) + i
                    if ac[(k, o)] and kap.get(gno, 0) - kul.get(gno, 0) > 1: havuz.append((gno, k))
            if not havuz: yer_yok += 1; basarisiz = True; break
            rnd.shuffle(kalan)
            sec = None
            for (k, o) in kalan:
                uygun = [h for h in havuz if not (k == 0 and o == 'Merdiven' and h[1] != 0)]
                if uygun: sec = ((k, o), rnd.choice(uygun)); break
            if sec is None: yer_yok += 1; basarisiz = True; break
            (k, o), h = sec; kul[h[0]] = kul.get(h[0], 0) + 1; var[(k, o)] = True; kalan.remove((k, o))
        if basarisiz: continue
        if not all(var.values()): bitmez += 1
    out.append('3000 tohum: yerlestirilemeyen %d, bitirilemez %d' % (yer_yok, bitmez))
    if yer_yok or bitmez: sorun.append('DAGITIM: %d yerlestirilemedi, %d bitirilemez' % (yer_yok, bitmez))
    return out, sorun


try:
    o, s = {1: b1, 2: b2, 3: b3, 4: b4}[BOLUM]()
    metin = '\n'.join(['=== BOLUM %d ===' % BOLUM] + o + ['--- SORUNLAR (%d) ---' % len(s)] + (s if s else ['yok']))
    print(metin); open(PROJE + 'Saved/anahtar_denetim_%d.txt' % BOLUM, 'w', encoding='utf-8').write(metin)
except Exception:
    traceback.print_exc()
