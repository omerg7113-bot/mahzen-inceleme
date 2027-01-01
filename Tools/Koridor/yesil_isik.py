"""Rahatsiz edici yesil isiklar (EDITORDE calisir, idempotent): odalara bolca (ustten + yandan), koridorlara belli noktalarda;
direction light (gunes) tamamen kisilir. Yanip sonme icin C++ AYesilIsikYonetici gerekir (derlenmemisse isiklar sabit yesil kalir).
  PR = unreal.SystemLibrary.get_project_directory(); exec(open(PR + 'Tools/Koridor/yesil_isik.py', encoding='utf-8-sig').read())
Etiket Dk_Yesil_*; geri alma: Outliner'da Dk_Yesil_ ara-sil; gunesin eski degeri Saved/YesilGeriAl.json.
Cizgi: en kisa evre 0.12 sn (fotosensitivite). Carpisma/navmesh etkisi yok."""
import json, math, traceback, random
import unreal as u
exec(open(u.SystemLibrary.get_project_directory().replace(chr(92), '/') + 'Tools/Koridor/koridor_ortak.py', encoding='utf-8-sig').read())

ONEK = 'Dk_Yesil_'
ZC = {1: 593.0, 2: 874.0}
GUNES_YOGUNLUK = 0.0              # direction light: tamamen kisik (ModAtmosferi zaten oyunda 0'a ceker)
ODA_TAVAN = 2                     # oda/kat basina ustten
ODA_YAN = 2                       # oda/kat basina yandan
KOR_TAVAN = 1                     # koridor parcasi/kat basina ustten
KOR_YAN = 1                       # koridor parcasi/kat basina yandan
ISIK = dict(tavan=1.7, yan=1.3, yaricap=280.0)
MAT_YOL = '/Game/Mahzen/Materyal'
# renk (dogrusal) listesi: rahatsiz edici yesil tonlari
RENK = [(0.15, 1.0, 0.25), (0.55, 1.0, 0.08), (0.02, 0.85, 0.35), (0.05, 1.0, 0.6), (0.0, 0.7, 0.12),
        (0.45, 1.0, 0.65), (0.4, 0.85, 0.05), (0.05, 1.0, 0.15), (0.0, 0.95, 0.5)]
# oda: ad, ic alan, renk indeksi, desenler (0 dusme, 1 nefes, 2 bozuk tup, 3 kalp atisi)
ODALAR = [
    ('Salon', (70, 1566, 550, 3110), 0, (0, 2)), ('Mutfak', (-165, 3365, 515, 4370), 1, (2, 0)), ('Kutuphane', (780, 2590, 1585, 3210), 2, (1, 3)),
    ('Depo', (75, 560, 625, 1305), 3, (3, 2)), ('Tapinak', (780, 3470, 1585, 4070), 4, (1, 3)), ('Cocuk', (1920, 3260, 2630, 3950), 5, (0, 1)),
    ('Yatak', (1895, 2205, 2560, 2990), 6, (3, 0)), ('Ofis', (1940, 1040, 2600, 1835), 7, (2, 1)), ('Lavabo', (2040, 660, 2560, 910), 8, (1, 2)),
]
KOR_RENK = {'ANA': 4, 'SERVIS': 1, 'TEHLIKELI': 0}
KOR_DESEN = {'ANA': (1, 0), 'SERVIS': (2, 0), 'TEHLIKELI': (2, 3, 1)}

istat = {}; no = [0]; grp = [0]


