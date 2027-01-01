"""Duvar PBR dokusu: M_Mahzen_Duvar'i genisletir + aday dokulari MI'lara uygular / geri alir (EDITORDE, PIE KAPALI).
    PROJE = u.SystemLibrary.get_project_directory().replace('\\', '/')
    exec(open(PROJE + 'Tools/mahzen_master/mz_duvar_pbr.py', encoding='utf-8-sig').read())      # yalniz malzemeyi yamalar + MI yedegi
    uygula('CastleWallSlates')       # Tas_A/Tas_B MI'larina aday dokuyu uygula (A/B olcum icin)
    geri()                           # Backup/.../mi_eski.json'dan eski MI degerlerini yukle
Malzeme yamasi (YERINDE, idempotent; M_Mahzen_Duvar_pbr_yedek_<etiket> yedegi): yeni parametreler (varsayilanlar ESKI gorunumu korur):
  OrhModu(0): 1 ise TR dokusu ORH paketi (R=AO, G=Roughness, B=Height) okunur   | DoygunlukOlcegi(1) | SogukKayma(0)
  AntiTiling(0): dokuyu 45 derece donmus ve 0.61 olcekli ikinci ornekle dusuk frekansli maskeyle karistirir (tekrar desenini kirar)
  AoGuc(1): AO yalniz Nrm.a (ambient/indirekt) cikisina gider; albedo'ya PISIRILMEZ   | RoughMin(0.05): roughness alt siniri
  NormalGuc (zaten MI'da vardi, HLSL'de kullanilmiyordu): normal kabarti siddeti
Poly Haven CC0 setleri /Game/Mahzen/DuvarTex/<Set>/T_Mahzen_Duvar_<Set>_{BC,N,ORH} (mz_texture_indir.py)."""
import json
import os
import time
import traceback

import unreal as u

# ---- SABITLER ---------------------------------------------------------------------------------------------
HEDEF = globals().get('HEDEF', '/Game/Mahzen/Materyal/M_Mahzen_Duvar')
YEDEK_ETIKET = '21_11'
MARKER = '// PBR_V3'
MARKER2 = '// PBR_V3b'   # DerzKoyu parametresi (ikinci yama)
YENI_PARAM = {'DerzKoyu': 0.18, 'OrhModu': 0.0, 'DoygunlukOlcegi': 1.0, 'SogukKayma': 0.0, 'AntiTiling': 0.0, 'AoGuc': 1.0, 'RoughMin': 0.05}
MI_YOLLARI = ['/Game/Mahzen/Materyal/MI_Mahzen_Duvar_Tas_A', '/Game/Mahzen/Materyal/MI_Mahzen_Duvar_Tas_B']
SET_DIZINI = '/Game/Mahzen/DuvarTex/'
BACKUP_KOK = u.SystemLibrary.get_project_directory().replace('\\', '/') + 'Backup/duvar_texture_' + time.strftime('%Y%m%d') + '/'
# aday basina MI degerleri (A/B icin). Parlaklik: albedo ortalamasina gore (BC ort. sRGB luma: Slates 127, Var 128, Brick07 87)
ADAY = {
    'CastleWallSlates': dict(Parlaklik=0.60, DerzEsik=0.60),
    'CastleWallVar': dict(Parlaklik=0.40, DerzEsik=0.695),
    'CastleBrick07': dict(Parlaklik=1.00, DerzEsik=0.79),
}
ORTAK_MI = dict(DerzKoyu=0.45, Tile=200.0, Islaklik=0.60, Tuz=0.50, Yosun=0.60, DerzW=0.03, DerzK=16.7, OrhModu=1.0, DoygunlukOlcegi=0.65, SogukKayma=0.35,
                AntiTiling=0.6, AoGuc=1.0, RoughMin=0.25, NormalGuc=1.0, SuIzi=0.8, MakroTon=0.2)
# -----------------------------------------------------------------------------------------------------------
MEL = u.MaterialEditingLibrary
EAL = u.EditorAssetLibrary

