"""Zemin PBR dokusu: M_Mahzen_Zemin'i genisletir + aday dokulari zemin MI'larina uygular / geri alir (EDITORDE, PIE KAPALI).
    PROJE = u.SystemLibrary.get_project_directory().replace('\\', '/')
    exec(open(PROJE + 'Tools/mahzen_master/mz_zemin_pbr.py', encoding='utf-8-sig').read())     # yalniz malzemeyi yamalar + MI yedegi
    uygula('MonasteryStone')       # 4 zemin MI'sina aday dokuyu uygula (A/B olcum icin)
    geri()                         # Backup/.../mi_eski.json'dan eski MI degerlerini yukle
Duvar isinin (mz_duvar_pbr.py) ortak parcalari AYNEN kullanilir: OrhModu, DoygunlukOlcegi, SogukKayma, AntiTiling, AoGuc, NormalGuc (HLSL parcalari ayni);
zemine ozel: DerzKoyu (groove koyulasmasi, eski sabit 0.8), KullanimIzi (koridor orta hatti: hafif acik + hafif dusuk roughness),
DuvarDibiKir (koridor kenarlari: koyu + yuksek roughness). Koridor dikdortgenleri Tools/Koridor/koridor_tipleri.json'dan (mz_islak.py ile ayni kaynak).
Tum varsayilanlar ESKI gorunumu verir. Yedek: M_Mahzen_Zemin_pbr_yedek_<etiket>. Halı / ahsap MI'larina DOKUNULMAZ (yalniz TasPlaka_A/B, Kaldirim, Cakil).
Doku adaylari: /Game/Mahzen/ZeminTex/<Set>/T_Mahzen_Zemin_<Set>_{BC,N,ORH} (mz_texture_indir.py zemin)."""
import json
import os
import time
import traceback

import unreal as u

# ---- SABITLER ---------------------------------------------------------------------------------------------
HEDEF = globals().get('HEDEF', '/Game/Mahzen/Materyal/M_Mahzen_Zemin')
YEDEK_ETIKET = '21_11'
MARKER = '// ZEMIN_PBR_V3'
YENI_PARAM = {'OrhModu': 0.0, 'DoygunlukOlcegi': 1.0, 'SogukKayma': 0.0, 'AntiTiling': 0.0, 'AoGuc': 1.0, 'NormalGuc': 1.0,
              'DerzKoyu': 0.8, 'KullanimIzi': 0.0, 'DuvarDibiKir': 0.0}
MI_YOLLARI = ['/Game/Mahzen/Materyal/MI_Mahzen_Zemin_TasPlaka_A', '/Game/Mahzen/Materyal/MI_Mahzen_Zemin_TasPlaka_B',
              '/Game/Mahzen/Materyal/MI_Mahzen_Zemin_Kaldirim', '/Game/Mahzen/Materyal/MI_Mahzen_Zemin_Cakil']
SET_DIZINI = '/Game/Mahzen/ZeminTex/'
PROJE_DIZIN = u.SystemLibrary.get_project_directory().replace('\\', '/')
BACKUP_KOK = PROJE_DIZIN + 'Backup/zemin_texture_' + time.strftime('%Y%m%d') + '/'
# aday basina MI degerleri. Tip=2: derz/groove DOKUNUN KENDI height'indan (SoilEsik = height esigi); PlakaBoyu cok buyuk: yapay plaka izgarasi YOK.
# Tile 170 cm: 2048/170 = 12.05 texel/cm (>= 12).  SoilEsik: height haritasinin ~22. yuzdeligi/255.
ADAY = {
    'MonasteryStone': dict(Parlaklik=0.9, SoilEsik=0.50),
    'SlateFloor02': dict(Parlaklik=0.9, SoilEsik=0.50),
    'ConcreteWorn001': dict(Parlaklik=0.9, SoilEsik=0.45),
}
ORTAK_MI = dict(Tip=2.0, PlakaBoyu=100000.0, Tile=170.0, OrhModu=1.0, DoygunlukOlcegi=0.65, SogukKayma=0.35, AntiTiling=0.6, AoGuc=1.0,
                NormalGuc=1.0, DerzKoyu=0.8, KullanimIzi=0.6, DuvarDibiKir=0.6)
# -----------------------------------------------------------------------------------------------------------
MEL = u.MaterialEditingLibrary
EAL = u.EditorAssetLibrary

BLOK_BAS = '// ZEMIN_PBR_KULLANIM_BAS'
BLOK_SON = '// ZEMIN_PBR_KULLANIM_SON'


def kullanim_blogu():
    satir = [BLOK_BAS, 'float orta=0; float kenar=0;']
    try:
        d = json.load(open(PROJE_DIZIN + 'Tools/Koridor/koridor_tipleri.json', encoding='utf-8'))
        for k in d.get('koridorlar', []):
            x0, y0, x1, y1 = k['dikdortgen']
            cx, cy, hx, hy = (x0 + x1) / 2.0, (y0 + y1) / 2.0, (x1 - x0) / 2.0, (y1 - y0) / 2.0
            q = 'abs(WP.y-%g)/%g' % (cy, hy) if hx > hy else 'abs(WP.x-%g)/%g' % (cx, hx)
            satir.append('if(WP.x>%d&&WP.x<%d&&WP.y>%d&&WP.y<%d){ float q=%s; orta=max(orta,1-q); kenar=max(kenar,saturate((q-0.82)*5.5)); }'
                         % (x0, x1, y0, y1, q))
    except Exception as e:
        print('ATLANDI: koridor_tipleri.json okunamadi (%s); kullanim izi / duvar dibi kiri etkisiz' % e)
    satir += ['a*=1+KullanimIzi*orta*0.10;', 'a*=1-DuvarDibiKir*kenar*0.30;',
              'float rKul=1-KullanimIzi*orta*0.12;', BLOK_SON]
    return '\n'.join(satir)