def mat_hazirla():
    """M_YesilEmissive (Renk, Parlak parametreli) ve renk basina MI_Yesil_<i>; yoksa olusturur."""
    mel = u.MaterialEditingLibrary; at = u.AssetToolsHelpers.get_asset_tools()
    mp = MAT_YOL + '/M_YesilEmissive'
    if not u.EditorAssetLibrary.does_asset_exist(mp):
        mat = at.create_asset('M_YesilEmissive', MAT_YOL, u.Material, u.MaterialFactoryNew())
        mat.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
        col = mel.create_material_expression(mat, u.MaterialExpressionVectorParameter, -700, 0)
        col.set_editor_property('parameter_name', 'Renk'); col.set_editor_property('default_value', u.LinearColor(0.15, 1.0, 0.25, 1.0))
        par = mel.create_material_expression(mat, u.MaterialExpressionScalarParameter, -700, 220)
        par.set_editor_property('parameter_name', 'Parlak'); par.set_editor_property('default_value', 1.0)
        yog = mel.create_material_expression(mat, u.MaterialExpressionConstant, -700, 400); yog.set_editor_property('r', 8.0)
        m1 = mel.create_material_expression(mat, u.MaterialExpressionMultiply, -420, 80)
        m2 = mel.create_material_expression(mat, u.MaterialExpressionMultiply, -220, 160)
        mel.connect_material_expressions(col, '', m1, 'A'); mel.connect_material_expressions(par, '', m1, 'B')
        mel.connect_material_expressions(m1, '', m2, 'A'); mel.connect_material_expressions(yog, '', m2, 'B')
        mel.connect_material_property(m2, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
        mel.recompile_material(mat); u.EditorAssetLibrary.save_loaded_asset(mat)
    ana = u.EditorAssetLibrary.load_asset(mp)
    mics = []
    for i, c in enumerate(RENK):
        yol = '%s/MI_Yesil_%d' % (MAT_YOL, i)
        if not u.EditorAssetLibrary.does_asset_exist(yol):
            mi = at.create_asset('MI_Yesil_%d' % i, MAT_YOL, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
            mi.set_editor_property('parent', ana)
            mel.set_material_instance_vector_parameter_value(mi, 'Renk', u.LinearColor(c[0], c[1], c[2], 1.0))
            u.EditorAssetLibrary.save_loaded_asset(mi)
        mics.append(u.EditorAssetLibrary.load_asset(yol))
    return mics


def tavan_nesneleri(zc):
    return [(a.get_actor_location().x, a.get_actor_location().y) for a in EAS.get_all_level_actors()
            if not a.get_actor_label().startswith(ONEK) and zc - 130 < a.get_actor_location().z < zc + 40]


def temiz(x, y, liste, r=90.0):
    return not any((x - a) ** 2 + (y - b) ** 2 < r * r for a, b in liste)


def renk255(c):
    f = lambda v: int(255 * (v ** (1 / 2.2)))
    return u.Color(f(c[0]), f(c[1]), f(c[2]), 255)


def grup_kur(ad, kat, tur, x, y, z, yaw, rk, desen, mics, kup):
    """Bir yesil isik grubu: gorunur emissive mesh + PointLight; ayni 'Grp_n' ve 'Desen_k' etiketleri."""
    grp[0] += 1; n = grp[0]
    etiketler = [u.Name('YesilTitrek'), u.Name('Grp_%d' % n), u.Name('Desen_%d' % desen)]
    # mesh
    a = EAS.spawn_actor_from_class(u.StaticMeshActor, u.Vector(x, y, z), u.Rotator(0, 0, yaw))
    c = a.static_mesh_component; c.set_static_mesh(kup)
    if tur == 'tavan': a.set_actor_scale3d(u.Vector(0.55, 0.05, 0.035))
    else: a.set_actor_scale3d(u.Vector(0.06, 0.08, 0.28))
    c.set_material(0, mics[rk])
    c.set_collision_profile_name('NoCollision'); c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    c.set_editor_property('can_ever_affect_navigation', False); c.set_editor_property('cast_shadow', False)
    a.set_editor_property('tags', etiketler)
    no[0] += 1; a.set_actor_label('%s%s_%s_M%03d%s' % (ONEK, ad, tur, no[0], '' if kat == 1 else '_2'))
    try: a.set_folder_path('Oda_Dekor/Yesil')
    except Exception: pass
    a.modify()
    # isik
    r = math.radians(yaw)
    if tur == 'tavan': lp = (x, y, z - 14)
    else: lp = (x + math.cos(r) * 24, y + math.sin(r) * 24, z)
    l = EAS.spawn_actor_from_class(u.PointLight, u.Vector(*lp))
    lc = l.get_component_by_class(u.PointLightComponent)
    lc.set_mobility(u.ComponentMobility.MOVABLE)
    lc.set_editor_property('intensity', ISIK[tur]); lc.set_editor_property('attenuation_radius', ISIK['yaricap']); lc.set_editor_property('source_radius', 0.0)
    lc.set_editor_property('light_color', renk255(RENK[rk])); lc.set_cast_shadows(False)
    l.set_editor_property('tags', etiketler)
    l.set_actor_label('%s%s_%s_I%03d%s' % (ONEK, ad, tur, no[0], '' if kat == 1 else '_2'))
    try: l.set_folder_path('Oda_Dekor/Yesil')
    except Exception: pass
    l.modify()
    istat[(ad, tur)] = istat.get((ad, tur), 0) + 1


def calis():
    kayit = {}
    for a in EAS.get_all_level_actors():                                   # direction light: tamamen kis
        if a.get_class().get_name() == 'DirectionalLight':
            c = a.get_component_by_class(u.DirectionalLightComponent)
            kayit[a.get_path_name()] = c.get_editor_property('intensity')
            c.set_editor_property('intensity', GUNES_YOGUNLUK); a.modify()
    json.dump(kayit, open(PROJE + 'Saved/YesilGeriAl.json', 'w'))
    sil = 0
    for a in EAS.get_all_level_actors():
        if a.get_actor_label().startswith(ONEK): a.destroy_actor(); sil += 1
    print('eski silinen', sil, 'gunes kayit', kayit)
    mics = mat_hazirla(); kup = varlik(['/Engine/BasicShapes/Cube'])
    kap_hepsi = kapilar()
    for kat in (1, 2):
        zc = ZC[kat]; zf = ZEMIN_Z[1] + (0.0 if kat == 1 else KAT2_DZ)
        kap = [(kx, ky, kz) for kx, ky, kz in kap_hepsi if abs(kz - zf) < 120]
        mevcut = tavan_nesneleri(zc)
        tohum('yesil', kat)
        for ad, (x0, y0, x1, y1), rk, desenler in ODALAR:
            for _ in range(ODA_TAVAN):                                    # ustten
                for _d in range(30):
                    x = random.uniform(x0 + 60, x1 - 60); y = random.uniform(y0 + 60, y1 - 60)
                    if temiz(x, y, mevcut): break
                else: continue
                mevcut.append((x, y))
                grup_kur(ad, kat, 'tavan', x, y, zc - 3, random.uniform(0, 180), rk, random.choice(desenler), mics, kup)
            for _ in range(ODA_YAN):                                      # yandan (duvar, 200 cm)
                for _d in range(40):
                    yan = random.choice(('x0', 'x1', 'y0', 'y1'))
                    if yan in ('x0', 'x1'): x = (x0 + 8) if yan == 'x0' else (x1 - 8); y = random.uniform(y0 + 80, y1 - 80); yaw = 0.0 if yan == 'x0' else 180.0
                    else: y = (y0 + 8) if yan == 'y0' else (y1 - 8); x = random.uniform(x0 + 80, x1 - 80); yaw = 90.0 if yan == 'y0' else -90.0
                    if not kapida_mi(x, y, kap, 110): break
                else: continue
                grup_kur(ad, kat, 'yan', x, y, zf + 200, yaw, rk, random.choice(desenler), mics, kup)
        for k in tipler():                                                # koridorlar: belli noktalar
            tp = k['tip']; r = k['dikdortgen']; ek = eksen(r); L = uzunluk(r); L0 = r[1] if ek == 'y' else r[0]
            for tur, adet in (('tavan', KOR_TAVAN), ('yan', KOR_YAN)):
                for _ in range(adet):
                    for _d in range(40):
                        s = L0 + UC_PAYI + random.random() * max(1.0, L - 2 * UC_PAYI)
                        if tur == 'tavan': x, y, _y = yerlestir(r, s, 0, 0); yaw = random.uniform(0, 180); z = zc - 3
                        else:
                            x, y, ny = yerlestir(r, s, random.choice((-1, 1)), 8); yaw = ny; z = zf + 200
                        if kapida_mi(x, y, kap, 110) or (tur == 'tavan' and not temiz(x, y, mevcut)): continue
                        break
                    else: continue
                    if tur == 'tavan': mevcut.append((x, y))
                    grup_kur(k['ad'], kat, tur, x, y, z, yaw, KOR_RENK[tp], random.choice(KOR_DESEN[tp]), mics, kup)
    yon = sinif('YesilIsikYonetici')
    if yon is None: print('UYARI: YesilIsikYonetici sinifi yok (C++ derlenmemis) -> isiklar sabit yesil, yanip sonme yok')
    else:
        a = EAS.spawn_actor_from_class(yon, u.Vector(0, 0, 0)); a.set_actor_label(ONEK + 'Yonetici'); a.modify(); print('yonetici eklendi')
    print('yesil gruplar:', grp[0], istat)


try:
    calis()
except Exception:
    traceback.print_exc()
