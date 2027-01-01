"""Pencere kiti + yeniden uretilen cephe/pencereler mesh'lerini UE'ye alir (04.12). EDITOR KAPALIYKEN:
  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput
- Saved/PencereKit/fbx/*.fbx -> /Game/Pencere  (slotlar: MD_* -> /Game/Mahzen/DisMekan/Materyal/MI_*, PN_Cam -> M_Pencere_Cam)
- Saved/DisMekanKit/fbx/{DM_Cephe,DM_Pencereler}.fbx -> /Game/Mahzen/DisMekan/Mesh (ayni yol: sahnedeki aktorler korunur)
"""
import glob
import os
import traceback
import unreal as u

KOK = u.SystemLibrary.get_project_directory()
DM = "/Game/Mahzen/DisMekan"
PN = "/Game/Pencere"
AT = u.AssetToolsHelpers.get_asset_tools()
MEL = u.MaterialEditingLibrary


def cam_materyali():
    yol = PN + "/M_Pencere_Cam"
    if u.EditorAssetLibrary.does_asset_exist(yol):
        return u.load_asset(yol)
    m = AT.create_asset("M_Pencere_Cam", PN, u.Material, u.MaterialFactoryNew())
    m.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("translucency_lighting_mode", u.TranslucencyLightingMode.TLM_SURFACE)
    renk = MEL.create_material_expression(m, u.MaterialExpressionConstant3Vector, -500, -150)
    renk.set_editor_property("constant", u.LinearColor(0.035, 0.045, 0.05, 1.0))
    MEL.connect_material_property(renk, "", u.MaterialProperty.MP_BASE_COLOR)
    for deger, prop, y in ((0.22, u.MaterialProperty.MP_OPACITY, 0), (0.08, u.MaterialProperty.MP_ROUGHNESS, 120),
                           (0.7, u.MaterialProperty.MP_SPECULAR, 240)):
        c = MEL.create_material_expression(m, u.MaterialExpressionConstant, -500, y)
        c.set_editor_property("r", deger)
        MEL.connect_material_property(c, "", prop)
    MEL.recompile_material(m)
    u.EditorAssetLibrary.save_loaded_asset(m, False)
    return m


def perde_materyali():
    yol = PN + "/M_Perde"
    if u.EditorAssetLibrary.does_asset_exist(yol):
        return u.load_asset(yol)
    m = AT.create_asset("M_Perde", PN, u.Material, u.MaterialFactoryNew())
    m.set_editor_property("two_sided", True)
    renk = MEL.create_material_expression(m, u.MaterialExpressionConstant3Vector, -500, -150)
    renk.set_editor_property("constant", u.LinearColor(0.16, 0.05, 0.045, 1.0))   # soluk bordo kumas
    MEL.connect_material_property(renk, "", u.MaterialProperty.MP_BASE_COLOR)
    r = MEL.create_material_expression(m, u.MaterialExpressionConstant, -500, 0)
    r.set_editor_property("r", 0.95)
    MEL.connect_material_property(r, "", u.MaterialProperty.MP_ROUGHNESS)
    MEL.recompile_material(m)
    u.EditorAssetLibrary.save_loaded_asset(m, False)
    return m


def al(dosya, hedef):
    ad = os.path.splitext(os.path.basename(dosya))[0]
    o = u.FbxImportUI()
    o.set_editor_property("import_mesh", True)
    o.set_editor_property("import_materials", False)
    o.set_editor_property("import_textures", False)
    o.set_editor_property("import_as_skeletal", False)
    o.set_editor_property("mesh_type_to_import", u.FBXImportType.FBXIT_STATIC_MESH)
    d = o.get_editor_property("static_mesh_import_data")
    d.set_editor_property("combine_meshes", True)
    d.set_editor_property("auto_generate_collision", False)
    d.set_editor_property("generate_lightmap_u_vs", False)
    t = u.AssetImportTask()
    t.filename = dosya
    t.destination_path = hedef
    t.destination_name = ad
    t.replace_existing = True
    t.automated = True
    t.save = False
    t.options = o
    AT.import_asset_tasks([t])
    sm = u.load_asset(hedef + "/" + ad)
    if not sm:
        print("PENCERE_IMPORT YOK", ad)
        return None
    return sm


def slotlari_bagla(sm, cam, perde=None):
    adlar = []
    for i, s in enumerate(sm.get_editor_property("static_materials")):
        isim = str(s.get_editor_property("imported_material_slot_name"))
        if isim == "PN_Cam":
            sm.set_material(i, cam)
        elif isim == "PN_Perde":
            sm.set_material(i, perde)
        elif isim.startswith("MD_"):
            mi = u.load_asset("%s/Materyal/MI_%s" % (DM, isim[3:]))
            if mi:
                sm.set_material(i, mi)
            else:
                print("PENCERE_IMPORT materyal yok", isim)
        else:
            print("PENCERE_IMPORT slot eslesmedi", sm.get_name(), isim)
        adlar.append(isim)
    return adlar


try:
    u.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
    cam = cam_materyali()
    perde = perde_materyali()
    for f in sorted(glob.glob(os.path.join(KOK, "Saved", "PencereKit", "fbx", "*.fbx"))):
        sm = al(f, PN)
        if sm:
            adlar = slotlari_bagla(sm, cam, perde)
            sm.get_editor_property("body_setup").set_editor_property("collision_trace_flag", u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
            u.EditorAssetLibrary.save_loaded_asset(sm, False)
            b = sm.get_bounding_box()
            print("PENCERE_IMPORT %s x %.1f..%.1f y %.1f..%.1f z %.1f..%.1f %s" % (
                sm.get_name(), b.min.x, b.max.x, b.min.y, b.max.y, b.min.z, b.max.z, adlar))
    for ad in ("DM_Cephe", "DM_Pencereler", "DM_Veranda"):
        sm = al(os.path.join(KOK, "Saved", "DisMekanKit", "fbx", ad + ".fbx"), DM + "/Mesh")
        if sm:
            slotlari_bagla(sm, cam)
            sm.get_editor_property("body_setup").set_editor_property("collision_trace_flag", u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
            u.EditorAssetLibrary.save_loaded_asset(sm, False)
            b = sm.get_bounding_box()
            print("PENCERE_IMPORT %s x %d..%d y %d..%d z %d..%d" % (ad, b.min.x, b.max.x, b.min.y, b.max.y, b.min.z, b.max.z))
    print("PENCERE_IMPORT BITTI")
except Exception:
    print("PENCERE_IMPORT HATA", traceback.format_exc())
