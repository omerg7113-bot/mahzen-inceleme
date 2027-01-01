"""Koridorlara kendi basina hareket eden nesneler yerlestirir (EDITORDE calisir, idempotent).
  Gerekir: AKoridorHareketli C++ sinifi derlenmis olmali (Source/MyProject2/KoridorHareketli.*).
  PR = unreal.SystemLibrary.get_project_directory(); exec(open(PR + 'Tools/Koridor/koridor_hareket.py', encoding='utf-8-sig').read())
Etiket Dk_Koridor_<Tip>_H###[_2]; geri alma: eski_sil('H') ya da Outliner'da Dk_Koridor_ + _H ara.
Hareket kozmetiktir (yalniz yerel gorunum; replikasyon yok). Carpisma/navmesh etkisi yok."""
import traceback, random
import unreal as u
exec(open(u.SystemLibrary.get_project_directory().replace(chr(92), '/') + 'Tools/Koridor/koridor_ortak.py', encoding='utf-8-sig').read())

# ---- BASLANGIC DEGERLERI ----------------------------------------------------------------------------------
KATLAR = (1, 2)
GOZDEN_KACAN_PARCA_BASI = 1       # parca basina en cok 1 "bakmayinca yaklasan" nesne
MIN_ARALIK = 110.0                # baska dekor nesnesine en az bu kadar uzak
KAPI_R = 150.0
F = '/Game/Fishermans_Cabin/Meshes/'
PH = '/Game/PolyHaven/Ev/'
# her giris: ad, tur (Sarkac/Salincak/GozdenKacan), mesh adaylari veya arama simgeleri, yer (tavan/duvar/zemin), genlik, frekans
HAREKET = {
    'ANA': [
        dict(ad='Saat', tur='SARKAC', yer='duvar', z=185, mesh=[F + 'Clock/SM_Clock_02', F + 'Clock/SM_Clock_01'], arama=('clock',), genlik=3.5, frek=0.5),
        dict(ad='AsiliLamba', tur='SARKAC', yer='tavan', mesh=[PH + 'hanging_industrial_lamp/hanging_industrial_lamp_2k/StaticMeshes/hanging_industrial_lamp_2k'], arama=('hanging',), genlik=5.0, frek=0.22),
        dict(ad='Sandalye', tur='GOZDEN_KACAN', yer='zemin', mesh=[PH + 'dining_chair_02/dining_chair_02_2k/StaticMeshes/dining_chair_02_2k', PH + 'WoodenChair_01/WoodenChair_01_1k/StaticMeshes/WoodenChair_01_1k'], arama=('chair',)),
    ],
    'SERVIS': [
        dict(ad='Zincir', tur='SARKAC', yer='tavan', mesh=[], arama=('chain', 'zincir'), genlik=9.0, frek=0.28),
        dict(ad='Zincir2', tur='SARKAC', yer='tavan', mesh=[], arama=('chain', 'zincir'), genlik=7.0, frek=0.2),
        dict(ad='Fener', tur='SARKAC', yer='tavan', mesh=[PH + 'Lantern_01/Lantern_01_1k/StaticMeshes/Lantern_01'], arama=('lantern',), genlik=8.0, frek=0.3),
    ],
    'TEHLIKELI': [
        dict(ad='Bebek', tur='GOZDEN_KACAN', yer='zemin', mesh=[], arama=('doll', 'bebek', 'puppet'), alt=['/Game/Fab/Plastic_Horse_Toy/plastic_horse_toy/StaticMeshes/plastic_horse_toy']),
        dict(ad='SallananSandalye', tur='SALINCAK', yer='zemin', mesh=[PH + 'Rockingchair_01/Rockingchair_01_2k/StaticMeshes/Rockingchair_01_2k'], arama=('rocking',), genlik=7.0, frek=0.3),
        dict(ad='Zincir', tur='SARKAC', yer='tavan', mesh=[], arama=('chain', 'zincir'), genlik=11.0, frek=0.25),
        dict(ad='Saat', tur='SARKAC', yer='duvar', z=185, mesh=[F + 'Clock/SM_Clock_04', F + 'Clock/SM_Clock_03'], arama=('clock',), genlik=4.0, frek=0.5),
    ],
}
# -----------------------------------------------------------------------------------------------------------

atlanan = []
istat = {}
_aranan = {}


