"""Isik sayisini homojen (uzamsal olarak dengeli) yuzde N azaltir + holdeki isiklari kirmiziya cevirir. EDITORDE calisir.
  AZALT = 0.60; DRY = True/False; exec(open(PR + 'Tools/Koridor/isik_yuzde_azalt.py', encoding='utf-8-sig').read())
Secim: en uzak nokta ornekleme (katlar ayri): her adimda kalan isiklara en uzak aday korunur -> harita boyunca esit seyrelme.
Korunanlar (silinmez ama sayilir): gol atan orijinaller, Gv_/Kasa/CCTV, nokta olmayan isiklar. Yesil grup silinince mesh'i de silinir.
Hol (Ana Hol dikdortgeni, iki kat): kalan isiklar kirmizi; yesil mesh'ler kirmizi MI ile degisir. Silinen orijinaller Saved/IsikSilKayit2.json."""
import json, math, traceback
import unreal as u

try: DRY
except NameError: DRY = True
try: AZALT
except NameError: AZALT = 0.60
HOL = (561, 1851, 2571, 2252)                 # Ana Hol (duvardan duvara), iki kat
KIRMIZI = (255, 18, 8)
KIRMIZI_LIN = (1.0, 0.012, 0.0025)
ORIJINAL_TERCIH = 1.15                         # orijinal isiklar esitlikte hafif tercih edilir

EAS = u.get_editor_subsystem(u.EditorActorSubsystem)
PROJE = u.SystemLibrary.get_project_directory().replace(chr(92), '/')


def kategori(a):
    l = a.get_actor_label()
    if l.startswith('Dk_Yesil_'): return 'yesil'
    if l.startswith('Dk_Koridor_'): return 'koridor'
    if l.startswith('Dk_Mahzen_'): return 'tavan'
    return 'orijinal'


def holde(x, y): return HOL[0] <= x <= HOL[2] and HOL[1] <= y <= HOL[3]


def calis():
    L = []
    for a in EAS.get_all_level_actors():
        cn = a.get_class().get_name()
        if cn not in ('PointLight', 'SpotLight', 'RectLight'): continue
        c = a.get_component_by_class(u.LightComponent)
        if c is None or not c.get_editor_property('visible'): continue
        p = a.get_actor_location(); kt = kategori(a); gol = bool(c.get_editor_property('cast_shadows'))
        kor = kt == 'orijinal' and (gol or cn != 'PointLight' or a.get_actor_label().startswith(('Gv_', 'GVN', 'Kasa', 'Cctv', 'CCTV')))
        L.append(dict(a=a, kt=kt, gol=gol, kor=kor, x=p.x, y=p.y, z=p.z, kat=1 if p.z < 620 else 2))
    N = len(L); hedef = int(round(N * (1.0 - AZALT)))
    kalan = [d for d in L if d['kor']]; aday = [d for d in L if not d['kor']]
    kalan_katlar = {1: [d for d in kalan if d['kat'] == 1], 2: [d for d in kalan if d['kat'] == 2]}
    secilen = []
    # en uzak nokta ornekleme (katlar birlikte, mesafe sadece ayni kattakilere)
    mind = {id(d): min([math.hypot(d['x'] - k['x'], d['y'] - k['y']) for k in kalan_katlar[d['kat']]] or [1e9]) for d in aday}
    while len(kalan) + len(secilen) < hedef and aday:
        en = max(aday, key=lambda d: mind[id(d)] * (ORIJINAL_TERCIH if d['kt'] == 'orijinal' else 1.0))
        aday.remove(en); secilen.append(en)
        for d in aday:
            if d['kat'] == en['kat']: mind[id(d)] = min(mind[id(d)], math.hypot(d['x'] - en['x'], d['y'] - en['y']))
    korunan = kalan + secilen; silinecek = aday
    holiski = [d for d in korunan if holde(d['x'], d['y'])]
    print('TOPLAM', N, '-> hedef', hedef, 'kalan', len(korunan), '(korumali', len(kalan), ') silinecek', len(silinecek), '| holde kirmiziya', len(holiski))
    if DRY: print('DRY: degisiklik yok'); return
    kayit = []
    for d in silinecek:
        a = d['a']
        if d['kt'] == 'orijinal':
            c = a.get_component_by_class(u.LightComponent); rc = c.get_editor_property('light_color'); l = a.get_actor_location(); ro = a.get_actor_rotation()
            kayit.append(dict(ad=a.get_actor_label(), sinif=a.get_class().get_name(), konum=[l.x, l.y, l.z], donus=[ro.roll, ro.pitch, ro.yaw],
                              siddet=c.get_editor_property('intensity'), renk=[rc.r, rc.g, rc.b], yaricap=c.get_editor_property('attenuation_radius'), golge=d['gol']))
        if d['kt'] == 'yesil':
            g = [str(t) for t in a.get_editor_property('tags') if str(t).startswith('Grp_')]
            if g:
                for b in EAS.get_all_level_actors():
                    if b is not a and b.get_actor_label().startswith('Dk_Yesil_') and u.Name(g[0]) in b.get_editor_property('tags'): b.destroy_actor()
        a.destroy_actor()
    json.dump(kayit, open(PROJE + 'Saved/IsikSilKayit2.json', 'w'), ensure_ascii=False)
    # hol: isiklar kirmizi
    for d in holiski:
        c = d['a'].get_component_by_class(u.LightComponent)
        if c.get_editor_property('use_temperature'): c.set_editor_property('use_temperature', False)
        c.set_editor_property('light_color', u.Color(*KIRMIZI, 255)); d['a'].modify()
    # holdeki yesil mesh'ler kirmizi malzeme
    mel = u.MaterialEditingLibrary; at = u.AssetToolsHelpers.get_asset_tools()
    yol = '/Game/Mahzen/Materyal/MI_Yesil_Kirmizi'
    if not u.EditorAssetLibrary.does_asset_exist(yol):
        mi = at.create_asset('MI_Yesil_Kirmizi', '/Game/Mahzen/Materyal', u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
        mi.set_editor_property('parent', u.EditorAssetLibrary.load_asset('/Game/Mahzen/Materyal/M_YesilEmissive'))
        mel.set_material_instance_vector_parameter_value(mi, 'Renk', u.LinearColor(KIRMIZI_LIN[0], KIRMIZI_LIN[1], KIRMIZI_LIN[2], 1.0))
        u.EditorAssetLibrary.save_loaded_asset(mi)
    kmi = u.EditorAssetLibrary.load_asset(yol); nm = 0
    for a in EAS.get_all_level_actors():
        if a.get_actor_label().startswith('Dk_Yesil_') and isinstance(a, u.StaticMeshActor):
            p = a.get_actor_location()
            if holde(p.x, p.y): a.static_mesh_component.set_material(0, kmi); a.modify(); nm += 1
    print('silindi', len(silinecek), 'orijinal kayit', len(kayit), 'hol kirmizi isik', len(holiski), 'mesh', nm)


try:
    calis()
except Exception:
    traceback.print_exc()
