"""Koridor parcalarina tip atar (ANA / SERVIS / TEHLIKELI) ve koridor_tipleri.json uretir.
Duz Python ya da editorde calisir:  exec(open(PROJE + 'Tools/Koridor/koridor_tip_ata.py', encoding='utf-8-sig').read())

Koridor dikdortgenleri: (x0, y0, x1, y1) = DUVARDAN DUVARA temiz ic alan, cm, zemin kat (ust kat = +KAT2_DZ).
Degerler 15.11 haritasinin olculerinden gelir (golge/isin olcumu). Yeni koridor eklemek icin KORIDOR_TIPLERI'ne satir ekle.
Varsayilan tip ANA (KORIDOR_TEMASI.md)."""
import json, os

VARSAYILAN_TIP = 'ANA'
# ad: (tip, (x0, y0, x1, y1))
KORIDOR_TIPLERI = {
    'AnaHol':          ('ANA',       (561, 1851, 2571, 2252)),
    'DoguKoridoru':    ('ANA',       (1660, 2280, 1905, 4075)),
    'SagKoridor':      ('ANA',       (1654, 1035, 1927, 1795)),
    'GuneyKoridoru':   ('ANA',       (800, 2326, 1560, 2563)),
    'SalonMutfak':     ('ANA',       (-173, 3127, 560, 3351)),       # yeni koridor C2
    'Bati1':           ('SERVIS',    (567, 880, 760, 1840)),
    'Bati2':           ('SERVIS',    (567, 2262, 760, 3110)),
    'DepoSalon':       ('SERVIS',    (67, 1326, 560, 1546)),         # yeni koridor C1
    'MutfakTapinak':   ('SERVIS',    (534, 3357, 754, 4075)),        # yeni koridor C3
    'KutuphaneTapinak': ('TEHLIKELI', (774, 3227, 1600, 3451)),      # yeni koridor C4
    'YatakCocuk':      ('TEHLIKELI', (1945, 3024, 2545, 3285)),
}
# Bu adlar koridor degildir (bilgi amacli): Oda_*, Merdiven_*, Salon, Mutfak, Depo, Kutuphane, Tapinak, Ofis, Lavabo, Yatak, Cocuk, Guvenlik.


def proje():
    try:
        import unreal
        return unreal.SystemLibrary.get_project_directory().replace(chr(92), '/')
    except Exception:
        return os.getcwd().replace(chr(92), '/') + '/'


def harita_kontrol(p):
    """kod_dokumu/harita_aktorleri.json'dan her dikdortgenin icindeki aktor sayisini raporlar (bilgi; eski harita olabilir)."""
    yol = p + 'kod_dokumu/harita_aktorleri.json'
    if not os.path.exists(yol): return {}
    veri = json.load(open(yol, encoding='utf-8'))
    sonuc = {}
    for ad, (tip, (x0, y0, x1, y1)) in KORIDOR_TIPLERI.items():
        n = 0
        for a in veri:
            k = a.get('konum') or [0, 0, 0]
            et = (a.get('etiket') or '')
            if x0 <= k[0] <= x1 and y0 <= k[1] <= y1 and (et.startswith('Hali') or 'Kor' in et): n += 1
        sonuc[ad] = n
    return sonuc


def main():
    p = proje()
    ciktidir = p + 'Tools/Koridor/'
    os.makedirs(ciktidir, exist_ok=True)
    cikti = {'varsayilan': VARSAYILAN_TIP, 'koridorlar': [dict(ad=a, tip=t if t in ('ANA', 'SERVIS', 'TEHLIKELI') else VARSAYILAN_TIP, dikdortgen=list(r)) for a, (t, r) in KORIDOR_TIPLERI.items()]}
    json.dump(cikti, open(ciktidir + 'koridor_tipleri.json', 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    kontrol = harita_kontrol(p)
    for k in cikti['koridorlar']: print('%-18s %-10s %s  hali/koridor aktoru(eski json): %s' % (k['ad'], k['tip'], k['dikdortgen'], kontrol.get(k['ad'], '-')))
    print('yazildi:', ciktidir + 'koridor_tipleri.json')


main()
