"""1. kat kutuphane yenilemesi (25.12). Editorde MCP ile calisir, tekrar calistirilabilir. Eklenenler 'Kut_' on ekli.
Geri alma: GERI=True tanimlayip calistir -> Kut_ aktorleri silinir, degisenler Tools/Kutuphane/once.json'dan doner."""
import unreal as u, traceback, json, os, random
GERI = globals().get('GERI', False); ADIM = globals().get('ADIM', 'hepsi')
KOKD = u.SystemLibrary.get_project_directory() + 'Tools/Kutuphane/'; ONCE = KOKD + 'once.json'
S = u.get_editor_subsystem(u.EditorActorSubsystem); EAL = u.EditorAssetLibrary; V = u.Vector; K = '/Game/Mahzen/Kutuphane'; RAP = []
G = u.GeometryScript_Primitives; ORTA = u.GeometryScriptPrimitiveOriginMode.CENTER; O = (1181.0, 2899.0, 351.0)
X0, X1, Y0, Y1, Z0, Z1 = 772.0, 1590.0, 2583.0, 3215.0, 351.0, 592.0
once = json.load(open(ONCE, encoding='utf-8')) if os.path.exists(ONCE) else {}
H = {}
for a in S.get_all_level_actors(): H.setdefault(a.get_actor_label(), []).append(a)
def icte(p, z=True): return X0-6 < p.x < X1+6 and Y0-6 < p.y < Y1+6 and (not z or Z0-3 < p.z < Z1+8)
def bul(ad):
    l = [a for a in H.get(ad, []) if icte(a.get_actor_location())]
    if len(l) != 1: RAP.append('BULUNAMADI %s %d' % (ad, len(l)))
    return l[0] if len(l) == 1 else None
def ism(ad): return H[ad][0].get_components_by_class(u.InstancedStaticMeshComponent)
def ornt(c, i):
    t = c.get_instance_transform(i, True); return t[-1] if isinstance(t, tuple) else t
# ---- mesh uretimi: kutular (dunya koordinati) -> pahli tek mesh
class Parca:
    def __init__(s, ad, mat, pah=0.35, carp=False): s.ad, s.mat, s.pah, s.carp, s.k, s.d, s.n = ad, mat, pah, carp, G, u.new_object(u.DynamicMesh), 0
    def kutu(s, x0, x1, y0, y1, z0, z1):
        G.append_box(s.d, u.GeometryScriptPrimitiveOptions(), u.Transform(location=V((x0+x1)/2-O[0], (y0+y1)/2-O[1], (z0+z1)/2-O[2])), abs(x1-x0), abs(y1-y0), abs(z1-z0), 0, 0, 0, ORTA); s.n += 1
    def bitir(s):
        if s.pah:
            b = u.GeometryScriptMeshBevelOptions(); b.set_editor_property('bevel_distance', s.pah); u.GeometryScript_MeshModeling.apply_mesh_polygroup_bevel(s.d, b)
        mesh_yaz('SM_' + s.ad, s.d, [s.mat], s.carp); a = koy('Kut_' + s.ad, K + '/SM_' + s.ad, O, carp=s.carp); RAP.append('%s kutu=%d ucgen=%d' % (s.ad, s.n, u.load_asset(K+'/SM_'+s.ad).get_num_triangles(0))); return a
def mesh_yaz(ad, d, matlar, carp=False):
    y = K + '/' + ad
    if EAL.does_asset_exist(y):
        o = u.GeometryScriptCopyMeshToAssetOptions(); u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(d, u.load_asset(y), o, u.GeometryScriptMeshWriteLOD())
    else:
        so = u.GeometryScriptCreateNewStaticMeshAssetOptions(); so.set_editor_property('enable_collision', carp)
        if carp: so.set_editor_property('collision_mode', u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(d, y, so)
    sm = u.load_asset(y)
    for i, m in enumerate(matlar): sm.set_material(i, u.load_asset(K + '/' + m if '/' not in m else m))
    EAL.save_loaded_asset(sm, False); return sm
def koy(ad, mesh, yer, yaw=0, olcek=1.0, mat=None, carp=False, taban=False):
    for a in H.pop(ad, []): S.destroy_actor(a)
    sm = u.load_asset(mesh)
    if not sm: RAP.append('MESH YOK ' + mesh); return
    z = yer[2] - (sm.get_bounding_box().min.z * olcek if taban else 0)
    a = S.spawn_actor_from_class(u.StaticMeshActor, V(yer[0], yer[1], z), u.Rotator(roll=0, pitch=0, yaw=yaw)); a.set_actor_label(ad); a.set_folder_path('Kutuphane')
    c = a.static_mesh_component; c.set_static_mesh(sm); a.set_actor_scale3d(V(olcek, olcek, olcek))
    if mat: c.set_material(0, u.load_asset(mat))
    if not carp: c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION); c.set_editor_property('can_ever_affect_navigation', False)
    H[ad] = [a]; return a
