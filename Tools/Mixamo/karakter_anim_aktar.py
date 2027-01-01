"""SourceAssets/Karakter/anim/*.fbx (Mixamo, iskeletsiz) -> /Game/Karakter/Anim, Remy iskeleti (/Game/Karakter/remy_idle_Skeleton) uzerine.
Mixamo karakterleri ayni kemik hiyerarsisini paylasir: retarget gerekmez. EDITOR KAPALIYKEN (komut satiri), tek tek (eszamanli) aktarim."""
import glob, os, traceback
import unreal as u

KOK = "C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/SourceAssets/Karakter/anim"
HEDEF = "/Game/Karakter/Anim"
at = u.AssetToolsHelpers.get_asset_tools()


def log(*a):
    print("KANIM:", *a)


try:
    sk = u.load_asset("/Game/Karakter/remy_idle_Skeleton")
    log("iskelet", bool(sk))
    for f in sorted(glob.glob(KOK + "/" + os.environ.get("ANIM_FILTRE", "*") + ".fbx")):
        t = u.AssetImportTask()
        t.filename = f; t.destination_path = HEDEF; t.replace_existing = True; t.automated = True; t.save = True
        o = u.FbxImportUI()
        o.import_mesh = False; o.import_animations = True; o.import_materials = False; o.import_textures = False
        o.mesh_type_to_import = u.FBXImportType.FBXIT_ANIMATION
        o.skeleton = sk
        t.options = o
        at.import_asset_tasks([t])
        log("aktarildi", os.path.basename(f))
    for a in u.EditorAssetLibrary.list_assets(HEDEF):
        x = u.load_asset(a)
        if x.get_class().get_name() == "AnimSequence":
            log(a.split("/")[-1], "sure", round(x.get_editor_property("sequence_length"), 2))
except Exception:
    traceback.print_exc()
