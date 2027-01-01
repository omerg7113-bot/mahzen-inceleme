"""Zemin islakligi v2 (EDITORDE calisir, idempotent, PIE KAPALI).
    exec(open(PROJE + 'Tools/mahzen_master/mz_islak.py', encoding='utf-8-sig').read())
Mevcut M_Mahzen_Zemin Custom dugumunu YERINDE yamalar (malzeme silinmez; MI'larin ve zemin aktorlerinin referansi bozulmaz):
  * yedek kopya: M_Mahzen_Zemin_yedek_<YEDEK_ETIKET> (yoksa olusturulur)
  * yeni parametreler (hepsi MI'dan ayarlanir): BirikintiEsik, BirikintiYumusaklik, DerzSu, NemKoyu, PudKoyu, HalkaKoyu, PudPurus,
    ZoneAna / ZoneServis / ZoneTehl / ZoneOda  (bolge kimligine gore Islaklik ofseti)
  * davranis: kuru -> nemli film (rough ~0.25-0.35, albedo -%20) -> birikinti (rough ~0.06, albedo -%38, normal duz),
    derz kanallarinda su, birikinti cevresinde koyu "islak kenar" halkasi
  * bolge tablosu Tools/Koridor/koridor_tipleri.json'dan HLSL'e yazilir (koridor dikdortgenleri, XY; iki kat icin ayni)
Geri alma: M_Mahzen_Zemin_yedek_<etiket>'in Custom kodunu geri yaz ya da bu betikteki GERI_AL=True ile calistir.
Geometriye, oynanisa, replikasyona dokunmaz."""
import json
import os
import traceback

import unreal as u

# ---- SABITLER ---------------------------------------------------------------------------------------------
HEDEF = globals().get('HEDEF', '/Game/Mahzen/Materyal/M_Mahzen_Zemin')
YEDEK_ETIKET = '21_11'
GERI_AL = globals().get('GERI_AL', False)
MARKER = '// ISLAK_V2'
PARAMETRELER = {   # ad: varsayilan  (MI'dan degistirilebilir)
    'BirikintiEsik': 0.70, 'BirikintiYumusaklik': 0.303, 'DerzSu': 0.50,
    'NemKoyu': 0.20, 'PudKoyu': 0.18, 'HalkaKoyu': 0.15, 'PudPurus': 0.06,
    'ZoneAna': -0.30, 'ZoneServis': -0.05, 'ZoneTehl': 0.10, 'ZoneOda': -0.30,
}
TIP_PARAM = {'ANA': 'ZoneAna', 'SERVIS': 'ZoneServis', 'TEHLIKELI': 'ZoneTehl'}
# -----------------------------------------------------------------------------------------------------------

MEL = u.MaterialEditingLibrary
EAL = u.EditorAssetLibrary
PROJE = u.SystemLibrary.get_project_directory().replace('\\', '/')

ESKI_WET = [
    'float wet=saturate((M1.g*0.75+M2.b*0.25-(0.85-Islaklik*0.35))*10);',
    'float pud=saturate((wet-0.7)*3.3)*Birikinti;',
    'a*=1-0.3*wet-0.28*pud;',
]


def bolge_hlsl():
    yol = PROJE + 'Tools/Koridor/koridor_tipleri.json'
    satir = ['float zn=ZoneOda;']
    try:
        d = json.load(open(yol, encoding='utf-8'))
        for k in d.get('koridorlar', []):
            x0, y0, x1, y1 = k['dikdortgen']
            p = TIP_PARAM.get(k['tip'], 'ZoneAna')
            satir.append('if(WP.x>%d&&WP.x<%d&&WP.y>%d&&WP.y<%d) zn=%s;' % (x0, x1, y0, y1, p))
    except Exception as e:
        print('ATLANDI: koridor_tipleri.json okunamadi (%s); tum zemin ZoneOda' % e)
    return '\n'.join(satir)


