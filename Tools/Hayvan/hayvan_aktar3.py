"""Fare FBX'lerini (kosma + bekleme) mevcut fare materyalleriyle ice aktarir -> /Game/Hayvanlar/Fare2. EDITOR KAPALIYKEN."""
import os
import traceback
import unreal as u

K = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()), "Hayvanlar", "yeni", "fare")
H = "/Game/Hayvanlar/Fare2"
AT = u.AssetToolsHelpers.get_asset_tools()
EAL = u.EditorAssetLibrary


def al(dosya, ad, mesh, iskelet=None):
    o = u.FbxImportUI()
    o.set_editor_property("import_mesh", mesh)
    o.set_editor_property("import_as_skeletal", True)
    o.set_editor_property("mesh_type_to_import", u.FBXImportType.FBXIT_SKELETAL_MESH if mesh else u.FBXImportType.FBXIT_ANIMATION)
    o.set_editor_property("import_animations", True)
    o.set_editor_property("import_materials", False)
    o.set_editor_property("import_textures", False)
    if iskelet:
        o.set_editor_property("skeleton", iskelet)
    d = o.get_editor_property("anim_sequence_import_data")
    d.set_editor_property("use_default_sample_rate", True)
    t = u.AssetImportTask()
    t.filename = os.path.join(K, dosya)
    t.destination_path = H
    t.destination_name = ad
    t.automated = True
    t.replace_existing = True
    t.save = True
    t.options = o
    AT.import_asset_tasks([t])


try:
    u.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
    al("fare_run_A1.fbx", "SK_Fare", True)
    sk = u.load_asset(H + "/SK_Fare")
    al("fare_idle_A1.fbx", "A_Fare_Bekle", False, sk.skeleton)
    EAL.save_directory(H, only_if_is_dirty=False, recursive=True)
    ana = {}
    for a in EAL.list_assets("/Game/Hayvanlar/Fare/blackrat/Materials", recursive=True):
        x = u.load_asset(a)
        ana[x.get_name().lower()] = x
    mats = sk.get_editor_property("materials")
    for i in range(len(mats)):
        s = mats[i]
        ad = str(s.get_editor_property("imported_material_slot_name")).lower()
        sec = next((v for k, v in ana.items() if k.split("_")[-1] in ad), ana.get("blackrat_body"))
        s.set_editor_property("material_interface", sec)
        mats[i] = s
        print("FA slot", ad, sec.get_name())
    sk.set_editor_property("materials", mats)
    sk.modify(True)
    EAL.save_directory(H, only_if_is_dirty=False, recursive=True)
    b = sk.get_bounds()
    print("FA boyut", b.box_extent.x * 2, b.box_extent.y * 2, b.box_extent.z * 2)
    for a in EAL.list_assets(H, recursive=True):
        x = u.load_asset(a)
        print("FA", x.get_class().get_name(), a, getattr(x, "get_play_length", lambda: "")())
    print("FA TAMAM")
except Exception:
    print("FA HATA", traceback.format_exc())