def isik(ad, sinif, yer, yon, **o):
    for a in H.pop(ad, []): S.destroy_actor(a)
    a = S.spawn_actor_from_class(sinif, V(*yer), u.Rotator(roll=0, pitch=yon[0], yaw=yon[1])); a.set_actor_label(ad); a.set_folder_path('Kutuphane'); a.tags = ['ElektrikDisi']
    c = a.get_component_by_class(u.LocalLightComponent); c.set_mobility(u.ComponentMobility.STATIONARY if False else u.ComponentMobility.MOVABLE); c.set_editor_property('intensity_units', u.LightUnits.CANDELAS)
    for k, v in o.items(): c.set_editor_property(k, v)
    H[ad] = [a]
def duvar():
    D, Yt = Parca('LambriDikey', 'MI_Ceviz_Dikey'), Parca('LambriYatay', 'MI_Ceviz_Yatay'); Kg = Parca('Kagit', 'M_EskiKagit', 0)
    def cev(e, w, yon):   # yerel (s0,s1,d0,d1,z0,z1) -> dunya
        def f(p, s0, s1, d0, d1, z0, z1):
            a, b = sorted((w + yon*d0, w + yon*d1)); p.kutu(*((a, b, s0, s1) if e == 'x' else (s0, s1, a, b)), z0, z1)
        return f
    for e, w, yon, par in (('y', Y1, -1, [(X0, 1262), (1409, X1)]), ('x', X0, 1, [(2622, 2865)]), ('x', 776.0, 1, [(3011, Y1)]), ('x', X1, -1, [(2622, 2897), (3067, Y1)])):
        f = cev(e, w, yon)
        for s0, s1 in par:
            f(Kg, s0 + (-9 if (e, s0) == ('x', 3067) else 0), s1 + (9 if s1 == 2897 else 0), 0, 1.0, 450, Z1); f(D, s0, s1, 0, 1.2, 365, 445)
            f(Yt, s0, s1, 0, 4.2, 351, 368); f(Yt, s0, s1, 0, 3.4, 368, 370.5); f(Yt, s0, s1, 0, 2.8, 370.5, 378); f(Yt, s0, s1, 0, 2.8, 438, 449); f(Yt, s0, s1, 0, 5.4, 449, 452.5); f(Yt, s0, s1, 0, 4.0, 446.5, 449)
            n = max(1, round((s1-s0)/58)); g = (s1-s0)/n
            for i in range(n+1):
                c = s0 + i*g; f(D, max(s0, c-4.5), min(s1, c+4.5), 0, 2.75, 378, 438)
            for i in range(n):
                a, b = s0+i*g+4.5, s0+(i+1)*g-4.5; f(D, a+4, b-4, 0, 2.0, 382, 434); f(D, a+7, b-7, 0, 2.7, 385, 431)
    f = cev('y', Y1, -1); f(D, 1262, 1273, 0, 5.2, 351, 565); f(D, 1398, 1409, 0, 5.2, 351, 565); f(Yt, 1260, 1411, 0, 5.8, 563.5, 575); f(Yt, 1257, 1414, 0, 7.4, 575, 578); f(Kg, 1262, 1409, 0, 1, 578, Z1)
    f = cev('x', X0, 1); f(D, 2865, 2876, 0, 5.2, 351, 572); f(D, 3000, 3011, 0, 6.4, 351, 572); f(Yt, 2863, 3013, 0, 7.0, 570, 580); f(Yt, 2860, 3016, 0, 8.6, 580, 583); f(Kg, 2865, 3011, 0, 5, 583, Z1)
    for p in (D, Yt, Kg): p.bitir()