def yeni_blok():
    return (MARKER + '\n' + bolge_hlsl() + '\n'
            'float isl=Islaklik+zn;\n'
            'float wet0=saturate((M1.g*0.75+M2.b*0.25-(0.85-isl*0.35))*10);\n'
            'float wet=saturate(wet0+groove*DerzSu*saturate(isl*1.3)*(0.6+0.4*M2.r));\n'
            'float pud=saturate((wet-BirikintiEsik)/max(BirikintiYumusaklik,0.02))*Birikinti;\n'
            'float halka=smoothstep(BirikintiEsik-0.28,BirikintiEsik,wet)*(1-pud);\n'
            'a*=1-NemKoyu*wet-PudKoyu*pud-HalkaKoyu*halka;')


def yamala(m):
    c = MEL.get_material_property_input_node(m, u.MaterialProperty.MP_BASE_COLOR)
    kod = c.get_editor_property('code')
    if MARKER in kod:
        print('zaten yamali (ISLAK_V2); yalnizca bolge tablosu yenilenir')
        bas = kod.index(MARKER)
        son = kod.index('a*=1-NemKoyu*wet-PudKoyu*pud-HalkaKoyu*halka;') + len('a*=1-NemKoyu*wet-PudKoyu*pud-HalkaKoyu*halka;')
        yeni = kod[:bas] + yeni_blok() + kod[son:]
    else:
        for s in ESKI_WET:
            if s not in kod:
                raise RuntimeError('beklenen HLSL satiri yok (malzeme degismis): ' + s)
        bas = kod.index(ESKI_WET[0])
        son = kod.index(ESKI_WET[2]) + len(ESKI_WET[2])
        yeni = kod[:bas] + yeni_blok() + kod[son:]
        if 'r=lerp(r,0.05,pud);' in yeni:
            yeni = yeni.replace('r=lerp(r,0.05,pud);', 'r=lerp(r,PudPurus,pud);')
        if 'r=clamp(r,0.05,1);' in yeni:
            yeni = yeni.replace('r=clamp(r,0.05,1);', 'r=clamp(r,0.03,1);')
    mevcut = [str(i.get_editor_property('input_name')) for i in c.get_editor_property('inputs')]
    ins = list(c.get_editor_property('inputs'))
    yeniler = [ad for ad in PARAMETRELER if ad not in mevcut]
    for ad in yeniler:                       # once HEPSINI ekle (her set oncekilerin baglantisini siler), sonra bagla
        ci = u.CustomInput()
        ci.set_editor_property('input_name', ad)
        ins.append(ci)
    c.set_editor_property('inputs', ins)
    y = 3000
    for ad in yeniler:
        e = MEL.create_material_expression(m, u.MaterialExpressionScalarParameter, -900, y)
        e.set_editor_property('parameter_name', ad)
        e.set_editor_property('default_value', PARAMETRELER[ad])
        MEL.connect_material_expressions(e, '', c, ad)
        y += 90
    c.set_editor_property('code', yeni)
    bagsiz = [i for i, x in enumerate(MEL.get_inputs_for_material_expression(m, c)) if x is None]
    if bagsiz:
        raise RuntimeError('bagsiz Custom girdileri: %s' % bagsiz)
    return c


try:
    m = u.load_asset(HEDEF)
    if not m:
        raise RuntimeError('hedef malzeme yok: ' + HEDEF)
    yedek = HEDEF.rsplit('/', 1)[0] + '/M_Mahzen_Zemin_yedek_' + YEDEK_ETIKET
    if not EAL.does_asset_exist(yedek) and 'yedek' not in HEDEF and 'test' not in HEDEF:
        EAL.duplicate_asset(HEDEF, yedek)
        print('yedek:', yedek)
    if GERI_AL:
        eski = u.load_asset(yedek)
        kb = MEL.get_material_property_input_node(eski, u.MaterialProperty.MP_BASE_COLOR).get_editor_property('code')
        MEL.get_material_property_input_node(m, u.MaterialProperty.MP_BASE_COLOR).set_editor_property('code', kb)
        print('geri alindi (kod yedekten); yeni parametreler kullanilmaz kalir')
    else:
        yamala(m)
    MEL.recompile_material(m)
    EAL.save_asset(HEDEF)
    try:
        s = MEL.get_statistics(m)
        print('ps=%s samp=%s tex=%s' % (s.num_pixel_shader_instructions, s.num_samplers, s.num_pixel_texture_samples))
    except Exception as e:
        print('istatistik yok:', e)
    print('tamam:', HEDEF)
except Exception:
    traceback.print_exc()
