"""Eski ev kapisi (25.12): dort aynali koyu ceviz, eski pirinc topuz/kilit/mentese.
Uretir ve kaydeder: /Game/Mahzen/Kapi/SM_EvKapisi, M_KapiCeviz(+MI Dikey/Yatay), M_KapiMetal.
UYGULA=True: Door mesh'inin ustune yazar + M_Cerceve_Ahsap'i ceviz yapar (43 kapi, 45 kasa; haritaya ve bp_kapi'ya dokunmaz). KAYDET=True: o iki dosyayi da kaydeder.
Geri alma: Saved/Yedek_25_12_kapi icindeki iki dosyayi editor kapaliyken Content/Fab/Wooden_Door'a kopyala."""
import unreal as u, traceback, json
_k = u.SystemLibrary.get_project_directory(); exec(open(_k + 'Tools/Kutuphane/malzeme.py', encoding='utf-8').read().split('def odalar_kur')[0])
KP = '/Game/Mahzen/Kapi'; SX, SY, SZ = 0.45, 0.40, 0.38; V = u.Vector; G = u.GeometryScript_Primitives; ORTA = u.GeometryScriptPrimitiveOriginMode.CENTER; RP = []
UYG, KAY = globals().get('UYGULA', False), globals().get('KAYDET', False)

