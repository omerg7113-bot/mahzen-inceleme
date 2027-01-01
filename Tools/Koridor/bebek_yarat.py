"""Yaramaz bebek (ARahatsizBebek) + devrilebilir fizikli esyalar (EDITORDE calisir, idempotent). C++ derlendikten SONRA calistir.
  PR = unreal.SystemLibrary.get_project_directory(); exec(open(PR + 'Tools/Koridor/bebek_yarat.py', encoding='utf-8-sig').read())
Tek bebek: Cocuk odasinda baslar. Etiketler: Dk_Bebek_Yaramaz (bebek), Dk_Devrilir_### (fizikli esyalar, etiket 'Devrilir').
Geri alma: Outliner'da Dk_Bebek_ / Dk_Devrilir_ ara-sil. Tum Dk_Koridor_*_B### (eski sabit bebekler) silinir."""
import traceback, random, math
import unreal as u
exec(open(u.SystemLibrary.get_project_directory().replace(chr(92), '/') + 'Tools/Koridor/koridor_ortak.py', encoding='utf-8-sig').read())

BOY = 64.0                                      # bebek boyu (cm)
CURSED_MESH = '/Game/BebekAnim/Cursed/SKM_CursedDoll'   # Fab Cursed Doll, Tools/BebekAnim ile riglendi
SADECE_BEBEK = bool(globals().get('SADECE_BEBEK', False))   # exec oncesi SADECE_BEBEK=True verilirse yalniz bebek (esyalar korunur)
BASLANGIC = (2242.0, 3700.0, 351.0)             # Cocuk odasi (navmesh uzerinde dogrulandi)
DEVRILIR_KAT = {1: 7, 2: 4}                     # kat basina fizikli esya adedi
FENER_UZUNLUK = 18.0                            # calinan fener boyu (cm)
SES = dict(ses_kikirda='/Game/Audio/Kiz/Bebek_Kikirda', ses_zipla='/Game/Audio/Kiz/Bebek_Zipla', ses_devir='/Game/Audio/SFX/impactMetal_medium_000',
           ses_kapi='/Game/Audio/Uretilen/Kapi_Vurma_2', ses_adim='/Game/Audio/SFX/footstep_wood_001')
F = '/Game/Fishermans_Cabin/Meshes/'
PH = '/Game/PolyHaven/Ev/'
ESYA = [F + 'Wooden_Crates/SM_Wooden_Crates_01', F + 'Wooden_Crates/SM_Wooden_Crates_02', F + 'Barrel/SM_Barrel_02', PH + 'Barrel_01/Barrel_01_1k/StaticMeshes/Barrel_01_1k',
        PH + 'WoodenChair_01/WoodenChair_01_1k/StaticMeshes/WoodenChair_01_1k', PH + 'SchoolChair_01/SchoolChair_01_1k/StaticMeshes/SchoolChair_01_1k',
        PH + 'Lantern_01/Lantern_01_1k/StaticMeshes/Lantern_01']


def mesh_ad(ad):
    for a in u.AssetRegistryHelpers.get_asset_registry().get_assets_by_path('/Game', recursive=True):
        if str(a.asset_class_path.asset_name) == 'StaticMesh' and str(a.asset_name) == ad:
            return u.EditorAssetLibrary.load_asset(str(a.package_name) + '.' + str(a.asset_name))
    return None


def carpismasi_var(m):
    try:
        bs = m.get_editor_property('body_setup'); ag = bs.get_editor_property('agg_geom')
        return len(ag.get_editor_property('convex_elems')) + len(ag.get_editor_property('box_elems')) + len(ag.get_editor_property('sphere_elems')) + len(ag.get_editor_property('sphyl_elems')) > 0
    except Exception:
        return False


