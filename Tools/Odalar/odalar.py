"""Kutuphane disindaki odalarin yenilenmesi (25.12). Editorde MCP ile calisir, tekrar calistirilabilir.
ODA='1salon,2salon' ; ADIM='kapla,esya' (varsayilan hepsi) ; GERI=True -> ODA'daki eklenenler silinir, degisenler once.json'dan doner."""
import unreal as u, traceback, json, os, random, math
_k = u.SystemLibrary.get_project_directory()
_g, _o, _a = globals().get('GERI', False), globals().get('ODA', ''), globals().get('ADIM', 'kapla,esya')
exec(open(_k + 'Tools/Kutuphane/kutuphane.py', encoding='utf-8').read().split('# ---- mesh uretimi')[0])
exec('class Parca:' + open(_k + 'Tools/Kutuphane/kutuphane.py', encoding='utf-8').read().split('class Parca:')[1].split('def duvar():')[0])
GERI, ODALAR, ADIM = _g, [x for x in _o.split(',') if x], _a.split(',')
ONCE = _k + 'Tools/Odalar/once.json'; once = json.load(open(ONCE, encoding='utf-8')) if os.path.exists(ONCE) else {}
MEL = u.MaterialEditingLibrary; AT = u.AssetToolsHelpers.get_asset_tools(); PH = '/Game/PolyHaven/Ev/'; BEYAZ = '/Engine/EngineResources/WhiteSquareTexture'
PLAN = json.load(open(_k + 'Saved/Zemin24/plan.json', encoding='utf-8'))
KENAR = {   # (eksen, duvar yuzu, icerisi yonu, bas, son)
 'cocuk': [('x', 1927, 1, 3298, 3840), ('x', 2570, -1, 3298, 3840), ('y', 3298, 1, 1927, 2570), ('y', 3840, -1, 1927, 2570)],
 'mutfak': [('x', -173, 1, 3439, 4320), ('x', 514, -1, 3363, 4320), ('y', 3439, 1, -173, 28), ('y', 3450, 1, 28, 60), ('x', 60, 1, 3363, 3450), ('y', 3363, 1, 60, 514), ('y', 4320, -1, -173, 514)],
 'salon': [('x', 67, 1, 1566, 3107), ('x', 551, -1, 1566, 3107), ('y', 1566, 1, 67, 551), ('y', 3107, -1, 67, 551)],
 'kutuphane': [('x', 772, 1, 2583, 3011), ('x', 776, 1, 3011, 3215), ('x', 1590, -1, 2583, 3215), ('y', 3215, -1, 772, 1590)],
 'yatak': [('x', 1927, 1, 2264, 3010), ('x', 2570, -1, 2264, 3010), ('y', 2264, 1, 1927, 2570), ('y', 3010, -1, 1927, 2570)],
 'guvenlik': [('x', 772, 1, 1032, 1839), ('x', 1644, -1, 1032, 1839), ('y', 1032, 1, 772, 1644), ('y', 1839, -1, 772, 1644)],
 'depo': [('x', 67, 1, 560, 1306), ('x', 542, -1, 560, 1306), ('y', 560, 1, 67, 542), ('y', 1306, -1, 67, 542)],
 'ofis': [('x', 1938, 1, 1032, 1839), ('x', 2570, -1, 1032, 1839), ('y', 1032, 1, 1938, 2570), ('y', 1839, -1, 1938, 2570)],
 'tapinak': [('x', 776, 1, 3471, 4080), ('x', 1590, -1, 3471, 4080), ('y', 3471, 1, 776, 1590), ('y', 4080, -1, 776, 1590)],
 'lavabo': [('x', 2023, 1, 560, 820), ('y', 820, -1, 2023, 2136), ('x', 2136, 1, 820, 1020), ('y', 1020, -1, 2136, 2570), ('x', 2570, -1, 560, 1020), ('y', 564, 1, 2023, 2570)],
 'merdiven': [('x', 572, 1, 564, 820), ('x', 1993, -1, 564, 820), ('y', 564, 1, 572, 1993), ('y', 820, -1, 572, 1993)]}
CV = ('MI_Ceviz_Dikey', 'MI_Ceviz_Yatay'); BY = lambda r: ('MI_Boyali_%s_Dikey' % r, 'MI_Boyali_%s_Yatay' % r); HT = ('MI_HamTahta_Dikey', 'MI_HamTahta_Yatay')
WF = lambda n: '/Game/AmbientCG/%s/MI_W_%s_Zk' % (n, n)
STIL = {  # tip, (dikey, yatay ahsap), ust kaplama, alt kaplama, kiris ekseni/sayisi, 2. kat zemini
 '1salon': ('lambri', CV, 'MI_Kagit_Salon1', None, ('y', 9), None), '2salon': ('lambri', CV, 'MI_Kagit_Salon2', None, ('y', 9), WF('WoodFloor051')),
 '2kutuphane': ('lambri', CV, 'MI_Kagit_Kutup2', None, ('x', 5), WF('WoodFloor064')),
 '1mutfak': ('fayans', BY('Krem'), 'MI_Boya_Islak', 'MI_Fayans_Mutfak1', ('y', 6), None), '2mutfak': ('fayans', BY('Gri'), 'MI_Boya_Yesil', 'MI_Fayans_Mutfak2', ('y', 6), WF('Tiles138')),
 '1yatak': ('lambri', BY('Krem'), 'MI_Kagit_Yatak1', None, ('x', 4), None), '2yatak': ('lambri', BY('Gri'), 'MI_Kagit_Yatak2', None, ('x', 4), WF('WoodFloor043')),
 '1cocuk': ('lambri', BY('Mavi'), 'MI_Kagit_Cocuk1', None, ('x', 4), None), '2cocuk': ('lambri', BY('Krem'), 'MI_Kagit_Cocuk2', None, ('x', 4), WF('WoodFloor040')),
 '1ofis': ('lambri', CV, 'MI_Kagit_Ofis1', None, ('x', 4), None), '2ofis': ('lambri', CV, 'MI_Kagit_Ofis2', None, ('x', 4), WF('Planks023A')),
 '1lavabo': ('fayans', BY('Gri'), 'MI_Boya_Yesil', 'MI_Fayans_Lavabo1', None, None), '2lavabo': ('fayans', BY('Krem'), 'MI_Boya_Islak', 'MI_Fayans_Lavabo2', None, WF('Tiles133A')),
 '1depo': ('tahta', HT, 'MI_Boya_Islak', None, ('y', 5), None), '2depo': ('tahta', HT, 'MI_Boya_Yesil', None, ('y', 5), WF('Concrete036')),
 '1guvenlik': ('boya', BY('Gri'), 'MI_Boya_Guv1', None, None, None), '2guvenlik': ('boya', BY('Gri'), 'MI_Boya_Guv2', None, None, WF('Concrete034')),
 '1tapinak': ('tas', CV, None, None, ('x', 5), None), '2tapinak': ('tas', CV, None, None, ('x', 5), None),
 '1merdiven': ('lambri', CV, 'M_EskiKagit', None, None, None), '2merdiven': ('lambri', CV, 'MI_Kagit_Salon2', None, None, None)}
