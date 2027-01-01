"""Yuksek kaliteli dis zemin: 6 katman (Poly Haven CC0), yukseklikle karisim, parallax occlusion, tekerlek izli toprak yol,
su birikintileri. M_DisZemin'i yeniden kurar. EDITOR KAPALIYKEN:
  UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script=<bu dosya> -unattended -nosplash -nopause -stdout -FullStdOutLogOutput"""
import os
import traceback
import unreal as u

KAYNAK = os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()), "DisZeminIndir")
HEDEF = "/Game/Mahzen/DisMekan"
MEL = u.MaterialEditingLibrary
AT = u.AssetToolsHelpers.get_asset_tools()
# sira HLSL'deki katman numarasi: toprak, kum-cakil, seyrek cim, saman, talas, yaprakli camur
KATMAN = (("Toprak2", "farm_soil"), ("Kum", "sandy_gravel_02"), ("Toprak", "sparse_grass"),
          ("Kuru", "withered_grass"), ("Talas", "wood_chips"), ("Yaprak", "brown_mud_leaves_01"))

KOD = r"""
struct FY {
  float h21(float2 p) { uint2 v = uint2(int2(p) + 32768); uint h = (v.x * 1597334673u) ^ (v.y * 3812015801u); h = (h ^ (h >> 16)) * 2246822519u; h ^= h >> 13; return (h & 0x00FFFFFFu) / 16777215.0; }
  float n(float2 p) { float2 i = floor(p), f = frac(p); f = f*f*(3-2*f);
    return lerp(lerp(h21(i), h21(i+float2(1,0)), f.x), lerp(h21(i+float2(0,1)), h21(i+float2(1,1)), f.x), f.y); }
  float fbm(float2 p) { float s = 0, a = 0.5; for (int k = 0; k < 4; k++) { s += a * n(p); p = p*2.03 + 17.7; a *= 0.5; } return s * 1.067; }
} F;
float2 p = P.xy;
float j1 = F.fbm(p/95.0), j2 = F.fbm(p/37.0 + 5.1);
float bozuk = (j1 - 0.5) * 1.5 + (j2 - 0.5) * 0.6;
#define OBEK(mx,my,r) saturate((1 - length(p - float2(mx,my)) / (r) + bozuk * 0.8) * 2.2)
// --- yol: minibusten verandaya, kivrimli, kenari bozuk; iki tekerlek izi
float yolAcik = smoothstep(2930, 3060, p.x);
float yolOrta = 2050 + 55 * sin(p.x / 330.0) * saturate((p.x - 3000) / 600.0);
float yd = p.y - yolOrta;
float yol = saturate((1.0 - abs(yd) / 128.0 + bozuk * 0.55) * 2.6) * yolAcik;
float iz = exp(-pow((abs(yd) - 60 + (j1 - 0.5) * 22) / 17.0, 2)) * yolAcik * smoothstep(3300, 3700, p.x);
float girisOnu = OBEK(3040, 2050, 300);
float cigne = max(yol, girisOnu);
// --- katman ortuleri (alttan uste)
float a1 = saturate((F.fbm(p/330.0 + 3.7) - 0.56) * 4.5);
a1 = max(a1 * 0.55, yol * saturate(0.30 + (F.fbm(p/62.0 + 9.0) - 0.5) * 2.6) * (1 - iz * 0.85));
float a2 = saturate((F.fbm(p/410.0 + 11.3) - 0.47) * 4.0) * (1 - cigne);
float a3 = saturate((F.fbm(p/260.0 + 23.9) - 0.66) * 4.0) * saturate(0.35 + j2);
a3 = max(a3, max(max(OBEK(4450,2970,380), OBEK(3050,2790,250)), OBEK(5250,1050,230))) * (1 - cigne * 0.8);
float a4 = saturate((F.fbm(p/190.0 + 41.0) - 0.74) * 6.0);
a4 = max(a4, max(max(OBEK(3500,3000,400), OBEK(3880,2720,250)), max(OBEK(4560,1430,220), OBEK(3180,3320,320)))) * (1 - yol);
float bahce = step(2680, p.x) * step(p.x, 5600) * step(600, p.y) * step(p.y, 3600);
float citDibi = bahce * saturate(1 - min(min(p.y - 600, 3600 - p.y), 5600 - p.x) / 260.0 + bozuk * 0.7);
float a5 = saturate((F.fbm(p/290.0 + 57.0) - 0.58) * 4.0);
a5 = max(a5, max(citDibi, (1 - bahce) * saturate(0.55 + (F.fbm(p/500.0 + 71.0) - 0.5) * 3.0)));
a5 *= (1 - cigne);
float W0 = (1-a1)*(1-a2)*(1-a3)*(1-a4)*(1-a5);
float W1 = a1*(1-a2)*(1-a3)*(1-a4)*(1-a5);
float W2 = a2*(1-a3)*(1-a4)*(1-a5);
float W3 = a3*(1-a4)*(1-a5);
float W4 = a4*(1-a5);
float W5 = a5;
const float B0 = 260.0, B1 = 150.0, B2 = 245.0, B3 = 200.0, B4 = 165.0, B5 = 230.0;
float2 gx = ddx(p), gy = ddy(p);
#define ORN(T, uv, b) Texture2DSampleGrad(T, GetMaterialSharedSampler(T##Sampler, View.MaterialTextureBilinearWrapedSampler), (uv)/(b), gx/(b), gy/(b))
// --- parallax occlusion: karisik yukseklik alani uzerinde isin yurutme
float3 V = normalize(Bakis);
float uzak = saturate((1500.0 - Mesafe) / 600.0);
float derin = Derinlik * uzak;
float2 q = p;
if (derin > 0.05)
{
  int N = (int)lerp(30.0, 10.0, saturate(V.z));
  float2 adim = -V.xy / max(V.z, 0.22) * derin / N;
  float isin = 1.0, onceH = 0, onceI = 1.0;
  [loop] for (int s = 0; s <= N; s++)
  {
    float hh = 0;
    [branch] if (W0 > 0.02) hh += W0 * ORN(H0, q, B0).b;
    [branch] if (W1 > 0.02) hh += W1 * ORN(H1, q, B1).b;
    [branch] if (W2 > 0.02) hh += W2 * ORN(H2, q, B2).b;
    [branch] if (W3 > 0.02) hh += W3 * ORN(H3, q, B3).b;
    [branch] if (W4 > 0.02) hh += W4 * ORN(H4, q, B4).b;
    [branch] if (W5 > 0.02) hh += W5 * ORN(H5, q, B5).b;
    hh = saturate(hh + 0.12 - iz * 0.45);
    if (hh >= isin)
    {
      float once = onceI - onceH, simdi = hh - isin;
      q -= adim * (simdi / max(once + simdi, 0.0001));
      break;
    }
    onceH = hh; onceI = isin;
    isin -= 1.0 / N; q += adim;
  }
}
// --- yukseklikle karisim
float3 c0 = ORN(H0, q, B0).rgb, c1 = ORN(H1, q, B1).rgb, c2 = ORN(H2, q, B2).rgb, c3 = ORN(H3, q, B3).rgb, c4 = ORN(H4, q, B4).rgb, c5 = ORN(H5, q, B5).rgb;
float k0 = c0.b + W0*2.0, k1 = c1.b + W1*2.0, k2 = c2.b + W2*2.0, k3 = c3.b + W3*2.0, k4 = c4.b + W4*2.0, k5 = c5.b + W5*2.0;
float tepe = max(max(max(k0, k1), max(k2, k3)), max(k4, k5)) - 0.28;
float b0 = max(k0 - tepe, 0) * step(0.001, W0), b1 = max(k1 - tepe, 0) * step(0.001, W1), b2 = max(k2 - tepe, 0) * step(0.001, W2);
float b3 = max(k3 - tepe, 0) * step(0.001, W3), b4 = max(k4 - tepe, 0) * step(0.001, W4), b5 = max(k5 - tepe, 0) * step(0.001, W5);
float top = b0+b1+b2+b3+b4+b5 + 0.00001;
b0/=top; b1/=top; b2/=top; b3/=top; b4/=top; b5/=top;
float3 renk = ORN(D0, q, B0).rgb * b0 * float3(0.92,0.86,0.78) + pow(abs(ORN(D1, q, B1).rgb), 1.35) * b1 * float3(0.66,0.60,0.52)
            + ORN(D2, q, B2).rgb * b2 * float3(0.86,0.92,0.72) + pow(abs(ORN(D3, q, B3).rgb), 1.3) * b3 * float3(0.58,0.50,0.33)
            + ORN(D4, q, B4).rgb * b4 * float3(0.74,0.64,0.52) + ORN(D5, q, B5).rgb * b5 * float3(0.80,0.74,0.66);
float3 orh = c0*b0 + c1*b1 + c2*b2 + c3*b3 + c4*b4 + c5*b5;     // r=AO g=puruz b=yukseklik
#define NOR(T, b) (ORN(T, q, b).rg * 2 - 1)
float2 nxy = NOR(N0,B0)*b0 + NOR(N1,B1)*b1*1.9 + NOR(N2,B2)*b2 + NOR(N3,B3)*b3*1.6 + NOR(N4,B4)*b4 + NOR(N5,B5)*b5;
nxy *= NormalGucu;
// tekerlek izi egimi
nxy.y += iz * sign(yd) * clamp((abs(yd) - 60) / 17.0, -1.5, 1.5) * -0.28;
// --- yakin mikro ayrinti (ikinci olcek)
float yakin = saturate((550.0 - Mesafe) / 350.0);
if (yakin > 0)
{
  float2 m = ORN(N1, q * 3.7 + 31.0, B1).rg * 2 - 1;
  nxy += m * 0.35 * yakin;
  renk *= lerp(1.0, 0.72 + 0.56 * ORN(H0, q * 4.3 + 7.0, B0).b, yakin * 0.55);
}
float3 nrm = normalize(float3(nxy, sqrt(saturate(1 - dot(nxy, nxy)) + 0.04)));
// --- genis olcekli ton, islaklik ve su birikintisi
float genis = F.fbm(p/760.0 + 101.0);
renk *= lerp(0.62, 1.24, saturate((genis - 0.5) * 1.6 + 0.5));
float nemli = saturate((F.fbm(p/430.0 + 131.0) - 0.46) * 3.2);
nemli = max(nemli, iz * 0.9);
renk *= lerp(1.0, 0.58, nemli);
float seviye = saturate((F.fbm(p/230.0 + 171.0) - 0.60) * 4.0) * 0.55 + iz * saturate((F.fbm(p/170.0 + 7.0) - 0.42) * 3.5) * 0.72;
seviye *= SuMiktari * (1 - girisOnu);
float su = saturate((seviye - orh.b - iz * -0.25) * 7.0) * step(0.05, seviye);
renk = lerp(renk, renk * 0.35 + float3(0.006, 0.005, 0.004), su);
nrm = normalize(lerp(nrm, float3((F.n(p/7.0 + Zaman*0.35) - 0.5)*0.035, (F.n(p/9.0 - Zaman*0.3) - 0.5)*0.035, 1), su));
float puruz = lerp(saturate(orh.g * 1.05), orh.g * 0.55, nemli);
puruz = lerp(puruz, 0.045, su);
Nrm = nrm;
Roz = puruz;
Spk = lerp(lerp(0.18, 0.32, nemli), 0.5, su);
AOc = lerp(lerp(1.0, orh.r, 0.9) * lerp(0.62, 1.0, saturate(orh.b * 1.7)), 1.0, su);
float parlak = dot(renk, float3(0.3, 0.59, 0.11));
renk = lerp(parlak.xxx, renk, 0.68);
return renk * Ton.rgb * lerp(0.8, 1.0, saturate(orh.b * 1.5));
"""


