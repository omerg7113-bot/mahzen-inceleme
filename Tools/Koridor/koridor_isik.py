"""Koridor isiklari (EDITORDE calisir, idempotent). Sadece isik + gorunur kaynak + yerel sis + toz.
  exec(open(PROJE + 'Tools/Koridor/koridor_isik.py', encoding='utf-8-sig').read())
Once Dk_Koridor_*_I* etiketli eski aktorleri siler, sonra yeniden uretir. Geometri/kapi/ses/oynanis/replikasyon degismez."""
import traceback
import unreal as u
exec(open(u.SystemLibrary.get_project_directory().replace('\\', '/') + 'Tools/Koridor/koridor_ortak.py', encoding='utf-8-sig').read())

# ---- BASLANGIC DEGERLERI (olcerek ayarla; FPS vaadi yok) --------------------------------------------------
KATLAR = (1, 2)
GOLGELI_PARCA_BASI = 1            # parca basina en cok 1 golgeli isik
GOLGELI_KATLAR = (1,)             # golgeli isik yalniz zemin katta (golge butcesi: ~22 kararli)
GOLGELI_MIN_UZUNLUK = 600         # kisa parcalarda golgeli isik yok; SERVIS'te hic yok
TITREYEN_PARCA_BASI = 1           # ALambaSalinimi yalniz golgeli isikleri sallar -> golgeli isik = parcadaki tek "titreyen" lamba
LAMBA_Z = 185.0                   # aplik yuksekligi (zemine gore)
SIS_ACIK = True
TOZ_ACIK = True
TIP = {
    'ANA':       dict(aralik=430, yan=True,  sicaklik=2800, renk=None,              siddet=1.6, yaricap=380, olu=4),   # her 4. lamba sonuk
    'SERVIS':    dict(aralik=380, yan=False, sicaklik=3200, renk=None,              siddet=2.2, yaricap=320, olu=3),   # tek cirplak ampul (orta cizgi, tavan)
    'TEHLIKELI': dict(aralik=340, yan=False, sicaklik=None, renk=(0.70, 1.0, 0.80), siddet=1.0, yaricap=300, olu=2),   # her 2. lamba sonuk
}
SIS = dict(radyal=0.0012, yukseklik=0.0010, albedo=(0.55, 0.58, 0.52))
# Gorunur kaynak mesh adaylari (ilk var olan kullanilir; hicbiri yoksa kure + ampul malzemesi)
APLIK_MESH = ['/Game/StarterContent/Props/SM_Lamp_Wall', '/Game/Fishermans_Cabin/Meshes/OutsideLamp/SM_OutsideLamp_01']
KAFES_MESH = ['/Game/PolyHaven/Ev/caged_hanging_light/caged_hanging_light_2k/StaticMeshes/caged_hanging_light_2k']
AMPUL_MAT = ['/Game/assetler/Lambalar/M_Ampul_LF', '/Game/assetler/Lambalar/M_Ampul_Parlama']
KURE = '/Engine/BasicShapes/Sphere'
SILINDIR = '/Engine/BasicShapes/Cylinder'
# -----------------------------------------------------------------------------------------------------------

atlanan = []
istat = {}
NORMAL = {0: (1, 0), 180: (-1, 0), 90: (0, 1), -90: (0, -1)}


def mesh_aktor(mesh, loc, rot, olcek, tp, no, kat, mat=None):
    a = EAS.spawn_actor_from_class(u.StaticMeshActor, u.Vector(*loc), u.Rotator(0, 0, rot))
    c = a.static_mesh_component
    c.set_static_mesh(mesh)
    if mat: c.set_material(0, mat)
    a.set_actor_scale3d(u.Vector(*olcek))
    c.set_collision_profile_name('NoCollision')
    c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    c.set_editor_property('can_ever_affect_navigation', False)   # navmesh etkisi yok
    c.set_editor_property('cast_shadow', False)
    etiketle(a, tp, 'I', no, kat)
    return a