ORTAK = GUR + r"""
float2 kim=floor(A.xy/7.0+0.5); float kh=G.h(kim+101), kh2=G.h(kim+57);
"""
AHSAP = ORTAK + r"""
float3 an=abs(N); bool yan=an.x>0.6; bool ust=an.z>0.6; float h=yan?P.y:P.x; float v=P.z; float dk=Dikey;
if(Kasa>0.5) dk=P.z>207?0:1;
float boy=dk>0.5?v:P.x+P.y; float en=dk>0.5?h:v; float3 B=dk>0.5?float3(0,0,1):float3(1,0,0); float3 E=dk>0.5?(yan?float3(0,1,0):float3(1,0,0)):float3(0,0,1);
float parca=dk>0.5?floor(P.x/14.7):floor(v/31.0)+20; float k=G.h(float2(parca+3,kh*97)); float2 of=float2(kh*5.1+k*2.3,kh2*3.7+k*1.9);
float2 uv=float2(boy/105.0,en/62.0)+of; float2 q=float2(P.x+P.y*0.7,v)+kh*200;
float3 a=Texture2DSample(Tc,TcSampler,uv).rgb; float2 n=Texture2DSample(Tn,TnSampler,uv).rg*2-1; float r=Texture2DSample(Tr,TrSampler,uv).r;
float l=dot(a,float3(0.299,0.587,0.114)); a=lerp(l.xxx,a,0.70)*Koyu*lerp(0.78,1.14,k)*lerp(0.88,1.10,kh2);
float bulut=G.fbm(q/float2(38,60),4); a*=lerp(0.70,1.18,bulut);
float2 cg=dk>0.5?float2(h/0.55,v/26.0):float2(P.x/26.0,v/0.55); float cat=smoothstep(0.80,0.90,G.fbm(cg+kh*60,3)); a*=1-0.72*cat;
float asin=saturate((G.fbm(q/float2(3.5,9.0)+9,5)-0.62)*5); a=lerp(a,a*1.45+0.004,asin*0.35);
float kir=saturate((G.fbm(q/14.0,4)-0.36)*2.2)*saturate(1.25-v/34.0); a*=lerp(1,0.36,kir);
float el=Kasa>0.5?0:exp(-dot((P.xz-float2(93,101))/float2(9,19),(P.xz-float2(93,101))/float2(9,19)))*(0.55+0.45*G.fbm(q/3.0,3)); a*=1-0.55*el;
float ciz=0; float2 cn=0;
if(Kasa<0.5&&kh>0.62){ float2 c=P.xz-float2(48+14*kh2,122+22*kh2); float ac=0.22+0.25*kh2; float2 d=float2(c.x*cos(ac)-c.y*sin(ac),c.x*sin(ac)+c.y*cos(ac)); d.x+=1.2*sin(d.y*0.13)+0.5*(G.n(float2(d.y*0.6,3))-0.5);
  float t=d.x/4.1; float i=floor(t+0.5); if(abs(i)<1.6){ float u0=abs(t-i)*4.1; float bo=20+7*G.h(float2(i+5,kh*50)); float g=0.34*saturate((bo-abs(d.y))/9.0); ciz=1-smoothstep(g*0.5,g+0.05,u0); cn=float2(sign(t-i),0)*ciz; } }
a=lerp(a,float3(0.105,0.062,0.034),ciz*0.6);
float toz=N.z>0.35?saturate(0.3+0.7*G.fbm(P.xy/3.0+kh*40,3)):0; a=lerp(a,float3(0.045,0.041,0.034),toz*0.45);
Rgh=clamp(lerp(0.50+0.32*r,0.92,saturate(kir*0.6+toz+ciz+cat*0.5+asin*0.3))-0.16*el,0.34,0.95); Met=0;
float3 nn=normalize(N+B*n.x*0.65+E*n.y*0.65+float3(cn.x*0.6,0,0)); Nrm=nn/S; return a;
"""
METAL = ORTAK + r"""
float2 q=float2(P.x+P.y*1.3,P.z)+kh*90; float p1=G.fbm(q/3.2,4), p2=G.fbm(q/0.35+7,3); float kar=smoothstep(0.30,0.72,p1);
float ov=saturate((3.4-length(P.xz-float2(94.6,102.5)))/0.6);   // topuz: elden parlamis
float3 a=lerp(float3(0.120,0.076,0.034),float3(0.040,0.031,0.022),kar*lerp(1,0.45,ov)); float yes=saturate((G.fbm(q/2.6+31,4)-0.64)*5)*(1-ov); a=lerp(a,float3(0.034,0.046,0.036),yes*0.5);
float2 d=P.xz-float2(94.6,94.3); float del=1-smoothstep(0.0,0.08,min(length(d)-0.42,max(abs(d.x)-0.19,abs(d.y+0.75)-0.75))); a*=1-0.97*del;
Met=lerp(0.85,0.35,saturate(kar*0.7+yes))*(1-del); Rgh=clamp(0.50+0.24*kar+0.14*p2-0.10*ov+0.3*del,0.38,0.95); Nrm=normalize(N+float3(p2-0.5,0,p1-0.5)*0.18)/S; return a;
"""
def malz(yol, kod, dokular, skaler):
    ad = yol.split('/')[-1]; m = u.load_asset(yol) if EAL.does_asset_exist(yol) else AT.create_asset(ad, yol[:-len(ad)-1], u.Material, u.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m); m.set_editor_property('tangent_space_normal', False)
    def e(s, **o):
        x = MEL.create_material_expression(m, getattr(u, 'MaterialExpression' + s), -900, 0)
        for a, v in o.items(): x.set_editor_property(a, v)
        return x
    def sec(sinif, son): return [getattr(sinif, x) for x in dir(sinif) if x.endswith(son)][0]
    ok = []
    s = e('Constant3Vector', constant=u.LinearColor(SX, SY, SZ, 1) if 'Cerceve' not in ad else u.LinearColor(1, 1, 1, 1))
    tp = e('TransformPosition', transform_source_type=sec(u.MaterialPositionTransformSource, 'SOURCE_WORLD'), transform_type=sec(u.MaterialPositionTransformSource, 'SOURCE_LOCAL')); ok.append(MEL.connect_material_expressions(e('WorldPosition'), '', tp, ''))
    tn = e('Transform', transform_source_type=sec(u.MaterialVectorCoordTransformSource, 'SOURCE_WORLD'), transform_type=sec(u.MaterialVectorCoordTransform, 'TRANSFORM_LOCAL')); ok.append(MEL.connect_material_expressions(e('VertexNormalWS'), '', tn, ''))
    g = [('Ph', tp), ('Nh', tn), ('S', s), ('A', e('ActorPositionWS'))]; T = u.MaterialSamplerType
    for a, y in dokular:
        t = u.load_asset(y); c = str(t.get_editor_property('compression_settings'))
        g.append((a, e('TextureObject', texture=t, sampler_type=T.SAMPLERTYPE_NORMAL if 'NORMALMAP' in c else T.SAMPLERTYPE_COLOR if t.get_editor_property('srgb') else T.SAMPLERTYPE_MASKS if 'MASKS' in c else T.SAMPLERTYPE_LINEAR_GRAYSCALE if 'GRAYSCALE' in c else T.SAMPLERTYPE_LINEAR_COLOR)))
    for a, v in skaler: g.append((a, e('ScalarParameter', parameter_name=a, default_value=v)))
    c = e('Custom', output_type=F3); gi = []
    for a, _ in g: i = u.CustomInput(); i.set_editor_property('input_name', a); gi.append(i)
    c.set_editor_property('inputs', gi); co = []
    for a, t in (('Nrm', F3), ('Rgh', F1), ('Met', F1)): o = u.CustomOutput(); o.set_editor_property('output_name', a); o.set_editor_property('output_type', t); co.append(o)
    c.set_editor_property('additional_outputs', co); c.set_editor_property('code', kod.replace('} G;', '} G; float3 P=Ph*S; float3 N=normalize(Nh*S);', 1))
    ok += [MEL.connect_material_expressions(x, '', c, a) for a, x in g]
    tw = e('Transform', transform_source_type=sec(u.MaterialVectorCoordTransformSource, 'SOURCE_LOCAL'), transform_type=sec(u.MaterialVectorCoordTransform, 'TRANSFORM_WORLD')); ok.append(MEL.connect_material_expressions(c, 'Nrm', tw, ''))
    ok += [MEL.connect_material_property(c, '', MP.MP_BASE_COLOR), MEL.connect_material_property(c, 'Rgh', MP.MP_ROUGHNESS), MEL.connect_material_property(c, 'Met', MP.MP_METALLIC), MEL.connect_material_property(tw, '', MP.MP_NORMAL)]
    MEL.recompile_material(m); RP.append('%s baglanti=%s komut=%d' % (ad, all(ok), MEL.get_statistics(m).num_pixel_shader_instructions)); return m