def tavan():
    p = Parca('TavanSiva', 'M_TavanEski', 0); p.kutu(X0, X1, Y0, Y1, 590.6, 591.7); p.bitir()
    k = Parca('Kiris', 'MI_Ceviz_Kiris', 1.0)
    for x in (853, 1017, 1181, 1345, 1509): k.kutu(x-8, x+8, Y0, Y1, 575, 591.8)
    k.bitir()
BOL = 6; KX0, KX1 = 776.0, 1587.0
def kitaplik():
    d, y = Parca('KitaplikDikey', 'MI_Ceviz_Dikey', 0.3, True), Parca('KitaplikYatay', 'MI_Ceviz_Yatay', 0.3, True); w = (KX1-KX0)/BOL
    d.kutu(KX0, KX1, 2583, 2585, 351, 575)
    for i in range(BOL+1):
        c = min(max(KX0+i*w, KX0+2), KX1-2); d.kutu(c-2, c+2, 2585, 2617, 351, 574); d.kutu(c-3.6, c+3.6, 2617, 2619, 430, 566)
    y.kutu(KX0, KX1, 2585, 2616, 351, 360); y.kutu(KX0, KX1, 2585, 2624, 424, 428)
    for z in (464, 499, 534): y.kutu(KX0, KX1, 2585, 2615, z-1.2, z+1.2)
    y.kutu(KX0, KX1, 2585, 2618.6, 566, 576); y.kutu(KX0, KX1, 2585, 2623, 576, 580); y.kutu(KX0, KX1, 2585, 2620, 580, 588); y.kutu(KX0, KX1, 2585, 2626, 588, 591.6)
    for i in range(BOL):
        for j in (0, 1):
            a = KX0+i*w+3+j*(w-6)/2; b = a+(w-6)/2; d.kutu(a+0.5, b-0.5, 2614, 2618, 361, 423); d.kutu(a+8, b-8, 2618, 2618.9, 369, 415); d.kutu(a+10.5, b-10.5, 2618, 2619.8, 371.5, 412.5)
    d.bitir(); y.bitir()
def kitap_mesh():
    d = u.new_object(u.DynamicMesh); o = u.GeometryScriptPrimitiveOptions()
    def ekle(kutular, mid, pah):
        t = u.new_object(u.DynamicMesh)
        for x0, x1, y0, y1, z0, z1 in kutular: G.append_box(t, o, u.Transform(location=V((x0+x1)/2, (y0+y1)/2, (z0+z1)/2)), x1-x0, y1-y0, z1-z0, 0, 0, 0, ORTA)
        if pah: b = u.GeometryScriptMeshBevelOptions(); b.set_editor_property('bevel_distance', pah); u.GeometryScript_MeshModeling.apply_mesh_polygroup_bevel(t, b)
        u.GeometryScript_Materials.enable_material_i_ds(t); u.GeometryScript_Materials.remap_material_i_ds(t, 0, mid)
        u.GeometryScript_MeshEdits.append_mesh(d, t, u.Transform())
    ekle([(-2, 2, 7.2, 8.5, -12, 12)], 0, 0.55); ekle([(-2, -1.65, -8.5, 7.6, -12, 12), (1.65, 2, -8.5, 7.6, -12, 12)], 0, 0)
    ekle([(-1.7, 1.7, -8.0, 7.4, -11.5, 11.5)], 1, 0); ekle([(-2.04, 2.04, 7.6, 8.75, z-0.28, z+0.28) for z in (-9.6, -8.6, 5.2, 9.2)], 2, 0)
    mesh_yaz('SM_Kitap', d, ['M_KitapKapak', 'MI_KitapSayfa', 'MI_KitapYaldiz']); RAP.append('SM_Kitap ucgen %d slot %d' % (u.load_asset(K+'/SM_Kitap').get_num_triangles(0), len(u.load_asset(K+'/SM_Kitap').static_materials)))
