"""Kapsul FBX'lerini UE'ye aktarir. EDITOR KAPALIYKEN, ayri surecte calistirilir (editor icinden MCP ile degil):
UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script="<bu dosya>" -unattended -nop4 -nosplash
"""
import traceback
import unreal as u

DOSYALAR = [
    ('C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/kapsul/SM_Kapsul_Govde.fbx', 'SM_Kapsul_Govde'),
    ('C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Blender/kapsul/SM_Kapsul_Kapak.fbx', 'SM_Kapsul_lid'),   # adda "_lid": mobilya sistemi kapak olarak tanir
]
try:
    gorevler = []
    for yol, ad in DOSYALAR:
        t = u.AssetImportTask()
        t.filename = yol
        t.destination_path = '/Game/Kapsul'
        t.destination_name = ad
        t.automated = True
        t.replace_existing = True
        t.save = True
        o = u.FbxImportUI()
        o.import_mesh = True
        o.import_materials = False
        o.import_textures = False
        o.import_as_skeletal = False
        t.options = o
        gorevler.append(t)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(gorevler)
    for t in gorevler:
        print('IMPORT_SONUC', list(t.imported_object_paths))
except Exception:
    traceback.print_exc()
