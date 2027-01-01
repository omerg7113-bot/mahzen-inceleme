"""Dis mekan zemini: Poly Haven (CC0) withered_grass + sparse_grass -> /Game/Mahzen/DisMekan.
EDITOR KAPALIYKEN:
  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput"""
import os
import traceback
import unreal as u

KAYNAK = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()), "DisZeminIndir")
HEDEF = "/Game/Mahzen/DisMekan"
MEL = u.MaterialEditingLibrary


def al(dosya, ad, tur):
    t = u.AssetImportTask()
    t.filename = os.path.join(KAYNAK, dosya)
    t.destination_path = HEDEF
    t.destination_name = ad
    t.replace_existing = True
    t.automated = True
    t.save = False
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    tex = u.load_asset(HEDEF + "/" + ad)
    if tur == "normal":
        tex.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP)
        tex.set_editor_property("srgb", False)
    elif tur == "maske":
        tex.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_MASKS)
        tex.set_editor_property("srgb", False)
    u.EditorAssetLibrary.save_loaded_asset(tex, False)
    print("DISZEMIN doku:", ad)
    return tex


def bagla(a, cikis, b, giris):
    if not MEL.connect_material_expressions(a, cikis, b, giris):
        print("DISZEMIN BAGLANAMADI:", a.get_name(), cikis, "->", b.get_name(), giris)


try:
    dokular = {}
    for onek, kaynak in (("Kuru", "withered_grass"), ("Toprak", "sparse_grass")):
        dokular[onek] = (
            al(kaynak + "_diff_2k.jpg", "T_DZ_%s_D" % onek, "renk"),
            al(kaynak + "_nor_dx_2k.jpg", "T_DZ_%s_N" % onek, "normal"),
            al(kaynak + "_rough_2k.jpg", "T_DZ_%s_R" % onek, "maske"),
        )

    yol = HEDEF + "/M_DisZemin"
    m = u.load_asset(yol) if u.EditorAssetLibrary.does_asset_exist(yol) else \
        u.AssetToolsHelpers.get_asset_tools().create_asset("M_DisZemin", HEDEF, u.Material, u.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)

    def yeni(sinif, x, y):
        return MEL.create_material_expression(m, sinif, x, y)

    def sayi(ad, deger, x, y):
        e = yeni(u.MaterialExpressionScalarParameter, x, y)
        e.set_editor_property("parameter_name", ad)
        e.set_editor_property("default_value", deger)
        return e

    def islem(sinif, a, b, x, y, ca="", cb=""):
        e = yeni(sinif, x, y)
        bagla(a, ca, e, "A")
        bagla(b, cb, e, "B")
        return e

    dunya = yeni(u.MaterialExpressionWorldPosition, -1800, 0)
    xy = yeni(u.MaterialExpressionComponentMask, -1600, 0)
    xy.set_editor_property("r", True)
    xy.set_editor_property("g", True)
    xy.set_editor_property("b", False)
    xy.set_editor_property("a", False)
    bagla(dunya, "", xy, "")

    uv = {
        "Kuru": islem(u.MaterialExpressionDivide, xy, sayi("KuruDoseme", 260.0, -1600, -300), -1400, -300),
        "Toprak": islem(u.MaterialExpressionDivide, xy, sayi("ToprakDoseme", 310.0, -1600, 300), -1400, 300),
    }

    # Leke maskesi: buyuk olcekli gurultu, hangi bolgede toprak gorunecegini secer
    gurultu_konum = islem(u.MaterialExpressionDivide, dunya, sayi("LekeBoyu", 550.0, -1600, 700), -1400, 700)
    gurultu = yeni(u.MaterialExpressionNoise, -1150, 700)
    gurultu.set_editor_property("noise_function", u.NoiseFunction.NOISEFUNCTION_GRADIENT_TEX)
    gurultu.set_editor_property("scale", 1.0)
    gurultu.set_editor_property("levels", 3)
    gurultu.set_editor_property("turbulence", False)
    gurultu.set_editor_property("output_min", 0.0)
    gurultu.set_editor_property("output_max", 1.0)
    bagla(gurultu_konum, "", gurultu, "")
    kaydir = islem(u.MaterialExpressionSubtract, gurultu, sayi("ToprakOrani", 0.5, -1150, 880), -950, 700)
    keskin = islem(u.MaterialExpressionMultiply, kaydir, sayi("LekeKeskinlik", 3.0, -950, 880), -800, 700)
    orta = yeni(u.MaterialExpressionAdd, -650, 700)
    bagla(keskin, "", orta, "A")
    orta.set_editor_property("const_b", 0.5)
    maske = yeni(u.MaterialExpressionSaturate, -500, 700)
    bagla(orta, "", maske, "")

    turler = (u.MaterialSamplerType.SAMPLERTYPE_COLOR,
              u.MaterialSamplerType.SAMPLERTYPE_NORMAL,
              u.MaterialSamplerType.SAMPLERTYPE_MASKS)
    ornek = {}
    for satir, onek in enumerate(("Kuru", "Toprak")):
        for i in range(3):
            s = yeni(u.MaterialExpressionTextureSample, -1100, -700 + satir * 750 + i * 220)
            s.set_editor_property("texture", dokular[onek][i])
            s.set_editor_property("sampler_type", turler[i])
            s.set_editor_property("sampler_source", u.SamplerSourceMode.SSM_WRAP_WORLD_GROUP_SETTINGS)
            bagla(uv[onek], "", s, "UVs")
            ornek[(onek, i)] = s

    def karistir(i, cikis, x, y):
        e = yeni(u.MaterialExpressionLinearInterpolate, x, y)
        bagla(ornek[("Kuru", i)], cikis, e, "A")
        bagla(ornek[("Toprak", i)], cikis, e, "B")
        bagla(maske, "", e, "Alpha")
        return e

    renk = karistir(0, "RGB", -400, -400)
    ton = yeni(u.MaterialExpressionVectorParameter, -400, -600)
    ton.set_editor_property("parameter_name", "Ton")
    ton.set_editor_property("default_value", u.LinearColor(0.62, 0.58, 0.50, 1.0))
    son_renk = islem(u.MaterialExpressionMultiply, renk, ton, -150, -450)
    MEL.connect_material_property(son_renk, "", u.MaterialProperty.MP_BASE_COLOR)

    MEL.connect_material_property(karistir(1, "RGB", -400, -100), "", u.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(karistir(2, "R", -400, 200), "", u.MaterialProperty.MP_ROUGHNESS)
    parlama = sayi("Spekuler", 0.15, -400, 420)
    MEL.connect_material_property(parlama, "", u.MaterialProperty.MP_SPECULAR)

    MEL.layout_material_expressions(m)
    MEL.recompile_material(m)
    m.modify(True)
    print("DISZEMIN materyal kayit:", u.EditorLoadingAndSavingUtils.save_packages([m.get_outermost()], False))
    print("DISZEMIN TAMAM")
except Exception:
    print("DISZEMIN HATA", traceback.format_exc())