def kitaplar():
    R = random.Random(25); T = []; w = (KX1-KX0)/BOL
    def ek(x, y, z, gen, der, boy, rot=(0, 0, 0)): T.append(u.Transform(location=V(x, y, z), rotation=u.Rotator(roll=rot[0], pitch=rot[1], yaw=rot[2]), scale=V(gen/4, der/17, boy/24)))
    for i in range(BOL):
        for z, h in ((428, 33.5), (465.3, 31), (500.3, 31), (535.3, 29.5)):
            x, son = KX0+i*w+3.2, KX0+(i+1)*w-3.2; seri = 0
            while x < son-7:
                r = R.random()
                if seri == 0:
                    if r < 0.09: x += R.uniform(8, 20); continue
                    if r < 0.19 and x < son-28:       # yatik yigin
                        zz = z; g = R.uniform(21, 25)
                        for _ in range(R.randint(2, 5)):
                            k = R.uniform(2.6, 5); 
                            if zz+k > z+h-3: break
                            ek(x+g/2+R.uniform(-1, 1), 2602+R.uniform(-1, 1), zz+k/2, k, R.uniform(15, 18), g-R.uniform(0, 3), (0, 90, 0)); zz += k
                        x += g+1.5; continue
                    seri = R.randint(4, 11); bg, bb, bd = R.uniform(2.4, 5.4), R.uniform(19, h-3), R.uniform(14, 19)
                takim = R.random() < 0.55; g = bg if takim else R.uniform(2.2, 5.6); b = bb+R.uniform(-.3, .3) if takim else R.uniform(18, h-2); d = bd if takim else R.uniform(13, 20)
                if x+g > son: break
                seri -= 1
                if seri == 0 and x+g+6 < son: ek(x+g/2+b*0.10, 2609-d/2+R.uniform(-1.5, 1), z+b/2+0.2, g, d, b, (0, -10, 0) if True else 0); x += g+b*0.19+1
                else: ek(x+g/2, 2610-d/2+R.uniform(-1.5, 1), z+b/2, g, d, b, (0, 0, R.uniform(-1.2, 1.2))); x += g+0.12
    raf = len(T)
    for x, y, n in ((1058, 2890, 5), (1090, 2925, 3)):                # masa
        zz = 416.6
        for _ in range(n): k = R.uniform(2.8, 5); ek(x, y, zz+k/2, k, R.uniform(15, 18), R.uniform(21, 25), (0, 90, R.uniform(-28, 28))); zz += k
    for x, y, n in ((1470, 2660, 4), (1446, 2684, 2), (930, 2668, 3)):               # yerde
        zz = 351.6
        for _ in range(n): k = R.uniform(3, 5.4); ek(x, y, zz+k/2, k, R.uniform(16, 19), R.uniform(22, 26), (0, 90, R.uniform(-40, 40))); zz += k
    for a in H.pop('Kut_Kitaplar', []): S.destroy_actor(a)
    a = S.spawn_actor_from_class(H['DuvarBoru'][0].get_class(), V(*O)); a.set_actor_label('Kut_Kitaplar'); a.set_folder_path('Kutuphane'); H['Kut_Kitaplar'] = [a]
    al = lambda: a.get_components_by_class(u.InstancedStaticMeshComponent)[0]      # ozellik yazmak BP bilesenini yeniden kurar: her adimda taze al
    al().set_collision_enabled(u.CollisionEnabled.NO_COLLISION); al().set_editor_property('can_ever_affect_navigation', False)
    al().set_static_mesh(u.load_asset(K+'/SM_Kitap'))
    for i, m in enumerate(('M_KitapKapak', 'MI_KitapSayfa', 'MI_KitapYaldiz')): al().set_material(i, u.load_asset(K+'/'+m))
    c = al(); a.modify(); c.modify(); c.clear_instances()
    for t in T: c.add_instance(t, True)
    RAP.append('kitap raf=%d toplam=%d sinif=%s mesh=%s carp=%s' % (raf, al().get_instance_count(), a.get_class().get_name(), al().static_mesh.get_name(), al().get_collision_enabled()))
