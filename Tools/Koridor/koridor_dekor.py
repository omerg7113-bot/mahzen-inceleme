"""Koridor dekoru: parca basi 1 odak + 1-3 hikaye nesnesi + decal (EDITORDE calisir, idempotent).
  exec(open(PROJE + 'Tools/Koridor/koridor_dekor.py', encoding='utf-8-sig').read())
Once Dk_Koridor_*_D* etiketli eski aktorleri siler, sonra yeniden uretir. Mevcut varliklar kullanilir; bulunamayan oge ATLANIR ve rapora yazilir.
Yeni asset uydurulmaz / ice aktarma yapilmaz. Geometri, kapi, ses, oynanis degismez."""
import traceback, random
import unreal as u
exec(open(u.SystemLibrary.get_project_directory().replace('\\', '/') + 'Tools/Koridor/koridor_ortak.py', encoding='utf-8-sig').read())

# ---- BASLANGIC DEGERLERI -------------------------------------------------------------------------------
KATLAR = (1, 2)
DECAL_PARCA_BASI = 4              # parca basi ~4 duvar/zemin decal'i
KAN_ENFAZLA = 1                   # parca basi kan decal'i (en cok 1-2); yalniz TEHLIKELI
EL_IZI_SAYISI = 4                 # tek sira, 3-5 kucuk (yalniz TEHLIKELI, el izi malzemesi bulunursa)
DECAL_DERINLIK = (8.0, 16.0)      # duvar decal derinligi (cm)
OBJE_KENAR_PAYI = 45.0            # nesne duvardan iceri mesafe
HIKAYE_SAYISI = {'ANA': 2, 'SERVIS': 2, 'TEHLIKELI': 3}
KISA_PARCA = 400                  # bundan kisa parcada yalniz odak + 1 hikaye

M = '/Game/Mahzen/Materyal/'
DECAL = {
    'ANA':       [M + 'MI_Mahzen_Decal_Tuz', M + 'MI_Mahzen_Decal_Siva', '/Game/AmbientCG/Leaking004/MI_Leaking004', '/Game/assetler/Kir/M_Kir_Decal'],
    'SERVIS':    [M + 'MI_Nem_Pas', M + 'MI_Nem_Akinti_Boru', '/Game/AmbientCG/Leaking005/MI_Leaking005', '/Game/Fishermans_Cabin/Materials/Material_Instances/Decals/MI_Leak_Decal_01'],
    'TEHLIKELI': [M + 'MI_Mahzen_Decal_Yosun', M + 'MI_Mahzen_Decal_Kazima', '/Game/AmbientCG/Leaking007/MI_Leaking007'],
}
ZEMIN_DECAL = ['/Game/assetler/Kir/M_Kir_Decal', M + 'MI_Mahzen_Decal_Tuz']
KAN = ['/Game/assetler/Kan/M_Kan_Decal']
EL_IZI = ['/Game/Mahzen/Materyal/MI_Mahzen_Decal_ElIzi', '/Game/assetler/Duvar/M_ElIzi']      # yoksa atlanir (rapora yazilir)

