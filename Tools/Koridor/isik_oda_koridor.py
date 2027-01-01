"""Her oda/kat'ta 1 isik birak; koridorlardaki tavan nesneleri (avize vb.) ve isiklarin %40'ini kaldir. EDITORDE calisir.
  DRY = True/False; exec(open(PR + 'Tools/Koridor/isik_oda_koridor.py', encoding='utf-8-sig').read())
Oda: kalan isik onceligi Dk_Yesil > golgeli orijinal > orijinal > diger; odaya merkezce en yakin. Ekran/Kasa/CCTV (Gv_) isiklari odada sayilmaz, silinmez.
Koridor: tavan nesne kumeleri (orumcek agi ve kirik floresan haric) ve isiklar en-uzak-nokta ornekleme ile %40 seyrelir (homojen).
Silinen orijinaller Saved/IsikSilKayit3.json."""
import json, math, traceback
import unreal as u

try: DRY
except NameError: DRY = True
try: KORIDOR_AZALT
except NameError: KORIDOR_AZALT = 0.40
EAS = u.get_editor_subsystem(u.EditorActorSubsystem)
PROJE = u.SystemLibrary.get_project_directory().replace(chr(92), '/')
ODALAR = [('Merdiven', (900, 488, 1881, 896)), ('Guvenlik', (775, 900, 1645, 1845)), ('Salon', (70, 1566, 550, 3110)), ('Mutfak', (-165, 3365, 515, 4370)),
          ('Kutuphane', (780, 2590, 1585, 3210)), ('Depo', (75, 560, 625, 1305)), ('Tapinak', (780, 3470, 1585, 4070)), ('Cocuk', (1920, 3260, 2630, 3950)),
          ('Yatak', (1895, 2205, 2560, 2990)), ('Ofis', (1940, 1040, 2600, 1835)), ('Lavabo', (2040, 660, 2560, 910))]
ONCELIK = {'yesil': 0, 'gol': 1, 'orijinal': 2, 'diger': 3}


def ic(r, x, y, pay=0.0): return r[0] - pay <= x <= r[2] + pay and r[1] - pay <= y <= r[3] + pay


def kat(z): return 1 if z < 620 else 2


def ozel(a): return a.get_actor_label().startswith(('Gv_', 'GVN', 'Kasa', 'Cctv', 'CCTV'))


def isiklar():
    r = []
    for a in EAS.get_all_level_actors():
        cn = a.get_class().get_name()
        if cn not in ('PointLight', 'SpotLight', 'RectLight'): continue
        c = a.get_component_by_class(u.LightComponent)
        if c is None or not c.get_editor_property('visible'): continue
        p = a.get_actor_location(); l = a.get_actor_label(); gol = bool(c.get_editor_property('cast_shadows'))
        k = 'yesil' if l.startswith('Dk_Yesil_') else ('gol' if (gol and not l.startswith('Dk_')) else ('orijinal' if not l.startswith('Dk_') else 'diger'))
        r.append(dict(a=a, x=p.x, y=p.y, z=p.z, kat=kat(p.z), k=k, ozel=ozel(a), gol=gol))
    return r


def sil_isik(d, kayit):
    a = d['a']
    if not a.get_actor_label().startswith('Dk_'):
        c = a.get_component_by_class(u.LightComponent); rc = c.get_editor_property('light_color'); l = a.get_actor_location(); ro = a.get_actor_rotation()
        kayit.append(dict(ad=a.get_actor_label(), sinif=a.get_class().get_name(), konum=[l.x, l.y, l.z], donus=[ro.roll, ro.pitch, ro.yaw],
                          siddet=c.get_editor_property('intensity'), renk=[rc.r, rc.g, rc.b], yaricap=c.get_editor_property('attenuation_radius'), golge=d['gol']))
    if a.get_actor_label().startswith('Dk_Yesil_'):
        g = [str(t) for t in a.get_editor_property('tags') if str(t).startswith('Grp_')]
        if g:
            for b in EAS.get_all_level_actors():
                if b is not a and b.get_actor_label().startswith('Dk_Yesil_') and u.Name(g[0]) in b.get_editor_property('tags'): b.destroy_actor()
    a.destroy_actor()


