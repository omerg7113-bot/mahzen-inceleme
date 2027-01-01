"""25.12: evdeki gorunur hatalar (Docs/EV_50_IYILESTIRME_25_12.md). Editorde MCP ile calisir, tekrar calistirilabilir.
Yedek: Saved/Yedek_25_12_harita. Kaldirilan korniş ornegi: Saved/Zemin24/ornekler.json (DuvarSilmeTavan 21)."""
import unreal as u, traceback, json
S = u.get_editor_subsystem(u.EditorActorSubsystem); MEL = u.MaterialEditingLibrary
MP = u.MaterialProperty; AT = u.AssetToolsHelpers.get_asset_tools()
V = u.Vector; R = lambda y=0: u.Rotator(roll=0, pitch=0, yaw=y)
DEG = []; RAP = []
def hepsi(): return S.get_all_level_actors()
def bul(ad, z=None):
    l = [a for a in hepsi() if a.get_actor_label() == ad and (z is None or abs(a.get_actor_location().z - z) < 25)]
    if len(l) != 1: RAP.append('BULUNAMADI %s %d' % (ad, len(l)))
    return l[0] if len(l) == 1 else None
def tasi(a, yer, yaw=None, olcek=None):
    if not a: return
    a.modify(); a.set_actor_location(V(*yer), False, True)
    if yaw is not None: a.set_actor_rotation(R(yaw), True)
    if olcek: a.set_actor_scale3d(V(olcek, olcek, olcek))
    RAP.append('tasindi ' + a.get_actor_label())
def yeni(ad, mesh, yer, olcek=(1, 1, 1), mat=None, carp=True, yaw=0, oynar=False, uzak=True):
    for a in hepsi():
        if a.get_actor_label() == ad: S.destroy_actor(a)      # yalniz bu betigin ekledigi EvD_ adlari
    a = S.spawn_actor_from_class(u.StaticMeshActor, V(*yer), R(yaw)); a.set_actor_label(ad); a.set_folder_path('EvDuzeltme')
    c = a.static_mesh_component
    if oynar: c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_static_mesh(u.load_asset(mesh) if isinstance(mesh, str) else mesh); a.set_actor_scale3d(V(*olcek))
    if mat: c.set_material(0, mat)
    if not carp: c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION); c.set_editor_property('can_ever_affect_navigation', False)
    if not uzak: a.set_editor_property('is_spatially_loaded', False)
    RAP.append('eklendi ' + ad); return a
def kutu(ad, x0, x1, y0, y1, z0, z1, mat):
    return yeni(ad, '/Engine/BasicShapes/Cube', ((x0+x1)/2, (y0+y1)/2, (z0+z1)/2), ((x1-x0)/100, (y1-y0)/100, (z1-z0)/100), mat)
