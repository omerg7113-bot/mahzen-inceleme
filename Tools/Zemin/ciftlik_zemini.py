"""Ciftlik zemini: toprak + kum/cakil + talas + saman + seyrek cim (Poly Haven, CC0). M_DisZemin'i yeniden kurar.
EDITOR KAPALIYKEN:
  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput"""
import os
import traceback
import unreal as u

KAYNAK = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()), "DisZeminIndir")
HEDEF = "/Game/Mahzen/DisMekan"
MEL = u.MaterialEditingLibrary
AT = u.AssetToolsHelpers.get_asset_tools()
KATMAN = (("Toprak2", "farm_soil", 310.0), ("Kum", "sandy_gravel_02", 240.0), ("Cim", "sparse_grass", 270.0),
          ("Saman", "withered_grass", 210.0), ("Talas", "wood_chips", 170.0))


def kaydet(a):
    a.modify(True)
    if not u.EditorLoadingAndSavingUtils.save_packages([a.get_outermost()], False):
        print("CZ KAYIT BASARISIZ", a.get_name())


def doku(dosya, ad, normal):
    yol = HEDEF + "/" + ad
    if not u.EditorAssetLibrary.does_asset_exist(yol):
        t = u.AssetImportTask()
        t.filename = os.path.join(KAYNAK, dosya)
        t.destination_path = HEDEF
        t.destination_name = ad
        t.automated = True
        t.save = False
        AT.import_asset_tasks([t])
        x = u.load_asset(yol)
        if normal:
            x.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP)
            x.set_editor_property("srgb", False)
        kaydet(x)
    return u.load_asset(yol)


def bagla(a, cikis, b, giris):
    if not MEL.connect_material_expressions(a, cikis, b, giris):
        print("CZ BAGLANAMADI", a.get_name(), "->", b.get_name(), giris)