PH = '/Game/PolyHaven/Ev/'
F = '/Game/Fishermans_Cabin/Meshes/'
# rol: odak / hikaye. tur: duvar (asili) | zemin. frak: parca boyunca denenecek konumlar (kapi/uc payina carparsa siradaki).
OBJE = {
    'ANA': [
        dict(ad='Tablo', rol='odak', tur='duvar', z=150, frak=[0.5, 0.35, 0.65], mesh=[F + 'Picture_Frames/SM_Picture_Frames_03', PH + 'fancy_picture_frame_01/fancy_picture_frame_01_1k/StaticMeshes/fancy_picture_frame_01']),
        dict(ad='Sandalye', rol='hikaye', tur='zemin', z=0, frak=[0.18, 0.82, 0.3], mesh=[PH + 'WoodenChair_01/WoodenChair_01_1k/StaticMeshes/WoodenChair_01_1k', PH + 'dining_chair_02/dining_chair_02_2k/StaticMeshes/dining_chair_02_2k']),
        dict(ad='Saat', rol='hikaye', tur='duvar', z=175, frak=[0.8, 0.2], mesh=[F + 'Clock/SM_Clock_02', F + 'Clock/SM_Clock_01']),
    ],
    'SERVIS': [
        dict(ad='Varil', rol='odak', tur='zemin', z=0, frak=[0.5, 0.3, 0.7], mesh=[F + 'Barrel/SM_Barrel_02', PH + 'Barrel_01/Barrel_01_1k/StaticMeshes/Barrel_01_1k']),
        dict(ad='Sandik', rol='hikaye', tur='zemin', z=0, frak=[0.2, 0.8], mesh=[F + 'Wooden_Crates/SM_Wooden_Crates_01', F + 'Wooden_Crates/SM_Wooden_Crates_02']),
        dict(ad='Fener', rol='hikaye', tur='zemin', z=0, frak=[0.65, 0.35], mesh=[PH + 'Lantern_01/Lantern_01_1k/StaticMeshes/Lantern_01']),
    ],
    'TEHLIKELI': [
        dict(ad='SallanSandalye', rol='odak', tur='zemin', z=0, frak=[0.5, 0.4, 0.6], mesh=[PH + 'Rockingchair_01/Rockingchair_01_2k/StaticMeshes/Rockingchair_01_2k']),
        dict(ad='OyuncakAt', rol='hikaye', tur='zemin', z=0, frak=[0.3, 0.7, 0.2], mesh=['/Game/Fab/Plastic_Horse_Toy/plastic_horse_toy/StaticMeshes/plastic_horse_toy']),
        dict(ad='DevrikSandalye', rol='hikaye', tur='zemin', z=0, frak=[0.8, 0.2], mesh=[PH + 'SchoolChair_01/SchoolChair_01_1k/StaticMeshes/SchoolChair_01_1k']),
        dict(ad='Saat', rol='hikaye', tur='duvar', z=170, frak=[0.15, 0.85], mesh=[F + 'Clock/SM_Clock_04', F + 'Clock/SM_Clock_03']),
    ],
}
# -----------------------------------------------------------------------------------------------------------

atlanan = []
istat = {}


def atla(m):
    if m not in atlanan: atlanan.append(m)


def mesh_koy(mesh, loc, yaw, tip, no, kat, olcek=1.0):
    a = EAS.spawn_actor_from_class(u.StaticMeshActor, u.Vector(*loc), u.Rotator(0, 0, yaw))
    c = a.static_mesh_component
    c.set_static_mesh(mesh); a.set_actor_scale3d(u.Vector(olcek, olcek, olcek))
    c.set_collision_profile_name('NoCollision')        # kucuk esya: carpisma yok
    c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    c.set_editor_property('can_ever_affect_navigation', False)   # navmesh etkisi yok
    etiketle(a, tip, 'D', no, kat)
    return a


def decal_koy(mat, loc, rot, boyut, tip, no, kat):
    cls = sinif('DecalActor')
    a = EAS.spawn_actor_from_class(cls, u.Vector(*loc), u.Rotator(*rot))
    c = a.get_component_by_class(u.DecalComponent)
    c.set_decal_material(mat)
    c.set_editor_property('decal_size', u.Vector(*boyut))
    etiketle(a, tip, 'D', no, kat)
    return a


def konum_sec(r, frak, kap, yan, ofset):
    pay = UC_PAYI if uzunluk(r) >= 600 else 70.0           # kisa parcada uc payi kucuk
    """Fraksiyon listesinden kapi/uc payina carpmayan ilk konumu dondurur: (x, y, yaw) ya da None."""
    L0 = r[1] if eksen(r) == 'y' else r[0]
    for f in frak:
        s = L0 + uzunluk(r) * f
        if s < L0 + pay or s > L0 + uzunluk(r) - pay: continue
        x, y, yaw = yerlestir(r, s, yan, ofset)
        if not kapida_mi(x, y, kap, 140.0): return (x, y, yaw)
    return None


