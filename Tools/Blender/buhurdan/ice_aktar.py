import traceback, unreal as u
try:
    t = u.AssetImportTask()
    t.filename = 'C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/buhurdan/SM_Buhurdan.fbx'
    t.destination_path = '/Game/Lanet'; t.destination_name = 'SM_Buhurdan'
    t.automated = True; t.replace_existing = True; t.save = True
    o = u.FbxImportUI(); o.import_mesh = True; o.import_materials = False; o.import_textures = False; o.import_as_skeletal = False
    t.options = o
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    print('IMPORT_SONUC', list(t.imported_object_paths))
except Exception:
    traceback.print_exc()
