# -*- coding: utf-8 -*-
"""
M_YesilDuman materyalini uretir (/Game/Lanet/M_YesilDuman). Editorde Python ile calistirin:
    exec(open(r"<proje>/Tools/YesilDuman/materyal_kur.py", encoding="utf-8").read())

Content klasoru commit'e girmedigi icin materyal bu betikten yeniden uretilir.
Duman gorunumu: Realistic_Starter_VFX_Pack_Vol2/T_Smoke_A (8x8 = 64 karelik gercek duman animasyonu).
Her sprite PerInstanceRandom ile farkli kareden baslar, kareler zamanla akar. Renk nane yesiline boyanir.
Surface TranslucencyLighting: fener isigi dumani aydinlatir. "Parlama" parametresi kendi parlamasini surer.
Renkler: ana nane #4DF0A8, golge zumrut #1E9A72, seyrek/kenar gri-yesil #9FE8CC.
"""
import traceback
import unreal as u

YOL = "/Game/Lanet"
AD = "M_YesilDuman"
DOKU = "/Game/Realistic_Starter_VFX_Pack_Vol2/Textures/T_Smoke_A"
KARE_HIZI = 0.0       # 16.12: 0 = kare animasyonu yok. Hizli kare degisimi "cizgi film" gibi titrer; her bulutun kendi sabit karesi vardir, hareketi parcacik dolasimi ve donmesi verir.

HLSL_DUMAN = """
float2 p = UV * 3.0 + S * 41.0;
float tt = T * 0.05;
float fb[5];
[unroll]
for (int k = 0; k < 5; k++)
{
    float2 o;
    if (k == 0) { o = p + float2(tt, 0.0); }
    else if (k == 1) { o = p + float2(5.2, 1.3) - float2(0.0, tt); }
    else if (k == 2) { o = p + 3.0 * float2(fb[0], fb[1]) + float2(1.7, 9.2) + tt * 0.6; }
    else if (k == 3) { o = p + 3.0 * float2(fb[0], fb[1]) + float2(8.3, 2.8) - tt * 0.5; }
    else { o = p + 3.0 * float2(fb[2], fb[3]); }
    float a = 0.5;
    float s = 0.0;
    [unroll]
    for (int i = 0; i < 4; i++)
    {
        float2 ip = floor(o);
        float2 fp = frac(o);
        fp = fp * fp * (3.0 - 2.0 * fp);
        float h00 = frac(sin(dot(ip, float2(127.1, 311.7))) * 43758.5453);
        float h10 = frac(sin(dot(ip + float2(1.0, 0.0), float2(127.1, 311.7))) * 43758.5453);
        float h01 = frac(sin(dot(ip + float2(0.0, 1.0), float2(127.1, 311.7))) * 43758.5453);
        float h11 = frac(sin(dot(ip + float2(1.0, 1.0), float2(127.1, 311.7))) * 43758.5453);
        s += a * lerp(lerp(h00, h10, fp.x), lerp(h01, h11, fp.x), fp.y);
        o = o * 2.03 + float2(13.7, 7.1);
        a *= 0.5;
    }
    fb[k] = s;
}
float f = fb[4];
float w = pow(saturate(1.0 - abs(2.0 * f - 1.0)), 4.0);
return saturate(lerp(f * f * 1.3, w * 1.7, 0.6));
"""