def somine():
    T = Parca('SomineTas', 'MI_SomineTas', 0.6, True); c = 2982
    for s in (-1, 1):
        a = lambda p, q: sorted((c+s*p, c+s*q)); T.kutu(1546, 1590, *a(45, 85), 355, 436); T.kutu(1543, 1590, *a(43, 87), 355, 367); T.kutu(1544, 1546.5, *a(52, 78), 374, 424); T.kutu(1542.5, 1590, *a(43, 87), 428, 436)
    T.kutu(1545, 1590, 2897, 3067, 436, 464); T.kutu(1543, 1546, 2945, 3019, 441, 459); T.kutu(1540, 1590, 2893, 3071, 464, 468); T.kutu(1534, 1590, 2886, 3078, 468, 473); T.kutu(1504, 1590, 2887, 3077, 349, 355)
    T.bitir()
    B = Parca('SomineIc', 'MI_SomineIs', 0); B.kutu(1586, 1590, 2937, 3027, 355, 436); B.kutu(1550, 1590, 2937, 2938.5, 355, 436); B.kutu(1550, 1590, 3025.5, 3027, 355, 436); B.bitir()
    P = Parca('SomineGovde', 'M_EskiKagit', 0); P.kutu(1556, 1590, 2905, 3059, 473, 591.5); P.bitir()
    D = Parca('SomineCita', 'MI_Ceviz_Dikey', 0.35)
    for y0, y1 in ((2903, 2911), (3053, 3061)): D.kutu(1553.5, 1590, y0, y1, 473, 591.6)
    D.bitir()
    I = Parca('SomineIzgara', '/Game/Mahzen/DisMekan/Materyal/MI_DovmeDemir', 0.2)
    for y in range(2952, 3014, 6): I.kutu(1550, 1582, y-0.7, y+0.7, 362, 363.5)
    for y in (2950, 3014): I.kutu(1549, 1551.5, y-1.3, y+1.3, 355, 382); I.kutu(1579, 1581, y-1, y+1, 355, 372)
    I.kutu(1549, 1550.5, 2950, 3014, 368, 369.5); I.kutu(1549, 1550.5, 2950, 3014, 376, 377.5); I.bitir()
    R = random.Random(4); o = u.GeometryScriptPrimitiveOptions(); d = u.new_object(u.DynamicMesh); e = u.new_object(u.DynamicMesh)
    for x, z, y, yaw in ((1573, 368, 2982, 3), (1560, 367.5, 2986, -5), (1566, 375, 2980, 11)): G.append_cylinder(d, o, u.Transform(location=V(x-O[0], y-O[1]-24, z-O[2]), rotation=u.Rotator(roll=90, pitch=0, yaw=yaw)), R.uniform(3.6, 4.6), 48, 14, 6, True, u.GeometryScriptPrimitiveOriginMode.BASE)
    for _ in range(34): G.append_sphere_box(e, o, u.Transform(location=V(1565+R.uniform(-11, 11)-O[0], 2982+R.uniform(-26, 26)-O[1], 364.5+R.uniform(0, 3)-O[2]), rotation=u.Rotator(roll=R.uniform(0, 90), pitch=R.uniform(0, 90), yaw=R.uniform(0, 90)), scale=V(1, R.uniform(.7, 1.4), R.uniform(.5, .8))), R.uniform(2.4, 4.2), 5, 5, 5, ORTA)
    po = u.GeometryScriptPerlinNoiseOptions(); bl = u.GeometryScriptPerlinNoiseLayerOptions(); bl.set_editor_property('magnitude', 1.3); bl.set_editor_property('frequency', 0.28); po.set_editor_property('base_layer', bl)
    u.GeometryScript_MeshDeformers.apply_perlin_noise_to_mesh(e, u.GeometryScriptMeshSelection(), po)
    for m, ad, mat in ((d, 'Odun', 'MI_Komur'), (e, 'Kor', 'M_SomineKor')):
        mesh_yaz('SM_'+ad, m, [mat]); koy('Kut_'+ad, K+'/SM_'+ad, O)
    isik('Kut_SomineIsik', u.SpotLight, (1548, 2982, 378), (6, 180), intensity=900.0, attenuation_radius=760.0, outer_cone_angle=78.0, inner_cone_angle=25.0, light_color=u.Color(r=255, g=112, b=38), cast_shadows=False, source_radius=14.0, volumetric_scattering_intensity=0.3)
    isik('Kut_SomineKor', u.PointLight, (1556, 2982, 374), (0, 0), intensity=60.0, attenuation_radius=85.0, light_color=u.Color(r=255, g=92, b=26), cast_shadows=False, source_radius=6.0, volumetric_scattering_intensity=0.0)
