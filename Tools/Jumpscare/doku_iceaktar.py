"""Komut satirindan (UnrealEditor-Cmd -run=pythonscript) calisir: jumpscare dis/goz dokularini ice aktarir,
MI_KizBas_Js (kirli dis) ve M_JumpscareGozBebek (beyaz goz + bebek, unlit) olusturur."""
import unreal as u

KAYNAK = 'C:/Users/KULLANICI/AppData/Local/Temp/claude/s/938897014455/scratchpad/doku_cikti/'
HEDEF = '/Game/Jumpscare'
at = u.AssetToolsHelpers.get_asset_tools()
L = u.MaterialEditingLibrary
EAL = u.EditorAssetLibrary

tasks = []
for ad in ('T_KizBas_DisKirli', 'T_JsGozBebek'):
    t = u.AssetImportTask()
    t.filename = KAYNAK + ad + '.png'
    t.destination_path = HEDEF
    t.destination_name = ad
    t.automated = True
    t.replace_existing = True
    t.save = True
    tasks.append(t)
at.import_asset_tasks(tasks)
for t in tasks:
    print('ICE AKTARILDI', list(t.get_editor_property('imported_object_paths')))

# Bas: orijinal MI'nin kopyasi, yalniz BaseColor kirli dis dokusu
mi_yol = HEDEF + '/MI_KizBas_Js'
if not EAL.does_asset_exist(mi_yol):
    EAL.duplicate_asset('/Game/ZombieFemale/Asset/Materials/Head/Zombie/MI_HorrorMaidenHeadZombie', mi_yol)
mi = u.load_asset(mi_yol)
L.set_material_instance_texture_parameter_value(mi, 'BaseColor', u.load_asset(HEDEF + '/T_KizBas_DisKirli'))
L.update_material_instance(mi)
print('MI', mi_yol, L.get_material_instance_texture_parameter_value(mi, 'BaseColor').get_path_name())

# Goz: unlit, emissive = doku * Siddet
gm_yol = HEDEF + '/M_JumpscareGozBebek'
if not EAL.does_asset_exist(gm_yol):
    m = at.create_asset('M_JumpscareGozBebek', HEDEF, u.Material, u.MaterialFactoryNew())
    m.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
    tex = L.create_material_expression(m, u.MaterialExpressionTextureSample, -600, 0)
    tex.set_editor_property('texture', u.load_asset(HEDEF + '/T_JsGozBebek'))
    sid = L.create_material_expression(m, u.MaterialExpressionScalarParameter, -600, 250)
    sid.set_editor_property('parameter_name', 'Siddet')
    sid.set_editor_property('default_value', 60.0)
    car = L.create_material_expression(m, u.MaterialExpressionMultiply, -250, 100)
    L.connect_material_expressions(tex, 'RGB', car, 'A')
    L.connect_material_expressions(sid, '', car, 'B')
    L.connect_material_property(car, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    L.recompile_material(m)
print('GOZMAT', EAL.does_asset_exist(gm_yol))
EAL.save_directory(HEDEF, only_if_is_dirty=True, recursive=False)
print('BITTI')
