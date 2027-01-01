"""Oda ici mobilya tasarimi (25.12). ODA='1salon' ; GERI=True yalniz bu adimi geri alir (duvar kagitlari ve odalar.py isi kalir).
Eklenenler Oda{kat}_{Oda}M_ onekli; ilk degerler Tools/Odalar/mobilya_once.json. Kaydetmez."""
import unreal as u, json, os, traceback
_mo, _mg = globals().get('ODA', ''), globals().get('GERI', False)
ODA, GERI, ADIM = '', False, ''
exec(open(u.SystemLibrary.get_project_directory()+'Tools/Odalar/odalar.py', encoding='utf-8').read())
RAP.clear(); MON = _k+'Tools/Odalar/mobilya_once.json'; once = json.load(open(MON, encoding='utf-8')) if os.path.exists(MON) else {}
def ob(ad): return 'Oda%s_%sM_%s' % (KAT, AD.capitalize(), ad)
_esk = esk
def esk(ad, ton, *p, a=None, **o): return _esk(KAT+AD+ad if a else ad, ton, *p, a=a, **o)     # malzeme adi odaya ozel
def yer_bul(ad): return bul2(ad if KAT == '1' else ad+'_2')
def otur(ad, yol, merkez, noktalar, **k):
    for i, (x, y, yaw) in enumerate(noktalar): yeni('%s%d' % (ad, i), yol, (x, y, 0.3), yaw, **k)
def cam_ac(ad):          # siyah basan cerceve cami -> seffaf cam
    a = bul2(ad)
    if a:
        c = a.static_mesh_component; L = [x.get_path_name().split('.')[0] if x else '' for x in c.get_materials()]; yaz('mat', a, L); a.modify(); c.modify()
        [c.set_material(i, u.load_asset(K+'/M_KutCam')) for i, y in enumerate(L) if 'glass' in y.lower()]
def m_salon():
    if KAT != '1': return
    for ad in ('tv_stand', 'tv_stand_door_01', 'tv_stand_door_02', 'tv_embeddedtextures', 'ancient_terracotta_vase', 'Ekran_Kaydı_2026-02-03_024254'): tasi(ad, dx=74)
    gizle('AA_Dekor_Salon_Sandalye')
    [S.destroy_actor(a) for l in list(H) if l.startswith(ob('')) for a in H.pop(l)]          # eski denemeler
    ah = (0.30, 0.21, 0.15)
    yeni('SehpaS', 'side_table_01', (100, 2648, 0.3), 0, ton=ah)
    for t in ('Dekor_Salon_Tablo1', 'Dekor_Salon_Tablo3'): tasi(t, yaw=0)
    for t in ('Dekor_Salon_Tablo1', 'Dekor_Salon_Tablo2', 'Dekor_Salon_Tablo3'): cam_ac(t)
    otur('Yemek', 'dining_chair_02', None, [(203, 2785, -90), (196, 2890, -83), (338, 2862, 92), (277, 2972, 180)], ton=(0.62, 0.42, 0.32))
    yeni('Konsol', 'ClassicConsole_01', (151, 1602, 0.3), 0, ton=ah); yeni('KonsolVazo', 'brass_vase_02', (98, 1600, 96.5), 20, carp=False)
    yeni('Bitki', 'potted_plant_02', (108, 2990, 0.3), 0, ton=None)
exec(open(_k+'Tools/Odalar/mobilya_plan.py', encoding='utf-8').read())
def hali_ortala():       # desen dunya merkezine gore ciziliyor: tasinan halida disari kaliyor
    for l, v in list(H.items()):
        for a in v:
            if not isinstance(a, u.StaticMeshActor) or not icte(a.get_actor_location()): continue
            m = a.static_mesh_component.get_material(0)
            if isinstance(m, u.MaterialInstanceConstant) and m.get_name().startswith('MI_H_') and 'CenterCm' in [str(x) for x in MEL.get_vector_parameter_names(m)]:
                o = a.get_actor_bounds(False)[0]; MEL.set_material_instance_vector_parameter_value(m, 'CenterCm', u.LinearColor(o.x, o.y, 0, 1))
                MEL.set_material_instance_vector_parameter_value(m, 'Base', u.LinearColor(0.19, 0.017, 0.023, 1)); MEL.set_material_instance_vector_parameter_value(m, 'Gold', u.LinearColor(0.21, 0.11, 0.03, 1)); MEL.update_material_instance(m)
def tekrar_goster(kalsin):
    N = {a.get_name(): a for v in H.values() for a in v}; g = once.get(KAT+AD, {}).get('gizli', {})
    for n in [n for n in g if n in N and N[n].get_actor_label() not in kalsin]:
        a = N[n]; a.modify(); a.set_actor_hidden_in_game(False); a.root_component.set_visibility(True, True)
        for c, q in zip(a.get_components_by_class(u.PrimitiveComponent), g[n]): c.set_collision_profile_name('BlockAll'); c.set_collision_enabled(getattr(u.CollisionEnabled, q.strip('<> ').split('.')[-1], u.CollisionEnabled.QUERY_AND_PHYSICS))
        del g[n]
