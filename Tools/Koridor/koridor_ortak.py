"""Koridor betiklerinin ortak yardimcilari. Diger betikler bunu exec eder; tek basina calistirilmaz."""
import json, os, random
import unreal as u

PROJE = u.SystemLibrary.get_project_directory().replace(chr(92), '/')
EAS = u.get_editor_subsystem(u.EditorActorSubsystem)
DUNYA = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
ETIKET_ONEKI = 'Dk_Koridor_'
ZEMIN_Z = {1: 351.0, 2: 643.0}          # zemin yuzeyi
KAT2_DZ = 293.0                          # ust kat ikizi (+293 z)
TAVAN_YUK = 242.0                        # oda yuksekligi
KAPI_YARICAP = 150.0                     # kapi agzi yasak yaricapi (xy)
UC_PAYI = 150.0                          # koridor ucu/kavsak payi (boyuna)


def tipler():
    yol = PROJE + 'Tools/Koridor/koridor_tipleri.json'
    if not os.path.exists(yol): raise RuntimeError('Once koridor_tip_ata.py calistir: ' + yol)
    return json.load(open(yol, encoding='utf-8'))['koridorlar']


def kapilar():
    """Haritadaki kapi (bp_kapi) konumlari (x, y, z)."""
    r = []
    for a in EAS.get_all_level_actors():
        if a.get_class().get_name().startswith('bp_kap'):
            l = a.get_actor_location(); r.append((l.x, l.y, l.z))
    return r


def kapida_mi(x, y, kapi_listesi, yaricap=KAPI_YARICAP):
    return any((x - kx) ** 2 + (y - ky) ** 2 < yaricap ** 2 for kx, ky, _ in kapi_listesi)


def eksen(r):
    return 'y' if (r[3] - r[1]) > (r[2] - r[0]) else 'x'


def uzunluk(r):
    return max(r[3] - r[1], r[2] - r[0])


def genislik(r):
    return min(r[3] - r[1], r[2] - r[0])


def boyuna(r, aralik, pay=UC_PAYI):
    """Koridor ekseni boyunca esit aralikli s degerleri (uc paylari hariclenir)."""
    a0 = (r[1] if eksen(r) == 'y' else r[0]) + pay
    a1 = (r[3] if eksen(r) == 'y' else r[2]) - pay
    if a1 <= a0: return [(a0 + a1) / 2.0]
    n = max(1, int((a1 - a0) // aralik) + 1)
    if n == 1: return [(a0 + a1) / 2.0]
    return [a0 + (a1 - a0) * i / (n - 1) for i in range(n)]


def yerlestir(r, s, yan, ofset=0.0):
    """Koridor icinde nokta. yan: -1/+1 = iki duvar (ofset = duvar yuzunden iceri mesafe), 0 = orta cizgi.
    Dondurur (x, y, duvar_normali_yaw): normal = duvardan koridora bakan yon, yaw derece."""
    cx, cy = (r[0] + r[2]) / 2.0, (r[1] + r[3]) / 2.0
    if eksen(r) == 'y':
        if yan == 0: return (cx, s, 0.0)
        x = (r[0] + ofset) if yan < 0 else (r[2] - ofset)
        return (x, s, 0.0 if yan < 0 else 180.0)        # sol duvar normali +x (yaw 0), sag duvar -x (yaw 180)
    if yan == 0: return (s, cy, 0.0)
    y = (r[1] + ofset) if yan < 0 else (r[3] - ofset)
    return (s, y, 90.0 if yan < 0 else -90.0)             # alt duvar normali +y (yaw 90), ust duvar -y (yaw -90)


def varlik(adaylar):
    """Aday yollardan ilk var olani yukler; yoksa None."""
    for y in adaylar:
        try:
            if u.EditorAssetLibrary.does_asset_exist(y): return u.EditorAssetLibrary.load_asset(y)
        except Exception: pass
    return None


def sinif(ad):
    return getattr(u, ad, None)


def eski_sil(tur=None):
    """Dk_Koridor_ etiketli aktorleri siler. tur: 'I' isik, 'D' dekor (None = hepsi)."""
    n = 0
    for a in EAS.get_all_level_actors():
        l = a.get_actor_label()
        if not l.startswith(ETIKET_ONEKI): continue
        p = l.split('_')
        if tur is None or (len(p) > 3 and p[3][:1] == tur): a.destroy_actor(); n += 1
    return n


def etiketle(a, tip, tur, no, kat):
    """Etiket Dk_Koridor_<Tip>_<tur><No>[_2]; klasor Oda_Dekor/Koridor/<Tip>."""
    a.set_actor_label('%s%s_%s%03d%s' % (ETIKET_ONEKI, tip, tur, no, '' if kat == 1 else '_2'))
    try: a.set_folder_path('Oda_Dekor/Koridor/' + tip)
    except Exception: pass
    a.modify()

def tohum(*parcalar):
    import zlib
    random.seed(zlib.crc32(repr(parcalar).encode()))
