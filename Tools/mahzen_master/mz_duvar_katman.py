"""Duvar katmanlari v2 (EDITORDE calisir, idempotent, PIE KAPALI).
    exec(open(PROJE + 'Tools/mahzen_master/mz_duvar_katman.py', encoding='utf-8-sig').read())
M_Mahzen_Duvar Custom dugumunu YERINDE yamalar (yedek: M_Mahzen_Duvar_yedek_<etiket>):
  * SuIzi  : dikey su izleri (yukaridan asagi koyu seritler, rough duser)           varsayilan 0 (eski gorunum)
  * MakroTon: dunya-koordinatli makro sicak/soguk ton varyasyonu (tas tas fark)      varsayilan 0 (eski gorunum)
  Sonra duvar MI'larina (Tas_A/Tas_B) degerler ve guclendirilmis nem/tuz/yosun yazilir (SABITLER).
Teshis (docs/ISLAKLIK_DUVAR_UYGULAMA.md): katmanlar (nem bandi, tuz, yosun, derz) ZATEN uygulaniyordu ama Tas_A'da Islaklik 0.28 -> nem bandi
yalniz %5 koyulasiyordu; tuz/yosun maskeleri yalniz 0-120 cm'de. Yani 'uygulanmamis' degil 'zayif'.
Geri alma: GERI_AL=True ile calistir (kodu yedekten geri yazar) ve MI degerlerini ESKI_MI sozlugune dondurur."""
import traceback

import unreal as u

# ---- SABITLER ---------------------------------------------------------------------------------------------
HEDEF = globals().get('HEDEF', '/Game/Mahzen/Materyal/M_Mahzen_Duvar')
YEDEK_ETIKET = '21_11'
GERI_AL = globals().get('GERI_AL', False)
MARKER = '// DUVAR_V2'
PARAMETRELER = {'SuIzi': 0.0, 'MakroTon': 0.0}
MI_YENI = {
    '/Game/Mahzen/Materyal/MI_Mahzen_Duvar_Tas_A': dict(Islaklik=0.60, Tuz=0.50, Yosun=0.60, SuIzi=0.80, MakroTon=0.20),
    '/Game/Mahzen/Materyal/MI_Mahzen_Duvar_Tas_B': dict(Islaklik=0.75, Tuz=0.65, Yosun=0.45, SuIzi=0.90, MakroTon=0.20),
}
ESKI_MI = {
    '/Game/Mahzen/Materyal/MI_Mahzen_Duvar_Tas_A': dict(Islaklik=0.28, Tuz=0.35, Yosun=0.45, SuIzi=0.0, MakroTon=0.0),
    '/Game/Mahzen/Materyal/MI_Mahzen_Duvar_Tas_B': dict(Islaklik=0.42, Tuz=0.49, Yosun=0.30, SuIzi=0.0, MakroTon=0.0),
}
# -----------------------------------------------------------------------------------------------------------
MEL = u.MaterialEditingLibrary
EAL = u.EditorAssetLibrary

ARA = ('float sx=(an.x>an.y)?WP.y:WP.x;\n'
       'float sk=Texture2DSample(TNo,TNoSampler,float2(sx/170.0+M2.g*0.3,WP.z/1100.0)).g;\n'
       'float izi=saturate((sk-0.60)*6)*wallk*saturate(hz/60)*SuIzi;\n'
       'a*=1-0.38*izi;\n'
       'a*=float3(1+MakroTon*(M2.r-0.5),1,1-MakroTon*(M2.r-0.5));')
ANA_SATIR = 'a*=1-0.18*mortar;'
ROUGH_SATIR = 'r*=1-0.58*wet;'


def yamala(m):
    c = MEL.get_material_property_input_node(m, u.MaterialProperty.MP_BASE_COLOR)
    kod = c.get_editor_property('code')
    if MARKER in kod:
        print('zaten yamali (DUVAR_V2)')
        return
    if ANA_SATIR not in kod or ROUGH_SATIR not in kod:
        raise RuntimeError('beklenen HLSL satiri yok (malzeme degismis)')
    kod = kod.replace(ANA_SATIR, ANA_SATIR + '\n' + MARKER + '\n' + ARA, 1)
    kod = kod.replace(ROUGH_SATIR, ROUGH_SATIR + '\nr*=1-0.45*izi;', 1)
    mevcut = [str(i.get_editor_property('input_name')) for i in c.get_editor_property('inputs')]
    yeniler = [a for a in PARAMETRELER if a not in mevcut]
    ins = list(c.get_editor_property('inputs'))
    for ad in yeniler:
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
    c.set_editor_property('code', kod)
    bagsiz = [i for i, x in enumerate(MEL.get_inputs_for_material_expression(m, c)) if x is None]
    if bagsiz:
        raise RuntimeError('bagsiz Custom girdileri: %s' % bagsiz)


def mi_yaz(sozluk):
    for yol, d in sozluk.items():
        mi = u.load_asset(yol)
        if not mi:
            print('ATLANDI: MI yok', yol)
            continue
        for k, v in d.items():
            MEL.set_material_instance_scalar_parameter_value(mi, k, v)
        MEL.update_material_instance(mi)
        EAL.save_asset(yol)
        print('MI ok:', yol.rsplit('/', 1)[1])


try:
    m = u.load_asset(HEDEF)
    if not m:
        raise RuntimeError('hedef malzeme yok: ' + HEDEF)
    yedek = HEDEF.rsplit('/', 1)[0] + '/M_Mahzen_Duvar_yedek_' + YEDEK_ETIKET
    if not EAL.does_asset_exist(yedek) and 'yedek' not in HEDEF and 'test' not in HEDEF:
        EAL.duplicate_asset(HEDEF, yedek)
        print('yedek:', yedek)
    if GERI_AL:
        eski = u.load_asset(yedek)
        kb = MEL.get_material_property_input_node(eski, u.MaterialProperty.MP_BASE_COLOR).get_editor_property('code')
        MEL.get_material_property_input_node(m, u.MaterialProperty.MP_BASE_COLOR).set_editor_property('code', kb)
        mi_yaz(ESKI_MI)
        print('geri alindi')
    else:
        yamala(m)
    MEL.recompile_material(m)
    EAL.save_asset(HEDEF)
    if not GERI_AL and 'test' not in HEDEF:
        mi_yaz(MI_YENI)
    print('tamam:', HEDEF)
except Exception:
    traceback.print_exc()
