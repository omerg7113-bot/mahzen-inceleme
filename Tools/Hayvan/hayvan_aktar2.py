"""Labrador ve siyah fare GLB'lerini ice aktarir (Saved/Hayvanlar/yeni). EDITOR KAPALIYKEN."""
import os
import traceback
import unreal as u

K = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()), "Hayvanlar", "yeni")
AT = u.AssetToolsHelpers.get_asset_tools()
EAL = u.EditorAssetLibrary

for dosya, hedef in ((os.path.join(K, "labrador", "Labrador", "GLB", "Labrador_AllAnimations.glb"), "/Game/Hayvanlar/Labrador"),
                     (os.path.join(K, "fare", "blackrat.glb"), "/Game/Hayvanlar/Fare")):
    try:
        if EAL.does_directory_exist(hedef) and EAL.list_assets(hedef):
            continue
        t = u.AssetImportTask()
        t.filename = dosya
        t.destination_path = hedef
        t.automated = True
        t.replace_existing = True
        t.save = True
        AT.import_asset_tasks([t])
        EAL.save_directory(hedef, only_if_is_dirty=False, recursive=True)
        for a in EAL.list_assets(hedef, recursive=True):
            d = EAL.find_asset_data(a)
            s = str(d.asset_class_path.asset_name)
            ek = ""
            if s == "SkeletalMesh":
                m = u.load_asset(a)
                b = m.get_bounds()
                ek = "boyut %d %d %d merkez %d %d %d" % (b.box_extent.x * 2, b.box_extent.y * 2, b.box_extent.z * 2, b.origin.x, b.origin.y, b.origin.z)
            elif s == "AnimSequence":
                ek = "%.2f" % u.load_asset(a).get_play_length()
            if s in ("SkeletalMesh", "AnimSequence"):
                print("HA", s, a, ek)
        print("HA TAMAM", hedef)
    except Exception:
        print("HA HATA", hedef, traceback.format_exc())
for ad in ("SK_Crow",):
    for a in u.AssetRegistryHelpers.get_asset_registry().get_assets_by_path("/Game/AnimalVarietyPack/Crow", True):
        s = str(a.asset_class_path.asset_name)
        if s == "SkeletalMesh":
            m = a.get_asset()
            b = m.get_bounds()
            print("HA SkeletalMesh", a.package_name, "boyut %d %d %d merkez %d %d %d" % (b.box_extent.x * 2, b.box_extent.y * 2, b.box_extent.z * 2, b.origin.x, b.origin.y, b.origin.z))
        elif s == "AnimSequence":
            print("HA AnimSequence", a.package_name, "%.2f" % a.get_asset().get_play_length())
