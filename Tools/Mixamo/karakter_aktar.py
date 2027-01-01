"""SourceAssets/Karakter/*.fbx (Mixamo karakteri, dokulu) -> /Game/Karakter. EDITOR KAPALIYKEN (komut satiri):
  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput
Karakter kendi iskeletiyle (kendi animasyonuyla birlikte) aktarilir; iskelet zorlamasi ters donme sorununa yol acti."""
import glob, os, traceback
import unreal as u

KOK = "C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/SourceAssets/Karakter"
HEDEF = "/Game/Karakter"
at = u.AssetToolsHelpers.get_asset_tools()


def log(*a):
    print("KARAKTER:", *a)


try:
    sk = u.load_asset("/Game/Mixamo/idle_Skeleton")
    for f in sorted(glob.glob(KOK + "/*.fbx")):
        t = u.AssetImportTask()
        t.filename = f; t.destination_path = HEDEF; t.replace_existing = True; t.automated = True; t.save = True
        o = u.FbxImportUI()
        o.import_mesh = True; o.import_as_skeletal = True; o.import_animations = True
        o.import_materials = True; o.import_textures = True
        o.mesh_type_to_import = u.FBXImportType.FBXIT_SKELETAL_MESH
        if False:
            o.skeleton = sk
        t.options = o
        at.import_asset_tasks([t])
        log("aktarildi", os.path.basename(f), "iskelet", bool(sk))
    log([a for a in u.EditorAssetLibrary.list_assets(HEDEF)])
except Exception:
    traceback.print_exc()
