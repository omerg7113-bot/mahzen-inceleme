"""Demir hapishane kapisi: mesh + materyal (05.12). EDITOR KAPALIYKEN:
  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput
- Tools/Blender/kapi/Door_Demir.fbx -> /Game/Fab/Wooden_Door/Door_Demir  (eski Door'a DOKUNMAZ)
- /Game/Fab/Wooden_Door/M_Kapi_Demir: Rust009 + Metal041A dokulari, kuf/pas maskesi, normal G cevrilir
"""
import os
import traceback
import unreal as u

KOK = u.SystemLibrary.get_project_directory()
FBX = os.path.join(KOK, "Tools", "Blender", "kapi", "Door_Demir.fbx")
KLS = "/Game/Fab/Wooden_Door"
AT = u.AssetToolsHelpers.get_asset_tools()
MEL = u.MaterialEditingLibrary
MAT = u.MaterialExpressionTextureSample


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
    t.destination_name = "Door_Demir"
    t.automated = True
    t.save = True
    t.replace_existing = True
    t.options = o
    AT.import_asset_tasks([t])
    m = u.load_asset(KLS + "/Door_Demir")
    try:
        m.set_editor_property("nanite_settings", u.MeshNaniteSettings(enabled=False))
    except Exception:
        pass
    u.EditorAssetLibrary.save_loaded_asset(m, False)
    return m


def dokulu(m, yol, x, y, tip):
    n = MEL.create_material_expression(m, MAT, x, y)
    t = u.load_asset(yol)
    n.set_editor_property("texture", t)
    TC = u.TextureCompressionSettings
    ST = u.MaterialSamplerType
    c = t.get_editor_property("compression_settings")
    if c == TC.TC_NORMALMAP:
        tip = ST.SAMPLERTYPE_NORMAL
    elif c in (TC.TC_GRAYSCALE, TC.TC_ALPHA):
        tip = ST.SAMPLERTYPE_GRAYSCALE
    elif c == TC.TC_MASKS:
        tip = ST.SAMPLERTYPE_MASKS
    elif t.get_editor_property("srgb"):
        tip = ST.SAMPLERTYPE_COLOR
    else:
        tip = ST.SAMPLERTYPE_LINEAR_COLOR
    n.set_editor_property("sampler_type", tip)
    return n


def sabit(m, v, x, y):
    c = MEL.create_material_expression(m, u.MaterialExpressionConstant, x, y)
    c.set_editor_property("r", v)
    return c


def renk(m, r, g, b, x, y):
    c = MEL.create_material_expression(m, u.MaterialExpressionConstant3Vector, x, y)
    c.set_editor_property("constant", u.LinearColor(r, g, b, 1.0))
    return c


def op(m, cls, x, y):
    return MEL.create_material_expression(m, cls, x, y)


def baglan(a, ap, b, bp):
    MEL.connect_material_expressions(a, ap, b, bp)