def yeni(): return u.new_object(u.DynamicMesh)
def model():
    o = u.GeometryScriptPrimitiveOptions(); D = {1: yeni(), 2: yeni(), 3: yeni()}; pahlar = {}
    def kutu(mid, pah, x0, x1, y0, y1, z0, z1):
        d = pahlar.setdefault((mid, pah), yeni()); G.append_box(d, o, u.Transform(location=V((x0+x1)/2, (y0+y1)/2, (z0+z1)/2)), x1-x0, y1-y0, z1-z0, 0, 0, 0, ORTA)
    W, H, Y0, Y1 = 102.9, 208.6, -0.6, 4.7; SD, OR = 14.0, 11.0; xa, xb = (W-OR)/2, (W+OR)/2
    kutu(1, .35, 0, SD, Y0, Y1, 0, H); kutu(1, .35, W-SD, W, Y0, Y1, 0, H)                                  # dikmeler
    for z0, z1 in ((0, 25), (78, 97), (H-14, H)): kutu(2, .35, SD, W-SD, Y0+.05, Y1-.05, z0, z1)               # kayitlar
    for z0, z1 in ((25, 78), (97, H-14)):
        kutu(1, .35, xa, xb, Y0+.05, Y1-.05, z0, z1)
        for x0, x1 in ((SD, xa), (xb, W-SD)):
            kutu(1, .05, x0, x1, 1.25, 2.85, z0, z1)                                                        # ayna levhasi
            kutu(1, .75, x0+6.5, x1-6.5, .35, 3.75, z0+6.5, z1-6.5)                                          # kabartma gobek
            for y0, y1, c in ((-.15, 1.4, 1.5), (2.7, 4.25, 1.5), (.5, 1.4, 2.7), (2.7, 3.6, 2.7)):          # iki kademeli cita
                kutu(1, .3, x0, x0+c, y0, y1, z0, z1); kutu(1, .3, x1-c, x1, y0, y1, z0, z1); kutu(2, .3, x0, x1, y0, y1, z0, z0+c); kutu(2, .3, x0, x1, y0, y1, z1-c, z1)
    for y0, y1 in ((-.95, -.5), (4.6, 5.05)): kutu(3, .12, 91.4, 97.8, y0, y1, 88, 110)                    # kilit plakasi
    for z in (24, 104, 184): kutu(3, .1, 0.2, 5.2, -.8, -.5, z-5.5, z+5.5)
    for (mid, pah), d in pahlar.items():
        b = u.GeometryScriptMeshBevelOptions(); b.set_editor_property('bevel_distance', pah); u.GeometryScript_MeshModeling.apply_mesh_polygroup_bevel(d, b); u.GeometryScript_MeshEdits.append_mesh(D[mid], d, u.Transform())
    yat = u.Rotator(roll=90, pitch=0, yaw=0)
    for yz, s in ((-.95, -1), (5.05, 1)):
        uc = -10.6*SY if s < 0 else 21.3*SY; tx, tz = 94.6, 102.5
        G.append_cylinder(D[3], o, u.Transform(location=V(tx, yz+s*.2, tz), rotation=yat), 2.3, .6, 20, 0, True, ORTA)
        G.append_cylinder(D[3], o, u.Transform(location=V(tx, (yz+uc)/2, tz), rotation=yat), .95, abs(uc-yz)*.7, 14, 0, True, ORTA)
        G.append_sphere_lat_long(D[3], o, u.Transform(location=V(tx, uc-s*1.35, tz), scale=V(1, 1.35/2.9, 1)), 2.9, 12, 20, ORTA)
        G.append_cylinder(D[3], o, u.Transform(location=V(tx, yz+s*.08, 94), rotation=yat), 1.0, .3, 14, 0, True, ORTA)  # anahtar deligi rozeti
        for z in (89.4, 108.6): G.append_sphere_lat_long(D[3], o, u.Transform(location=V(tx, yz, z), scale=V(1, .5, 1)), .45, 5, 8, ORTA)
    for z in (24, 104, 184): G.append_cylinder(D[3], o, u.Transform(location=V(.95, -1.1, z)), .75, 11, 12, 0, True, ORTA)
    t = yeni()
    for mid, d in D.items():
        u.GeometryScript_Materials.enable_material_i_ds(d); u.GeometryScript_Materials.clear_material_i_ds(d, mid)
        u.GeometryScript_MeshEdits.append_mesh(t, d, u.Transform(scale=V(1/SX, 1/SY, 1/SZ)))
    sp = u.GeometryScriptSplitNormalsOptions(); u.GeometryScript_Normals.compute_split_normals(t, sp, u.GeometryScriptCalculateNormalsOptions()); return t

