# Selim'in sigara icebilen modeli -> /Game/Mahzen/Selim/SK_MemurSelim2 (doku, ses ve ana malzemeler selim_aktar.py'den). AYRI ISLEMDE calisir.
import unreal as u, os, traceback
K = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()), 'Karakol', 'memur', 'oyun'); H = '/Game/Mahzen/Selim'; AT = u.AssetToolsHelpers.get_asset_tools(); EL = u.EditorAssetLibrary; ME = u.MaterialEditingLibrary; P = u.MaterialProperty
def duz(ad, renk, isik=0, metal=0):
    y = H + '/M_Selim_' + ad; m = EL.load_asset(y) if EL.does_asset_exist(y) else AT.create_asset('M_Selim_' + ad, H, u.Material, u.MaterialFactoryNew()); ME.delete_all_material_expressions(m)
    c = ME.create_material_expression(m, u.MaterialExpressionConstant3Vector, -500, 0); c.set_editor_property('constant', u.LinearColor(*renk, 1)); ME.connect_material_property(c, '', P.MP_BASE_COLOR)
    r = ME.create_material_expression(m, u.MaterialExpressionConstant, -500, 300); r.set_editor_property('r', .6 if not metal else .35); ME.connect_material_property(r, '', P.MP_ROUGHNESS)
    if metal: r = ME.create_material_expression(m, u.MaterialExpressionConstant, -500, 400); r.set_editor_property('r', 1); ME.connect_material_property(r, '', P.MP_METALLIC)
    if isik:
        s = ME.create_material_expression(m, u.MaterialExpressionScalarParameter, -500, 150); s.set_editor_property('parameter_name', 'Parlak'); s.set_editor_property('default_value', isik); x = ME.create_material_expression(m, u.MaterialExpressionMultiply, -250, 100)
        ME.connect_material_expressions(c, '', x, 'A'); ME.connect_material_expressions(s, '', x, 'B'); ME.connect_material_property(x, '', P.MP_EMISSIVE_COLOR)
    m.set_editor_property('used_with_skeletal_mesh', True); m.set_editor_property('used_with_morph_targets', True); ME.recompile_material(m); EL.save_loaded_asset(m, False); return m
try:
    M = {'Sigara': duz('Sigara', (.16, .15, .13)), 'Kor': duz('Kor', (1, .22, .03), 300), 'Cakmak': duz('Cakmak', (.12, .11, .09), 0, 1), 'Alev': duz('Alev', (1, .5, .12), 1200)}
    for k in ('Yuz', 'Govde', 'Agiz'): M[k] = EL.load_asset(H + '/M_Selim_' + k)
    o = u.FbxImportUI(); o.import_mesh = True; o.import_as_skeletal = True; o.import_animations = False; o.import_materials = False; o.import_textures = False; o.create_physics_asset = False; o.mesh_type_to_import = u.FBXImportType.FBXIT_SKELETAL_MESH
    o.skeletal_mesh_import_data.set_editor_property('import_morph_targets', True); o.skeletal_mesh_import_data.set_editor_property('use_t0_as_ref_pose', True)
    t = u.AssetImportTask(); t.filename = K + '/SK_MemurSelim2.fbx'; t.destination_path = H; t.destination_name = 'SK_MemurSelim2'; t.automated = True; t.replace_existing = True; t.save = False; t.options = o; AT.import_asset_tasks([t])
    sm = EL.load_asset(H + '/SK_MemurSelim2'); L = list(sm.get_editor_property('materials'))
    for x in L: a = str(x.material_slot_name).replace('M_', '').split('.')[0]; x.set_editor_property('material_interface', M[a]); print('SELIMB yuva', a)
    sm.set_editor_property('materials', L); print('SELIMB mimik', [str(x) for x in sm.get_all_morph_target_names()]); print('SELIMB kayit', EL.save_loaded_asset(sm, False), EL.save_loaded_asset(sm.skeleton, False))
except Exception: print('SELIMB HATA', traceback.format_exc())
print('SELIMB BITTI')