def kur_oda(oda):
    global KAT, AD, O, X0, X1, Y0, Y1, Z0, Z1, TZ, KS
    KAT, AD = oda[0], oda[1:]; KS = KENAR[AD]; xs = [k[1] for k in KS if k[0] == 'x'] + [v for k in KS if k[0] == 'y' for v in k[3:]]; ys = [k[1] for k in KS if k[0] == 'y'] + [v for k in KS if k[0] == 'x' for v in k[3:]]
    X0, X1, Y0, Y1 = min(xs), max(xs), min(ys), max(ys); Z0 = 351.0 if KAT == '1' else 643.0; TZ = 591.7 if KAT == '1' else 873.7; Z1 = TZ; O = ((X0+X1)/2, (Y0+Y1)/2, Z0)
def ob(ad): return 'Oda%s_%s_%s' % (KAT, AD.capitalize(), ad)
class P2(Parca):
    def bitir(s, matlar=None):
        if not s.n: return
        if s.pah: b = u.GeometryScriptMeshBevelOptions(); b.set_editor_property('bevel_distance', s.pah); u.GeometryScript_MeshModeling.apply_mesh_polygroup_bevel(s.d, b)
        mesh_yaz('SM_' + ob(s.ad), s.d, [s.mat], s.carp); a = koy2(s.ad, K + '/SM_' + ob(s.ad), O, carp=s.carp); RAP.append('%s:%d' % (s.ad, s.n)); return a
def koy2(ad, *p, **o):
    a = koy(ob(ad), *p, **o)
    if a: a.set_folder_path('Odalar/' + KAT + AD)
    return a
def cev(e, w, yon):
    def f(p, s0, s1, d0, d1, z0, z1):       # z'ler oda tabanina gore
        if s1-s0 < 0.6 or z1-z0 < 0.3: return
        a, b = sorted((w + yon*d0, w + yon*d1)); p.kutu(*((a, b, s0, s1) if e == 'x' else (s0, s1, a, b)), Z0+z0, Z0+z1)
    return f
def bosluk(e, w, s0, s1):
    kp, pn = [], []
    for ad, x0, x1, y0, y1, z0, z1 in PLAN['kapi']:
        if not ('DoorFrame' in ad or ad.startswith('YolAc_Cerceve')) or abs(z0-Z0) > 5: continue
        o, a, b = ((x0+x1)/2, y0, y1) if e == 'x' else ((y0+y1)/2, x0, x1)
        if abs(o-w) < 24 and a > s0-5 and b < s1+5 and b-a > 60: kp.append((a, b, z1-z0))
    for l, v in H.items():
        if l.startswith('PN_') and l.endswith('_Kasa'):
            for q in v:
                c = q.static_mesh_component; bb = u.SystemLibrary.get_component_bounds(c); m, x = bb[0], bb[1]
                if abs(m.z-Z0-142) > 40: continue
                o, a, b = (m.x, m.y-x.y, m.y+x.y) if e == 'x' else (m.y, m.x-x.x, m.x+x.x)
                if abs(o-w) < 24 and a > s0-5 and b < s1+5: pn.append((a, b, m.z-x.z-Z0, m.z+x.z-Z0))
    return sorted(kp), sorted(pn)
def kapla():
    tip, (md, my), ust, alt, kir, zem = STIL[KAT+AD]; H1 = TZ-Z0
    D, Y, U = P2('AhsapD', md), P2('AhsapY', my), P2('Ust', ust or 'M_EskiKagit', 0); F, B = P2('Fayans', alt or 'MI_Fayans_Lavabo1', 0), P2('Bordur', 'MI_Fayans_Bordur', 0.3)
    ub = {'lambri': 99, 'fayans': 150, 'boya': 0, 'tahta': 132, 'tas': 0}[tip]
    def dolu(f, s0, s1, ust_z=None):         # ust_z: pencere altindaysa oraya kadar
        if tip == 'tas': return
        k = ust_z is not None; h = ust_z if k else ub
        if tip == 'lambri':
            t = (ust_z-3) if k else 98; f(D, s0, s1, 0, 1.2, 14, t-4)
            for a, b, d in ((0, 17, 4.2), (17, 19.5, 3.4), (19.5, 27, 2.8), (t-11, t, 2.8)): f(Y, s0, s1, 0, d, a, b)
            if not k: f(Y, s0, s1, 0, 5.4, 98, 101.5); f(Y, s0, s1, 0, 4.0, 95.5, 98)
            n = max(1, round((s1-s0)/58)); g = (s1-s0)/n
            for i in range(n+1): c = s0+i*g; f(D, max(s0, c-4.5), min(s1, c+4.5), 0, 2.75, 27, t-11)
            for i in range(n):
                a, b = s0+i*g+4.5, s0+(i+1)*g-4.5
                if b-a > 18: f(D, a+4, b-4, 0, 2.0, 31, t-15); f(D, a+7, b-7, 0, 2.7, 34, t-18)
        elif tip == 'fayans':
            f(F, s0, s1, 0, 1.4, 0, h); f(B, s0, s1, 0, 2.2, 0, 7.5)
            if not k: f(B, s0, s1, 0, 2.3, 150, 154)
        elif tip == 'boya':
            f(Y, s0, s1, 0, 2.6, 0, 10); f(U, s0, s1, 0, 0.9, 0, h) if k else None
        elif tip == 'tahta':
            R = random.Random(int(s0*7+s1)); x = s0
            while x < s1-0.5: g = min(R.uniform(13, 19), s1-x); f(D, x+0.25, x+g-0.25, 0, R.uniform(1.6, 2.7), R.uniform(0, 1.5), (h-3) if k else h-R.uniform(0, 7)); x += g
            f(Y, s0, s1, 0, 4.2, 16, 25); f(Y, s0, s1, 0, 4.2, h-26, h-17)
        if not k: f(U, s0, s1, 0, 1.0 if tip != 'boya' else 0.9, max(0, ub-1), H1)
    for e, w, yon, s0, s1 in KS:
        f = cev(e, w, yon); kp, pn = bosluk(e, w, s0, s1); L = [(a-11, b+11, 'k', (a, b, z)) for a, b, z in kp] + [(a-9, b+9, 'p', (a, b, za, zu)) for a, b, za, zu in pn]; L.sort(); x = s0; RAP.append('%s%d k%d p%d' % (e, w, len(kp), len(pn)))
        for a, b, t, v in L:
            dolu(f, x, a); x = b
            if t == 'k':
                p, q, z = v; f(D, max(p-11, s0), p, 0, 5.2, 0, z+1); f(D, q, min(q+11, s1), 0, 5.2, 0, z+1); f(Y, max(p-13, s0), min(q+13, s1), 0, 5.8, z, z+11); f(Y, max(p-16, s0), min(q+16, s1), 0, 7.4, z+11, z+14)
                if tip != 'tas': f(U, a, b, 0, 1, z+13, H1)
            else:
                p, q, za, zu = v; dolu(f, a, b, za-3) if tip != 'tas' else None
                f(D, a, p, 0, 3.4, za-3, zu+1); f(D, q, b, 0, 3.4, za-3, zu+1); f(Y, a-4, b+4, 0, 8.0, za-4, za-0.5); f(Y, a-3, b+3, 0, 4.4, zu, zu+9)
                if tip != 'tas': f(U, a, b, 0, 1, zu+8, H1)
        dolu(f, x, s1)
    if tip in ('fayans', 'tas') or AD == 'merdiven': pass
    for p in (D, Y, U, F, B): p.bitir()
    T = P2('Tavan', 'M_TavanEski', 0)
    if KAT+AD == '1merdiven': T.kutu(572, 930, 564, 820, TZ-1.1, TZ); T.kutu(1266, 1993, 564, 820, TZ-1.1, TZ)
    else: T.kutu(X0, X1, Y0, Y1, TZ-1.1, TZ)
    T.bitir()
    if kir:
        q = P2('Kiris', 'MI_Ceviz_Kiris', 1.0); n = kir[1]; g = ((X1-X0) if kir[0] == 'x' else (Y1-Y0))/n; y = 11 if tip == 'tas' else 8; dr = 21 if tip == 'tas' else 16
        for i in range(n):
            c = (X0 if kir[0] == 'x' else Y0)+(i+.5)*g
            q.kutu(*((c-y, c+y, Y0, Y1) if kir[0] == 'x' else (X0, X1, c-y, c+y)), TZ-dr, TZ)
        q.bitir()
    if zem or KAT+AD == '1mutfak':
        q = P2('Zemin', zem or WF('Tiles138'), 0)
        if KAT == '1': q.kutu(X0, X1, 4040, Y1, 350.3, 351.0)
        elif AD == 'lavabo': q.kutu(2023, 2570, 564, 820, 643, 643.3); q.kutu(2136, 2570, 820, 1020, 643, 643.3)
        else: q.kutu(X0, X1, Y0, Y1, 643, 643.3)
        q.bitir()