try:
    dk = {}
    for ad, kaynak, _ in KATMAN:
        onek = {"Cim": "Toprak", "Saman": "Kuru"}.get(ad, ad)      # cim ve saman dokulari daha once alinmisti
        dk[ad] = (doku(kaynak + "_diff_2k.jpg", "T_DZ_%s_D" % onek, False), doku(kaynak + "_nor_dx_2k.jpg", "T_DZ_%s_N" % onek, True))
    m = u.load_asset(HEDEF + "/M_DisZemin")
    MEL.delete_all_material_expressions(m)

    def yeni(sinif, x, y, **oz):
        e = MEL.create_material_expression(m, sinif, x, y)
        for k, v in oz.items():
            e.set_editor_property(k, v)
        return e

    def islem(sinif, a, b, x, y, ca="", cb=""):
        e = yeni(sinif, x, y)
        bagla(a, ca, e, "A")
        bagla(b, cb, e, "B")
        return e

    dunya = yeni(u.MaterialExpressionWorldPosition, -2200, 0)
    xy = yeni(u.MaterialExpressionComponentMask, -2000, 0, r=True, g=True, b=False, a=False)
    bagla(dunya, "", xy, "")

    gurultuler = []
    for i, (boy, kayma) in enumerate(((620.0, 0.0), (430.0, 137.0), (350.0, 511.0), (260.0, 905.0))):
        bol = yeni(u.MaterialExpressionDivide, -1800, 900 + i * 170, const_b=boy)
        bagla(dunya, "", bol, "A")
        top = yeni(u.MaterialExpressionAdd, -1650, 900 + i * 170, const_b=kayma / 100.0)
        bagla(bol, "", top, "A")
        n = yeni(u.MaterialExpressionNoise, -1450, 900 + i * 170, noise_function=u.NoiseFunction.NOISEFUNCTION_GRADIENT_TEX,
                 scale=1.0, levels=4, turbulence=False, output_min=0.0, output_max=1.0)
        bagla(top, "", n, "")
        gurultuler.append(n)

    c = yeni(u.MaterialExpressionCustom, -1150, 900, output_type=u.CustomMaterialOutputType.CMOT_FLOAT4)
    girisler = []
    for ad in ("P", "A", "B", "C", "D"):
        g = u.CustomInput()
        g.set_editor_property("input_name", ad)
        girisler.append(g)
    c.set_editor_property("inputs", girisler)
    c.set_editor_property("code", """
float2 p = P.xy;
float bozuk = (D - 0.5) * 0.9;
#define OBEK(mx,my,r) saturate((1 - length(p - float2(mx,my)) / (r) + bozuk) * 2.4)
// kulube onu, kutuk ve fici cevresi: talas
float talasYer = max(max(OBEK(3500,3000,420), OBEK(3880,2720,260)), max(OBEK(4560,1430,230), OBEK(3200,3300,330)));
// balyalarin cevresi: saman
float samanYer = max(max(OBEK(4450,2970,390), OBEK(3050,2780,260)), OBEK(5250,1050,240));
// yol ve giris cevresi: kum
float yolMesafe = abs(p.y - 2050) / 300.0;
float kumYer = (p.x > 2680 && p.x < 5900) ? saturate((1 - yolMesafe + bozuk) * 1.6) : 0;
float kum = saturate(max((A - 0.55) * 4.5, kumYer));
float cim = saturate((B - 0.53) * 4.0) * (1 - kumYer * 0.85);
float saman = saturate(max((C - 0.58) * 4.5, samanYer));
float talas = saturate(max((D - 0.70) * 5.0, talasYer));
return float4(kum, cim, saman, talas);
""")
    bagla(dunya, "", c, "P")
    for ad, n in zip(("A", "B", "C", "D"), gurultuler):
        bagla(n, "", c, ad)

    agirlik = []
    for i, kanal in enumerate("rgba"):
        k = yeni(u.MaterialExpressionComponentMask, -900, 900 + i * 120, r=kanal == "r", g=kanal == "g", b=kanal == "b", a=kanal == "a")
        bagla(c, "", k, "")
        agirlik.append(k)

    ornek = []
    for i, (ad, _, boy) in enumerate(KATMAN):
        s = yeni(u.MaterialExpressionScalarParameter, -1800, -900 + i * 330, parameter_name=ad + "Doseme", default_value=boy)
        uv = islem(u.MaterialExpressionDivide, xy, s, -1600, -900 + i * 330)
        cift = []
        for j, tur in enumerate((u.MaterialSamplerType.SAMPLERTYPE_COLOR, u.MaterialSamplerType.SAMPLERTYPE_NORMAL)):
            t = yeni(u.MaterialExpressionTextureSample, -1300 + j * 40, -1000 + i * 330 + j * 160, texture=dk[ad][j], sampler_type=tur,
                     sampler_source=u.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
            bagla(uv, "", t, "UVs")
            cift.append(t)
        ornek.append(cift)

    def zincir(j, x, y):
        onceki, cikis = ornek[0][j], "RGB"
        for i in range(1, len(KATMAN)):
            l = yeni(u.MaterialExpressionLinearInterpolate, x + i * 150, y)
            bagla(onceki, cikis, l, "A")
            bagla(ornek[i][j], "RGB", l, "B")
            bagla(agirlik[i - 1], "", l, "Alpha")
            onceki, cikis = l, ""
        return onceki

    renk = zincir(0, -800, -600)
    ton = yeni(u.MaterialExpressionVectorParameter, -100, -850, parameter_name="Ton", default_value=u.LinearColor(0.55, 0.51, 0.45, 1))
    r1 = islem(u.MaterialExpressionMultiply, renk, ton, 80, -600)
    # genis olcekli ton degisimi: islak/kuru bolgeler, tekrar gorunmesin
    leke = yeni(u.MaterialExpressionLinearInterpolate, -100, -350, const_a=0.68, const_b=1.22)
    bagla(gurultuler[0], "", leke, "Alpha")
    r2 = islem(u.MaterialExpressionMultiply, r1, leke, 250, -500)
    MEL.connect_material_property(r2, "", u.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(zincir(1, -800, 100), "", u.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(yeni(u.MaterialExpressionConstant, 100, 300, r=0.9), "", u.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(yeni(u.MaterialExpressionConstant, 100, 400, r=0.1), "", u.MaterialProperty.MP_SPECULAR)
    MEL.recompile_material(m)
    kaydet(m)

    mi = u.load_asset(HEDEF + "/MI_DisZemin")
    MEL.clear_all_material_instance_parameters(mi)
    MEL.update_material_instance(mi)
    kaydet(mi)
    print("CZ TAMAM")
except Exception:
    print("CZ HATA", traceback.format_exc())