def isik_aktor(tp, ayar, loc, golgeli, no, kat):
    a = EAS.spawn_actor_from_class(u.PointLight, u.Vector(*loc))
    c = a.get_component_by_class(u.PointLightComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_editor_property('intensity', ayar['siddet'])
    c.set_editor_property('attenuation_radius', float(ayar['yaricap']))
    c.set_editor_property('source_radius', 0.0)
    if ayar['sicaklik']:
        c.set_editor_property('use_temperature', True); c.set_editor_property('temperature', float(ayar['sicaklik']))
    else:
        r, g, b = ayar['renk']; c.set_editor_property('light_color', u.Color(int(r * 255), int(g * 255), int(b * 255), 255))
    c.set_cast_shadows(bool(golgeli))
    etiketle(a, tp, 'I', no, kat)
    return a


def calis():
    print('eski silinen', eski_sil('I'))
    kap = kapilar()
    mesh_aplik = varlik(APLIK_MESH); mesh_kafes = varlik(KAFES_MESH); mesh_kure = varlik([KURE]); mesh_sil = varlik([SILINDIR]); mat_ampul = varlik(AMPUL_MAT)
    if not mesh_aplik: atlanan.append('aplik mesh bulunamadi -> ANA icin kure+ampul')
    if not mesh_kafes: atlanan.append('kafesli lamba mesh yok -> TEHLIKELI icin kure+ampul')
    if not mat_ampul: atlanan.append('ampul malzemesi yok -> kure duz')
    no = {}
    for k in tipler():
        tp = k['tip']; r = k['dikdortgen']; ayar = TIP[tp]
        L = uzunluk(r)
        for kat in KATLAR:
            dz = 0.0 if kat == 1 else KAT2_DZ
            zf = ZEMIN_Z[1] + dz
            kapi_kat = [(kx, ky, kz) for kx, ky, kz in kap if abs(kz - zf) < 120]
            golgeli_kalan = GOLGELI_PARCA_BASI if (kat in GOLGELI_KATLAR and L >= GOLGELI_MIN_UZUNLUK and tp != 'SERVIS') else 0
            for i, s in enumerate(boyuna(r, ayar['aralik'])):
                yan = (-1 if i % 2 == 0 else 1) if ayar['yan'] else 0
                x, y, yaw = yerlestir(r, s, yan, ofset=6.0)
                if kapida_mi(x, y, kapi_kat, 90): continue
                olu = ((i + 1) % ayar['olu'] == 0)
                n = no.get(tp, 0) + 1; no[tp] = n
                if ayar['yan']:
                    z = zf + LAMBA_Z
                    dxn, dyn = NORMAL[int(round(yaw))]
                    if mesh_aplik: mesh_aktor(mesh_aplik, (x, y, z), yaw, (1, 1, 1), tp, n, kat)
                    elif mesh_kure: mesh_aktor(mesh_kure, (x + dxn * 6, y + dyn * 6, z), 0, (0.08, 0.08, 0.08), tp, n, kat, mat_ampul)
                    lp = (x + dxn * 28, y + dyn * 28, z)
                else:
                    z = zf + TAVAN_YUK - 35.0
                    if tp == 'TEHLIKELI' and mesh_kafes: mesh_aktor(mesh_kafes, (x, y, zf + TAVAN_YUK), yaw, (0.5, 0.5, 0.5), tp, n, kat)
                    elif mesh_kure:
                        mesh_aktor(mesh_kure, (x, y, z), 0, (0.07, 0.07, 0.07), tp, n, kat, mat_ampul)
                        if mesh_sil: mesh_aktor(mesh_sil, (x, y, z + 16), 0, (0.008, 0.008, 0.32), tp, n, kat)   # kablo
                    lp = (x, y, z - 6)
                if olu: continue          # sonuk lamba: mesh var, isik yok (gercek karanlik)
                gol = golgeli_kalan > 0
                if gol: golgeli_kalan -= 1
                isik_aktor(tp, ayar, lp, gol, n, kat)
                istat[(tp, kat)] = istat.get((tp, kat), 0) + 1
            if SIS_ACIK:                                   # parca basi 1 yerel hafif sis
                cls = sinif('LocalFogVolume')
                if cls is None:
                    if 'LocalFogVolume sinifi yok' not in atlanan: atlanan.append('LocalFogVolume sinifi yok')
                else:
                    cx, cy = (r[0] + r[2]) / 2.0, (r[1] + r[3]) / 2.0
                    f = EAS.spawn_actor_from_class(cls, u.Vector(cx, cy, zf + TAVAN_YUK / 2.0))
                    f.set_actor_scale3d(u.Vector(max(0.2, (r[2] - r[0]) / 100.0), max(0.2, (r[3] - r[1]) / 100.0), TAVAN_YUK / 100.0))
                    try:
                        c = f.get_component_by_class(u.LocalFogVolumeComponent)
                        c.set_editor_property('radial_fog_extinction', SIS['radyal']); c.set_editor_property('height_fog_extinction', SIS['yukseklik'])
                        c.set_editor_property('fog_albedo', u.LinearColor(SIS['albedo'][0], SIS['albedo'][1], SIS['albedo'][2], 1.0))
                    except Exception as e: atlanan.append('sis ozellikleri atlandi: %s' % e)
                    no['sis'] = no.get('sis', 0) + 1; etiketle(f, tp, 'I', 900 + no['sis'], kat)
    if TOZ_ACIK:                                           # toz: proje icinde 'dust/toz' adli Niagara sistemi varsa
        sistem = None
        ar = u.AssetRegistryHelpers.get_asset_registry()
        for ad in ar.get_assets_by_path('/Game', recursive=True):
            if str(ad.asset_class_path.asset_name) == 'NiagaraSystem' and any(t in str(ad.asset_name).lower() for t in ('dust', 'toz', 'particle')):
                sistem = u.EditorAssetLibrary.load_asset(str(ad.package_name) + '.' + str(ad.asset_name)); break
        na = sinif('NiagaraActor')
        if sistem is None or na is None: atlanan.append('Niagara toz sistemi bulunamadi (dust/toz adli) -> toz atlandi')
        else:
            for k in tipler():
                r = k['dikdortgen']
                if uzunluk(r) < 500: continue
                for kat in KATLAR:
                    z = ZEMIN_Z[1] + (0 if kat == 1 else KAT2_DZ) + 120
                    a = EAS.spawn_actor_from_class(na, u.Vector((r[0] + r[2]) / 2.0, (r[1] + r[3]) / 2.0, z))
                    a.niagara_component.set_asset(sistem)
                    no['toz'] = no.get('toz', 0) + 1; etiketle(a, k['tip'], 'I', 950 + no['toz'], kat)
    cls = sinif('LambaSalinimi')                           # yalniz golgeli isikleri sallar; haritada yoksa tek tane ekle
    if cls is None: atlanan.append('LambaSalinimi sinifi yok (C++ derlenmemis olabilir) -> titreyen lamba atlandi')
    elif not any(a.get_class().get_name() == 'LambaSalinimi' for a in EAS.get_all_level_actors()):
        a = EAS.spawn_actor_from_class(cls, u.Vector(0, 0, 0)); a.set_actor_label('Dk_Koridor_Sistem_I000'); a.modify()
    print('isik/parca:', istat); print('atlanan:', atlanan)


try:
    calis()
except Exception:
    traceback.print_exc()