def demir():
    y = '/Game/Mahzen/DisMekan/Materyal/MI_DovmeDemir'
    if not u.EditorAssetLibrary.does_asset_exist(y):
        m = AT.create_asset('MI_DovmeDemir', '/Game/Mahzen/DisMekan/Materyal', u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(m, u.load_asset('/Game/Mahzen/DisMekan/Materyal/M_DM_Duz'))
        MEL.set_material_instance_vector_parameter_value(m, 'Ton', u.LinearColor(0.085, 0.078, 0.07, 1))
        MEL.set_material_instance_vector_parameter_value(m, 'Isima', u.LinearColor(0, 0, 0, 1))
        for k, v in (('Puruzluluk', 0.58), ('Metal', 0.85), ('Spekuler', 0.4)): MEL.set_material_instance_scalar_parameter_value(m, k, v)
        MEL.update_material_instance(m); u.EditorAssetLibrary.save_loaded_asset(m, False)
    return u.load_asset(y)
def boya():
    """13: MI_Trim'in kamuflaj gibi dokusu: ayni parametre adlariyla dusuk karsitlikli eski boyali ahsap."""
    y = '/Game/Mahzen/DisMekan/Materyal/M_DM_EskiBoya'
    if not u.EditorAssetLibrary.does_asset_exist(y):
        m = AT.create_asset('M_DM_EskiBoya', '/Game/Mahzen/DisMekan/Materyal', u.Material, u.MaterialFactoryNew())
        E = lambda t, x, yy: MEL.create_material_expression(m, t, x, yy)
        D = '/Game/Mahzen/DisMekan/Doku/T_wood_peeling_paint_weathered_'
        def tex(ad, dosya, tip, yy):
            e = E(u.MaterialExpressionTextureSampleParameter2D, -900, yy); e.set_editor_property('parameter_name', ad)
            e.set_editor_property('texture', u.load_asset(D + dosya)); e.set_editor_property('sampler_type', tip); return e
        T = u.MaterialSamplerType
        def tip(dosya, normal=False):
            t = u.load_asset(D + dosya)
            if normal: return T.SAMPLERTYPE_NORMAL
            if t.get_editor_property('srgb'): return T.SAMPLERTYPE_COLOR
            return T.SAMPLERTYPE_MASKS if 'MASKS' in str(t.get_editor_property('compression_settings')) else T.SAMPLERTYPE_LINEAR_COLOR
        r = tex('Renk', 'diff_1k', tip('diff_1k'), -300); n = tex('Normal', 'nor_dx_1k', tip('', True) if False else T.SAMPLERTYPE_NORMAL, 100); p = tex('Puruz', 'rough_1k', tip('rough_1k'), 400)
        ton = E(u.MaterialExpressionVectorParameter, -900, -550); ton.set_editor_property('parameter_name', 'Ton'); ton.set_editor_property('default_value', u.LinearColor(0.8, 0.8, 0.74, 1))
        c = E(u.MaterialExpressionCustom, -450, -300); c.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT3)
        c.set_editor_property('code', 'float g=dot(R,float3(0.3,0.59,0.11));\nfloat3 b=float3(0.115,0.098,0.078);\nreturn lerp(b,b*(0.55+2.2*g),0.75)*T/0.78;')
        gi = []
        for ad in ('R', 'T'):
            i = u.CustomInput(); i.set_editor_property('input_name', ad); gi.append(i)
        c.set_editor_property('inputs', gi)
        ok = [MEL.connect_material_expressions(r, 'RGB', c, 'R'), MEL.connect_material_expressions(ton, '', c, 'T'), MEL.connect_material_property(c, '', MP.MP_BASE_COLOR)]
        fl = E(u.MaterialExpressionCustom, -450, 100); fl.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT3); fl.set_editor_property('code', 'return normalize(float3(N.xy*0.55,N.z));')
        i = u.CustomInput(); i.set_editor_property('input_name', 'N'); fl.set_editor_property('inputs', [i])
        ok += [MEL.connect_material_expressions(n, 'RGB', fl, 'N'), MEL.connect_material_property(fl, '', MP.MP_NORMAL)]
        rr = E(u.MaterialExpressionCustom, -450, 400); rr.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT1); rr.set_editor_property('code', 'return lerp(0.62,0.92,P.x);')
        i = u.CustomInput(); i.set_editor_property('input_name', 'P'); rr.set_editor_property('inputs', [i])
        ok += [MEL.connect_material_expressions(p, 'RGB', rr, 'P'), MEL.connect_material_property(rr, '', MP.MP_ROUGHNESS)]
        MEL.recompile_material(m); u.EditorAssetLibrary.save_loaded_asset(m, False); RAP.append('M_DM_EskiBoya baglanti %s' % all(ok))
    t = u.load_asset('/Game/Mahzen/DisMekan/Materyal/MI_Trim'); t.modify(); MEL.set_material_instance_parent(t, u.load_asset(y)); MEL.update_material_instance(t)
    u.EditorAssetLibrary.save_loaded_asset(t, False); RAP.append('MI_Trim yeni ana malzeme')
def kapi_demiri(mat):
    """19: halka tokmak + ayna + menteşe kuşaklari; kanat yerel ekseni: x kalinlik, y 0..79, z 0..238."""
    y = '/Game/Mahzen/DisMekan/Mesh/SM_OnKapi_Demir'
    if not u.EditorAssetLibrary.does_asset_exist(y):
        G = u.GeometryScript_Primitives; o = u.GeometryScriptPrimitiveOptions(); d = u.new_object(u.DynamicMesh)
        T = lambda x, yy, z, p=0, yaw=0: u.Transform(location=V(x, yy, z), rotation=u.Rotator(roll=0, pitch=p, yaw=yaw), scale=V(1, 1, 1))
        orta = u.GeometryScriptPrimitiveOriginMode.CENTER
        for s in (-1, 1):
            G.append_cylinder(d, o, T(s*5.0, 68, 105, 90), 9.0, 3.0, 28, 0, True, orta)
            G.append_sphere_lat_long(d, o, T(s*8.5, 68, 105), 6.8, 14, 22, orta)
            G.append_torus(d, o, T(s*13.5, 68, 95.5, 90), u.GeometryScriptRevolveOptions(), 9.0, 1.15, 28, 10, orta)
            G.append_box(d, o, T(s*5.6, 68, 80), 3.2, 6.0, 11.0, 0, 0, 0, orta)
            for z in (90, 168):
                G.append_box(d, o, T(s*5.9, 27, z), 4.2, 54, 6.0, 0, 0, 0, orta)
                for yy in (6, 20, 34, 48): G.append_sphere_lat_long(d, o, T(s*8.0, yy, z), 1.5, 8, 10, orta)
        so = u.GeometryScriptCreateNewStaticMeshAssetOptions(); so.set_editor_property('enable_collision', False)
        r = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(d, y, so); RAP.append('kapi demiri mesh %s' % (r,))
        sm = u.load_asset(y); sm.set_material(0, mat); u.EditorAssetLibrary.save_loaded_asset(sm, False)
    for t in ('Sol', 'Sag'):
        k = bul('DM_OnKapi_' + t)
        if not k: continue
        l = k.get_actor_location(); c = k.static_mesh_component; k.modify(); c.modify(); c.set_material(2, mat)
        a = yeni('EvD_OnKapiDemir_' + t, y, (l.x, l.y, l.z), mat=mat, carp=False, yaw=k.get_actor_rotation().yaw, oynar=True, uzak=False)
        a.attach_to_actor(k, '', u.AttachmentRule.KEEP_WORLD, u.AttachmentRule.KEEP_WORLD, u.AttachmentRule.KEEP_WORLD, False)