def kaydet(a):
    a.modify(True)
    if not u.EditorLoadingAndSavingUtils.save_packages([a.get_outermost()], False):
        print("GZ KAYIT BASARISIZ", a.get_name())


def doku(dosya, ad, tur):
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
        if tur == "n":
            x.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP)
            x.set_editor_property("srgb", False)
        elif tur == "m":
            x.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_MASKS)
            x.set_editor_property("srgb", False)
        kaydet(x)
    return u.load_asset(yol)


try:
    dk = []
    for ad, kaynak in KATMAN:
        dk.append((doku(kaynak + "_diff_2k.jpg", "T_DZ_%s_D" % ad, "d"), doku(kaynak + "_nor_dx_2k.jpg", "T_DZ_%s_N" % ad, "n"),
                   doku(kaynak + "_orh_2k.png", "T_DZ_%s_ORH" % ad, "m")))
    print("GZ doku tamam")
    m = u.load_asset(HEDEF + "/M_DisZemin")
    MEL.delete_all_material_expressions(m)

    def yeni(sinif, x, y, **oz):
        e = MEL.create_material_expression(m, sinif, x, y)
        for k, v in oz.items():
            e.set_editor_property(k, v)
        return e

    c = yeni(u.MaterialExpressionCustom, -500, 0, output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
    adlar = ["P", "Bakis", "Mesafe", "Zaman", "Ton", "Derinlik", "NormalGucu", "SuMiktari"]
    for i in range(6):
        adlar += ["D%d" % i, "N%d" % i, "H%d" % i]
    girisler = []
    for ad in adlar:
        g = u.CustomInput()
        g.set_editor_property("input_name", ad)
        girisler.append(g)
    c.set_editor_property("inputs", girisler)
    cikislar = []
    for ad, tur in (("Nrm", u.CustomMaterialOutputType.CMOT_FLOAT3), ("Roz", u.CustomMaterialOutputType.CMOT_FLOAT1),
                    ("Spk", u.CustomMaterialOutputType.CMOT_FLOAT1), ("AOc", u.CustomMaterialOutputType.CMOT_FLOAT1)):
        o = u.CustomOutput()
        o.set_editor_property("output_name", ad)
        o.set_editor_property("output_type", tur)
        cikislar.append(o)
    c.set_editor_property("additional_outputs", cikislar)
    c.set_editor_property("code", KOD)

    def bagla(a, cikis, giris):
        if not MEL.connect_material_expressions(a, cikis, c, giris):
            print("GZ BAGLANAMADI", giris)

    dunya = yeni(u.MaterialExpressionWorldPosition, -1100, -700)
    bagla(dunya, "", "P")
    bagla(yeni(u.MaterialExpressionCameraVectorWS, -1100, -600), "", "Bakis")
    mesafe = yeni(u.MaterialExpressionDistance, -1100, -500)
    MEL.connect_material_expressions(dunya, "", mesafe, "A")
    MEL.connect_material_expressions(yeni(u.MaterialExpressionCameraPositionWS, -1300, -460), "", mesafe, "B")
    bagla(mesafe, "", "Mesafe")
    bagla(yeni(u.MaterialExpressionTime, -1100, -400), "", "Zaman")
    bagla(yeni(u.MaterialExpressionVectorParameter, -1100, -300, parameter_name="Ton", default_value=u.LinearColor(0.56, 0.56, 0.53, 1)), "", "Ton")
    for i, (ad, v) in enumerate((("Derinlik", 7.5), ("NormalGucu", 1.15), ("SuMiktari", 1.0))):
        bagla(yeni(u.MaterialExpressionScalarParameter, -1100, -180 + i * 90, parameter_name=ad, default_value=v), "", ad)
    turler = (("D", u.MaterialSamplerType.SAMPLERTYPE_COLOR, 0), ("N", u.MaterialSamplerType.SAMPLERTYPE_NORMAL, 1), ("H", u.MaterialSamplerType.SAMPLERTYPE_MASKS, 2))
    for i in range(6):
        for harf, tur, j in turler:
            t = yeni(u.MaterialExpressionTextureObjectParameter, -1500 - j * 260, 200 + i * 200, parameter_name="%s%d" % (harf, i), texture=dk[i][j], sampler_type=tur)
            bagla(t, "", "%s%d" % (harf, i))
    MEL.connect_material_property(c, "", u.MaterialProperty.MP_BASE_COLOR)
    for ad, p in (("Nrm", u.MaterialProperty.MP_NORMAL), ("Roz", u.MaterialProperty.MP_ROUGHNESS),
                  ("Spk", u.MaterialProperty.MP_SPECULAR), ("AOc", u.MaterialProperty.MP_AMBIENT_OCCLUSION)):
        if not MEL.connect_material_property(c, ad, p):
            print("GZ CIKIS BAGLANAMADI", ad)
    MEL.recompile_material(m)
    kaydet(m)
    mi = u.load_asset(HEDEF + "/MI_DisZemin")
    MEL.clear_all_material_instance_parameters(mi)
    MEL.update_material_instance(mi)
    kaydet(mi)
    print("GZ TAMAM komut", MEL.get_statistics(m).get_editor_property("num_pixel_shader_instructions"))
except Exception:
    print("GZ HATA", traceback.format_exc())