def calis():
    cls = sinif('RahatsizBebek')
    if cls is None:
        print('HATA: RahatsizBebek sinifi yok (C++ derlenmemis). Once derle.'); return
    for a in EAS.get_all_level_actors():
        l = a.get_actor_label()
        if l.startswith('Dk_Bebek_') or (l.startswith('Dk_Devrilir_') and not SADECE_BEBEK): a.destroy_actor()
    if not SADECE_BEBEK: eski_sil('B')           # eski sabit koridor bebekleri (Dk_Koridor_*_B###); SADECE_BEBEK'te dokunulmaz
    # ---- bebek (iskeletli: kizin KillerDoll govdesi + KizAnim animasyonlari; kucuk olcek)
    sm = u.EditorAssetLibrary.load_asset(CURSED_MESH) or u.EditorAssetLibrary.load_asset('/Game/FreeKillerDoll/Giyimli/SKM_KillerDollGiyimli')
    if sm is None: print('HATA: iskeletli bebek mesh yok'); return
    OLCEK = 0.23 if sm.get_name() == 'SKM_CursedDoll' else 0.40         # cursed doll 269 cm ham boy -> ~62 cm
    a = EAS.spawn_actor_from_class(cls, u.Vector(*BASLANGIC), u.Rotator(0, 0, random.uniform(0, 360)))
    bd = a.get_editor_property('beden'); bd.set_editor_property('skeletal_mesh_asset', sm)
    a.set_actor_scale3d(u.Vector(OLCEK, OLCEK, OLCEK))
    AD = '/Game/BebekAnim/Cursed/'
    for alan, yol in (('anim_bekle', AD + 'Bebek_Bekle'), ('anim_yuru', AD + 'Bebek_Yuru'), ('anim_kos', AD + 'Bebek_Kos'),
                      ('anim_firlat', AD + 'Bebek_Firlat'), ('anim_vur', AD + 'Bebek_Tut'),
                      ('anim_hazirla', AD + 'Bebek_Hazirla'), ('anim_sicra', AD + 'Bebek_Sicra'),
                      ('anim_tut', AD + 'Bebek_Tut'), ('anim_geri', AD + 'Bebek_Geri')):
        an = varlik([yol])
        if an is not None: a.set_editor_property(alan, an)
        else: print('UYARI: animasyon yok', yol)
    bd.set_editor_property('animation_mode', u.AnimationMode.ANIMATION_SINGLE_NODE)
    fm = mesh_ad('FlaslightD29') or mesh_ad('FlashlightUV')
    if fm is not None:
        fb = fm.get_bounding_box(); ol = FENER_UZUNLUK / max(fb.max.x - fb.min.x, fb.max.y - fb.min.y, fb.max.z - fb.min.z, 1.0)
        a.set_editor_property('fener_mesh', fm); a.set_editor_property('fener_olcek', ol)
    else: print('UYARI: fener mesh bulunamadi (calinan fener gorunmez)')
    for k, y in SES.items():
        s_ = varlik([y])
        if s_ is not None: a.set_editor_property(k, s_)
        else: print('UYARI: ses yok', y)
    a.set_actor_label('Dk_Bebek_Yaramaz'); a.modify()
    print('bebek yerlestirildi', BASLANGIC, 'olcek', OLCEK, 'mesh', sm.get_name())
    if SADECE_BEBEK: return                      # fizikli esyalar yeniden kurulmaz
    # ---- devrilebilir fizikli esyalar
    meshler = []
    for y in ESYA:
        mm = varlik([y])
        if mm is None: continue
        if carpismasi_var(mm): meshler.append(mm)
        else: print('atlandi (carpisma yok):', y.split('/')[-1])
    if not meshler: print('UYARI: carpismali esya meshi yok -> devrilebilir esya konmadi'); return
    kap_hepsi = kapilar(); n = 0
    parcalar = [k for k in tipler() if uzunluk(k['dikdortgen']) > 450]
    for kat in (1, 2):
        zf = ZEMIN_Z[1] + (0.0 if kat == 1 else KAT2_DZ)
        kap = [(kx, ky, kz) for kx, ky, kz in kap_hepsi if abs(kz - zf) < 120]
        mevcut = [(x.get_actor_location().x, x.get_actor_location().y) for x in EAS.get_all_level_actors() if zf - 5 < x.get_actor_location().z < zf + 120 and x.get_class().get_name() in ('StaticMeshActor', 'Bp_Kasa_C', 'bm_key_C', 'SkeletalMeshActor')]
        tohum('devrilir', kat)
        for _ in range(DEVRILIR_KAT[kat]):
            for _d in range(60):
                k = random.choice(parcalar); r = k['dikdortgen']
                s_ = (r[1] if eksen(r) == 'y' else r[0]) + UC_PAYI + random.random() * max(1.0, uzunluk(r) - 2 * UC_PAYI)
                x, y, yaw = yerlestir(r, s_, random.choice((-1, 1)), 55)
                if kapida_mi(x, y, kap, 220) or any((x - p) ** 2 + (y - q) ** 2 < 110 ** 2 for p, q in mevcut): continue
                break
            else: continue
            mm = random.choice(meshler); b = mm.get_bounding_box()
            e = EAS.spawn_actor_from_class(u.StaticMeshActor, u.Vector(x, y, zf - b.min.z + 2), u.Rotator(0, 0, random.uniform(0, 360)))
            c = e.static_mesh_component; c.set_mobility(u.ComponentMobility.MOVABLE); c.set_static_mesh(mm)
            c.set_collision_profile_name('PhysicsActor'); c.set_simulate_physics(True); c.set_enable_gravity(True)
            c.set_editor_property('can_ever_affect_navigation', False)
            e.set_editor_property('tags', [u.Name('Devrilir')])
            try: e.set_replicates(True); e.set_replicate_movement(True)
            except Exception: pass
            n += 1; e.set_actor_label('Dk_Devrilir_%03d' % n); e.modify(); mevcut.append((x, y))
            try: e.set_folder_path('Oda_Dekor/Devrilir')
            except Exception: pass
    print('devrilebilir esya', n)


try:
    calis()
except Exception:
    traceback.print_exc()