DEGISIM = [
    ('float h=Texture2DSample(TH,THSampler,uv).r;',
     'float4 orh=Texture2DSample(TR,TRSampler,uv);\nfloat h=lerp(Texture2DSample(TH,THSampler,uv).r,orh.b,OrhModu);'),
    ('float4 cs=Texture2DSample(TC,TCSampler,uv);',
     'float4 cs=Texture2DSample(TC,TCSampler,uv);\n' + MARKER + '\n'
     'float2 uvB=float2(uv.x-uv.y,uv.x+uv.y)*0.4314+float2(0.37,0.11);\n'
     'float3 csB=Texture2DSample(TC,TCSampler,uvB).rgb;\n'
     'cs.rgb=lerp(cs.rgb,csB,saturate((M2.g-0.35)*3.5)*0.5*AntiTiling);'),
    ('float3 a=cs.rgb*Parlaklik*Ton.rgb;',
     'float3 a=cs.rgb*Parlaklik*Ton.rgb;\n'
     'float lum0=dot(a,float3(0.299,0.587,0.114));\n'
     'a=lerp(float3(lum0,lum0,lum0),a,DoygunlukOlcegi);\n'
     'a*=lerp(float3(1,1,1),float3(0.93,0.99,1.06),SogukKayma);'),
    ('float r=Texture2DSample(TR,TRSampler,uv).r;', 'float r=lerp(orh.r,orh.g,OrhModu);'),
    ('r=clamp(r,0.05,1);', 'r=clamp(r,RoughMin,1);'),
    ('tn.y=-tn.y;', 'tn.y=-tn.y;\ntn.xy*=NormalGuc;'),
    ('float ao=saturate((1-0.45*mortar)*(1+(M3.b-0.5)*0.12));',
     'float ao=saturate((1-0.45*mortar)*(1+(M3.b-0.5)*0.12)*lerp(1,orh.r,OrhModu*AoGuc));'),
]

def _ikinci(m, c, kod):
    if 'a*=1-0.18*mortar;' not in kod:
        raise RuntimeError('DerzKoyu yamasi icin satir yok')
    kod = kod.replace('a*=1-0.18*mortar;', 'a*=1-DerzKoyu*mortar;' + chr(10) + MARKER2, 1)
    mevcut = [str(i.get_editor_property('input_name')) for i in c.get_editor_property('inputs')]
    if 'DerzKoyu' not in mevcut:
        ins = list(c.get_editor_property('inputs'))
        ci = u.CustomInput()
        ci.set_editor_property('input_name', 'DerzKoyu')
        ins.append(ci)
        c.set_editor_property('inputs', ins)
        e = MEL.create_material_expression(m, u.MaterialExpressionScalarParameter, -900, 3900)
        e.set_editor_property('parameter_name', 'DerzKoyu')
        e.set_editor_property('default_value', 0.18)
        MEL.connect_material_expressions(e, '', c, 'DerzKoyu')
    c.set_editor_property('code', kod)
    print('ikinci yama (DerzKoyu) uygulandi')


def yamala(m):
    c = MEL.get_material_property_input_node(m, u.MaterialProperty.MP_BASE_COLOR)
    kod = c.get_editor_property('code')
    if MARKER in kod and MARKER2 not in kod:
        _ikinci(m, c, kod)
        return
    if MARKER2 in kod:
        print('zaten yamali (PBR_V3b)')
        return
    for eski, yeni in DEGISIM:
        if eski not in kod:
            raise RuntimeError('beklenen HLSL parcasi yok: ' + eski)
        kod = kod.replace(eski, yeni, 1)
    mevcut = [str(i.get_editor_property('input_name')) for i in c.get_editor_property('inputs')]
    yeniler = [a for a in YENI_PARAM if a not in mevcut]
    ins = list(c.get_editor_property('inputs'))
    for ad in yeniler:
        ci = u.CustomInput()
        ci.set_editor_property('input_name', ad)
        ins.append(ci)
    c.set_editor_property('inputs', ins)
    y = 3300
    for ad in yeniler:
        e = MEL.create_material_expression(m, u.MaterialExpressionScalarParameter, -900, y)
        e.set_editor_property('parameter_name', ad)
        e.set_editor_property('default_value', YENI_PARAM[ad])
        MEL.connect_material_expressions(e, '', c, ad)
        y += 90
    c.set_editor_property('code', kod)
    bagsiz = [i for i, x in enumerate(MEL.get_inputs_for_material_expression(m, c)) if x is None]
    if bagsiz:
        raise RuntimeError('bagsiz Custom girdileri: %s' % bagsiz)