def calis():
    print('eski silinen', eski_sil('D'))
    kap_hepsi = kapilar()
    no = {}
    dc_cls = sinif('DecalActor')
    if dc_cls is None: atla('DecalActor sinifi yok -> decal atlandi')
    for k in tipler():
        tp = k['tip']; r = k['dikdortgen']; L = uzunluk(r); W = genislik(r)
        for kat in KATLAR:
            dz = 0.0 if kat == 1 else KAT2_DZ
            zf = ZEMIN_Z[1] + dz
            kap = [(kx, ky, kz) for kx, ky, kz in kap_hepsi if abs(kz - zf) < 120]
            tohum(k['ad'], kat)
            n = lambda: no.__setitem__(tp, no.get(tp, 0) + 1) or no[tp]
            # ---- nesneler: 1 odak + 1-3 hikaye
            liste = OBJE[tp]
            hik = 0; maks_hik = 1 if L < KISA_PARCA else HIKAYE_SAYISI[tp]
            for o in liste:
                if o['rol'] == 'hikaye':
                    if hik >= maks_hik: continue
                m = varlik(o['mesh'])
                if m is None: atla('%s: %s mesh bulunamadi -> atlandi' % (tp, o['ad'])); continue
                yan = random.choice((-1, 1))
                ofs = OBJE_KENAR_PAYI if o['tur'] == 'zemin' else 6.0
                kp = konum_sec(r, o['frak'], kap, yan, ofs)
                if kp is None: kp = konum_sec(r, o['frak'], kap, -yan, ofs)
                if kp is None: atla('%s/%s: kapi/ucta uygun yer yok (%s) -> atlandi' % (tp, k['ad'], o['ad'])); continue
                x, y, yaw = kp
                mesh_koy(m, (x, y, zf + o['z']), yaw + (random.uniform(-12, 12) if o['tur'] == 'zemin' else 0.0), tp, n(), kat)
                istat[(tp, 'nesne')] = istat.get((tp, 'nesne'), 0) + 1
                if o['rol'] == 'hikaye': hik += 1
            # ---- decal'ler
            if dc_cls is None: continue
            mats = [varlik([y]) for y in DECAL[tp]]; mats = [m for m in mats if m]
            if not mats: atla('%s: duvar decal malzemesi yok' % tp)
            zmat = varlik(ZEMIN_DECAL)
            adet = 0
            for i in range(DECAL_PARCA_BASI):
                zemin = (i == DECAL_PARCA_BASI - 1)
                mat = zmat if zemin else (random.choice(mats) if mats else None)
                if mat is None: continue
                s = (r[1] if eksen(r) == 'y' else r[0]) + uzunluk(r) * random.uniform(0.15, 0.85)
                if zemin:
                    cx, cy = (r[0] + r[2]) / 2.0, (r[1] + r[3]) / 2.0
                    x, y = (cx, s) if eksen(r) == 'y' else (s, cy)
                    decal_koy(mat, (x, y, zf + 2), (0, -90, random.uniform(0, 360)), (12.0, random.uniform(35, 60), random.uniform(35, 60)), tp, n(), kat)
                else:
                    x, y, yaw = yerlestir(r, s, random.choice((-1, 1)), 3.0)
                    der = random.uniform(*DECAL_DERINLIK)
                    decal_koy(mat, (x, y, zf + random.uniform(60, 190)), (random.uniform(-180, 180), 0, yaw + 180), (der, random.uniform(35, 75), random.uniform(35, 75)), tp, n(), kat)
                adet += 1
            if tp == 'TEHLIKELI':
                kan = varlik(KAN)
                if kan is None: atla('kan decal malzemesi yok')
                else:
                    for _ in range(KAN_ENFAZLA):
                        s = (r[1] if eksen(r) == 'y' else r[0]) + L * random.uniform(0.25, 0.75)
                        x, y, yaw = yerlestir(r, s, random.choice((-1, 1)), 3.0)
                        decal_koy(kan, (x, y, zf + random.uniform(70, 150)), (random.uniform(-180, 180), 0, yaw + 180), (10.0, 38.0, 38.0), tp, n(), kat); adet += 1
                el = varlik(EL_IZI)
                if el is None: atla('el izi decal malzemesi yok -> el izi atlandi')
                else:                                       # tek sira, kucuk
                    yan = random.choice((-1, 1)); s0 = (r[1] if eksen(r) == 'y' else r[0]) + L * 0.3
                    for j in range(EL_IZI_SAYISI):
                        x, y, yaw = yerlestir(r, s0 + j * 38.0, yan, 3.0)
                        decal_koy(el, (x, y, zf + 125 + random.uniform(-4, 4)), (random.uniform(-15, 15), 0, yaw + 180), (8.0, 9.0, 9.0), tp, n(), kat); adet += 1
            istat[(tp, 'decal')] = istat.get((tp, 'decal'), 0) + adet
    print('uretilen:', istat)
    print('ATLANAN:')
    for a in atlanan: print('  -', a)


try:
    calis()
except Exception:
    traceback.print_exc()