try:
    ml = u.MaterialEditingLibrary
    tools = u.AssetToolsHelpers.get_asset_tools()
    m = u.load_asset(YOL + "/" + AD)
    if m is None:
        m = tools.create_asset(AD, YOL, u.Material, u.MaterialFactoryNew())
    ml.delete_all_material_expressions(m)
    m.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("shading_model", u.MaterialShadingModel.MSM_DEFAULT_LIT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    try:
        m.set_editor_property("translucency_lighting_mode", u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    except Exception:
        pass

    def mk(c, x=0, y=0):
        return ml.create_material_expression(m, c, x, y)

    def bag(a, b, pin=""):
        return ml.connect_material_expressions(a, "", b, pin)

    # --- flipbook: ornek basina rastgele baslangic karesi, zamanla akar ---
    # 16.12: Dokulu kare animasyonu (bulaniik yuvarlak bloklar) yerine PROSEDURAL kivrimli duman: "domain warp" fbm gurultusu.
    # Ince, dagilan, kivrilan duman telleri uretir (referans: siyah zeminde gercek sigara dumani). Doku yok, cozunurluk siniri yok;
    # ornek basina rastgele tohum (PerInstanceRandom) ve yavas zaman kaymasi ile her bulut farkli ve surekli kivrilir.
    UV = mk(u.MaterialExpressionTextureCoordinate, -2400, 0)
    PIR = mk(u.MaterialExpressionPerInstanceRandom, -2400, 300)
    T = mk(u.MaterialExpressionTime, -2400, 450)
    WP = mk(u.MaterialExpressionCustom, -1900, 250)
    ci1 = u.CustomInput(); ci1.set_editor_property("input_name", "UV")
    ci2 = u.CustomInput(); ci2.set_editor_property("input_name", "T")
    ci3 = u.CustomInput(); ci3.set_editor_property("input_name", "S")
    WP.set_editor_property("inputs", [ci1, ci2, ci3])
    WP.set_editor_property("output_type", u.CustomMaterialOutputType.CMOT_FLOAT1)
    WP.set_editor_property("code", HLSL_DUMAN)
    bag(UV, WP, "UV"); bag(T, WP, "T"); bag(PIR, WP, "S")

    # --- yumusak yuvarlak kenar (kare siniri gorunmesin) ---
    C2 = mk(u.MaterialExpressionConstant2Vector, -2400, 120); C2.set_editor_property("r", 0.5); C2.set_editor_property("g", 0.5)
    Di = mk(u.MaterialExpressionDistance, -2200, 60); bag(UV, Di, "A"); bag(C2, Di, "B")
    R2 = mk(u.MaterialExpressionMultiply, -2050, 60); R2.set_editor_property("const_b", 2.0); bag(Di, R2, "A")
    Ro = mk(u.MaterialExpressionOneMinus, -1900, 60); bag(R2, Ro)
    Rm = mk(u.MaterialExpressionMultiply, -1750, 60); Rm.set_editor_property("const_b", 1.7); bag(Ro, Rm, "A")   # 16.12: 3.0 -> 1.7, kenar yumusak (sert disk gorunmesin)
    Rs = mk(u.MaterialExpressionSaturate, -1600, 60); bag(Rm, Rs)

    # --- yogunluk: dokunun alfasi x yuvarlak maske ---
    SA = mk(u.MaterialExpressionSaturate, -200, 100); bag(WP, SA)
    Sh = mk(u.MaterialExpressionMultiply, -50, 100); bag(SA, Sh, "A"); bag(Rs, Sh, "B")
    N2 = SA   # renk karisimi icin ayni yogunluk (eski dokunun kirmizi kanali yerine)

    # --- saydamlik: cekirdek neredeyse opak, kenar seffaf ---
    Pw = mk(u.MaterialExpressionPower, 100, 140); bag(Sh, Pw, "Base"); Pw.set_editor_property("const_exponent", 1.0)
    Mk = mk(u.MaterialExpressionMultiply, 250, 140); Mk.set_editor_property("const_b", 1.1); bag(Pw, Mk, "A")
    Sa = mk(u.MaterialExpressionSaturate, 400, 140); bag(Mk, Sa)
    # 16.12: "Yogunluk" parametresi (C++): buyuk ve seyrek bulutlarda tek tek puflar degil, ust uste binerek biriken sis gorunsun
    YG = mk(u.MaterialExpressionScalarParameter, 250, 300)
    YG.set_editor_property("parameter_name", "Yogunluk"); YG.set_editor_property("default_value", 1.0)
    Ca = mk(u.MaterialExpressionMultiply, 550, 140); bag(Sa, Ca, "A"); bag(YG, Ca, "B")   # doğma/solma: örnek boyuyla (örnek verisi kullanılmıyor)
    PD = mk(u.MaterialExpressionPixelDepth, 100, 600)
    Sb = mk(u.MaterialExpressionSubtract, 250, 600); Sb.set_editor_property("const_b", 15.0); bag(PD, Sb, "A")
    Dv = mk(u.MaterialExpressionMultiply, 400, 600); Dv.set_editor_property("const_b", 1.0 / 90.0); bag(Sb, Dv, "A")
    Sf = mk(u.MaterialExpressionSaturate, 550, 600); bag(Dv, Sf)
    Fm = mk(u.MaterialExpressionMultiply, 700, 200); bag(Ca, Fm, "A"); bag(Sf, Fm, "B")
    DF = mk(u.MaterialExpressionDepthFade, 850, 200); bag(Fm, DF, "Opacity"); DF.set_editor_property("fade_distance_default", 90.0)
    ml.connect_material_property(DF, "", u.MaterialProperty.MP_OPACITY)

    # --- renk: uc ton, dokunun parlakligiyla karisir ---
    # 16.12: renkler artik VECTOR PARAMETRE (C++ LanetSisRengi(), mahzen.Lanet.SisRenk ile canli degisir). Varsayilan: koyu bordo.
    def renk(r, g, b, y, ad):
        c = mk(u.MaterialExpressionVectorParameter, 100, y)
        c.set_editor_property("parameter_name", ad)
        c.set_editor_property("default_value", u.LinearColor(r, g, b, 1)); return c
    Koyu = renk(0.012, 0.001, 0.002, 1100, "RenkKoyu")    # siyaha yakin kan golgesi
    Nane = renk(0.320, 0.008, 0.014, 1220, "RenkOrta")    # koyu bordo govde
    Acik = renk(0.500, 0.050, 0.045, 1340, "RenkAcik")    # soluk pas-kirmizi kenar
    Lp = mk(u.MaterialExpressionMultiply, 250, 1180); Lp.set_editor_property("const_b", 1.5); bag(N2, Lp, "A")
    Ls = mk(u.MaterialExpressionSaturate, 400, 1180); bag(Lp, Ls)
    C1 = mk(u.MaterialExpressionLinearInterpolate, 550, 1180); bag(Koyu, C1, "A"); bag(Nane, C1, "B"); bag(Ls, C1, "Alpha")
    Sh3 = mk(u.MaterialExpressionPower, 250, 1420); bag(Sh, Sh3, "Base"); Sh3.set_editor_property("const_exponent", 3.0)
    Sh3k = mk(u.MaterialExpressionMultiply, 400, 1420); Sh3k.set_editor_property("const_b", 0.5); bag(Sh3, Sh3k, "A")
    Ke = mk(u.MaterialExpressionOneMinus, 250, 1520); bag(Sh, Ke)
    Kek = mk(u.MaterialExpressionMultiply, 400, 1520); Kek.set_editor_property("const_b", 0.35); bag(Ke, Kek, "A")
    A2 = mk(u.MaterialExpressionAdd, 550, 1440); bag(Sh3k, A2, "A"); bag(Kek, A2, "B")
    A2s = mk(u.MaterialExpressionSaturate, 700, 1440); bag(A2, A2s)
    C3 = mk(u.MaterialExpressionLinearInterpolate, 850, 1300); bag(C1, C3, "A"); bag(Acik, C3, "B"); bag(A2s, C3, "Alpha")
    ml.connect_material_property(C3, "", u.MaterialProperty.MP_BASE_COLOR)

    # --- kendi parlamasi: ayarlanabilir "Parlama" (karanlik sahnede cok hafif) ---
    PA = mk(u.MaterialExpressionScalarParameter, 850, 1600)
    PA.set_editor_property("parameter_name", "Parlama"); PA.set_editor_property("default_value", 0.3)
    Pc = mk(u.MaterialExpressionMultiply, 1000, 1600); Pc.set_editor_property("const_b", 300.0); bag(PA, Pc, "A")
    # 16.12: nefes — C++ "Nefes" (0..1) parlakligi 0.7..1.3 carpaniyla kabartir/soldurur
    NF = mk(u.MaterialExpressionScalarParameter, 850, 1760)
    NF.set_editor_property("parameter_name", "Nefes"); NF.set_editor_property("default_value", 0.5)
    NFm = mk(u.MaterialExpressionMultiply, 1000, 1760); NFm.set_editor_property("const_b", 0.6); bag(NF, NFm, "A")
    NFa = mk(u.MaterialExpressionAdd, 1150, 1760); NFa.set_editor_property("const_b", 0.7); bag(NFm, NFa, "A")
    Pn = mk(u.MaterialExpressionMultiply, 1300, 1660); bag(Pc, Pn, "A"); bag(NFa, Pn, "B")
    Em = mk(u.MaterialExpressionMultiply, 1450, 1500); bag(C3, Em, "A"); bag(Pn, Em, "B")
    ml.connect_material_property(Em, "", u.MaterialProperty.MP_EMISSIVE_COLOR)

    # --- kaba, mat ---
    R = mk(u.MaterialExpressionConstant, 1000, 1800); R.set_editor_property("r", 1.0)
    ml.connect_material_property(R, "", u.MaterialProperty.MP_ROUGHNESS)
    Sp = mk(u.MaterialExpressionConstant, 1000, 1900); Sp.set_editor_property("r", 0.0)
    ml.connect_material_property(Sp, "", u.MaterialProperty.MP_SPECULAR)

    def ad(n):
        return n.get_class().get_name() if n else None
    print("opacity ->", ad(ml.get_material_property_input_node(m, u.MaterialProperty.MP_OPACITY)),
          "| base ->", ad(ml.get_material_property_input_node(m, u.MaterialProperty.MP_BASE_COLOR)),
          "| emissive ->", ad(ml.get_material_property_input_node(m, u.MaterialProperty.MP_EMISSIVE_COLOR)))
    print("prosedurel duman girdileri:", [ad(k) for k in ml.get_inputs_for_material_expression(m, WP)])
    ml.recompile_material(m)
    u.EditorAssetLibrary.save_loaded_asset(m)
    print("M_YesilDuman KURULDU")
except Exception:
    traceback.print_exc()
