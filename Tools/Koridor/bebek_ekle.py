"""Sahneye bebekler ekler (EDITORDE calisir, idempotent). Fab 'Cursed Doll' mesh'leri (iki model).
  PR = unreal.SystemLibrary.get_project_directory(); exec(open(PR + 'Tools/Koridor/bebek_ekle.py', encoding='utf-8-sig').read())
AKoridorHareketli sinifi derlenmisse bebekler GozdenKacan (bakmayinca doner/yaklasir) olarak konur, yoksa sabit mesh.
Etiket Dk_Koridor_<Tip>_B###[_2] (tip: ODA adi veya koridor tipi); geri alma: eski_sil('B'). Carpisma/navmesh etkisi yok."""
import math, traceback, random
import unreal as u
exec(open(u.SystemLibrary.get_project_directory().replace(chr(92), '/') + 'Tools/Koridor/koridor_ortak.py', encoding='utf-8-sig').read())

BOY = 62.0                                  # bebek boyu (cm)
# oda: ad, ic alan, kat basina bebek sayisi
ODALAR = [('Cocuk', (1920, 3260, 2630, 3950), 2), ('Yatak', (1895, 2205, 2560, 2990), 1), ('Tapinak', (780, 3470, 1585, 4070), 1),
          ('Kutuphane', (780, 2590, 1585, 3210), 1), ('Mutfak', (-165, 3365, 515, 4370), 1)]
KORIDOR_TIP = ('TEHLIKELI',)                # bu tipteki koridor parcalarinda parca basina 1
BEBEK_YOLLARI = ['cursed_doll', 'cursed_doll_no02']
MESHLER = {}


def mesh_bul(ad):
    if ad in MESHLER: return MESHLER[ad]
    m = None
    for a in u.AssetRegistryHelpers.get_asset_registry().get_assets_by_path('/Game/Fab', recursive=True):
        if str(a.asset_class_path.asset_name) == 'StaticMesh' and str(a.asset_name) == ad:
            m = u.EditorAssetLibrary.load_asset(str(a.package_name) + '.' + str(a.asset_name)); break
    MESHLER[ad] = m
    return m


def yakin_mi(x, y, zf, liste, r=75.0):
    return any((x - a) ** 2 + (y - b) ** 2 < r * r for a, b in liste)


def calis():
    cls = sinif('KoridorHareketli'); en = sinif('KorHareketTuru')
    print('eski silinen', eski_sil('B'))
    kap_hepsi = kapilar(); sayac = {}; rapor = []
    for kat in (1, 2):
        zf = ZEMIN_Z[1] + (0.0 if kat == 1 else KAT2_DZ)
        kap = [(kx, ky, kz) for kx, ky, kz in kap_hepsi if abs(kz - zf) < 120]
        mevcut = [(a.get_actor_location().x, a.get_actor_location().y) for a in EAS.get_all_level_actors()
                  if zf - 5 < a.get_actor_location().z < zf + 80 and a.get_class().get_name() in ('StaticMeshActor', 'SkeletalMeshActor', 'Bp_Kasa_C', 'bm_key_C')]
        tohum('bebek', kat)
        hedefler = []
        for ad, (x0, y0, x1, y1), n in ODALAR:
            for _ in range(n): hedefler.append((ad, 'oda', (x0, y0, x1, y1)))
        for k in tipler():
            if k['tip'] in KORIDOR_TIP and uzunluk(k['dikdortgen']) > 400: hedefler.append((k['tip'], 'kor', k['dikdortgen']))
        for ad, tur, r in hedefler:
            yol = random.choice(BEBEK_YOLLARI); m = mesh_bul(yol)
            if m is None: rapor.append('mesh yok: ' + yol); continue
            bb = m.get_bounding_box(); h = max(bb.max.z - bb.min.z, 1.0); s = BOY / h
            for _d in range(60):
                if tur == 'oda':
                    x = random.uniform(r[0] + 70, r[2] - 70); y = random.uniform(r[1] + 70, r[3] - 70)
                    if min(x - r[0], r[2] - x, y - r[1], r[3] - y) > 180 and random.random() < 0.7: continue      # duvara yakin tercih
                else:
                    s_ = (r[1] if eksen(r) == 'y' else r[0]) + UC_PAYI + random.random() * max(1.0, uzunluk(r) - 2 * UC_PAYI)
                    x, y, _ = yerlestir(r, s_, random.choice((-1, 1)), 55)
                if kapida_mi(x, y, kap, 150) or yakin_mi(x, y, zf, mevcut): continue
                break
            else:
                rapor.append('%s kat%d: bebek icin yer yok' % (ad, kat)); continue
            mevcut.append((x, y))
            cx, cy = (r[0] + r[2]) / 2.0, (r[1] + r[3]) / 2.0
            yaw = math.degrees(math.atan2(cy - y, cx - x)) + random.uniform(-25, 25) if tur == 'oda' else random.uniform(0, 360)
            z = zf - bb.min.z * s
            if cls is not None and en is not None:
                a = EAS.spawn_actor_from_class(cls, u.Vector(x, y, z), u.Rotator(0, 0, yaw))
                a.set_editor_property('tur', en.GOZDEN_KACAN)
                mc = a.get_editor_property('mesh'); mc.set_static_mesh(m); a.set_actor_scale3d(u.Vector(s, s, s))
            else:
                a = EAS.spawn_actor_from_class(u.StaticMeshActor, u.Vector(x, y, z), u.Rotator(0, 0, yaw))
                c = a.static_mesh_component; c.set_static_mesh(m); a.set_actor_scale3d(u.Vector(s, s, s))
                c.set_collision_profile_name('NoCollision'); c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
                c.set_editor_property('can_ever_affect_navigation', False)
            sayac[ad] = sayac.get(ad, 0) + 1
            etiketle(a, ad, 'B', sum(sayac.values()), kat)
    print('bebekler:', sayac, '| hareketli' if cls is not None else '| sabit (C++ derlenmemis)')
    for r in rapor: print('  -', r)


try:
    calis()
except Exception:
    traceback.print_exc()
