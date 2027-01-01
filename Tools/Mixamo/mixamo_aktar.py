"""Tools/Mixamo/*.fbx -> /Game/Mixamo (iskelet+animasyon) -> IK Rig + IK Retargeter -> MH_Kiz govdesine retarget (/Game/Mixamo/MH).
EDITOR KAPALIYKEN:
  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput
Not: IK Rig/Retargeter Python API'si surume gore degisir; adimlar try/except ile loglanir (MIXAMO: ...)."""
import glob, os, traceback
import unreal as u

KOK = "C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/Tools/Mixamo"
HEDEF = "/Game/Mixamo"
MH_MESH = "/Game/MetaHumans/MH_Kiz/Body/SKM_MH_Kiz_BodyMesh"   # Kur'daki GGovdeYolu ile ayni olmali
at = u.AssetToolsHelpers.get_asset_tools()


def log(*a):
    print("MIXAMO:", *a)


def aktar():
    dosyalar = sorted(glob.glob(KOK + "/*.fbx"))
    if not dosyalar:
        log("fbx yok"); return None
    ilk = KOK + "/idle.fbx" if os.path.exists(KOK + "/idle.fbx") else dosyalar[0]
    gorevler = []
    for f in dosyalar:
        t = u.AssetImportTask()
        t.filename = f; t.destination_path = HEDEF; t.replace_existing = True; t.automated = True; t.save = True
        o = u.FbxImportUI()
        if f == ilk:
            o.import_mesh = True; o.import_as_skeletal = True; o.import_animations = True
            o.mesh_type_to_import = u.FBXImportType.FBXIT_SKELETAL_MESH
        else:
            o.import_mesh = False; o.import_animations = True
            o.mesh_type_to_import = u.FBXImportType.FBXIT_ANIMATION
            sk = u.load_asset(HEDEF + "/" + os.path.splitext(os.path.basename(ilk))[0] + "_Skeleton")
            if sk: o.skeleton = sk
        o.import_materials = False; o.import_textures = False
        t.options = o
        if f == ilk:   # iskelet once olussun
            at.import_asset_tasks([t])
        else:
            gorevler.append(t)
    for t in gorevler:   # toplu cagri eszamansiz kaliyor (komut satirinda yarim kalir): tek tek
        at.import_asset_tasks([t])
    log("aktarildi", len(dosyalar))
    return os.path.splitext(os.path.basename(ilk))[0]


def retarget(ilkad):
    kaynak_mesh = u.load_asset(HEDEF + "/" + ilkad)
    hedef_mesh = u.load_asset(MH_MESH)
    if not kaynak_mesh or not hedef_mesh:
        log("mesh yok", bool(kaynak_mesh), bool(hedef_mesh)); return
    def rig(ad, mesh):
        r = at.create_asset(ad, HEDEF, u.IKRigDefinition, u.IKRigDefinitionFactory())
        c = u.IKRigController.get_controller(r)
        c.set_skeletal_mesh(mesh)
        try: c.apply_auto_generated_retarget_definition()
        except Exception: log("auto retarget tanimi yok", traceback.format_exc().splitlines()[-1])
        try: c.apply_auto_fbik()
        except Exception: pass
        return r
    kr = u.load_asset(HEDEF + "/IK_Mixamo") or rig("IK_Mixamo", kaynak_mesh)
    hr = u.load_asset("/Game/UAL/IK_MH_Kiz") or rig("IK_MH_Kiz", hedef_mesh)   # UAL hattinda kurulmus hedef rig
    rt = u.load_asset(HEDEF + "/RTG_Mixamo_MH") or at.create_asset("RTG_Mixamo_MH", HEDEF, u.IKRetargeter, u.IKRetargetFactory())
    rc = u.IKRetargeterController.get_controller(rt)
    rc.set_ik_rig(u.RetargetSourceOrTarget.SOURCE, kr)
    rc.set_ik_rig(u.RetargetSourceOrTarget.TARGET, hr)
    try: rc.auto_map_chains(u.AutoMapChainType.FUZZY, True)
    except Exception: log("auto_map_chains basarisiz", traceback.format_exc().splitlines()[-1])
    anims = [a for a in u.EditorAssetLibrary.list_assets(HEDEF) if u.load_asset(a).get_class().get_name() == "AnimSequence"]
    secili = [u.EditorAssetLibrary.find_asset_data(a) for a in anims]
    sonuc = u.IKRetargetBatchOperation.duplicate_and_retarget(secili, kaynak_mesh, hedef_mesh, rt, "", "", "MH_", "", False)
    log("retarget", len(secili), "->", len(sonuc))
    u.EditorAssetLibrary.save_directory(HEDEF)


try:
    ad = aktar()
    if ad:
        retarget(ad)
except Exception:
    traceback.print_exc()
