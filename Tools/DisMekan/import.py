"""Dis mekan kitini ice aktarir. EDITOR KAPALIYKEN:
  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput"""
import glob
import os
import traceback
import unreal as u

KOK = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()), "DisMekanKit")
HEDEF = "/Game/Mahzen/DisMekan"
MEL = u.MaterialEditingLibrary
AT = u.AssetToolsHelpers.get_asset_tools()


def kaydet(a):
    a.modify(True)
    if not u.EditorLoadingAndSavingUtils.save_packages([a.get_outermost()], False):
        print("DM KAYIT BASARISIZ", a.get_name())


def doku(ad, tur):
    hedef_ad = "T_" + ad
    yol = HEDEF + "/Doku/" + hedef_ad
    t = u.AssetImportTask()
    t.filename = os.path.join(KOK, "doku", ad + ".jpg")
    t.destination_path = HEDEF + "/Doku"
    t.destination_name = hedef_ad
    t.replace_existing = True
    t.automated = True
    t.save = False
    AT.import_asset_tasks([t])
    x = u.load_asset(yol)
    if tur == "n":
        x.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP)
        x.set_editor_property("srgb", False)
    elif tur == "r":
        x.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_MASKS)
        x.set_editor_property("srgb", False)
    kaydet(x)
    return x


