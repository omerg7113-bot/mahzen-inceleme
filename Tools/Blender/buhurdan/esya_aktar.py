import traceback, unreal as u
try:
    t = u.AssetImportTask()
    t.filename = 'C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/buhurdan/SM_Buhurdan_Esya.fbx'
    t.destination_path = '/Game/Lanet'; t.destination_name = 'SM_Buhurdan_Esya'
    t.automated = True; t.replace_existing = True; t.save = True
    o = u.FbxImportUI(); o.import_mesh = True; o.import_materials = False; o.import_textures = False; o.import_as_skeletal = False
    t.options = o
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    sm = u.EditorAssetLibrary.load_asset('/Game/Lanet/SM_Buhurdan_Esya')
    p = u.EditorAssetLibrary.load_asset('/Game/Lanet/M_Buhurdan_Pirinc'); k = u.EditorAssetLibrary.load_asset('/Game/Lanet/M_Buhurdan_Kor')
    yeni = [u.StaticMaterial(material_interface=(k if 'kor' in str(s.material_slot_name).lower() else p), material_slot_name=s.material_slot_name) for s in sm.static_materials]
    sm.set_editor_property('static_materials', yeni)
    u.EditorAssetLibrary.save_loaded_asset(sm)
    print('ESYA_TAMAM')
except Exception:
    traceback.print_exc()