def mesh_ara(o):
    m = varlik(o['mesh']) if o['mesh'] else None
    if m: return m
    for t in o['arama']:
        if t in _aranan: m = _aranan[t]
        else:
            m = None
            ar = u.AssetRegistryHelpers.get_asset_registry()
            for ad in ar.get_assets_by_path('/Game', recursive=True):
                if str(ad.asset_class_path.asset_name) == 'StaticMesh' and t in str(ad.asset_name).lower() and 'Kiz' not in str(ad.package_path):
                    m = u.EditorAssetLibrary.load_asset(str(ad.package_name) + '.' + str(ad.asset_name)); break
            _aranan[t] = m
        if m: return m
    return varlik(o.get('alt', [])) if o.get('alt') else None


def konum(r, kap, dekorlar, yer, yan):
    L0 = r[1] if eksen(r) == 'y' else r[0]
    for _ in range(40):
        s = L0 + UC_PAYI + random.random() * max(1.0, uzunluk(r) - 2 * UC_PAYI)
        if yer == 'tavan': x, y, yaw = yerlestir(r, s, 0, 0)
        else: x, y, yaw = yerlestir(r, s, yan, 45.0 if yer == 'zemin' else 8.0)
        if kapida_mi(x, y, kap, KAPI_R): continue
        if any((x - dx) ** 2 + (y - dy) ** 2 < MIN_ARALIK ** 2 for dx, dy in dekorlar): continue
        return x, y, yaw
    return None


def calis():
    cls = sinif('KoridorHareketli'); en = sinif('KorHareketTuru')
    if cls is None or en is None:
        print('HATA: KoridorHareketli sinifi yok (C++ derlenmemis). Once derle.'); return
    print('eski silinen', eski_sil('H'))
    kap_hepsi = kapilar()
    mevcut = [a for a in EAS.get_all_level_actors() if a.get_actor_label().startswith(ETIKET_ONEKI)]
    no = {}
    for k in tipler():
        tp = k['tip']; r = k['dikdortgen']
        for kat in KATLAR:
            zf = ZEMIN_Z[1] + (0.0 if kat == 1 else KAT2_DZ)
            zc = zf + TAVAN_YUK
            kap = [(kx, ky, kz) for kx, ky, kz in kap_hepsi if abs(kz - zf) < 120]
            dek = [(a.get_actor_location().x, a.get_actor_location().y) for a in mevcut if abs(a.get_actor_location().z - zf) < 260 and abs(a.get_actor_location().z - zf) >= -10]
            tohum(k['ad'], kat, 'hareket'); gk = 0
            for o in HAREKET[tp]:
                if o['tur'] == 'GOZDEN_KACAN':
                    if gk >= GOZDEN_KACAN_PARCA_BASI or uzunluk(r) < 450: continue
                m = mesh_ara(o)
                if m is None:
                    msg = '%s: %s mesh bulunamadi -> atlandi' % (tp, o['ad'])
                    if msg not in atlanan: atlanan.append(msg)
                    continue
                kp = konum(r, kap, dek, o['yer'], random.choice((-1, 1)))
                if kp is None:
                    atlanan.append('%s/%s kat%d: %s icin uygun yer yok' % (tp, k['ad'], kat, o['ad'])); continue
                x, y, yaw = kp
                z = zc if o['yer'] == 'tavan' else (zf + o.get('z', 0) if o['yer'] == 'duvar' else zf)
                a = EAS.spawn_actor_from_class(cls, u.Vector(x, y, z), u.Rotator(0, 0, yaw if o['yer'] != 'tavan' else random.uniform(0, 360)))
                a.set_editor_property('tur', getattr(en, o['tur']))
                if 'genlik' in o: a.set_editor_property('genlik', float(o['genlik'])); a.set_editor_property('frekans', float(o['frek']))
                mc = a.get_editor_property('mesh'); mc.set_static_mesh(m)
                bb = m.get_bounding_box()
                if o['yer'] in ('tavan', 'duvar'): mc.set_relative_location(u.Vector(0, 0, -bb.max.z), False, False)   # ust ucu pivotta
                else: mc.set_relative_location(u.Vector(0, 0, -bb.min.z), False, False)                               # tabani zeminde
                no[tp] = no.get(tp, 0) + 1
                etiketle(a, tp, 'H', no[tp], kat)
                dek.append((x, y))
                istat[(tp, o['tur'])] = istat.get((tp, o['tur']), 0) + 1
                if o['tur'] == 'GOZDEN_KACAN': gk += 1
    print('hareketli nesneler:', istat)
    print('ATLANAN:'); [print('  -', s) for s in atlanan]


try:
    calis()
except Exception:
    traceback.print_exc()