def yakin(yol):
    l = [x.split('.')[0] for x in EAL.list_assets('/Game/PolyHaven/Ev/'+yol, True)]; l = [x for x in l if isinstance(u.load_asset(x), u.StaticMesh)]; RAP.append(yol+' '+str([(x.split('/')[-1], [round(v) for v in u.load_asset(x).get_bounding_box().min.to_tuple()+u.load_asset(x).get_bounding_box().max.to_tuple()]) for x in l])); return l
def dekor():
    koy('Kut_Avize', '/Game/PolyHaven/Ev/Chandelier_01/Chandelier_01_2k/StaticMeshes/Chandelier_01_2k', (1181, 2899, 575.5))
    for i, x in enumerate(yakin('mantel_clock_01')): koy('Kut_SomineSaat_%d' % i, x, (1546, 2976, 473.2), 90)
    for i, x in enumerate(yakin('vintage_grandfather_clock_01')): koy('Kut_AyakliSaat_%d' % i, x, (1500, 3192, 351.3), 180, carp=True)
    for i, x in enumerate(yakin('side_table_01')): koy('Kut_YanSehpa_%d' % i, x, (1540, 2664, 351.3), 0, carp=True)
    m = '/Game/Dungeon/Candles/Meshes/'
    for i, (n, x, y, z) in enumerate((('SM_Candle_Melted_03', 1545, 2908, 473.2), ('SM_Candle_Melted_08', 1549, 2922, 473.2), ('SM_Candle_Melted_05', 1541, 2919, 473.2), ('SM_Candle_Melted_02', 1547, 3056, 473.2), ('SM_Candle_Melted_04', 1544, 3045, 473.2))): koy('Kut_Mum_%d' % i, m+n, (x, y, z), i*70, taban=True)
def cam():
    for ad, v in list(H.items()):
        for a in v:
            if not (ad.startswith('Kut_') and 'aat' in ad or ad == 'Dekor_Kutuphane_GazLambasi_l_lamp_glass' and icte(a.get_actor_location())): continue
            c = a.static_mesh_component
            for i, m in enumerate(c.get_materials()):
                if 'glass' in m.get_name():
                    if not ad.startswith('Kut_'): once.setdefault('mat', {}).setdefault(ad, {})[str(i)] = m.get_path_name().split('.')[0]
                    a.modify(); c.modify(); c.set_material(i, u.load_asset(K+'/M_KutCam')); RAP.append('cam ' + ad)
