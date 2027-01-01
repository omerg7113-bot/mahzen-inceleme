"""Hayvan sahnesinin ek varliklari: ucan karga + zincir mesleri, sesler, goz materyalleri, kopegin bozuk tuy kartlarini gizleme.
EDITOR KAPALIYKEN calistir."""
import glob
import os
import traceback
import unreal as u

K = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()), "Hayvanlar")
H = "/Game/Hayvanlar"
DM = "/Game/Mahzen/DisMekan/Materyal"
AT = u.AssetToolsHelpers.get_asset_tools()
EAL = u.EditorAssetLibrary
MEL = u.MaterialEditingLibrary


def kaydet(a):
    a.modify(True)
    if not u.EditorLoadingAndSavingUtils.save_packages([a.get_outermost()], False):
        print("HE KAYIT BASARISIZ", a.get_name())


def ice_al(dosya, hedef, secenek=None):
    t = u.AssetImportTask()
    t.filename = dosya
    t.destination_path = hedef
    t.automated = True
    t.replace_existing = True
    t.save = False
    if secenek:
        t.options = secenek
    AT.import_asset_tasks([t])
    return u.load_asset(hedef + "/" + os.path.splitext(os.path.basename(dosya))[0])


try:
    u.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
    mats = {"MD_Black": u.load_asset(DM + "/MI_Black"), "MD_Rust": u.load_asset(DM + "/MI_Rust")}
    for f in glob.glob(os.path.join(K, "fbx", "*.fbx")):
        o = u.FbxImportUI()
        o.set_editor_property("import_mesh", True)
        o.set_editor_property("import_materials", False)
        o.set_editor_property("import_textures", False)
        o.set_editor_property("import_as_skeletal", False)
        o.set_editor_property("mesh_type_to_import", u.FBXImportType.FBXIT_STATIC_MESH)
        d = o.get_editor_property("static_mesh_import_data")
        d.set_editor_property("combine_meshes", True)
        d.set_editor_property("auto_generate_collision", False)
        sm = ice_al(f, H + "/Mesh", o)
        ad = "MD_Rust" if "Halka" in f else "MD_Black"
        sm.set_material(0, mats[ad])
        kaydet(sm)
        print("HE mesh", sm.get_name())

    for f in glob.glob(os.path.join(K, "ses", "*.wav")):
        s = ice_al(f, H + "/Ses")
        if "Gece" in f:
            s.set_editor_property("looping", True)
        kaydet(s)
        print("HE ses", s.get_name(), round(s.get_editor_property("duration"), 1))

    def goz(ad, isima):
        yol = H + "/" + ad
        mi = u.load_asset(yol) if EAL.does_asset_exist(yol) else AT.create_asset(ad, H, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, u.load_asset(DM + "/M_DM_Duz"))
        MEL.set_material_instance_vector_parameter_value(mi, "Ton", u.LinearColor(0.02, 0.01, 0.0, 1))
        MEL.set_material_instance_vector_parameter_value(mi, "Isima", u.LinearColor(isima[0], isima[1], isima[2], 1))
        MEL.update_material_instance(mi)
        kaydet(mi)

    goz("MI_Goz_Sari", (5.0, 3.0, 0.25))
    goz("MI_Goz_Kizil", (6.0, 0.25, 0.05))

    yol = H + "/M_Gorunmez"
    m = u.load_asset(yol) if EAL.does_asset_exist(yol) else AT.create_asset("M_Gorunmez", H, u.Material, u.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    m.set_editor_property("blend_mode", u.BlendMode.BLEND_MASKED)
    m.set_editor_property("used_with_skeletal_mesh", True)
    c = MEL.create_material_expression(m, u.MaterialExpressionConstant, -300, 0)
    c.set_editor_property("r", 0.0)
    MEL.connect_material_property(c, "", u.MaterialProperty.MP_OPACITY_MASK)
    MEL.recompile_material(m)
    kaydet(m)

    ar = u.AssetRegistryHelpers.get_asset_registry()
    ar.scan_paths_synchronous([H], True)
    for a in ar.get_assets_by_path(H + "/Grimhound", True):
        if str(a.asset_class_path.asset_name) == "SkeletalMesh":
            sk = a.get_asset()
            l = sk.get_editor_property("materials")
            s = l[2]
            s.set_editor_property("material_interface", m)
            l[2] = s
            sk.set_editor_property("materials", l)
            kaydet(sk)
            print("HE kopek tuy karti gizlendi")
    print("HE TAMAM")
except Exception:
    print("HE HATA", traceback.format_exc())