def yazdir(d, sm, mats):
    o = u.GeometryScriptCopyMeshToAssetOptions(); o.set_editor_property('replace_materials', True); o.set_editor_property('new_materials', mats); o.set_editor_property('enable_recompute_tangents', True)
    u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(d, sm, o, u.GeometryScriptMeshWriteLOD())
    ss = u.get_editor_subsystem(u.StaticMeshEditorSubsystem); n = sm.get_num_sections(0)   # bos 0. yuva (bp_kapi override'i) atlanir: kesitler 1,2,3 yuvalarini kullanir
    for i in range(3): ss.set_lod_material_slot(sm, i+1, 0, i + (n-3))
    RP.append('yuva %s' % [ss.get_lod_material_slot(sm, 0, i) for i in range(n)]); b = sm.get_bounding_box()
    RP.append('%s ucgen=%d kesit=%d slot=%s sinir=%s' % (sm.get_name(), sm.get_num_triangles(0), sm.get_num_sections(0), [x.material_interface.get_name() for x in sm.static_materials], [round(v, 1) for v in (b.min.x, b.min.y, b.min.z, b.max.x, b.max.y, b.max.z)]))
try:
    dk = [('Tc', W+'Color'), ('Tn', W+'NormalGL'), ('Tr', W+'Roughness')]; ana = malz(KP+'/M_KapiCeviz', AHSAP, dk, [('Dikey', 1.0), ('Koyu', 0.26), ('Kasa', 0.0)]); met = malz(KP+'/M_KapiMetal', METAL, [], [])
    _eK = K; K = KP; di, ya = orn('MI_KapiCeviz_Dikey', ana, [('Dikey', 1.0)]), orn('MI_KapiCeviz_Yatay', ana, [('Dikey', 0.0)]); K = _eK
    for m in (ana, met): EAL.save_loaded_asset(m, False)
    d = model(); y = KP+'/SM_EvKapisi'; mats = [di, di, ya, met]
    if not EAL.does_asset_exist(y): u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(d, y, u.GeometryScriptCreateNewStaticMeshAssetOptions())
    yazdir(d, u.load_asset(y), mats); EAL.save_loaded_asset(u.load_asset(y), False)
    if UYG:
        kapi = u.load_asset('/Game/Fab/Wooden_Door/Door'); yazdir(d, kapi, mats); kasa = malz('/Game/Fab/Wooden_Door/M_Cerceve_Ahsap', AHSAP, dk, [('Dikey', 1.0), ('Koyu', 0.25), ('Kasa', 1.0)])
        if KAY: RP.append('KAYIT %s' % [EAL.save_loaded_asset(x, False) for x in (kapi, kasa)])
except Exception: RP.append(traceback.format_exc())
open(_k + 'Saved/Kapi/rapor.txt', 'w', encoding='utf-8').write('\n'.join(RP)); print('\n'.join(RP))