def eskiler():
    """Gizlenen / tasinan / kisilanlar; ilk degerler once.json'a yazilir."""
    gizle = ['bookshelf_short_lowpoly', 'Dk_Mahzen_TavanDekor_mutfak_014', 'Dekor_Kutuphane_MasaLambasi'] + ['Dekor_Kutuphane_Kitaplar_et_01_book%02d' % i for i in range(1, 21)]
    gizle += [l for l, v in H.items() for a in v if isinstance(a, u.DecalActor) and icte(a.get_actor_location()) and l.startswith(('DuvMz_', 'NemMz_', 'DuvarLeke_'))]
    once.setdefault('gizli', []); once.setdefault('yer', {}); once.setdefault('isik', {}); once.setdefault('mat', {}); once.setdefault('orn', {})
    for ad in gizle:
        a = bul(ad)
        if not a: continue
        a.modify(); a.set_actor_hidden_in_game(True); r = a.root_component; r.modify(); r.set_visibility(False, True); a.set_actor_enable_collision(False)
        for c in a.get_components_by_class(u.PrimitiveComponent): c.modify(); c.set_collision_profile_name('NoCollision')
        if ad not in once['gizli']: once['gizli'].append(ad)
    for ad, dx, dy, dz in (('Dekor_Kutuphane_Cerceve_me_02_canvas', -35, 242.5, 27), ('Dekor_Kutuphane_Cerceve_ure_frame_02', -35, 242.5, 27), ('GorevDekor_kutuphane.kasa_plaka', 0, -1.6, 0)):
        a = bul(ad)
        if a:
            if ad not in once['yer']: once['yer'][ad] = list(a.get_actor_location().to_tuple())
            p = once['yer'][ad]; a.modify(); a.set_actor_location(V(p[0]+dx, p[1]+dy, p[2]+dz), False, True)
    for ad, cd in (('ODA_Isik_kutuphane', 950.0), ('ODA_Dolgu_kutuphane', 260.0)):
        a = bul(ad); c = a.get_component_by_class(u.LightComponent); once['isik'].setdefault(ad, c.get_editor_property('intensity')); a.modify(); c.modify(); c.set_editor_property('intensity', cd)
    ME = u.MaterialEditingLibrary; AT = u.AssetToolsHelpers.get_asset_tools()
    for ad, renk in (('game_ready_rustic_table_with_chairs', (0.30, 0.20, 0.135)), ('Dekor_Kutuphane_OkumaKoltugu', (0.42, 0.30, 0.24)), ('Kut_Avize', (0.34, 0.27, 0.19)), ('wooden_storage_shelf1', (0.42, 0.33, 0.26))):
        a = bul(ad); c = a.get_component_by_class(u.MeshComponent); a.modify(); c.modify()
        for i, m in enumerate(c.get_materials()):
            if K in m.get_path_name(): continue
            if 'BaseColorFactor' not in [str(x) for x in ME.get_vector_parameter_names(m)]: RAP.append('renk parametresi yok ' + ad); continue
            if not ad.startswith('Kut_'): once['mat'].setdefault(ad, {})[str(i)] = m.get_path_name().split('.')[0]
            n = 'MI_%s_%d' % ('Masa' if 'table' in ad else 'Koltuk' if 'Koltu' in ad else 'Avize' if 'Avize' in ad else 'AcikRaf', i); y = K+'/'+n
            mi = u.load_asset(y) if EAL.does_asset_exist(y) else AT.create_asset(n, K, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
            ME.set_material_instance_parent(mi, m); ME.set_material_instance_vector_parameter_value(mi, 'BaseColorFactor', u.LinearColor(*renk, 1)); ME.update_material_instance(mi); EAL.save_loaded_asset(mi, False); c.set_material(i, mi)
    for ad in ('DuvarBoru', 'DuvarKelepce', 'DuvarPilaster'):
        for ci, c in enumerate(ism(ad)):
            n = 0; H[ad][0].modify(); c.modify()
            for i in range(c.get_instance_count()):
                t = ornt(c, i); p = t.translation
                if icte(p):
                    once['orn'].setdefault('%s/%d' % (ad, ci), {})[str(i)] = p.z; t.translation = V(p.x, p.y, p.z-5000); c.update_instance_transform(i, t, True, False, True); n += 1
            RAP.append('%s/%d inen %d' % (ad, ci, n))
    json.dump(once, open(ONCE, 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
def geri():
    for l, v in list(H.items()):
        if l.startswith('Kut_'): [S.destroy_actor(a) for a in v]
    for ad in once.get('gizli', []):
        a = bul(ad); a.modify(); a.set_actor_hidden_in_game(False); a.root_component.set_visibility(True, True); a.set_actor_enable_collision(True)
        for c in a.get_components_by_class(u.PrimitiveComponent): c.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS)
    for ad, p in once.get('yer', {}).items(): H[ad][0].modify(); H[ad][0].set_actor_location(V(*p), False, True)
    for ad, cd in once.get('isik', {}).items(): H[ad][0].modify(); H[ad][0].get_component_by_class(u.LightComponent).set_editor_property('intensity', cd)
    for ad, m in once.get('mat', {}).items():
        for i, y in m.items(): H[ad][0].modify(); bul(ad).get_component_by_class(u.MeshComponent).set_material(int(i), u.load_asset(y))
    for k, d in once.get('orn', {}).items():
        ad, ci = k.split('/'); c = ism(ad)[int(ci)]; H[ad][0].modify(); c.modify()
        for i, z in d.items(): t = ornt(c, int(i)); t.translation = V(t.translation.x, t.translation.y, z); c.update_instance_transform(int(i), t, True, False, True)
    RAP.append('geri alindi')
try:
    if u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(): RAP.append('PIE ACIK, YAPILMADI')
    else:
        with u.ScopedEditorTransaction('Kutuphane'):
            if GERI: geri()
            else:
                for n, fn in (('duvar', duvar), ('tavan', tavan), ('kitaplik', kitaplik), ('kitap_mesh', kitap_mesh), ('kitaplar', kitaplar), ('somine', somine), ('dekor', dekor), ('eskiler', eskiler), ('cam', cam)):
                    if ADIM == 'hepsi' or n in ADIM.split(','): fn()
except Exception: RAP.append(traceback.format_exc())
print(json.dumps(RAP, ensure_ascii=False))