def materyal():
    yol = KLS + "/M_Kapi_Demir"
    if u.EditorAssetLibrary.does_asset_exist(yol):
        u.EditorAssetLibrary.delete_asset(yol)
    m = AT.create_asset("M_Kapi_Demir", KLS, u.Material, u.MaterialFactoryNew())
    ST = u.MaterialSamplerType
    # dokular
    rc = dokulu(m, "/Game/AmbientCG/Rust009/T_Rust009_Color", -1500, -300, ST.SAMPLERTYPE_COLOR)
    rr = dokulu(m, "/Game/AmbientCG/Rust009/T_Rust009_Roughness", -1500, -100, ST.SAMPLERTYPE_LINEAR_COLOR)
    rn = dokulu(m, "/Game/AmbientCG/Rust009/T_Rust009_NormalGL", -1500, 100, ST.SAMPLERTYPE_NORMAL)
    ra = dokulu(m, "/Game/AmbientCG/Rust009/T_Rust009_AmbientOcclusion", -1500, 300, ST.SAMPLERTYPE_LINEAR_COLOR)
    mc = dokulu(m, "/Game/AmbientCG/Metal041A/T_Metal041A_Color", -1500, 500, ST.SAMPLERTYPE_COLOR)
    mr = dokulu(m, "/Game/AmbientCG/Metal041A/T_Metal041A_Roughness", -1500, 700, ST.SAMPLERTYPE_LINEAR_COLOR)

    # UV: kapi UV'si 1/80 cm -> 1.4 kat sikistir (daha ince tane)
    uv = op(m, u.MaterialExpressionTextureCoordinate, -2000, 100)
    uv.set_editor_property("coordinate_index", 0)
    uv.set_editor_property("u_tiling", 1.4)
    uv.set_editor_property("v_tiling", 1.4)
    for t in (rc, rr, rn, ra, mc, mr):
        baglan(uv, "", t, "UVs")

    # pas maskesi: AO gri tonu + dunya konumuna bagli buyuk leke (Noise) -> 0..1
    wp = op(m, u.MaterialExpressionWorldPosition, -2000, 800)
    nz = op(m, u.MaterialExpressionNoise, -1700, 800)
    nz.set_editor_property("scale", 0.012)
    nz.set_editor_property("levels", 4)
    nz.set_editor_property("output_min", 0.0)
    nz.set_editor_property("output_max", 1.0)
    nz.set_editor_property("turbulence", True)
    baglan(wp, "", nz, "Position")
    ao_inv = op(m, u.MaterialExpressionOneMinus, -1200, 300)
    baglan(ra, "R", ao_inv, "")
    mix_m = op(m, u.MaterialExpressionMultiply, -1000, 450)    # AO tersi x gurultu
    baglan(ao_inv, "", mix_m, "A")
    baglan(nz, "", mix_m, "B")
    pas_k = sabit(m, 2.6, -1000, 600)
    pas_p = op(m, u.MaterialExpressionMultiply, -800, 450)
    baglan(mix_m, "", pas_p, "A")
    baglan(pas_k, "", pas_p, "B")
    pas = op(m, u.MaterialExpressionSaturate, -600, 450)
    baglan(pas_p, "", pas, "")

    # kuf maskesi: zemine yakin (z dusuk) + ayri gurultu
    wz = op(m, u.MaterialExpressionComponentMask, -1700, 1050)
    wz.set_editor_property("b", True)
    wz.set_editor_property("r", False)
    wz.set_editor_property("g", False)
    baglan(wp, "", wz, "")
    kuf = op(m, u.MaterialExpressionNoise, -1700, 1250)
    kuf.set_editor_property("scale", 0.03)
    kuf.set_editor_property("levels", 3)
    kuf.set_editor_property("output_min", 0.0)
    kuf.set_editor_property("output_max", 1.0)
    baglan(wp, "", kuf, "Position")
    kuf_ph = op(m, u.MaterialExpressionMultiply, -1400, 1250)
    baglan(kuf, "", kuf_ph, "A")
    baglan(ra, "R", kuf_ph, "B")                 # kuf oluklara (AO koyu) birikir -> AO'yu da kat
    kuf_p = op(m, u.MaterialExpressionPower, -1200, 1250)
    baglan(kuf_ph, "", kuf_p, "Base")
    kuf_p.set_editor_property("const_exponent", 0.5)
    kuf_k = sabit(m, 2.2, -1200, 1400)
    kuf_m = op(m, u.MaterialExpressionMultiply, -1000, 1250)
    baglan(kuf_p, "", kuf_m, "A")
    baglan(kuf_k, "", kuf_m, "B")
    kuf_s = op(m, u.MaterialExpressionSaturate, -800, 1250)
    baglan(kuf_m, "", kuf_s, "")

    # temel renk: demir (koyu) -> pas (turuncu-kahve) -> kuf (yesil-siyah)
    demir = op(m, u.MaterialExpressionMultiply, -1100, 650)
    baglan(mc, "RGB", demir, "A")
    baglan(renk(m, 0.30, 0.30, 0.32, -1300, 700), "", demir, "B")
    pasli = op(m, u.MaterialExpressionMultiply, -1100, -250)
    baglan(rc, "RGB", pasli, "A")
    baglan(renk(m, 0.55, 0.45, 0.40, -1300, -200), "", pasli, "B")
    l1 = op(m, u.MaterialExpressionLinearInterpolate, -450, 0)
    baglan(demir, "", l1, "A")
    baglan(pasli, "", l1, "B")
    baglan(pas, "", l1, "Alpha")
    kuf_renk = renk(m, 0.035, 0.055, 0.025, -450, 250)
    l2 = op(m, u.MaterialExpressionLinearInterpolate, -250, 0)
    baglan(l1, "", l2, "A")
    baglan(kuf_renk, "", l2, "B")
    baglan(kuf_s, "", l2, "Alpha")
    MEL.connect_material_property(l2, "", u.MaterialProperty.MP_BASE_COLOR)

    # roughness: demir kisim 0.45-0.7, pas/kuf 0.9
    rg = op(m, u.MaterialExpressionLinearInterpolate, -450, 450)
    baglan(mr, "R", rg, "A")
    baglan(rr, "R", rg, "B")
    baglan(pas, "", rg, "Alpha")
    rg2 = op(m, u.MaterialExpressionLinearInterpolate, -250, 450)
    baglan(rg, "", rg2, "A")
    baglan(sabit(m, 0.92, -450, 600), "", rg2, "B")
    baglan(kuf_s, "", rg2, "Alpha")
    MEL.connect_material_property(rg2, "", u.MaterialProperty.MP_ROUGHNESS)

    # metallik: temiz demir 0.7, pas/kuf 0
    ters = op(m, u.MaterialExpressionOneMinus, -450, 800)
    baglan(pas, "", ters, "")
    ters2 = op(m, u.MaterialExpressionOneMinus, -450, 900)
    baglan(kuf_s, "", ters2, "")
    mt = op(m, u.MaterialExpressionMultiply, -250, 800)
    baglan(ters, "", mt, "A")
    baglan(ters2, "", mt, "B")
    mt2 = op(m, u.MaterialExpressionMultiply, -100, 800)
    baglan(mt, "", mt2, "A")
    baglan(sabit(m, 0.7, -250, 950), "", mt2, "B")
    MEL.connect_material_property(mt2, "", u.MaterialProperty.MP_METALLIC)

    # normal: NormalGL -> Y cevir
    nf = op(m, u.MaterialExpressionMultiply, -800, 100)
    baglan(rn, "RGB", nf, "A")
    baglan(renk(m, 1.0, -1.0, 1.0, -1000, 150), "", nf, "B")
    MEL.connect_material_property(nf, "", u.MaterialProperty.MP_NORMAL)

    MEL.recompile_material(m)
    u.EditorAssetLibrary.save_loaded_asset(m, False)
    return m


try:
    me = mesh_al()
    b = me.get_bounds()
    print("DEMIR mesh", me.get_path_name(), "ext", b.box_extent, "origin", b.origin)
    ma = materyal()
    print("DEMIR materyal", ma.get_path_name())
    me.set_material(0, ma)
    u.EditorAssetLibrary.save_loaded_asset(me, False)
    print("DEMIR tamam")
except Exception:
    traceback.print_exc()
