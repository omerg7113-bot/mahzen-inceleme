"""Tools/UI/T_Remy_Portre.png -> /Game/UI/T_Remy_Portre (UI dokusu). EDITOR KAPALIYKEN:
  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput"""
import unreal as u

t = u.AssetImportTask()
t.filename = r"C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/UI/T_Remy_Portre.png"
t.destination_path = "/Game/UI"
t.destination_name = "T_Remy_Portre"
t.replace_existing = True
t.automated = True
t.save = True
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
tex = u.load_asset("/Game/UI/T_Remy_Portre")
if tex:
    tex.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("mip_gen_settings", u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("never_stream", True)
    tex.set_editor_property("srgb", True)
    u.EditorAssetLibrary.save_loaded_asset(tex)
    print("REMY_PORTRE: tamam", tex.blueprint_get_size_x(), tex.blueprint_get_size_y())
else:
    print("REMY_PORTRE: YOK")