# eski -> yeni (hepsi ilk yamada; ISLAK_V2 blogundan SONRA kullanim blogu eklenir)
DEGISIM = [
    ('float h=Texture2DSample(TH,THSampler,uv).r;',
     'float4 orh=Texture2DSample(TR,TRSampler,uv);\nfloat h=lerp(Texture2DSample(TH,THSampler,uv).r,orh.b,OrhModu);'),
    ('float3 a=Texture2DSample(TC,TCSampler,uv).rgb*Parlaklik*Ton.rgb;',
     MARKER + '\n'
     'float3 csA=Texture2DSample(TC,TCSampler,uv).rgb;\n'
     'float2 uvB=float2(uv.x-uv.y,uv.x+uv.y)*0.4314+float2(0.37,0.11);\n'
     'float3 csB=Texture2DSample(TC,TCSampler,uvB).rgb;\n'
     'csA=lerp(csA,csB,saturate((M2.g-0.35)*3.5)*0.5*AntiTiling);\n'
     'float3 a=csA*Parlaklik*Ton.rgb;\n'
     'float lum0=dot(a,float3(0.299,0.587,0.114));\n'
     'a=lerp(float3(lum0,lum0,lum0),a,DoygunlukOlcegi);\n'
     'a*=lerp(float3(1,1,1),float3(0.93,0.99,1.06),SogukKayma);'),
    ('a*=1-NemKoyu*wet-PudKoyu*pud-HalkaKoyu*halka;', 'a*=1-NemKoyu*wet-PudKoyu*pud-HalkaKoyu*halka;\n@@KULLANIM@@'),
    ('a=lerp(a,float3(0.05,0.042,0.032)*Parlaklik*2.2,groove*0.8);', 'a=lerp(a,float3(0.05,0.042,0.032)*Parlaklik*2.2,groove*DerzKoyu);'),
    ('float r=Texture2DSample(TR,TRSampler,uv).r;', 'float r=lerp(orh.r,orh.g,OrhModu);'),
    ('r*=1-0.3*wear;', 'r*=1-0.3*wear;\nr*=rKul;'),
    ('tn.y=-tn.y;', 'tn.y=-tn.y;\ntn.xy*=NormalGuc;'),
    ('Nrm=float4(T*tn.x+vd*tn.y+Nn*tn.z,saturate((1-0.4*groove)*(1+(M3.b-0.5)*0.12)));',
     'Nrm=float4(T*tn.x+vd*tn.y+Nn*tn.z,saturate((1-0.4*groove)*(1+(M3.b-0.5)*0.12)*lerp(1,orh.r,OrhModu*AoGuc)));'),
]
# NOT: 'r*=1-0.3*wear;' rKul tanimindan ONCE gelir (kullanim blogu wet blogundan sonra, r hesabindan once): sira koddaki akisa uygun.


def yamala(m):
    c = MEL.get_material_property_input_node(m, u.MaterialProperty.MP_BASE_COLOR)
    kod = c.get_editor_property('code')
    if MARKER in kod:
        # yalniz kullanim bloku yenile (koridor tablosu degismis olabilir)
        bas, son = kod.index(BLOK_BAS), kod.index(BLOK_SON) + len(BLOK_SON)
        kod = kod[:bas] + kullanim_blogu() + kod[son:]
        c.set_editor_property('code', kod)
        print('zaten yamali (ZEMIN_PBR_V3): kullanim blogu yenilendi')
        return
    for eski, yeni in DEGISIM:
        if eski not in kod:
            raise RuntimeError('beklenen HLSL parcasi yok: ' + eski)
        kod = kod.replace(eski, yeni.replace('@@KULLANIM@@', kullanim_blogu()), 1)
    mevcut = [str(i.get_editor_property('input_name')) for i in c.get_editor_property('inputs')]
    yeniler = [a for a in YENI_PARAM if a not in mevcut]
    ins = list(c.get_editor_property('inputs'))
    for ad in yeniler:
        ci = u.CustomInput()
        ci.set_editor_property('input_name', ad)
        ins.append(ci)
    c.set_editor_property('inputs', ins)
    y = 4200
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


def uygula(ad, kaydet=True):
    if ad not in ADAY:
        raise RuntimeError('bilinmeyen aday: ' + ad)
    mi_yedekle()
    kl = SET_DIZINI + ad + '/T_Mahzen_Zemin_' + ad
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
        if kaydet:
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
    yedek = HEDEF.rsplit('/', 1)[0] + '/M_Mahzen_Zemin_pbr_yedek_' + YEDEK_ETIKET
    if not EAL.does_asset_exist(yedek):
        EAL.duplicate_asset(HEDEF, yedek)
        print('yedek:', yedek)
    yamala(m)
    MEL.recompile_material(m)
    EAL.save_asset(HEDEF)
    try:
        s = MEL.get_statistics(m)
        print('ps=%s samp=%s' % (s.num_pixel_shader_instructions, s.num_samplers))
    except Exception as e:
        print('istatistik yok:', e)
    mi_yedekle()
    print('tamam:', HEDEF)
except Exception:
    traceback.print_exc()
