"""Quaternius Universal Animation Library (CC0) -> UE -> MH_Kiz govdesine retarget. EDITOR KAPALIYKEN:
  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput
Kaynak: SourceAssets/UAL1 (Unreal FBX), SourceAssets/UAL2 (Unity FBX). Sonuc: /Game/UAL/<paket>/ ve MH_ onekli retarget animasyonlar (/Game/UAL/MH)."""
import os, traceback
import unreal as u

KOK = "C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/SourceAssets"
PAKETLER = {
    "UAL1": KOK + "/UAL1/ual1/Animation Library[Standard]/Unreal Engine/AL_Standard.fbx",
    "UAL2": KOK + "/UAL2/ual2/Universal Animation Library 2 [Standard]/Unity/UAL2_Standard.fbx",
}
HEDEF_MESH = "/Game/MetaHumans/MH_Kiz/Body/SKM_MH_Kiz_BodyMesh"
at = u.AssetToolsHelpers.get_asset_tools()


def varsa_yoksa(klasor, ad, sinif, fabrika):
    yol = klasor + "/" + ad
    if u.EditorAssetLibrary.does_asset_exist(yol):
        return u.load_asset(yol)
    return at.create_asset(ad, klasor, sinif, fabrika)


def log(*a):
    print("UAL:", *a)


def aktar(ad, fbx):
    t = u.AssetImportTask()
    t.filename = fbx
    t.destination_path = "/Game/UAL/" + ad
    t.replace_existing = True
    t.automated = True
    t.save = True
    o = u.FbxImportUI()
    o.import_mesh = True
    o.import_as_skeletal = True
    o.import_animations = True
    o.import_materials = False
    o.import_textures = False
    o.mesh_type_to_import = u.FBXImportType.FBXIT_SKELETAL_MESH
    t.options = o
    at.import_asset_tasks([t])
    liste = u.EditorAssetLibrary.list_assets("/Game/UAL/" + ad)
    anims = [a for a in liste if u.load_asset(a).get_class().get_name() == "AnimSequence"]
    meshes = [a for a in liste if u.load_asset(a).get_class().get_name() == "SkeletalMesh"]
    log(ad, "animasyon", len(anims), "mesh", meshes)
    return anims, meshes


def rig_kur(yol_adi, klasor, mesh):
    r = varsa_yoksa(klasor, yol_adi, u.IKRigDefinition, u.IKRigDefinitionFactory())
    c = u.IKRigController.get_controller(r)
    c.set_skeletal_mesh(mesh)
    try:
        c.apply_auto_generated_retarget_definition()
    except Exception:
        log("otomatik retarget tanimi basarisiz:", traceback.format_exc().splitlines()[-1])
    return r


def retarget(ad, anims, mesh_yolu, hedef_rig, hedef_mesh):
    kaynak_mesh = u.load_asset(mesh_yolu)
    kr = rig_kur("IK_" + ad, "/Game/UAL/" + ad, kaynak_mesh)
    rt = varsa_yoksa("/Game/UAL/" + ad, "RTG_%s_MH" % ad, u.IKRetargeter, u.IKRetargetFactory())
    rc = u.IKRetargeterController.get_controller(rt)
    rc.set_ik_rig(u.RetargetSourceOrTarget.SOURCE, kr)
    rc.set_ik_rig(u.RetargetSourceOrTarget.TARGET, hedef_rig)
    try:
        rc.auto_map_chains(u.AutoMapChainType.FUZZY, True)
    except Exception:
        log("auto_map_chains basarisiz:", traceback.format_exc().splitlines()[-1])
    secili = [u.EditorAssetLibrary.find_asset_data(a) for a in anims]
    sonuc = u.IKRetargetBatchOperation.duplicate_and_retarget(secili, kaynak_mesh, hedef_mesh, rt, "", "", "MH_", "", True)
    log(ad, "retarget", len(secili), "->", len(sonuc))


try:
    hedef_mesh = u.load_asset(HEDEF_MESH)
    hedef_rig = rig_kur("IK_MH_Kiz", "/Game/UAL", hedef_mesh)
    log("hedef mesh", hedef_mesh.get_path_name() if hedef_mesh else None)
    for ad, fbx in PAKETLER.items():
        if not os.path.exists(fbx):
            log("yok:", fbx)
            continue
        try:
            anims, meshes = aktar(ad, fbx)
            if anims and meshes:
                retarget(ad, anims, meshes[0].split(".")[0], hedef_rig, hedef_mesh)
        except Exception:
            traceback.print_exc()
    u.EditorAssetLibrary.save_directory("/Game/UAL")
except Exception:
    traceback.print_exc()