# ---------------- esya
def yaz(tur, a, deger): once.setdefault(KAT+AD, {}).setdefault(tur, {}).setdefault(a.get_name(), deger)
def bul2(ad):
    l = [a for a in H.get(ad, []) if X0-60 < a.get_actor_location().x < X1+60 and Y0-60 < a.get_actor_location().y < Y1+60 and Z0-60 < a.get_actor_location().z < Z1+60]
    if not l and len(H.get(ad, [])) == 1: l = H[ad]          # pivotu uzakta olan, adi tek parca
    if len(l) != 1: RAP.append('YOK %s %d' % (ad, len(l)))
    return l[0] if len(l) == 1 else None
def gizle(*adlar, on=False):
    for ad in adlar:
        for a in ([x for l, v in H.items() if l.startswith(ad) for x in v if icte(x.get_actor_location())] if on else [bul2(ad)]):
            if not a: continue
            yaz('gizli', a, [str(c.get_collision_enabled()).split('.')[-1].split(':')[0] for c in a.get_components_by_class(u.PrimitiveComponent)])
            a.modify(); a.set_actor_hidden_in_game(True); r = a.root_component; r.modify(); r.set_visibility(False, True)
            for c in a.get_components_by_class(u.PrimitiveComponent): c.modify(); c.set_collision_profile_name('NoCollision')   # set_collision_enabled oyunda geri aciliyor
def tasi(ad, dx=0, dy=0, dz=0, yaw=None):
    a = bul2(ad)
    if a:
        yaz('yer', a, list(a.get_actor_location().to_tuple())+list(a.get_actor_rotation().to_tuple())); p = once[KAT+AD]['yer'][a.get_name()]; a.modify(); a.set_actor_location(V(p[0]+dx, p[1]+dy, p[2]+dz), False, True)
        if yaw is not None: a.set_actor_rotation(u.Rotator(roll=p[3], pitch=p[4], yaw=p[5]+yaw), True)
def matver(ad, *m):
    a = bul2(ad)
    if a:
        c = a.get_component_by_class(u.MeshComponent); yaz('mat', a, [x.get_path_name().split('.')[0] if x else '' for x in c.get_materials()]); a.modify(); c.modify()
        for i in range(c.get_num_materials()): c.set_material(i, u.load_asset(K+'/'+m[min(i, len(m)-1)]))
def doku(m):
    ad = [str(x) for x in MEL.get_texture_parameter_names(m)]
    for p in ad:
        if any(w in p.lower() for w in ('basecolor', 'base_color', 'base color', 'albedo', 'diffuse', 'color', 'base') ) or p.lower() == 'bc' and 'rough' not in p.lower():
            t = MEL.get_material_instance_texture_parameter_value(m, p) if isinstance(m, u.MaterialInstance) else MEL.get_material_default_texture_parameter_value(m, p)
            if t: return t
    L = list(MEL.get_used_textures(m.get_base_material())) if hasattr(MEL, 'get_used_textures') else []
    L = [t for t in L if isinstance(t, u.Texture2D) and t.get_editor_property('srgb') and 'normal' not in t.get_name().lower()]
    return L[0] if L else None
def hali(ad, k=0.45):
    """Kendi malzemesini korur; renk parametrelerini koyultan bir ornek takar."""
    a = bul2(ad)
    if not a: return
    c = a.get_component_by_class(u.MeshComponent); yaz('mat', a, [x.get_path_name().split('.')[0] if x else '' for x in c.get_materials()]); a.modify(); c.modify()
    for i, y0 in enumerate(once[KAT+AD]['mat'][a.get_name()]):
        m = u.load_asset(y0); c.set_material(i, m); n = 'MI_H_%s_%d' % (''.join(q for q in ad if q.isalnum() and ord(q) < 128), i); y = K+'/'+n; vp = [str(x) for x in MEL.get_vector_parameter_names(m)]; vp = [x for x in vp if any(w in x.lower() for w in ('color', 'base', 'gold')) and 'offset' not in x.lower()]
        if not vp: RAP.append('hali parametresiz '+ad); continue
        mi = u.load_asset(y) if EAL.does_asset_exist(y) else AT.create_asset(n, K, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew()); MEL.set_material_instance_parent(mi, m)
        for x in vp: q = MEL.get_material_instance_vector_parameter_value(m, x) if isinstance(m, u.MaterialInstance) else MEL.get_material_default_vector_parameter_value(m, x); MEL.set_material_instance_vector_parameter_value(mi, x, u.LinearColor(q.r*k, q.g*k, q.b*k, q.a))
        MEL.update_material_instance(mi); EAL.save_loaded_asset(mi, False); c.set_material(i, mi)
