# Memur Selim'i oyuna aktarir. AYRI ISLEMDE calisir (MCP ile ASLA):
#   UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script="<bu dosya>" -unattended -nop4 -nosplash -nullrhi -stdout -FullStdOutLogOutput
import unreal as u, os, traceback
K = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()), 'Karakol', 'memur', 'oyun'); H = '/Game/Mahzen/Selim'
AT = u.AssetToolsHelpers.get_asset_tools(); EL = u.EditorAssetLibrary; ME = u.MaterialEditingLibrary
def al(dosya, yol, ad, secenek=None):
    t = u.AssetImportTask(); t.filename = os.path.join(K, dosya); t.destination_path = yol; t.destination_name = ad; t.automated = True; t.replace_existing = True; t.replace_existing_settings = True; t.save = False
    if secenek: t.options = secenek
    AT.import_asset_tasks([t]); a = EL.load_asset(yol + '/' + ad); print('SELIMA', ad, a is not None); return a
try:
    T = {}
    for g in ('Yuz', 'Govde'):
        for e in 'DNR':
            a = al('T_Selim_%s_%s.png' % (g, e), H, 'T_Selim_%s_%s' % (g, e)); a.set_editor_property('srgb', e == 'D')
            a.set_editor_property('compression_settings', {'D': u.TextureCompressionSettings.TC_DEFAULT, 'N': u.TextureCompressionSettings.TC_NORMALMAP, 'R': u.TextureCompressionSettings.TC_MASKS}[e]); T[g + e] = a; EL.save_loaded_asset(a, False)
    def malzeme(ad, kur):
        y = H + '/' + ad
        m = EL.load_asset(y) if EL.does_asset_exist(y) else AT.create_asset(ad, H, u.Material, u.MaterialFactoryNew()); ME.delete_all_material_expressions(m)
        kur(m); m.set_editor_property('used_with_skeletal_mesh', True); m.set_editor_property('used_with_morph_targets', True); ME.recompile_material(m); EL.save_loaded_asset(m, False); return m
    def ana(g):
        def kur(m):
            n = lambda s, e, y: (lambda x: (x.set_editor_property('texture', T[g + e]), x.set_editor_property('sampler_type', s), x)[2])(ME.create_material_expression(m, u.MaterialExpressionTextureSample, -700, y))
            d = n(u.MaterialSamplerType.SAMPLERTYPE_COLOR, 'D', -200); ME.connect_material_property(d, 'RGB', u.MaterialProperty.MP_BASE_COLOR)
            b = n(u.MaterialSamplerType.SAMPLERTYPE_NORMAL, 'N', 400); ME.connect_material_property(b, 'RGB', u.MaterialProperty.MP_NORMAL)
            r = n(u.MaterialSamplerType.SAMPLERTYPE_MASKS, 'R', 100); k = ME.create_material_expression(m, u.MaterialExpressionLinearInterpolate, -300, 100)   # ten ve kumas plastik gibi parlamasin
            k.set_editor_property('const_a', .48 if g == 'Yuz' else .42); k.set_editor_property('const_b', .95); ME.connect_material_expressions(r, 'R', k, 'Alpha'); ME.connect_material_property(k, '', u.MaterialProperty.MP_ROUGHNESS)
            s = ME.create_material_expression(m, u.MaterialExpressionConstant, -300, 260); s.set_editor_property('r', .32); ME.connect_material_property(s, '', u.MaterialProperty.MP_SPECULAR)
        return kur
    def agiz(m):
        c = ME.create_material_expression(m, u.MaterialExpressionConstant3Vector, -300, 0); c.set_editor_property('constant', u.LinearColor(.012, .004, .004, 1)); ME.connect_material_property(c, '', u.MaterialProperty.MP_BASE_COLOR)
        r = ME.create_material_expression(m, u.MaterialExpressionConstant, -300, 150); r.set_editor_property('r', .8); ME.connect_material_property(r, '', u.MaterialProperty.MP_ROUGHNESS)
    M = {'Yuz': malzeme('M_Selim_Yuz', ana('Yuz')), 'Govde': malzeme('M_Selim_Govde', ana('Govde')), 'Agiz': malzeme('M_Selim_Agiz', agiz)}
    o = u.FbxImportUI(); o.import_mesh = True; o.import_as_skeletal = True; o.import_animations = False; o.import_materials = False; o.import_textures = False; o.create_physics_asset = False
    o.mesh_type_to_import = u.FBXImportType.FBXIT_SKELETAL_MESH; d = o.skeletal_mesh_import_data; d.set_editor_property('import_morph_targets', True); d.set_editor_property('use_t0_as_ref_pose', True)
    sm = al('SK_MemurSelim.fbx', H, 'SK_MemurSelim', o); L = list(sm.get_editor_property('materials'))
    for x in L:
        ad = str(x.material_slot_name); x.set_editor_property('material_interface', M['Yuz' if 'Yuz' in ad else 'Agiz' if 'Agiz' in ad else 'Govde']); print('SELIMA yuva', ad)
    sm.set_editor_property('materials', L); b = sm.get_bounds()
    print('SELIMA sinir', [round(v, 1) for v in (b.origin.x, b.origin.y, b.origin.z, b.box_extent.x, b.box_extent.y, b.box_extent.z)]); print('SELIMA mimik', [str(x) for x in sm.get_all_morph_target_names()] if hasattr(sm, 'get_all_morph_target_names') else len(sm.get_editor_property('morph_targets')))
    s = al('selim_miril.wav', '/Game/Audio/Harita', 'Kar_SelimMiril'); EL.save_loaded_asset(s, False)
    print('SELIMA kayit', EL.save_directory(H, False, True), EL.list_assets(H))
except Exception: print('SELIMA HATA', traceback.format_exc())
print('SELIMA BITTI')
