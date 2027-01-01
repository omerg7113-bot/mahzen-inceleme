"""Grab3D 'Vampire' (CC0) beyefendi -> UE. EDITOR KAPALIYKEN:
  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput
Girdi: SourceAssets/Grab3D_Aday/beyefendi_oyun.fbx + tex_beyefendi/*.png (Blender'da 39k ucgene indirildi).
Sonuc: /Game/Oyuncu/Beyefendi/{SK_Beyefendi, T_*, M_Beyefendi, IK_Beyefendi, RTG_UAL1_Beyefendi}"""
import traceback
import unreal as u

KOK = "C:/Users/KULLANICI/Documents/Unreal Projects/anaoyun/SourceAssets/Grab3D_Aday"
HEDEF = "/Game/Oyuncu/Beyefendi"
at = u.AssetToolsHelpers.get_asset_tools()


def log(*a):
    print("BEY:", *a)


def varsa_yoksa(klasor, ad, sinif, fabrika):
    yol = klasor + "/" + ad
    if u.EditorAssetLibrary.does_asset_exist(yol):
        return u.load_asset(yol)
    return at.create_asset(ad, klasor, sinif, fabrika)


def aktar_mesh():
    t = u.AssetImportTask()
    t.filename = KOK + "/beyefendi_oyun.fbx"
    t.destination_path = HEDEF
    t.destination_name = "SK_Beyefendi"
    t.replace_existing = True
    t.automated = True
    t.save = True
    o = u.FbxImportUI()
    o.import_mesh = True
    o.import_as_skeletal = True
    o.import_animations = False
    o.import_materials = False
    o.import_textures = False
    o.mesh_type_to_import = u.FBXImportType.FBXIT_SKELETAL_MESH
    t.options = o
    at.import_asset_tasks([t])
    m = u.load_asset(HEDEF + "/SK_Beyefendi")
    log("mesh", m)
    return m


def aktar_doku(ad, dosya, normal=False, srgb=True):
    t = u.AssetImportTask()
    t.filename = KOK + "/tex_beyefendi/" + dosya
    t.destination_path = HEDEF
    t.destination_name = ad
    t.replace_existing = True
    t.automated = True
    t.save = True
    at.import_asset_tasks([t])
    tex = u.load_asset(HEDEF + "/" + ad)
    if tex:
        if normal:
            tex.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property("srgb", srgb)
        if not normal and not srgb:
            tex.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_MASKS)
        u.EditorAssetLibrary.save_loaded_asset(tex)
    return tex


def materyal_kur(bc, nm, mt, rg):
    mat = varsa_yoksa(HEDEF, "M_Beyefendi", u.Material, u.MaterialFactoryNew())
    L = u.MaterialEditingLibrary
    L.delete_all_material_expressions(mat)

    def doku(tex, x, y, tip):
        n = L.create_material_expression(mat, u.MaterialExpressionTextureSample, x, y)
        n.set_editor_property("texture", tex)
        n.set_editor_property("sampler_type", tip)
        return n
    a = doku(bc, -500, -300, u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    n = doku(nm, -500, 0, u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    m = doku(mt, -500, 300, u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    r = doku(rg, -500, 600, u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    L.connect_material_property(a, "RGB", u.MaterialProperty.MP_BASE_COLOR)
    L.connect_material_property(n, "RGB", u.MaterialProperty.MP_NORMAL)
    L.connect_material_property(m, "R", u.MaterialProperty.MP_METALLIC)
    L.connect_material_property(r, "R", u.MaterialProperty.MP_ROUGHNESS)
    L.recompile_material(mat)
    u.EditorAssetLibrary.save_loaded_asset(mat)
    return mat


try:
    mesh = aktar_mesh()
    bc = aktar_doku("T_Beyefendi_BC", "vampire-rigged_basecolor.png")
    nm = aktar_doku("T_Beyefendi_N", "vampire-rigged_normal.png", normal=True, srgb=False)
    mt = aktar_doku("T_Beyefendi_M", "vampire-rigged_metallic-roughness_metallic.png", srgb=False)
    rg = aktar_doku("T_Beyefendi_R", "vampire-rigged_metallic-roughness_roughness.png", srgb=False)
    mat = materyal_kur(bc, nm, mt, rg)
    if mesh:
        mats = mesh.get_editor_property("materials")
        yeni = []
        for s in mats:
            s2 = u.SkeletalMaterial()
            s2.set_editor_property("material_interface", mat)
            s2.set_editor_property("material_slot_name", s.get_editor_property("material_slot_name"))
            yeni.append(s2)
        mesh.set_editor_property("materials", yeni)
        u.EditorAssetLibrary.save_loaded_asset(mesh)
        sk = mesh.get_editor_property("skeleton")
        log("iskelet", sk)
        # IK rig (otomatik insansi tanim) + retargeter UAL1 -> Beyefendi
        rig = varsa_yoksa(HEDEF, "IK_Beyefendi", u.IKRigDefinition, u.IKRigDefinitionFactory())
        c = u.IKRigController.get_controller(rig)
        c.set_skeletal_mesh(mesh)
        try:
            c.apply_auto_generated_retarget_definition()
        except Exception:
            log("otomatik tanim basarisiz", traceback.format_exc().splitlines()[-1])
        log("zincirler", [str(x) for x in c.get_retarget_chains()] if hasattr(c, "get_retarget_chains") else "?")
        kaynak = u.load_asset("/Game/UAL/IK_UAL1")
        rt = varsa_yoksa(HEDEF, "RTG_UAL1_Beyefendi", u.IKRetargeter, u.IKRetargetFactory())
        rc = u.IKRetargeterController.get_controller(rt)
        rc.set_ik_rig(u.RetargetSourceOrTarget.SOURCE, kaynak)
        rc.set_ik_rig(u.RetargetSourceOrTarget.TARGET, rig)
    u.EditorAssetLibrary.save_directory(HEDEF)
    log("bitti")
except Exception:
    traceback.print_exc()