def mi_yedekle():
    os.makedirs(BACKUP_KOK, exist_ok=True)
    yol = BACKUP_KOK + 'mi_eski.json'
    if os.path.exists(yol):
        return
    veri = {}
    for p in MI_YOLLARI:
        mi = u.load_asset(p)
        veri[p] = {'scalar': {str(x.parameter_info.name): x.parameter_value for x in mi.scalar_parameter_values},
                   'texture': {str(x.parameter_info.name): (x.parameter_value.get_path_name() if x.parameter_value else None) for x in mi.texture_parameter_values}}
    json.dump(veri, open(yol, 'w'), indent=1)
    print('MI yedegi:', yol)


def uygula(ad):
    if ad not in ADAY:
        raise RuntimeError('bilinmeyen aday: ' + ad)
    mi_yedekle()
    kl = SET_DIZINI + ad + '/T_Mahzen_Duvar_' + ad
    bc, n, orh = u.load_asset(kl + '_BC'), u.load_asset(kl + '_N'), u.load_asset(kl + '_ORH')
    if not (bc and n and orh):
        raise RuntimeError('aday dokulari yok: ' + kl)
    for p in MI_YOLLARI:
        mi = u.load_asset(p)
        for k, t in (('TC', bc), ('TN', n), ('TR', orh), ('TH', orh)):
            MEL.set_material_instance_texture_parameter_value(mi, k, t)
        for k, v in dict(ORTAK_MI, **ADAY[ad]).items():
            MEL.set_material_instance_scalar_parameter_value(mi, k, v)
        MEL.update_material_instance(mi)
        EAL.save_asset(p)
    print('uygulandi:', ad)


def geri():
    veri = json.load(open(BACKUP_KOK + 'mi_eski.json'))
    for p, d in veri.items():
        mi = u.load_asset(p)
        for k, v in d['texture'].items():
            if v:
                MEL.set_material_instance_texture_parameter_value(mi, k, u.load_asset(v.split('.')[0]))
        for k, v in d['scalar'].items():
            MEL.set_material_instance_scalar_parameter_value(mi, k, v)
        # yeni parametreleri eski gorunume dondur
        for k, v in YENI_PARAM.items():
            if k not in d['scalar']:
                MEL.set_material_instance_scalar_parameter_value(mi, k, v)
        MEL.update_material_instance(mi)
        EAL.save_asset(p)
    print('geri alindi (MI)')


try:
    m = u.load_asset(HEDEF)
    if not m:
        raise RuntimeError('hedef yok: ' + HEDEF)
    yedek = HEDEF.rsplit('/', 1)[0] + '/M_Mahzen_Duvar_pbr_yedek_' + YEDEK_ETIKET
    if not EAL.does_asset_exist(yedek):
        EAL.duplicate_asset(HEDEF, yedek)
        print('yedek:', yedek)
    yamala(m)
    MEL.recompile_material(m)
    EAL.save_asset(HEDEF)
    try:
        s = MEL.get_statistics(m)
        print('ps=%s samp=%s tex=%s' % (s.num_pixel_shader_instructions, s.num_samplers, s.num_pixel_texture_samples))
    except Exception as e:
        print('istatistik yok:', e)
    mi_yedekle()
    print('tamam:', HEDEF)
except Exception:
    traceback.print_exc()

