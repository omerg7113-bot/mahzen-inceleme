"""Koridor/hol isiklarinin %50'sini kapatir, kalanlar esit aralikli kalir (EDITORDE calisir, PIE KAPALI, GERI ALINABILIR).
    PROJE = u.SystemLibrary.get_project_directory().replace('\\', '/')
    exec(open(PROJE + 'Tools/Koridor/isik_yariya.py', encoding='utf-8-sig').read())      # uygular
    geri()                                                                               # kapatilan isiklari geri acar
Mantik: koridor_tipleri.json dikdortgenlerinde (koridor + ana hol; iki kat ayri) bulunan isiklar uzun eksen boyunca siralanir; sirayla
her ikinci isik KAPATILIR (kalanlar yaklasik esit aralikli kalir). n isik icin n//2 kapanir (tek isik olan grupta hicbiri kapanmaz).
SILME YOK: isik bileseni gorunmez yapilir (visible=False), aktore 'IsikYariya' etiketi verilir; Dolgu_* ile eslesen LambaPanel_* gorunum disi birakilir
(isiksiz parlayan panel kalmasin). Liste Saved/IsikYariya_<tarih>.json'a yazilir.
Dokunulmayanlar: Fener*, Gv_* (guvenlik ekrani), koridor/hol disindaki isiklar."""
import json
import time
import traceback

import unreal as u

# ---- SABITLER ---------------------------------------------------------------------------------------------
ETIKET = 'IsikYariya'
KORUNAN_ONEK = ('Fener', 'Gv_', 'GVN', 'Cctv', 'CCTV')
ORAN = 0.5                    # kapatilacak oran
TUMU = globals().get('TUMU', False)   # True: koridor/hol isiklarinin HEPSI kapatilir (ORAN yok sayilir)
# -----------------------------------------------------------------------------------------------------------
EAS = u.get_editor_subsystem(u.EditorActorSubsystem)
PROJE = u.SystemLibrary.get_project_directory().replace('\\', '/')
KAYIT = PROJE + 'Saved/IsikYariya_' + time.strftime('%Y%m%d') + '.json'
ISIK_SINIFLARI = (u.PointLight, u.SpotLight, u.RectLight)


def _isik_bilesen(a):
    return a.get_component_by_class(u.LightComponent)


def _etiketli(a):
    return any(str(t) == ETIKET for t in a.tags)


def uygula():
    dikd = json.load(open(PROJE + 'Tools/Koridor/koridor_tipleri.json', encoding='utf-8'))['koridorlar']
    aktorler = EAS.get_all_level_actors()
    gruplar = {}
    for a in aktorler:
        if not isinstance(a, ISIK_SINIFLARI) or a.get_actor_label().startswith(KORUNAN_ONEK):
            continue
        c = _isik_bilesen(a)
        if c is None or not c.is_visible():
            continue
        p = a.get_actor_location()
        kat = 1 if p.z < 700 else 2
        for r in dikd:
            x0, y0, x1, y1 = r['dikdortgen']
            if x0 <= p.x <= x1 and y0 <= p.y <= y1:
                eksen = p.x if (x1 - x0) >= (y1 - y0) else p.y
                gruplar.setdefault((r['ad'], kat), []).append((eksen, a))
                break
    paneller = {a.get_actor_label()[len('LambaPanel_'):]: a for a in aktorler if a.get_actor_label().startswith('LambaPanel_')}
    kapatilan = []
    for (ad, kat), liste in sorted(gruplar.items()):
        liste.sort(key=lambda t: t[0])
        n = len(liste)
        kapat = n if TUMU else int(n * ORAN)
        # her ikinci isik: indeks 1,3,5,...  (n//2 adet)
        for k, (eksen, a) in enumerate(liste):
            if (TUMU or k % 2 == 1) and len([1 for x in kapatilan if x['grup'] == '%s_K%d' % (ad, kat)]) < kapat:
                _kapat(a, paneller, kapatilan, '%s_K%d' % (ad, kat))
    json.dump(kapatilan, open(KAYIT, 'w'), indent=1)
    print('grup basina (acik->kalan):', {'%s_K%d' % k: (len(v), len(v) - int(len(v) * ORAN)) for k, v in gruplar.items()})
    print('kapatilan isik: %d  | panel gizlenen: %d  | kayit: %s' % (len(kapatilan), len([x for x in kapatilan if x['panel']]), KAYIT))
    u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)


def _kapat(a, paneller, kapatilan, grup):
    a.modify(True)
    c = _isik_bilesen(a)
    c.set_visibility(False)
    t = list(a.tags)
    if not any(str(x) == ETIKET for x in t):
        t.append(ETIKET)
        a.tags = t
    ad = a.get_actor_label()
    panel_ad = None
    if ad.startswith('Dolgu_') and ad[len('Dolgu_'):] in paneller:
        p = paneller[ad[len('Dolgu_'):]]
        p.modify(True)
        p.set_actor_hidden_in_game(True)
        pt = list(p.tags)
        if not any(str(x) == ETIKET for x in pt):
            pt.append(ETIKET)
            p.tags = pt
        panel_ad = p.get_actor_label()
    kapatilan.append({'isik': ad, 'grup': grup, 'panel': panel_ad})


def geri():
    n = 0
    for a in EAS.get_all_level_actors():
        if _etiketli(a):
            a.modify(True)
            c = _isik_bilesen(a)
            if c is not None:
                c.set_visibility(True)
            if a.get_actor_label().startswith('LambaPanel_'):
                a.set_actor_hidden_in_game(False)
            a.tags = [t for t in a.tags if str(t) != ETIKET]
            n += 1
    u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    print('geri acilan aktor:', n)


if globals().get('GERI_AL'):
    geri()
else:
    try:
        uygula()
    except Exception:
        traceback.print_exc()