def kornis():
    """23, 30, 34: ust kat dosemesiyle ayni yukseklikte (643) duran kornisler 2.5 cm iner; merdiven boslugundan gecen kaldirilir."""
    a = bul('DuvarSilmeTavan')
    c = a.get_components_by_class(u.InstancedStaticMeshComponent)[0]; a.modify(); c.modify(); n = 0; sil = []
    for i in range(c.get_instance_count()):
        t = c.get_instance_transform(i, True); t = t[-1] if isinstance(t, tuple) else t; p = t.translation
        if abs(p.x-1184) < 1 and abs(p.y-623) < 1: sil.append(i); continue
        if abs(p.z-639) < 0.6:
            t.translation = V(p.x, p.y, p.z-2.5); c.update_instance_transform(i, t, True, True, True); n += 1
    for i in sil: c.remove_instance(i)
    RAP.append('kornis inen %d kaldirilan %d kalan %d' % (n, len(sil), c.get_instance_count()))
def calis():
    with u.ScopedEditorTransaction('Ev 13 hata'):
        tas = u.load_asset('/Game/Mahzen/Materyal/MI_Mahzen_Duvar_Tas_A') or [m for a in hepsi() if a.get_actor_label() == 'KrokiDuvar_K1_X3357_T12' for m in a.static_mesh_component.get_materials()][0]
        d = demir(); boya(); kornis(); kapi_demiri(d)
        a = bul('MZ_UstBasamak_13')                                                            # 18
        if a and a.get_actor_location().z > 193: l = a.get_actor_location(); tasi(a, (l.x, l.y, l.z-4))
        for k, z0, z1 in (('K1', 346, 596), ('K2', 638, 878)):                                  # 21/22
            kutu('EvD_MutfakDolgu_' + k, -176, 49, 3357, 3439, z0, z1, tas); kutu('EvD_MutfakKose_' + k, 28, 60, 3419, 3450, z0, z1, tas)
            kutu('EvD_BatiDolgu_' + k, 674, 758, 4084, 4330, z0, z1, tas)
        tasi(bul('Dk_Mut_AsiRaf_2'), (512.8, 4130, 798.5), 90)                                  # 32
        tasi(bul('Dk_Mut_Caydanlik_2', 749) or bul('Dk_Mut_Caydanlik_2', 730.6), (402.1, 3632, 730.4))   # 33
        zincir = '/Engine/BasicShapes/Cylinder'
        tasi(bul('Dk_Mahzen_TavanDekor_asili_ahsap_089_2'), (1182.5, 2900, 801.1), olcek=1.5); yeni('EvD_Aski_Kutuphane', zincir, (1182.5, 2900, 866.5), (0.012, 0.012, 0.16), d, False)   # 40
        tasi(bul('Dk_Mahzen_TavanDekor_asili_fener_106_2'), (2137.5, 2597.5, 826.8), olcek=1.4); yeni('EvD_Aski_Yatak', zincir, (2137.5, 2597.5, 870.5), (0.012, 0.012, 0.08), d, False)
        h = bul('Dekor_HaliYeni_Cocuk_2')                                                       # 45
        if h:
            h.modify(); c = h.static_mesh_component; c.modify(); h.set_actor_hidden_in_game(True); c.set_visibility(False); c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION); RAP.append('hali gizlendi')
try:
    if u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(): RAP.append('PIE ACIK, YAPILMADI')
    else: calis()
except Exception: RAP.append(traceback.format_exc())
print(json.dumps({'rapor': RAP}, ensure_ascii=False))
