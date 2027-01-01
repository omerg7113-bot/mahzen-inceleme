"""Birikinti decal'i duzenleyici (EDITORDE calisir, idempotent, PIE KAPALI).
    exec(open(PROJE + 'Tools/mahzen_master/mz_islak_decal.py', encoding='utf-8-sig').read())
ZeminSu_* (koyu ayna su birikintisi decal'i; /Game/assetler/Kan/M_Su_Decal) icin kurallar:
  * kapi agzi / gecis: bp_kapi aktorlerine KAPI_YARICAP cm'den yakin olan silinir (kayma/okunurluk)
  * koridor parcasi (koridor_tipleri.json dikdortgenleri) + kat basina en cok KORIDOR_BASI adet birakilir
  * koridor disi (oda) birikintileri en cok ODA_TOPLAM adet
  * kan decal'inden ayridir (ZeminKan_*), onlara dokunmaz
Geometriye / oynanisa dokunmaz. Silinen sayi yazdirilir."""
import json
import random
import traceback

import unreal as u

# ---- SABITLER ---------------------------------------------------------------------------------------------
KORIDOR_BASI = 3        # koridor parcasi + kat basina
ODA_TOPLAM = 24         # koridor disi toplam
KAPI_YARICAP = 140.0    # cm, kapi aktorune yatay uzaklik
KAT_Z_ESIK = 500.0      # z < esik: zemin kat
SEED = 77
# -----------------------------------------------------------------------------------------------------------

EAS = u.get_editor_subsystem(u.EditorActorSubsystem)
PROJE = u.SystemLibrary.get_project_directory().replace('\\', '/')


def main():
    rects = []
    try:
        d = json.load(open(PROJE + 'Tools/Koridor/koridor_tipleri.json', encoding='utf-8'))
        for k in d.get('koridorlar', []):
            rects.append((k['ad'],) + tuple(k['dikdortgen']))
    except Exception as e:
        print('ATLANDI: koridor_tipleri.json okunamadi:', e)
    aktorler = EAS.get_all_level_actors()
    kapilar = [a.get_actor_location() for a in aktorler if a.get_class().get_name().startswith('bp_kap')]
    su = [a for a in aktorler if a.get_actor_label().startswith('ZeminSu_')]
    random.seed(SEED)
    random.shuffle(su)
    sayac = {}
    oda = 0
    silinen = 0
    for a in su:
        p = a.get_actor_location()
        kat = 1 if p.z < KAT_Z_ESIK else 2
        if any(((p.x - k.x) ** 2 + (p.y - k.y) ** 2) ** 0.5 < KAPI_YARICAP and abs(p.z - k.z) < 400 for k in kapilar):
            EAS.destroy_actor(a)
            silinen += 1
            continue
        ad = None
        for r in rects:
            if r[1] <= p.x <= r[3] and r[2] <= p.y <= r[4]:
                ad = r[0]
                break
        if ad:
            anahtar = (ad, kat)
            if sayac.get(anahtar, 0) >= KORIDOR_BASI:
                EAS.destroy_actor(a)
                silinen += 1
            else:
                sayac[anahtar] = sayac.get(anahtar, 0) + 1
        else:
            if oda >= ODA_TOPLAM:
                EAS.destroy_actor(a)
                silinen += 1
            else:
                oda += 1
    kalan = len(su) - silinen
    print('birikinti decal: %d -> %d (silinen %d; koridor/kat bazinda %s; oda %d)' % (len(su), kalan, silinen, sorted(sayac.items()), oda))
    u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)


try:
    main()
except Exception:
    traceback.print_exc()
