"""Paslı kapı: mesh + doku + materyal (05.12). EDITOR KAPALIYKEN:
  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput
- Tools/Blender/kapi/Door_Pas.fbx -> /Game/Fab/Wooden_Door/Door_Pas
- Tools/Kapi/T_Kapi_Pas_BC.png    -> /Game/Fab/Wooden_Door/T_Kapi_Pas_BC (1024x2048, sRGB)
- /Game/Fab/Wooden_Door/M_Kapi_Pas: doku -> BaseColor, sabit roughness/metallic
Eski Door / Door_Demir / M_Kapi_Demir'e DOKUNMAZ.
"""
import os
import traceback
import unreal as u

KOK = u.SystemLibrary.get_project_directory()
FBX = os.path.join(KOK, "Tools", "Blender", "kapi", "Door_Pas.fbx")
PNG = os.path.join(KOK, "Tools", "Kapi", "T_Kapi_Pas_BC.png")
KLS = "/Game/Fab/Wooden_Door"
AT = u.AssetToolsHelpers.get_asset_tools()
MEL = u.MaterialEditingLibrary


def doku_al():
    t = u.AssetImportTask()
    t.filename = PNG
    t.destination_path = KLS
    t.destination_name = "T_Kapi_Pas_BC"
    t.automated = True
    t.save = True
    t.replace_existing = True
    AT.import_asset_tasks([t])
    tx = u.load_asset(KLS + "/T_Kapi_Pas_BC")
    tx.set_editor_property("srgb", True)
    tx.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_DEFAULT)
    tx.set_editor_property("mip_gen_settings", u.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP)
    u.EditorAssetLibrary.save_loaded_asset(tx, False)
    return tx


def mesh_al():
    o = u.FbxImportUI()
    o.set_editor_property("import_mesh", True)
    o.set_editor_property("import_materials", False)
    o.set_editor_property("import_textures", False)
    o.set_editor_property("import_as_skeletal", False)
    o.set_editor_property("mesh_type_to_import", u.FBXImportType.FBXIT_STATIC_MESH)
    d = o.get_editor_property("static_mesh_import_data")
    d.set_editor_property("combine_meshes", True)
    d.set_editor_property("auto_generate_collision", True)
    d.set_editor_property("generate_lightmap_u_vs", True)
    t = u.AssetImportTask()
    t.filename = FBX
    t.destination_path = KLS
    t.destination_name = "Door_Pas"
    t.automated = True
    t.save = True
    t.replace_existing = True
    t.options = o
    AT.import_asset_tasks([t])
    m = u.load_asset(KLS + "/Door_Pas")
    try:
        m.set_editor_property("nanite_settings", u.MeshNaniteSettings(enabled=False))
    except Exception:
        pass
    u.EditorAssetLibrary.save_loaded_asset(m, False)
    return m


def materyal(tx):
    yol = KLS + "/M_Kapi_Pas"
    if u.EditorAssetLibrary.does_asset_exist(yol):
        # bp_kapi bu materyale bagli: silme, yerinde birak (doku yerinde yeniden alindi, ayni nesne)
        return u.load_asset(yol)
    m = AT.create_asset("M_Kapi_Pas", KLS, u.Material, u.MaterialFactoryNew())
    n = MEL.create_material_expression(m, u.MaterialExpressionTextureSample, -700, 0)
    n.set_editor_property("texture", tx)
    n.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    # taranmis dokunun gomulu isigi parlak: biraz kisip pas/mavi tonunu koru
    k = MEL.create_material_expression(m, u.MaterialExpressionConstant, -700, 250)
    k.set_editor_property("r", 0.85)
    mul = MEL.create_material_expression(m, u.MaterialExpressionMultiply, -400, 0)
    MEL.connect_material_expressions(n, "RGB", mul, "A")
    MEL.connect_material_expressions(k, "", mul, "B")
    MEL.connect_material_property(mul, "", u.MaterialProperty.MP_BASE_COLOR)
    r = MEL.create_material_expression(m, u.MaterialExpressionConstant, -400, 200)
    r.set_editor_property("r", 0.72)
    MEL.connect_material_property(r, "", u.MaterialProperty.MP_ROUGHNESS)
    mt = MEL.create_material_expression(m, u.MaterialExpressionConstant, -400, 320)
    mt.set_editor_property("r", 0.25)
    MEL.connect_material_property(mt, "", u.MaterialProperty.MP_METALLIC)
    MEL.recompile_material(m)
    u.EditorAssetLibrary.save_loaded_asset(m, False)
    return m


try:
    tx = doku_al()
    print("PAS doku", tx.get_path_name(), tx.blueprint_get_size_x(), tx.blueprint_get_size_y())
    me = mesh_al()
    b = me.get_bounds()
    print("PAS mesh", me.get_path_name(), "ext", b.box_extent, "origin", b.origin, "tris", me.get_num_triangles(0))
    ma = materyal(tx)
    me.set_material(0, ma)
    u.EditorAssetLibrary.save_loaded_asset(me, False)
    print("PAS materyal", ma.get_path_name())
    print("PAS tamam")
except Exception:
    traceback.print_exc()