def en_uzak_sec(adaylar, tutulacak, tohum=()):
    """adaylar arasindan 'tutulacak' kadarini homojen sec (katlar ayri). Dondurur (tutulan, silinen)."""
    secilen = []; aday = list(adaylar)
    mind = {id(d): min([math.hypot(d['x'] - k['x'], d['y'] - k['y']) for k in tohum if k['kat'] == d['kat']] or [1e9]) for d in aday}
    while len(secilen) < tutulacak and aday:
        en = max(aday, key=lambda d: mind[id(d)]); aday.remove(en); secilen.append(en)
        for d in aday:
            if d['kat'] == en['kat']: mind[id(d)] = min(mind[id(d)], math.hypot(d['x'] - en['x'], d['y'] - en['y']))
    return secilen, aday


def calis():
    kor = [k['dikdortgen'] for k in json.load(open(PROJE + 'Tools/Koridor/koridor_tipleri.json', encoding='utf-8'))['koridorlar']]
    kayit = []
    # ---- 1) odalar: her oda/kat'ta 1 isik
    L = isiklar(); oda_silinecek = []
    for ad, r in ODALAR:
        for kt in (1, 2):
            ic_ = [d for d in L if not d['ozel'] and d['kat'] == kt and ic(r, d['x'], d['y']) and not any(ic(k, d['x'], d['y']) for k in kor)]
            if len(ic_) <= 1: continue
            cx, cy = (r[0] + r[2]) / 2.0, (r[1] + r[3]) / 2.0
            ic_.sort(key=lambda d: (ONCELIK[d['k']], math.hypot(d['x'] - cx, d['y'] - cy)))
            oda_silinecek += ic_[1:]
    print('ODA: silinecek isik', len(oda_silinecek))
    if not DRY:
        for d in oda_silinecek: sil_isik(d, kayit)
    # ---- 2) koridor tavan nesneleri (avize vb.) %40 seyrelt
    kume_sil = []
    dekor = [a for a in EAS.get_all_level_actors() if isinstance(a, u.StaticMeshActor)
             and ((a.get_actor_label().startswith('Dk_Mahzen_TavanDekor_') and not any(t in a.get_actor_label() for t in ('Orumcek', 'KirikFloresan')))
                  or (a.get_actor_label().startswith('Dk_Koridor_') and '_I' in a.get_actor_label().split('Dk_Koridor_')[1][:14]))]
    kumeler = []
    for a in dekor:
        p = a.get_actor_location()
        if not any(ic(k, p.x, p.y) for k in kor): continue
        for c in kumeler:
            if c['kat'] == kat(p.z) and math.hypot(c['x'] - p.x, c['y'] - p.y) < 45: c['aktorler'].append(a); break
        else: kumeler.append(dict(x=p.x, y=p.y, kat=kat(p.z), aktorler=[a]))
    tut, sil_ = en_uzak_sec(kumeler, int(round(len(kumeler) * (1 - KORIDOR_AZALT))))
    print('KORIDOR TAVAN NESNE kumesi', len(kumeler), '-> kalan', len(tut), 'silinecek', len(sil_))
    if not DRY:
        for c in sil_:
            for a in c['aktorler']: a.destroy_actor()
            # ayni noktadaki dekor isigi
            for b in EAS.get_all_level_actors():
                if (b.get_actor_label().startswith('Dk_Mahzen_TavanDekor_') and 'Isik' in b.get_actor_label()) or (b.get_actor_label().startswith('Dk_Koridor_') and b.get_class().get_name() == 'PointLight'):
                    p = b.get_actor_location()
                    if kat(p.z) == c['kat'] and math.hypot(p.x - c['x'], p.y - c['y']) < 60: b.destroy_actor()
    # ---- 3) koridor isiklari %40 seyrelt
    L = isiklar(); kl = [d for d in L if not d['ozel'] and any(ic(k, d['x'], d['y']) for k in kor)]
    tut, sil_ = en_uzak_sec(kl, int(round(len(kl) * (1 - KORIDOR_AZALT))))
    print('KORIDOR ISIK', len(kl), '-> kalan', len(tut), 'silinecek', len(sil_))
    if not DRY:
        for d in sil_: sil_isik(d, kayit)
        json.dump(kayit, open(PROJE + 'Saved/IsikSilKayit3.json', 'w'), ensure_ascii=False)
        print('tamam; orijinal kayit', len(kayit), 'toplam isik simdi', len(isiklar()))
    else: print('DRY: degisiklik yok')


try:
    calis()
except Exception:
    traceback.print_exc()