def resim(): # bos beyaz resimli cerceve -> evdeki tablo malzemesi
    for l, v in list(H.items()):
        for a in v:
            if isinstance(a, u.StaticMeshActor) and icte(a.get_actor_location()) and a.static_mesh_component.static_mesh and a.static_mesh_component.static_mesh.get_name().startswith('hanging_picture_frame_01'):
                cam_ac(l); c = a.static_mesh_component; c.set_material(1, u.load_asset('/Game/assetler/Tablolar/MI_Tablo_Saturn'))
def m_plan(q):
    global PH; p = PLAN2[q]; ph = PH
    [S.destroy_actor(a) for l in list(H) if l.startswith(ob('')) for a in H.pop(l)]
    tekrar_goster(set(p['gizle'])|{x[0] for x in p.get('klon', [])})
    for g in p['gizle']: gizle(g)
    if 'dosek' in p:
        x0, x1, y0, y1, a0, a1 = p['dosek']; koy2('Dosek', '/Engine/BasicShapes/Cube', ((x0+x1)/2, (y0+y1)/2, Z0+(a0+a1)/2), 0, 1.0, carp=False); b = H[ob('Dosek')][0]; b.set_actor_scale3d(V((x1-x0)/100, (y1-y0)/100, (a1-a0)/100)); esk('Dosek', (0.20, 0.18, 0.14), 0.8, 0.5, 0.9, a=b, beyaz=True)
    for eski, kaynak, dy in p.get('klon', []):
        gizle(eski); n = 0
        for l, v in list(H.items()):
            if l == kaynak or l.startswith(kaynak+'_door'):
                for a in v:
                    t = a.get_actor_location(); c = a.static_mesh_component; b = koy2('Klon%d' % n, c.static_mesh.get_path_name().split('.')[0], (t.x, t.y+dy, t.z), a.get_actor_rotation().yaw, 1.0, carp=True); n += 1
                    b.set_actor_scale3d(a.get_actor_scale3d()); [b.static_mesh_component.set_material(i, m) for i, m in enumerate(c.get_materials()) if m]
    for x in p['koy']:
        PH = '/Game/PolyHaven/'; yeni(x['ad'], x['model'], (x['x'], x['y'], x['z']), x['yaw'], x['olcek'], x['carp'], True, x['ton']); PH = ph
        if x['dev']:
            L = [a for l, v in H.items() if l.startswith(ob(x['ad'])+'_') for a in v]
            for a in L: a.set_actor_rotation(u.Rotator(roll=90, pitch=0, yaw=x['yaw']), True)
            if L:
                al = min(a.get_actor_bounds(False)[0].z-a.get_actor_bounds(False)[1].z for a in L); ox = sum(a.get_actor_bounds(False)[0].x for a in L)/len(L)-x['x']; oy = sum(a.get_actor_bounds(False)[0].y for a in L)/len(L)-x['y']
                for a in L: t = a.get_actor_location(); a.set_actor_location(V(t.x-ox, t.y-oy, t.z-al+Z0+x['z']), False, True)
    for l, v in list(H.items()):
        for a in v:
            if isinstance(a, u.StaticMeshActor) and icte(a.get_actor_location()) and a.static_mesh_component.static_mesh and 'hanging_picture_frame' in a.static_mesh_component.static_mesh.get_name() and any(m and 'glass' in m.get_name().lower() for m in a.static_mesh_component.get_materials()): cam_ac(l)
def m_geri():
    for l, v in list(H.items()):
        if l.startswith('Oda%s_%sM_' % (KAT, AD.capitalize())): [S.destroy_actor(a) for a in v]
    geri()
if u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(): RAP.append('PIE ACIK, YAPILMADI')
else:
    with u.ScopedEditorTransaction('Mobilya'):
        for q in [x for x in _mo.split(',') if x]:
            kur_oda(q); RAP.append('## '+q)
            try:
                if _mg: m_geri()
                elif q in PLAN2: m_plan(q)
                else: globals()['m_'+AD]()
                if not _mg:
                    for h in DUZ.get(q, []):
                        a = bul2(h)
                        if a:
                            tasi(h); p = once[q]['yer'][a.get_name()]; a.set_actor_rotation(u.Rotator(roll=0, pitch=0, yaw=p[5]), True); b = a.get_actor_bounds(False); t = a.get_actor_location(); a.set_actor_location(V(t.x, t.y, t.z+Z0+0.4-(b[0].z-b[1].z)), False, True); RAP.append('%s egim %.1f/%.1f kalinlik %.1f' % (h, p[3], p[4], a.get_actor_bounds(False)[1].z*2))
                    hali_ortala(); resim()
            except Exception: RAP.append(traceback.format_exc())
    json.dump(once, open(MON, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
open(_k+'Saved/Zemin24/mobilya_rapor.txt', 'w', encoding='utf-8').write('\n'.join(map(str, RAP))); print(json.dumps(RAP, ensure_ascii=False))