def esk(ad, ton, kir=0.7, doy=0.6, puruz=0.6, a=None, atla=(), beyaz=False):
    a = a or bul2(ad)
    if not a: return
    c = a.get_component_by_class(u.MeshComponent); L = [x.get_path_name().split('.')[0] if x else '' for x in c.get_materials()]; a.modify(); c.modify()
    if not a.get_actor_label().startswith('Oda'): yaz('mat', a, L); L = once[KAT+AD]['mat'][a.get_name()]
    for i, y0 in enumerate(L):
        m = u.load_asset(y0) if y0 else None
        if not m or y0.startswith(K) or 'glass' in y0.lower() or i in atla: continue
        t = None if beyaz else doku(m); n = 'MI_E_%s_%d' % (''.join(q for q in ad if q.isalnum() and ord(q) < 128), i); y = K+'/'+n
        mi = u.load_asset(y) if EAL.does_asset_exist(y) else AT.create_asset(n, K, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
        MEL.set_material_instance_parent(mi, u.load_asset(K+'/M_EskiEsya')); MEL.set_material_instance_texture_parameter_value(mi, 'Doku', t or u.load_asset(BEYAZ)); MEL.set_material_instance_vector_parameter_value(mi, 'Ton', u.LinearColor(*ton, 1))
        for k, v in (('Kir', kir), ('Doy', doy), ('Puruz', puruz)): MEL.set_material_instance_scalar_parameter_value(mi, k, v)
        MEL.update_material_instance(mi); EAL.save_loaded_asset(mi, False); c.set_material(i, mi)
        if not t and not beyaz: RAP.append('doku yok %s/%d' % (ad, i))
def yeni(ad, yol, yer, yaw=0, olcek=1.0, carp=True, taban=True, ton=None, kir=0.6):
    """PolyHaven klasorundeki butun parcalari ayni yere koyar (parcalarin ortak merkezi var)."""
    l = sorted(x.split('.')[0] for x in EAL.list_assets(PH+yol, True) if 'StaticMeshes' in x or '/SM_' in x or True); l = [x for x in l if str(EAL.find_asset_data(x).asset_class_path.asset_name) == 'StaticMesh']
    if not l: RAP.append('MESH YOK '+yol); return
    zm = min(u.load_asset(x).get_bounding_box().min.z for x in l)*olcek if taban else 0
    for i, x in enumerate(l):
        a = koy2('%s_%d' % (ad, i), x, (yer[0], yer[1], Z0+yer[2]-zm), yaw, olcek, carp=carp)
        if ton: esk(ad, ton, kir, a=a)
def cam():
    for l, v in H.items():
        for a in v:
            if not isinstance(a, u.StaticMeshActor) or not icte(a.get_actor_location()) or l.startswith('PN_'): continue
            c = a.static_mesh_component
            for i, m in enumerate(c.get_materials()):
                if m and 'glass' in m.get_name().lower() and m.get_name() != 'M_KutCam' and any(w in l.lower() for w in ('lamp', 'saat', 'clock', 'canvas', 'oda')) and 'wine' not in l:
                    if not l.startswith('Oda'): yaz('mat', a, [x.get_path_name().split('.')[0] if x else '' for x in c.get_materials()])
                    a.modify(); c.modify(); c.set_material(i, u.load_asset(K+'/M_KutCam'))
def ortak(boru=True):
    gizle('DuvMz_', 'NemMz_', 'DuvarLeke_', on=True)
    for ad in ('ODA_Isik_', 'ODA_Dolgu_'):
        for l, v in H.items():
            if l.startswith(ad+AD) and KAT == '1':
                for a in v: c = a.get_component_by_class(u.LightComponent); yaz('isik', a, c.get_editor_property('intensity')); a.modify(); c.modify(); c.set_editor_property('intensity', 950.0 if 'Isik' in ad else 260.0)
    if boru:
        for ad in ('DuvarBoru', 'DuvarKelepce', 'DuvarPilaster'):
            for ci, c in enumerate(ism(ad)):
                H[ad][0].modify(); c.modify()
                for i in range(c.get_instance_count()):
                    t = ornt(c, i); p = t.translation
                    if icte(p): once.setdefault(KAT+AD, {}).setdefault('orn', {}).setdefault('%s/%d' % (ad, ci), {})[str(i)] = p.z; t.translation = V(p.x, p.y, p.z-5000); c.update_instance_transform(i, t, True, False, True)
    if KAT == '2' and STIL[KAT+AD][5]:          # yeni zeminin altinda kalacak yassi seyler
        for l, v in list(H.items()):
            for a in v:
                if not isinstance(a, u.StaticMeshActor) or not icte(a.get_actor_location()) or l.startswith(('Oda', 'PNW', 'Zemin', 'KD_', 'Dk_Zemin', 'TavanS')): continue
                bb = u.SystemLibrary.get_component_bounds(a.static_mesh_component); al, ut = bb[0].z-bb[1].z, bb[0].z+bb[1].z
                if 642.4 < ut < 644.2 and bb[1].z < 3: tasi(l, dz=0.6)
    cam()
def perde(ad, e, w, yon, c, ton, gen=150, zu=226, za=14, ac=0.55, seed=1):
    """Pencerenin iki yanina kivrimli kumas ve korniş. ac: her kanadin pencerenin ne kadarini orttugu."""
    R = random.Random(seed); d = u.new_object(u.DynamicMesh); o = u.GeometryScriptPrimitiveOptions(); f = cev(e, w, yon)
    for s in (-1, 1):
        g = gen*0.5*ac; x0 = c+s*(gen/2+6); n = 34; pts = []; N = max(3, int(g/6.5)); fz = R.uniform(0, 6)
        dl = lambda t: 11+3.0*math.sin(t*N*math.pi*2+fz)+0.9*math.sin(t*N*5.1+fz)
        on = [(x0-s*g*i/n, dl(i/n)) for i in range(n+1)]; pts = on + [(x, q+0.7) for x, q in reversed(on)]
        P = [u.Vector2D(w+yon*q-O[0], x-O[1]) if e == 'x' else u.Vector2D(x-O[0], w+yon*q-O[1]) for x, q in pts]
        al = sum(P[i].x*P[(i+1) % len(P)].y-P[(i+1) % len(P)].x*P[i].y for i in range(len(P)))
        if al < 0: P.reverse()
        G.append_simple_extrude_polygon(d, o, u.Transform(location=V(0, 0, za)), P, zu-za+R.uniform(-1, 1), 8, True, u.GeometryScriptPrimitiveOriginMode.BASE)
    sp = u.GeometryScriptSplitNormalsOptions(); u.GeometryScript_Normals.compute_split_normals(d, sp, u.GeometryScriptCalculateNormalsOptions())
    y = K+'/MI_E_Perde_'+KAT+AD; mi = u.load_asset(y) if EAL.does_asset_exist(y) else AT.create_asset('MI_E_Perde_'+KAT+AD, K, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, u.load_asset(K+'/M_EskiEsya')); MEL.set_material_instance_texture_parameter_value(mi, 'Doku', u.load_asset(BEYAZ)); MEL.set_material_instance_vector_parameter_value(mi, 'Ton', u.LinearColor(*ton, 1)); MEL.set_material_instance_scalar_parameter_value(mi, 'Kir', 0.9); MEL.set_material_instance_scalar_parameter_value(mi, 'Puruz', 0.95); MEL.update_material_instance(mi); EAL.save_loaded_asset(mi, False)
    mesh_yaz('SM_'+ob(ad), d, [y]); koy2(ad, K+'/SM_'+ob(ad), O)
    q = P2(ad+'Kornis', '/Game/Mahzen/DisMekan/Materyal/MI_DovmeDemir', 0.4); f(q, c-gen/2-14, c+gen/2+14, 10.5, 13, zu-1, zu+1.5)
    for s in (-1, 1): f(q, c+s*(gen/2+8)-0.8, c+s*(gen/2+8)+0.8, 0, 12, zu-0.5, zu+1); f(q, *sorted((c+s*(gen/2+14), c+s*(gen/2+18))), 9.7, 13.8, zu-2, zu+2.4)
    q.bitir()
def somine(c, w, yon, yanik):               # bati/dogu duvarinda; kutuphanedekinin genel hali
    f = cev('x', w, yon); T = P2('SomineTas', 'MI_SomineTas_Salon', 0.6, True); L = lambda p, a, b, *r: f(p, *sorted((c+a, c+b)), *r)
    for s in (-1, 1): L(T, s*45, s*85, 0, 44, 4, 85); L(T, s*43, s*87, 0, 47, 4, 16); L(T, s*52, s*78, 43, 46, 23, 73); L(T, s*43, s*87, 0, 47.5, 77, 85)
    L(T, -85, 85, 0, 45, 85, 113); L(T, -37, 37, 44, 47, 90, 108); L(T, -89, 89, 0, 50, 113, 117); L(T, -96, 96, 0, 56, 117, 122); L(T, -95, 95, 0, 86, -1, 4); T.bitir()
    B = P2('SomineIc', 'MI_SomineIs_Salon', 0); L(B, -45, 45, 0, 4, 4, 85); L(B, -45, -43.5, 0, 40, 4, 85); L(B, 43.5, 45, 0, 40, 4, 85); B.bitir()
    G2 = P2('SomineGovde', STIL[KAT+AD][2], 0); L(G2, -77, 77, 0, 34, 122, TZ-Z0-0.3); G2.bitir()
    D = P2('SomineCita', 'MI_Ceviz_Dikey', 0.35)
    for s in (-1, 1): L(D, s*71, s*79, 0, 36.5, 122, TZ-Z0-0.2)
    D.bitir()
    I = P2('SomineIzgara', '/Game/Mahzen/DisMekan/Materyal/MI_DovmeDemir', 0.2)
    for y in range(-30, 32, 6): L(I, y-0.7, y+0.7, 8, 40, 11, 12.5)
    for y in (-32, 32): L(I, y-1.3, y+1.3, 38.5, 41, 4, 31); L(I, y-1, y+1, 9, 11, 4, 21)
    L(I, -32, 32, 39.5, 41, 17, 18.5); L(I, -32, 32, 39.5, 41, 25, 26.5); I.bitir()
    kx = 1566.0; dx = w+yon*24-kx if yon < 0 else w+24-kx; kay = (dx+1181.0, c-2982.0+2899.0, Z0)
    koy2('Odun', K+'/SM_Odun', kay)
    if yanik:
        koy2('Kor', K+'/SM_Kor', kay)
        isik(ob('SomineIsik'), u.SpotLight, (w+yon*42, c, Z0+27), (6, 0 if yon > 0 else 180), intensity=900.0, attenuation_radius=760.0, outer_cone_angle=78.0, inner_cone_angle=25.0, light_color=u.Color(r=255, g=112, b=38), cast_shadows=False, source_radius=14.0, volumetric_scattering_intensity=0.3)
        isik(ob('SomineKorIsik'), u.PointLight, (w+yon*34, c, Z0+23), (0, 0), intensity=60.0, attenuation_radius=85.0, light_color=u.Color(r=255, g=92, b=26), cast_shadows=False, source_radius=6.0, volumetric_scattering_intensity=0.0)
def alevler(adlar, isiklar):
    """Mumlarin ucunu mesh koselerinden bulur, hepsine tek mesh alev koyar."""
    d = u.new_object(u.DynamicMesh); o = u.GeometryScriptPrimitiveOptions(); n = 0
    for ad, esik in adlar:
        a = bul2(ad)
        if not a: continue
        t = u.new_object(u.DynamicMesh); u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(a.static_mesh_component.static_mesh, t, u.GeometryScriptCopyMeshFromAssetOptions(), u.GeometryScriptMeshReadLOD())
        r = u.GeometryScript_MeshQueries.get_all_vertex_positions(t, False); pl = [q for q in (r if isinstance(r, tuple) else (r,)) if isinstance(q, u.GeometryScriptVectorList)][0]; X = a.get_actor_transform()
        vs = [u.MathLibrary.transform_location(X, p) for p in u.GeometryScript_List.convert_vector_list_to_array(pl)]; zl, zh = min(v.z for v in vs), max(v.z for v in vs); c = {}
        for v in vs:
            if v.z > zl+(zh-zl)*esik: q = (round(v.x/2.5), round(v.y/2.5)); c[q] = max(c.get(q, (0,)), (v.z, v.x, v.y))
        uc = []
        for z, x, y in sorted(c.values(), reverse=True):
            if all((x-p[1])**2+(y-p[2])**2 > 20 for p in uc): uc.append((z, x, y))
        for z, x, y in uc[:9]: G.append_sphere_lat_long(d, o, u.Transform(location=V(x-O[0], y-O[1], z+1.5-O[2]), scale=V(0.55, 0.55, 1.6)), 1.4, 8, 10, ORTA); n += 1
        RAP.append('%s alev %d' % (ad, len(uc[:9])))
    mesh_yaz('SM_'+ob('Alev'), d, ['M_Alev']); koy2('Alev', K+'/SM_'+ob('Alev'), O)
    for i, (x, y, z, cd) in enumerate(isiklar): isik(ob('MumIsik%d' % i), u.PointLight, (x, y, Z0+z), (0, 0), intensity=cd, attenuation_radius=420.0, light_color=u.Color(r=255, g=150, b=66), cast_shadows=False, source_radius=5.0, volumetric_scattering_intensity=0.4)
s2 = lambda a, b=None: a if KAT == '1' else (b or a+'_2')
def e_salon():
    ortak(); kr = (0.15, 0.045, 0.038) if KAT == '1' else (0.075, 0.085, 0.055)
    esk(s2('vintage_sofa_23mb', 'vintage_sofa_23mb2'), kr, 0.75, 0.25, 0.8)
    for ad in ('tv_stand', 'tv_stand_door_01', 'tv_stand_door_02'): esk(ad if KAT == '1' else ad.replace('tv_stand', 'tv_stand2'), (0.40, 0.28, 0.19), 0.7, 0.9, 0.5)
    gizle(s2('controller_3d_scan_test', 'controller_3d_scan_test2'))
    if KAT == '2': gizle('tv_embeddedtextures2'); yeni('EskiTv', 'Television_01', (486, 2118, 101.5), 90)
    esk(s2('Salon_Masa'), (0.30, 0.21, 0.15)); esk(s2('Dekor_Salon_YemekMasasi'), (0.30, 0.21, 0.15)); esk(s2('AA_Dekor_Salon_Sandalye'), (0.35, 0.25, 0.18)); esk(s2('Dekor_Salon_Avize'), (0.30, 0.24, 0.16))
    for ad in ('_oden_cabinet', '_et_drawer_01', '_et_drawer_02', '_inet_door_01', '_inet_door_02'): esk('Dekor_Salon_Dolap'+('' if KAT == '1' else '_2')+ad, (0.42, 0.40, 0.33))
    esk('table_01' if KAT == '1' else 'table_2', (0.36, 0.26, 0.18)); hali(s2('Hali_SalonYemek')); hali(s2('Dekor_Salon_Hali'), 0.6); esk(s2('Dekor_Salon_YanSehpa'), (0.38, 0.28, 0.20))
    tasi(s2('Salon_Sandalye3'), dx=160, dy=10); somine(2515, 67, 1, KAT == '1')
    for i, (n, y) in enumerate((('03', 2450), ('08', 2462), ('02', 2582))): koy2('Mum_%d' % i, '/Game/Dungeon/Candles/Meshes/SM_Candle_Melted_'+n, (106, y, Z0+122.1), i*70, taban=True)
    yeni('Tablo', 'fancy_picture_frame_01', (104, 2515, 142), 270, 1.35, False); yeni('Koltuk', 'ArmChair_01', (200, 2465, 0.3) if KAT == '1' else (238, 2436, 0.3), 65, 1.0, True, True, kr)
    perde('Perde1', 'x', 67, 1, 1800, (kr[0]*1.1, kr[1]*1.1, kr[2]*1.1), seed=3); perde('Perde2', 'x', 67, 1, 2700, (kr[0]*1.1, kr[1]*1.1, kr[2]*1.1), seed=4)
def e_kutuphane():
    ortak(); d = (1181.0, 2899.0, 643.0)
    gizle('bookshelf_short_lowpoly2', 'Dekor_Kutuphane_MasaLambasi_2', *['Dekor_Kutuphane_Kitaplar_2_et_01_book%02d' % i for i in range(1, 21)])
    for n in ('KitaplikDikey', 'KitaplikYatay'): koy2(n, K+'/SM_'+n, d, carp=True)
    for a in H.pop(ob('Kitaplar'), []): S.destroy_actor(a)
    src = H['Kut_Kitaplar'][0].get_components_by_class(u.InstancedStaticMeshComponent)[0]; R = random.Random(9); T = []
    for i in range(src.get_instance_count()):
        t = ornt(src, i); p = t.translation
        if p.y < 2625 and p.z > 425 and R.random() > 0.13: t.translation = V(p.x, p.y, p.z+292); T.append(t)
    a = S.spawn_actor_from_class(H['DuvarBoru'][0].get_class(), V(*d)); a.set_actor_label(ob('Kitaplar')); a.set_folder_path('Odalar/2kutuphane'); H[ob('Kitaplar')] = [a]
    al = lambda: a.get_components_by_class(u.InstancedStaticMeshComponent)[0]
    al().set_collision_enabled(u.CollisionEnabled.NO_COLLISION); al().set_editor_property('can_ever_affect_navigation', False); al().set_static_mesh(u.load_asset(K+'/SM_Kitap'))
    for i, m in enumerate(('M_KitapKapak', 'MI_KitapSayfa', 'MI_KitapYaldiz')): al().set_material(i, u.load_asset(K+'/'+m))
    c = al(); c.modify(); c.clear_instances(); [c.add_instance(t, True) for t in T]; RAP.append('kitap %d' % al().get_instance_count())
    for n in ('SomineTas', 'SomineIc', 'SomineCita', 'SomineIzgara', 'Odun'): koy2(n, K+'/SM_'+n, d, carp=n == 'SomineTas')
    a = koy2('SomineGovde', K+'/SM_SomineGovde', d); a.static_mesh_component.set_material(0, u.load_asset(K+'/MI_Kagit_Kutup2'))
    esk('game_ready_rustic_table_with_chairs2', (0.26, 0.18, 0.13)); esk('Dekor_Kutuphane_OkumaKoltugu_2', (0.24, 0.10, 0.08)); esk('wooden_storage_shelf2', (0.40, 0.32, 0.25))
    for ad in ('Dekor_Kutuphane_Cerceve_2_me_02_canvas', 'Dekor_Kutuphane_Cerceve_2_ure_frame_02'): tasi(ad, -35, 242.5, 27)
    hali('Hali_Kutuphane_2'); gizle('Dk_Mahzen_TavanDekor_asili_ahsap_089_2', 'EvD_Aski_Kutuphane'); av = koy2('Avize', '/Game/PolyHaven/Ev/Chandelier_01/Chandelier_01_2k/StaticMeshes/Chandelier_01_2k', (1181, 2899, 857.5))
    for i, x in enumerate(H['Kut_Avize'][0].static_mesh_component.get_materials()): av.static_mesh_component.set_material(i, x)
    m = '/Game/Dungeon/Candles/Meshes/SM_Candle_Melted_'
    for i, (n, x, y) in enumerate((('03', 1545, 2908), ('08', 1549, 2922), ('02', 1547, 3056))): koy2('Mum_%d' % i, m+n, (x, y, 643+122.1), i*70, taban=True)
def e_mutfak():
    ortak(); r = 'Gri' if KAT == '1' else 'Mavi'; e = '' if KAT == '1' else '_2'
    matver('Mut_AdaGovde'+e, 'MI_Boyali_%s_Dikey' % r); matver('Mut_AdaTabla'+e, 'MI_HamTahta_Yatay')
    D, Y, I = P2('AdaD', 'MI_Boyali_%s_Dikey' % r, 0.3), P2('AdaY', 'MI_Boyali_%s_Yatay' % r, 0.3), P2('AdaKulp', '/Game/Mahzen/DisMekan/Materyal/MI_DovmeDemir', 0.3); k = lambda p, x0, x1, y0, y1, z0, z1: p.kutu(x0, x1, y0, y1, Z0+z0, Z0+z1)
    k(Y, 92, 208, 3657, 3863, 0, 8); k(Y, 93, 207, 3658, 3862, 74, 81)
    for s in (0, 1):                                    # uzun yuzler: 3 cekmece + 3 kapak
        xa = (92.6, 95) if s == 0 else (205, 207.4); xp = (91.2, 93) if s == 0 else (207, 208.8); xk = (89.6, 91.4) if s == 0 else (208.6, 210.4)
        for i in range(4): y = 3660+i*66.67; k(D, *xa, max(3659, y-3), min(3861, y+3), 8, 74)
        k(Y, *xa, 3660, 3860, 53, 57)
        for i in range(3):
            y0, y1 = 3660+i*66.67+4.5, 3660+(i+1)*66.67-4.5; k(Y, *xp, y0, y1, 58.5, 72.5); k(D, *xp, y0, y1, 10, 51.5); k(I, *xk, (y0+y1)/2-6, (y0+y1)/2+6, 64.8, 66.4); k(I, *xk, y1-6, y1-4.4, 30, 38)
            q = (xp[0]-0.7, xp[0]+0.4) if s == 0 else (xp[1]-0.4, xp[1]+0.7); k(D, *q, y0, y0+6, 10, 51.5); k(D, *q, y1-6, y1, 10, 51.5); k(Y, *q, y0+6, y1-6, 10, 17); k(Y, *q, y0+6, y1-6, 44.5, 51.5)
    for ya in ((3657.6, 3660), (3860, 3862.4)):
        for x in (98, 150, 202): k(D, x-4, x+4, *ya, 8, 74)
    for p in (D, Y, I): p.bitir()
    for i in (0, 1): esk('Dk_Mut_Abajur%d%s' % (i, e), (0.16, 0.19, 0.16), 0.9, 0.5, 0.45)
    esk('Dk_Mut_Avize'+e, (0.30, 0.24, 0.16)); esk('Mut_RafTall'+e, (0.40, 0.31, 0.22)); esk('Mut_Kuzine'+e, (0.42, 0.40, 0.34), 0.95); esk('Dk_Mut_Masa'+e, (0.32, 0.23, 0.16))
    if KAT == '2': esk('Dk_Mut_Buzdolabi_2', (0.34, 0.33, 0.27), 0.95)
def e_yatak():
    ortak(); b = KAT == '1'
    esk('bed' if b else 'bed2', (0.36, 0.30, 0.23), 1.0, 0.7, 0.85)
    for ad in ('fbx', 'fbx_drawer_01', 'fbx_drawer_02'): esk(ad if b else ad.replace('fbx', 'fbx2'), (0.34, 0.25, 0.18))
    esk('game_ready_free_bedroom_shelf'+('' if b else '2'), (0.34, 0.25, 0.18)); esk('scene3' if b else 'scene8', (0.42, 0.36, 0.26))
    if not b: hali('SM_Carpet_2')
    else: hali('Dekor_HaliYeni_Yatak', 0.6)
    perde('Perde', 'x', 2570, -1, 2560, (0.115, 0.085, 0.068) if b else (0.060, 0.074, 0.085), seed=5)
    for i, y in enumerate((2300, 2960)): pass
    yeni('Gardirop', 'painted_wooden_cabinet_02', (2060, 2300, 0.3), 0, 0.9, True, True, (0.36, 0.28, 0.20))
def e_cocuk():
    ortak(); b = KAT == '1'; esk('scene5' if b else 'scene10', (0.40, 0.36, 0.29), 1.0, 0.6, 0.8)
    for n in (('', '2') if b else ('3', '4')):
        for q in ('', '_drawer_01', '_drawer_02', '_drawer_03'): esk('rustic_desk_with_drawers'+n+q, (0.42, 0.36, 0.28))
    if b: hali('Dekor_HaliYeni_Cocuk', 0.6)
    else: esk('theappxr_Tappeto1_NODRACO_standard2', (0.17, 0.14, 0.13), 0.95, 0.6, 0.95)
    perde('Perde', 'x', 2570, -1, 3520, (0.060, 0.080, 0.098) if b else (0.115, 0.060, 0.064), zu=224, za=62, seed=6)
    M = P2('BoyIsareti', 'MI_Komur', 0); f = cev('y', 3298, 1); R = random.Random(int(KAT))      # kapi pervazina kazinmis boy cizgileri
    for i in range(9): z = 78+i*6.3+R.uniform(-1, 1); f(M, 2203, 2203+R.uniform(4, 8), 5.0, 5.35, z, z+0.5)
    M.bitir(); yeni('SallananSandalye', 'Rockingchair_01', (2222, 3785, 0.3), 170 if b else 205, 0.8, True, True, (0.36, 0.28, 0.20))
def e_ofis():
    ortak(); b = KAT == '1'; e = '' if b else '_2'; gizle('office_chair' if b else 'office_chair2', 'post_apocalyptic_laptop' if b else 'post_apocalyptic_laptop2')
    yeni('Koltuk', 'GreenChair_01', (2388, 1400, 0.3), 285 if b else 235, 1.0, True, True, (0.22, 0.11, 0.07)); hali('SM_Carpet_02' if b else 'SM_Carpet_3')
    R = random.Random(8+int(KAT)); P = 'Dekor_Ofis_NotDefteri'+e+'_'
    for ad in ('otepads_a4_a', 'otepads_a4_b', 'otepads_a4_c', 'yellow_sheet'):
        t = P+ad; tasi(t, R.uniform(-85, 60), R.uniform(-90, 90), 0, R.uniform(0, 360)); esk(t, (0.40, 0.34, 0.24), 0.9)
    for ad in ('ads_a4_stack', 's_yellow_pad', 's_note_stack', 's_note_sheet'): esk(P+ad, (0.40, 0.34, 0.24), 0.9)
    for ad in ('_oden_cabinet', '_et_drawer_01', '_et_drawer_02', '_inet_door_01', '_inet_door_02'): esk('Dekor_Ofis_Dolap'+e+ad, (0.34, 0.29, 0.22))
    for ad in ('_awer_cabinet', '_et_drawer_01', '_et_drawer_02', '_et_drawer_03', '_et_drawer_04'): esk('Dekor_Ofis_DosyaDolabi'+e+ad, (0.36, 0.27, 0.19))
    for l in [l for l in H if l.startswith('vhskccxaw_LOD0_TIER2')]:
        if any(icte(a.get_actor_location()) for a in H[l]): esk(l, (0.36, 0.34, 0.28), 1.0)
    esk('Dk_Ofis_Sandik1'+e if b else 'Dk_Ofis_Kova_2' if 'Dk_Ofis_Kova_2' in H else 'Dk_Ofis_Sandalye_2', (0.36, 0.28, 0.20))
    for i, y in enumerate((1150, 1600)): perde('Perde%d' % i, 'x', 2570, -1, y, (0.085, 0.040, 0.034) if b else (0.075, 0.062, 0.042), seed=10+i)
def e_lavabo():
    ortak(False); b = KAT == '1'; n = '' if b else '2'
    gizle('SM_Carpet_09_0003' if b else 'SM_Carpet_09_4', 'modern_clothes_dryer'+n, 'Shower_Column'+n, 'SM_Doormat'+n)
    for ad in (('retro_patterned_curtain', 'retro_patterned_curtain2') if b else ('retro_patterned_curtain3', 'retro_patterned_curtain4')): esk(ad, (0.15, 0.13, 0.088), 1.0, 0.0, 0.8, beyaz=True)
    for ad in ('scene4', 'scene4_door_01', 'scene4_door_02'): esk(ad if b else ad.replace('scene4', 'scene9'), (0.38, 0.36, 0.29), 0.95)
    esk('toilet'+n, (0.46, 0.43, 0.34), 1.0, 0.6, 0.25); yeni('Komodin', 'painted_wooden_nightstand', (2362, 988, 0.3), 180, 1.16, True, True, (0.36, 0.34, 0.27))
def e_depo():
    ortak(False); e = '' if KAT == '1' else '_2'; gizle('Hali_Depo'+e); esk('Dekor_Depo_Raf1'+e, (0.34, 0.29, 0.22), 0.95); esk('AA_Dekor_Depo_Kutu'+e, (0.36, 0.28, 0.19), 0.9)
    yeni('Merdiven', 'wooden_ladder_02', (505, 1080, 0.3), 90, 1.0, False, True, (0.36, 0.28, 0.20)); yeni('Kasa', 'wooden_crate_02', (480, 660, 0.3), 14, 1.0, True, True)
def e_guvenlik():
    ortak(False); e = '' if KAT == '1' else '_K2'; gizle('Gv_Uyari'+e)
    esk('Gv_Tahta'+e, (0.34, 0.28, 0.21))
def e_tapinak():
    ortak(); e = '' if KAT == '1' else '_2'
    alevler([('Tapinak_Kandelabr_Sol'+e, 0.55), ('Tapinak_Kandelabr_Sag'+e, 0.55), ('Tapinak_Samdan_Sol'+e, 0.6), ('Tapinak_Samdan_Sag'+e, 0.8), ('Tapinak_Mum1'+e, 0.8), ('Tapinak_Mum2'+e, 0.8), ('Tapinak_AhsapMum'+e, 0.8)], [(1180, 3985, 100, 330.0), (1180, 3715, 122, 240.0)] if KAT == '1' else [(1180, 3715, 122, 260.0)])
    esk('Tapinak_SunakMasasi'+e, (0.27, 0.18, 0.125)); hali('Hali_Tapinak'+e, 0.4)
def e_merdiven():
    ortak(); esk(s2('Depo_Raf2'), (0.40, 0.30, 0.21))
    if KAT == '1':
        B = P2('Basamak', 'MI_HamTahta_Dikey', 0.6); D = P2('Baba', 'MI_Ceviz_Koyu', 0.8)
        for l, v in H.items():
            if not l.startswith('MA_') or len(v) != 1: continue
            a = v[0]; yaz('mat', a, [x.get_path_name().split('.')[0] for x in a.static_mesh_component.get_materials()]); a.modify(); a.static_mesh_component.modify(); a.static_mesh_component.set_material(0, u.load_asset(K+'/'+('MI_Ceviz_Yatay' if any(w in l for w in ('Siper', 'Pervaz', 'Basamak')) else 'MI_Ceviz_Koyu')))
            if l.startswith('MA_Basamak') and not l.endswith('16'):
                q = u.SystemLibrary.get_component_bounds(a.static_mesh_component); m, x = q[0], q[1]; B.kutu(m.x-x.x, m.x+x.x+2.6, 713.5, 820, m.z+x.z-2.6, m.z+x.z+0.5)
        for x, y, z0, z1 in ((1270, 712, 351, 472), (928, 713, 643, 752), (1277, 713, 643, 752)): D.kutu(x-5, x+5, y-5, y+5, z0, z1); D.kutu(x-6.6, x+6.6, y-6.6, y+6.6, z0, z0+22); D.kutu(x-6.6, x+6.6, y-6.6, y+6.6, z1-9, z1-6); D.kutu(x-7.2, x+7.2, y-7.2, y+7.2, z1, z1+3); D.kutu(x-4.5, x+4.5, y-4.5, y+4.5, z1+3, z1+8)
        B.bitir(); D.bitir(); W = P2('Kesit', 'M_EskiKagit', 0); W.kutu(930, 1266, 819, 820, 590, 644); W.kutu(930, 1266, 564, 565, 590, 644); W.bitir()
        perde('Perde1', 'y', 564, 1, 900, (0.075, 0.085, 0.055), zu=224, seed=20)
def geri():
    for l, v in list(H.items()):
        if l.startswith('Oda%s_%s_' % (KAT, AD.capitalize())): [S.destroy_actor(a) for a in v]
    N = {a.get_name(): a for v in H.values() for a in v if u.SystemLibrary.is_valid(a)}; o = once.get(KAT+AD, {})
    for n, cl in o.get('gizli', {}).items():
        a = N[n]; a.modify(); a.set_actor_hidden_in_game(False); a.root_component.set_visibility(True, True)
        for c, q in zip(a.get_components_by_class(u.PrimitiveComponent), cl): c.set_collision_enabled(getattr(u.CollisionEnabled, q.strip('<> ').split('.')[-1], u.CollisionEnabled.QUERY_AND_PHYSICS))
    for n, p in o.get('yer', {}).items(): N[n].modify(); N[n].set_actor_location_and_rotation(V(*p[:3]), u.Rotator(*p[3:]), False, True)
    for n, cd in o.get('isik', {}).items(): N[n].modify(); N[n].get_component_by_class(u.LightComponent).set_editor_property('intensity', cd)
    for n, m in o.get('mat', {}).items():
        N[n].modify(); c = N[n].get_component_by_class(u.MeshComponent); [c.set_material(i, u.load_asset(y)) for i, y in enumerate(m) if y]
    for k, d in o.get('orn', {}).items():
        ad, ci = k.split('/'); c = ism(ad)[int(ci)]; c.modify()
        for i, z in d.items(): t = ornt(c, int(i)); t.translation = V(t.translation.x, t.translation.y, z); c.update_instance_transform(int(i), t, True, False, True)
    once.pop(KAT+AD, None); RAP.append('geri alindi')
try:
    if u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(): RAP.append('PIE ACIK, YAPILMADI')
    else:
        with u.ScopedEditorTransaction('Odalar'):
            for q in ODALAR:
                kur_oda(q); RAP.append('## '+q)
                try:
                    if GERI: geri()
                    else:
                        if 'kapla' in ADIM: kapla()
                        if 'esya' in ADIM: globals()['e_'+AD]()
                except Exception: RAP.append(traceback.format_exc())
        json.dump(once, open(ONCE, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
except Exception: RAP.append(traceback.format_exc())
open(_k + 'Saved/Zemin24/odalar_rapor.txt', 'w', encoding='utf-8').write('\n'.join(map(str, RAP)))
print(json.dumps(RAP, ensure_ascii=False))