def yeni_materyal(ad):
    yol = HEDEF + "/Materyal/" + ad
    m = u.load_asset(yol) if u.EditorAssetLibrary.does_asset_exist(yol) else \
        AT.create_asset(ad, HEDEF + "/Materyal", u.Material, u.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    return m


def ifade(m, sinif, x, y, **oz):
    e = MEL.create_material_expression(m, sinif, x, y)
    for k, v in oz.items():
        e.set_editor_property(k, v)
    return e


def bagla(a, cikis, b, giris):
    if not MEL.connect_material_expressions(a, cikis, b, giris):
        print("DM BAGLANAMADI", a.get_name(), "->", b.get_name(), giris)


def cikis(e, ad, prop):
    if not MEL.connect_material_property(e, ad, prop):
        print("DM CIKIS BAGLANAMADI", prop)


def dokulu_ana(ornek_d, ornek_n, ornek_r):
    m = yeni_materyal("M_DM_Dokulu")
    d = ifade(m, u.MaterialExpressionTextureSampleParameter2D, -700, -300, parameter_name="Renk", texture=ornek_d)
    n = ifade(m, u.MaterialExpressionTextureSampleParameter2D, -700, 0, parameter_name="Normal", texture=ornek_n,
              sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    r = ifade(m, u.MaterialExpressionTextureSampleParameter2D, -700, 300, parameter_name="Puruz", texture=ornek_r,
              sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
    t = ifade(m, u.MaterialExpressionVectorParameter, -700, -520, parameter_name="Ton", default_value=u.LinearColor(0.7, 0.7, 0.7, 1))
    c = ifade(m, u.MaterialExpressionMultiply, -300, -350)
    bagla(d, "RGB", c, "A")
    bagla(t, "", c, "B")
    cikis(c, "", u.MaterialProperty.MP_BASE_COLOR)
    cikis(n, "RGB", u.MaterialProperty.MP_NORMAL)
    cikis(r, "R", u.MaterialProperty.MP_ROUGHNESS)
    cikis(ifade(m, u.MaterialExpressionConstant, -300, 450, r=0.08), "", u.MaterialProperty.MP_SPECULAR)
    MEL.recompile_material(m)
    kaydet(m)
    return m


def duz_ana(ad, cift):
    m = yeni_materyal(ad)
    m.set_editor_property("two_sided", cift)
    t = ifade(m, u.MaterialExpressionVectorParameter, -600, -200, parameter_name="Ton", default_value=u.LinearColor(0.1, 0.1, 0.1, 1))
    cikis(t, "", u.MaterialProperty.MP_BASE_COLOR)
    cikis(ifade(m, u.MaterialExpressionScalarParameter, -600, 100, parameter_name="Puruzluluk", default_value=0.8), "", u.MaterialProperty.MP_ROUGHNESS)
    cikis(ifade(m, u.MaterialExpressionScalarParameter, -600, 200, parameter_name="Metal", default_value=0.0), "", u.MaterialProperty.MP_METALLIC)
    cikis(ifade(m, u.MaterialExpressionScalarParameter, -600, 300, parameter_name="Spekuler", default_value=0.2), "", u.MaterialProperty.MP_SPECULAR)
    e = ifade(m, u.MaterialExpressionVectorParameter, -600, 420, parameter_name="Isima", default_value=u.LinearColor(0, 0, 0, 1))
    cikis(e, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m)
    kaydet(m)
    return m


def gok():
    m = yeni_materyal("M_DM_Gok")
    m.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("is_sky", True)
    cv = ifade(m, u.MaterialExpressionCameraVectorWS, -900, 0)
    par = ifade(m, u.MaterialExpressionScalarParameter, -900, 200, parameter_name="Parlaklik", default_value=1.0)
    zaman = ifade(m, u.MaterialExpressionTime, -900, 320)
    c = ifade(m, u.MaterialExpressionCustom, -400, 0, output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
    girisler = []
    for ad in ("Bakis", "Parlaklik", "Zaman"):
        g = u.CustomInput()
        g.set_editor_property("input_name", ad)
        girisler.append(g)
    c.set_editor_property("inputs", girisler)
    c.set_editor_property("code", """
float3 d = normalize(-Bakis);
float h = d.z;
float3 renk = lerp(float3(0.0105,0.0165,0.034), float3(0.0016,0.0026,0.0088), saturate(h*2.2));
renk = lerp(renk, float3(0.0022,0.0028,0.0048), saturate(-h*14));
// bulut
float2 p = d.xy / (abs(h) + 0.22) * 1.7 + float2(Zaman*0.004, 0);
float b = 0, a = 0.55;
for (int i = 0; i < 5; i++) {
  float2 ip = floor(p), fp = frac(p); fp = fp*fp*(3-2*fp);
  float n00 = frac(sin(dot(ip, float2(127.1,311.7)))*43758.5453);
  float n10 = frac(sin(dot(ip+float2(1,0), float2(127.1,311.7)))*43758.5453);
  float n01 = frac(sin(dot(ip+float2(0,1), float2(127.1,311.7)))*43758.5453);
  float n11 = frac(sin(dot(ip+float2(1,1), float2(127.1,311.7)))*43758.5453);
  b += a * lerp(lerp(n00,n10,fp.x), lerp(n01,n11,fp.x), fp.y);
  p = p*2.07 + 3.1; a *= 0.52;
}
float bulut = smoothstep(0.45, 0.85, b) * saturate(h*6);
// yildiz
float3 q = d * 260.0; float3 iq = floor(q);
float s = frac(sin(dot(iq, float3(12.9898,78.233,37.719)))*43758.5453);
float yildiz = step(0.9962, s) * saturate(1 - length(frac(q)-0.5)*2.6) * saturate(h*5) * (1-bulut);
renk += yildiz * (0.12 + 0.4*frac(s*91.7));
// ay
float3 ay = normalize(float3(-0.80,-0.46,0.37));
float k = dot(d, ay);
float disk = smoothstep(0.99968, 0.99976, k);
float3 mq = d*230.0; float3 mi = floor(mq), mf = frac(mq); mf = mf*mf*(3-2*mf);
#define MH(o) frac(sin(dot(mi+o, float3(17.1,113.3,57.7)))*43758.5453)
float leke = 0.62 + 0.38*lerp(lerp(lerp(MH(float3(0,0,0)),MH(float3(1,0,0)),mf.x), lerp(MH(float3(0,1,0)),MH(float3(1,1,0)),mf.x), mf.y),
                            lerp(lerp(MH(float3(0,0,1)),MH(float3(1,0,1)),mf.x), lerp(MH(float3(0,1,1)),MH(float3(1,1,1)),mf.x), mf.y), mf.z);
renk += disk * float3(0.75,0.82,0.95) * leke * (1 - bulut*0.7);
renk += pow(saturate(k), 350) * float3(0.030,0.040,0.066) + pow(saturate(k), 24) * float3(0.006,0.009,0.018);
renk += bulut * (float3(0.006,0.008,0.014) + pow(saturate(k), 12)*float3(0.025,0.032,0.05));
return renk * Parlaklik;
""")
    bagla(cv, "", c, "Bakis")
    bagla(par, "", c, "Parlaklik")
    bagla(zaman, "", c, "Zaman")
    cikis(c, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
    MEL.recompile_material(m)
    kaydet(m)


def ornek(ad, ana, vekt=None, say=None, dok=None):
    yol = HEDEF + "/Materyal/" + ad
    mi = u.load_asset(yol) if u.EditorAssetLibrary.does_asset_exist(yol) else \
        AT.create_asset(ad, HEDEF + "/Materyal", u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, ana)
    for k, v in (dok or {}).items():
        MEL.set_material_instance_texture_parameter_value(mi, k, v)
    for k, v in (vekt or {}).items():
        MEL.set_material_instance_vector_parameter_value(mi, k, u.LinearColor(v[0], v[1], v[2], 1))
    for k, v in (say or {}).items():
        MEL.set_material_instance_scalar_parameter_value(mi, k, v)
    MEL.update_material_instance(mi)
    kaydet(mi)
    return mi


try:
    u.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX 0")
    DOKULU = {
        "MD_Siding": ("weathered_plank_siding", (0.72, 0.72, 0.72)), "MD_Planks": ("weathered_brown_planks", (0.7, 0.66, 0.6)),
        "MD_Deck": ("old_planks_02", (0.55, 0.52, 0.48)), "MD_Roof": ("roof_slates_02", (0.17, 0.17, 0.2)),
        "MD_RoofRust": ("rusty_metal_02", (0.18, 0.15, 0.13)), "MD_Bark": ("bark_brown_02", (0.55, 0.5, 0.45)),
        "MD_Path": ("brown_mud_rocks_01", (0.75, 0.68, 0.6)), "MD_Stone": ("old_stone_wall", (0.55, 0.56, 0.55)),
        "MD_Rust": ("rusty_metal_02", (0.7, 0.65, 0.6)), "MD_Hay": ("thatch_roof_angled", (1.1, 0.9, 0.5)),
        "MD_Trim": ("wood_peeling_paint_weathered", (0.8, 0.8, 0.74)),
    }
    dk = {}
    for mad, (ad, ton) in DOKULU.items():
        if ad not in dk:
            dk[ad] = (doku(ad + "_diff_1k", "d"), doku(ad + "_nor_dx_1k", "n"), doku(ad + "_rough_1k", "r"))
    print("DM doku", len(dk) * 3)
    ana = dokulu_ana(*dk["weathered_brown_planks"])
    duz = duz_ana("M_DM_Duz", False)
    cift = duz_ana("M_DM_DuzCift", True)
    gok()
    mats = {}
    for mad, (ad, ton) in DOKULU.items():
        mats[mad] = ornek("MI_" + mad[3:], ana, vekt={"Ton": ton}, dok={"Renk": dk[ad][0], "Normal": dk[ad][1], "Puruz": dk[ad][2]})
    DUZ = {
        "MD_Van": (duz, {"Ton": (0.24, 0.26, 0.25)}, {"Puruzluluk": 0.42, "Spekuler": 0.4}),
        "MD_Black": (cift, {"Ton": (0.003, 0.003, 0.004)}, {"Puruzluluk": 0.95, "Spekuler": 0.0}),
        "MD_Glass": (duz, {"Ton": (0.004, 0.006, 0.01)}, {"Puruzluluk": 0.1, "Spekuler": 0.5}),
        "MD_GlassLit": (duz, {"Ton": (0.02, 0.012, 0.004), "Isima": (0.85, 0.43, 0.12)}, {"Puruzluluk": 0.5}),
        "MD_Bulb": (duz, {"Ton": (0.1, 0.08, 0.05), "Isima": (3.2, 1.9, 0.7)}, {}),
        "MD_Red": (duz, {"Ton": (0.12, 0.004, 0.004), "Isima": (0.05, 0.0, 0.0)}, {"Puruzluluk": 0.3}),
        "MD_Brass": (duz, {"Ton": (0.6, 0.42, 0.1), "Isima": (0.05, 0.032, 0.006)}, {"Puruzluluk": 0.32, "Metal": 1.0}),
        "MD_Needle": (cift, {"Ton": (0.016, 0.034, 0.024)}, {"Puruzluluk": 0.95, "Spekuler": 0.05}),
        "MD_Grass": (cift, {"Ton": (0.16, 0.13, 0.055)}, {"Puruzluluk": 0.9, "Spekuler": 0.05}),
    }
    for mad, (p, v, s) in DUZ.items():
        mats[mad] = ornek("MI_" + mad[3:], p, vekt=v, say=s)
    print("DM materyal", len(mats))

    for f in sorted(glob.glob(os.path.join(KOK, "fbx", "*.fbx"))):
        ad = os.path.splitext(os.path.basename(f))[0]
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
        t.filename = f
        t.destination_path = HEDEF + "/Mesh"
        t.destination_name = ad
        t.replace_existing = True
        t.automated = True
        t.save = False
        t.options = o
        AT.import_asset_tasks([t])
        sm = u.load_asset(HEDEF + "/Mesh/" + ad)
        if not sm:
            print("DM MESH YOK", ad)
            continue
        slotlar = sm.get_editor_property("static_materials")
        adlar = []
        for i, s in enumerate(slotlar):
            isim = str(s.get_editor_property("imported_material_slot_name"))
            if isim not in mats:
                isim = str(s.get_editor_property("material_slot_name"))
            if isim in mats:
                sm.set_material(i, mats[isim])
            else:
                print("DM SLOT ESLESMEDI", ad, isim)
            adlar.append(isim)
        bs = sm.get_editor_property("body_setup")
        bs.set_editor_property("collision_trace_flag", u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        kaydet(sm)
        b = sm.get_bounding_box()
        print("DM mesh %s x %d..%d y %d..%d z %d..%d %s" % (ad, b.min.x, b.max.x, b.min.y, b.max.y, b.min.z, b.max.z, ",".join(adlar)))
    print("DM TAMAM")
except Exception:
    print("DM HATA", traceback.format_exc())
