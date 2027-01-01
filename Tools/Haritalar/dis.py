# Dis gecis alani (30.12): on kapi -> avlu -> binanin yani -> koridora yan kapi. Oyuncu avluda dogar, oyun iceri girince baslar (DisGiris.cpp); disarida gorev/esya yeri YOK.
# harita_yap.py exec edildikten SONRA dis.py + dis_konsept.py exec: dis('Karakol'). 'DIS_' etiketlileri silip yeniden kurar; duvar deligi bir kez acilir. Kaydetmez. Geri alma: Saved/Karakol/yedek_dis
import unreal as u, json, math, random
_DS=u.get_editor_subsystem(u.EditorActorSubsystem); PH='/Game/PolyHaven/Harita/'; PE='/Game/PolyHaven/Ev/'; AS='/Game/assetler/'
DIS={
# G: zemin dikdortgenleri (m) ; K: (eksen 'y' yatay duvar / 'd' dikey duvar, sabit, orta) on kapi ve yan kapi ; ust: cephe ust yuksekligi (cm)
'Karakol':dict(kat='Zemin kat',z=648.,ust=1090.,G=[(-6,-11,26,0),(-6,0,2,21.2),(2,8,5.5,11.4),(2,11.4,2.6,21.2),(2.6,17.4,8.6,21.2)],K=[('y',0,13.5),('d',8.6,18.7)]),
'Mezbaha':dict(kat='Tek kat',z=648.,ust=1090.,G=[(-9,-11,24,0),(-9,0,0,20),(-9,20,-5,37),(-5,30,6.5,37)],K=[('y',0,14.7),('d',6.5,33.5)]),
'YatiliOkul':dict(kat='Zemin kat',z=648.,ust=1290.,G=[(-8,-12,26,0),(-8,0,0,11.4),(0,8,4,11.4)],K=[('y',0,12.),('d',4,9.7)]),
'Otel':dict(kat='Zemin kat',z=648.,ust=1290.,G=[(-7,-13,32,0),(-7,0,0,23),(0,0,6,9.5),(0,15.5,6,23)],K=[('y',0,20.),('d',6,19.)])}
def _d_et(a,ad,kl='Dis'): a.set_actor_label('DIS_'+ad); a.set_folder_path('Dis/'+kl); return a
def _d_kutu(ad,x0,y0,z0,x1,y1,z1,m,carp=True,golge=True):
    a=_DS.spawn_actor_from_object(u.load_asset('/Engine/BasicShapes/Cube'),u.Vector((x0+x1)*50,(y0+y1)*50,(z0+z1)/2)); a.set_actor_scale3d(u.Vector(x1-x0,y1-y0,(z1-z0)/100)); c=a.static_mesh_component
    if m: c.set_material(0,m)
    if not carp: c.set_collision_profile_name('NoCollision')
    c.set_cast_shadow(golge); return _d_et(a,ad)
def _d_sil(ad,x,y,z0,z1,cap,m):
    a=_DS.spawn_actor_from_object(u.load_asset('/Engine/BasicShapes/Cylinder'),u.Vector(x*100,y*100,(z0+z1)/2)); a.set_actor_scale3d(u.Vector(cap,cap,(z1-z0)/100)); a.static_mesh_component.set_material(0,m); return _d_et(a,ad)
_dyok=set()
def _d_koy(y,x,yy,z,yaw=0.,ol=1.,ad=None,carp=True,uzak=5200.):
    """modelin alt-ortasi (x,yy) m, z cm noktasina gelir; ekseni kaymis modellerde de"""
    m=u.load_asset(y)
    if not m: _dyok.add(y); return
    a=_DS.spawn_actor_from_object(m,u.Vector(0,0,0),u.Rotator(0,0,yaw)); o3=ol if isinstance(ol,tuple) else (ol,)*3; a.set_actor_scale3d(u.Vector(*o3)); o,e=a.get_actor_bounds(False)
    a.set_actor_location(u.Vector(x*100-o.x,yy*100-o.y,z-(o.z-e.z)),False,False); c=a.static_mesh_component; c.set_editor_property('ld_max_draw_distance',uzak)
    if not carp: c.set_collision_profile_name('NoCollision')
    return _d_et(a,ad or y.split('/')[-1],'Esya')
def _d_isik(tur,ad,x,y,z,g,renk,menzil,rot=None,golge=False,dis=60.,ic=20.,hacim=1.,uzak=5000.,kaynak=8.):
    l=_DS.spawn_actor_from_class(u.SpotLight if tur=='s' else u.PointLight,u.Vector(x*100,y*100,z),rot or u.Rotator(0,0,0)); e=l.spot_light_component if tur=='s' else l.point_light_component; e.set_mobility(u.ComponentMobility.MOVABLE)
    e.set_editor_property('intensity_units',u.LightUnits.CANDELAS); e.set_intensity(g); e.set_attenuation_radius(menzil); e.set_light_color(u.LinearColor(*renk,1)); e.set_cast_shadows(golge)
    if tur=='s': e.set_outer_cone_angle(dis); e.set_inner_cone_angle(ic)
    for n,v in (('max_draw_distance',uzak),('max_distance_fade_range',700.),('volumetric_scattering_intensity',hacim),('source_radius',kaynak)): e.set_editor_property(n,v)
    l.set_editor_property('tags',['ElektrikDisi','LanetEsik']); return _d_et(l,ad,'Isik')
def _d_gok():
    y=KL+'/M_KK_GeceGok3'
    if u.EditorAssetLibrary.does_asset_exist(y): return u.load_asset(y)
    m=u.AssetToolsHelpers.get_asset_tools().create_asset('M_KK_GeceGok3',KL,u.Material,u.MaterialFactoryNew()); m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided',True); Q=u.MaterialEditingLibrary
    c=Q.create_material_expression(m,u.MaterialExpressionCustom,-300,0); g=[]
    for n in ('P','K'): i=u.CustomInput(); i.set_editor_property('input_name',n); g.append(i)
    c.set_editor_property('inputs',g); c.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
    c.set_editor_property('code','float3 d=normalize(P-K); float h=saturate(d.z*1.3+.05); float3 a=lerp(float3(.55,.80,1.15),float3(.05,.09,.18),pow(h,.55)); float2 q=d.xy/(d.z+.22)*2.1; float n=0,g=.5; for(int i=0;i<4;i++){n+=g*(sin(q.x*1.7+sin(q.y*1.3+i*2.1)*1.4)*sin(q.y*1.9+sin(q.x*1.1-i)*1.2)*.5+.5); q=q*2.03+3.7; g*=.5;} a*=.45+1.0*smoothstep(.35,.75,n); return a*Guc;'.replace('Guc','55.0'))
    w=Q.create_material_expression(m,u.MaterialExpressionWorldPosition,-600,0); k=Q.create_material_expression(m,u.MaterialExpressionObjectPositionWS,-600,150)
    Q.connect_material_expressions(w,'',c,'P'); Q.connect_material_expressions(k,'',c,'K'); Q.connect_material_property(c,'',u.MaterialProperty.MP_EMISSIVE_COLOR); Q.recompile_material(m); u.EditorAssetLibrary.save_asset(y); return m
def _d_malz(ad):
    o=lambda n,t,ust,**k: ornek('MI_KK_Dis_'+n,t,Ust=ust,Alt=ust,**{**dict(Serit=0.,Boya=.55,Kir=1.2,Derin=1.2,RozC=.9),**k})
    if ad=='Karakol': return dict(zem=o('Asfalt','Concrete036',(.050,.052,.055),Boyut=340.,RozC=.42,Derin=1.5),cep=o('CepKarakol','PaintedPlaster015',(.150,.145,.125),Boyut=300.,Kir=1.6),duv=o('Beton','Concrete034',(.12,.12,.115),Boyut=280.))
    if ad=='Mezbaha': return dict(zem=o('Camur','Concrete036',(.075,.052,.034),Boyut=260.,RozC=.40,Derin=2.4,Kir=.8),cep=o('CepMezbaha','Concrete034',(.135,.120,.100),Boyut=300.,Kir=1.8),duv=o('Beton','Concrete034',(.12,.12,.115),Boyut=280.))
    if ad=='YatiliOkul': return dict(zem=o('Toprak','Concrete036',(.062,.058,.040),Boyut=300.,RozC=.8,Derin=2.0),cep=o('CepOkul','PaintedPlaster015',(.165,.130,.085),Boyut=320.,Kir=1.6),duv=o('Beton','Concrete034',(.12,.12,.115),Boyut=280.))
    return dict(zem=o('Kar','Plaster002',(.30,.33,.38),Boyut=420.,Kir=.10,RozC=.85,Derin=1.6),cep=o('CepOtel','PaintedPlaster015',(.200,.150,.110),Boyut=320.,Kir=1.3),duv=o('Beton','Concrete034',(.12,.12,.115),Boyut=280.))
def dis_yer(D,h):
    """haritanin dunyadaki kaymasi (cm) ve kat yuksekligi: var olan kapilardan"""
    ET={a.get_actor_label():a.get_actor_location() for a in u.GameplayStatics.get_all_actors_of_class(u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world() or u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world(),u.Actor) if a.get_actor_label().startswith('KK_Kapi_')}; X=[]
    for k in h['kapi_yerleri']:
        if k[0]!=D['kat']: continue
        for n in ('KK_Kapi_%s_%s'%(k[1],k[2]),'KK_Kapi_%s_%s'%(k[2],k[1])):
            if n in ET: q=ET[n]; X.append((round(q.x-(k[4]*100-52 if k[3]=='y' else k[4]*100+.6)),round(q.y-(k[5]*100-1 if k[3]=='y' else k[5]*100-52)),round(q.z))); break
    import collections
    c=collections.Counter(X).most_common(2); print('DIS kayma',c,'kapi',len(X)); return c[0][0]
def _d_delik(ad,D,h):
    """on ve yan duvari kapi kadar acar, yakindaki kapinin kopyasini koyar (bir kez)"""
    z=D['z']; akt=_DS.get_all_level_actors()
    if any(a.get_actor_label()=='KK_Kapi_Dis_0' for a in akt): return
    for n,(ek,c,m) in enumerate(D['K']):
        ox,oy=D['ox'],D['oy']; c=c*100+(oy if ek=='y' else ox); m=m*100+(ox if ek=='y' else oy); a0,a1=m-55,m+55; sil=[]
        for a in akt:
            l=a.get_actor_label()
            if not isinstance(a,(u.StaticMeshActor,u.Light)) or l.startswith(('KK_Zemin','KK_Tavan','KK_Kapi','KK_Cerceve','KK_UstDuvar','OY_')): continue
            o,e=a.get_actor_bounds(False); L=a.get_actor_location()
            if isinstance(a,u.Light): 
                if abs((L.y if ek=='y' else L.x)-c)<60 and abs((L.x if ek=='y' else L.y)-m)<90 and z-5<L.z<z+282: sil.append(a)
                continue
            s0,s1=(o.x-e.x,o.x+e.x) if ek=='y' else (o.y-e.y,o.y+e.y); t0,t1=(o.y-e.y,o.y+e.y) if ek=='y' else (o.x-e.x,o.x+e.x); z0,z1=o.z-e.z,o.z+e.z
            if s1<a0-8 or s0>a1+8 or t1<c-70 or t0>c+110 or z1<z+3 or z0>z+206: continue
            if l.startswith(('KK_Duvar','KK_Pervaz')) and t0<c<t1:
                if s0>a0-1 and s1<a1+1 and l.startswith('KK_Duvar'): pass
                mt=a.static_mesh_component.get_material(0); y=e.y if ek=='y' else e.x; ort=o.y if ek=='y' else o.x
                P=[(s0,a0,z0,z1),(a1,s1,z0,z1),(a0,a1,max(z0,z+208),z1)]
                for p0,p1,q0,q1 in P:
                    if p1-p0<2 or q1-q0<1: continue
                    b=_DS.spawn_actor_from_object(u.load_asset('/Engine/BasicShapes/Cube'),u.Vector((p0+p1)/2,ort,(q0+q1)/2) if ek=='y' else u.Vector(ort,(p0+p1)/2,(q0+q1)/2)); b.set_actor_scale3d(u.Vector((p1-p0)/100,y/50,(q1-q0)/100) if ek=='y' else u.Vector(y/50,(p1-p0)/100,(q1-q0)/100)); b.static_mesh_component.set_material(0,mt); b.set_actor_label(l+'_d'); b.set_folder_path(str(a.get_folder_path()))
                sil.append(a)
            elif max(e.x,e.y)<130: sil.append(a)
        print('DIS delik',n,'kaldirilan',[a.get_actor_label() for a in sil]); [_DS.destroy_actor(a) for a in sil]; akt=_DS.get_all_level_actors()
        # ayni yondeki kapinin kopyasi
        ET={a.get_actor_label():a for a in akt}; q=None
        for k in h['kapi_yerleri']:
            if k[0]!=D['kat'] or k[3]!=ek: continue
            for x,yy in ((k[1],k[2]),(k[2],k[1])):
                if 'KK_Kapi_%s_%s'%(x,yy) in ET and 'KK_Cerceve_%s_%s'%(x,yy) in ET: q=(x,yy,k); break
            if q: break
        if not q: print('DIS HATA ornek kapi yok',ek); continue
        dl=u.Vector((m if ek=='y' else c)-ox-q[2][4]*100,(c if ek=='y' else m)-oy-q[2][5]*100,0)
        for tur in ('Kapi','Cerceve'):
            b=_DS.duplicate_actor(ET['KK_%s_%s_%s'%(tur,q[0],q[1])],None,dl); b.set_actor_label('KK_%s_Dis_%d'%(tur,n))
            if tur=='Kapi':
                for p,v in (('gerekenanahtar',''),('GerekliMuhurAdi',''),('TestModu_KilitsizAc',True),('bKilidiAcildi',True)): b.set_editor_property(p,v)
                print('DIS kapi',n,'ornek',q[:2],b.get_actor_location())
def dis_baslangic(D):
    """oyuncu avluda, on kapiya bakarak dogar"""
    e,c,m=D['K'][0]
    for a in _DS.get_all_level_actors():
        if isinstance(a,u.PlayerStart): a.modify(); a.set_actor_location(u.Vector(m*100+D['ox'],(c-7)*100+D['oy'],D['z']+106),False,True); a.set_actor_rotation(u.Rotator(0,0,90),True); print('DIS baslangic',a.get_actor_label(),a.get_actor_location())
def dis_adim(ad,tohum=3):
    """uretec: her yield bir kare bekler (tek karede kurmak bellegi tuketip GPU'yu dusurdu, 31.12)"""
    W=u.get_editor_subsystem(u.UnrealEditorSubsystem); assert not W.get_game_world() and W.get_editor_world().get_name()==ad
    D=DIS[ad]; h=next(q for q in json.load(open(KOK+'Tools/Haritalar/planlar.json',encoding='utf-8')) if q['ad']==('Yatılı okul' if ad=='YatiliOkul' else ad)); R=random.Random(tohum); G=D['G']; z0=D['z0']=D.get('z0',D['z']); D['ox'],D['oy'],D['z']=dis_yer(D,h); z=float(D['z']); D['ust']=D.get('ust0',D['ust']); D['ust0']=D['ust']; D['ust']+=z-z0
    for a in _DS.get_all_level_actors():
        if a.get_actor_label().startswith('DIS_'): _DS.destroy_actor(a)
    yield; _d_delik(ad,D,h); yield; M=_d_malz(ad); yield; yield from K_HAZIR(ad); OD=list(h['katlar'][D['kat']].values())
    ic=lambda L,x,y: any(r[0]<x<r[2] and r[1]<y<r[3] for r in L)
    for i,r in enumerate(G): _d_kutu('Zemin_%d'%i,r[0],r[1],z-14,r[2],r[3],z-.4,M['zem'])
    # kenarlar: binaya bakan -> cephe ; bosluga bakan -> cit
    CIT=[]; CEP=[]
    for r in G:
        for ek,c,l0,l1,yon in (('y',r[1],r[0],r[2],-1),('y',r[3],r[0],r[2],1),('d',r[0],r[1],r[3],-1),('d',r[2],r[1],r[3],1)):
            n=round((l1-l0)/.1); bas=None; son=None
            for i in range(n+1):
                t=l0+(i+.5)*.1; x,y=((t,c+yon*.15) if ek=='y' else (c+yon*.15,t)); tur=None if i==n else 'B' if ic(OD,x,y) else None if ic(G,x,y) else 'C'
                if tur!=son:
                    if son: (CEP if son=='B' else CIT).append((ek,c,round(bas,2),round(l0+i*.1,2),yon))
                    bas=l0+i*.1; son=tur
    KP=D['K']; D['CEP']=CEP
    for ek,c,a,b,yon in CEP:                                                       # cephe kaplamasi (ic duvarin disina 7-15 cm), kapi delikli
        t0,t1=sorted((c-yon*.072,c-yon*.15)); uz=.15 if ek=='y' else .073; P=[(a-uz,b+uz,z-14,D['ust'])]                  # kose boslugu kapansin
        for ke,kc,km in KP:
            if ke==ek and abs(kc-c)<.05 and a<km<b: P=[(a-uz,km-.56,z-14,D['ust']),(km+.56,b+uz,z-14,D['ust']),(km-.56,km+.56,z+208,D['ust'])]
        for p0,p1,q0,q1 in P: _d_kutu('Cephe',*((p0,t0,q0,p1,t1,q1) if ek=='y' else (t0,p0,q0,t1,p1,q1)),M['cep'])
        s0,s1=sorted((c-yon*.05,c-yon*.30)); _d_kutu('Sacak',*((a,s0,D['ust'],b,s1,D['ust']+16) if ek=='y' else (s0,a,D['ust'],s1,b,D['ust']+16)),M['duv'])
        yield; D_PENCERE(ad,D,ek,c,a,b,yon,M,R); yield
    for ek,c,a,b,yon in CIT: D_CIT(ad,ek,c,a,b,yon,z,M,R); yield
    # avluya bakmayan dis yuzler: cit ustunden ciplak ic duvar gorunmesin (garaj kapisi acilir, ona dokunma)
    UO=[r for kt,o in h['katlar'].items() if kt!='Bodrum' for r in o.values()]; GR=[r for o in h['katlar'].values() for a_,r in o.items() if 'Garaj' in a_]
    for r in {tuple(q) for q in UO}:
        if list(r) in [list(q) for q in GR]: continue
        for ek,c,l0,l1,yon in (('y',r[1],r[0],r[2],-1),('y',r[3],r[0],r[2],1),('d',r[0],r[1],r[3],-1),('d',r[2],r[1],r[3],1)):
            n=round((l1-l0)/.1); bas=None
            for i in range(n+1):
                t=l0+(i+.5)*.1; x,y=(t,c+yon*.15) if ek=='y' else (c+yon*.15,t); bos=i<n and not ic(UO,x,y) and not ic(G,x,y) and not ic(GR,x,y)
                if bos and bas is None: bas=l0+i*.1
                if not bos and bas is not None:
                    b=l0+i*.1; t0,t1=sorted((c-0+yon*.072,c+yon*.15)); _d_kutu('ArkaCephe',*((bas,t0,z-14,b,t1,D['ust']) if ek=='y' else (t0,bas,z-14,t1,b,D['ust'])),M['cep'],False); bas=None
    # kapi sacagi + lamba
    for i,(ek,c,m) in enumerate(KP):
        _d_kutu('KapiSacak',*((m-.95,c-1.1,z+232,m+.95,c-.1,z+240) if ek=='y' else (c-1.1,m-.95,z+232,c-.1,m+.95,z+240)),M['duv']); lx,ly=(m,c-.75) if ek=='y' else (c-.75,m)
        _d_isik('s','KapiLamba_%d'%i,lx,ly,z+226,30000.,(1.,.62,.30),620.,u.Rotator(0,-90,0),False,68.,20.,1.6); _d_koy(PE+'industrial_wall_lamp/industrial_wall_lamp_2k/StaticMeshes/industrial_wall_lamp',lx,ly,z+214,0,.8,carp=False) if False else _d_sil('KapiLambaG',lx,ly,z+226,z+232,.16,D_AH())
    # gokyuzu, uzak zemin, agac siluetleri
    xs=[r[0] for r in G]+[r[2] for r in G]+[r[2] for r in OD]; ys=[r[1] for r in G]+[r[3] for r in G]+[r[3] for r in OD]; x0,x1,y0,y1=min(xs),max(xs),min(ys),max(ys)
    k=_DS.spawn_actor_from_object(u.load_asset('/Engine/BasicShapes/Sphere'),u.Vector((x0+x1)*50,(y0+y1)*50,z)); k.set_actor_scale3d(u.Vector(230,230,150)); k.static_mesh_component.set_material(0,K_GOK(ad)); k.static_mesh_component.set_collision_profile_name('NoCollision'); k.static_mesh_component.set_cast_shadow(False); k.static_mesh_component.set_editor_property('can_ever_affect_navigation',False); _d_et(k,'Gok')
    gx0,gy0,gy1=min(r[0] for r in G),min(r[1] for r in G),max(r[3] for r in G); gx1=max(r[2] for r in G)
    for q in ((gx0-28,gy0-28,gx1+28,gy0),(gx0-28,gy0,gx0,gy1+14)): _d_kutu('UzakZemin',q[0],q[1],z-22,q[2],q[3],z-3,M['zem'],False,False)
    D['SIN']=(gx0,gy0,gx1,gy1); yield; D_CEVRE[ad](D,z,M,R); yield
    # ay: tek golgeli isik yandan, iki dolgu
    ox,oy=(gx0+gx1)/2,gy0; _d_isik('s','Ay_On',ox-7,gy0-9,z+1500,D_AY,D_AYR[ad],3000.,u.Rotator(0,-52,62),True,56.,30.,.45,4200.,40.)
    for i,x in enumerate((KP[0][2]-6,KP[0][2]+6)): _d_isik('s','CepheDolgu_%d'%i,x,gy0+1,z+430,60000.,D_AYR[ad],1500.,u.Rotator(0,-6,90),False,62.,20.,0.,3600.,40.)
    yan=[r for r in G if r[0]==gx0 and r[1]>=0]; r=max(yan,key=lambda r:r[3]-r[1]); _d_isik('s','Ay_Yan',gx0-5,(r[1]+r[3])/2,z+1200,D_AY,D_AYR[ad],2100.,u.Rotator(0,-62,0),True,58.,30.,.45,3600.,40.)
    yield; D_SUS[ad](z,M,R); yield
    for i,(sx,sy) in enumerate((((gx0+gx1)/2,gy0+4),((r[0]+r[2])/2,(r[1]+r[3])/2))):       # ruzgar: iceriden boguk
        w=_DS.spawn_actor_from_class(u.AmbientSound,u.Vector(sx*100,sy*100,z+350)); c=w.audio_component; q=u.SoundAttenuationSettings()
        for n,v in (('attenuation_shape_extents',u.Vector(500,0,0)),('falloff_distance',1700.),('enable_occlusion',True),('occlusion_volume_attenuation',.3)): q.set_editor_property(n,v)
        for n,v in (('sound',u.load_asset('/Game/Audio/Harita/Oku_Ruzgar')),('volume_multiplier',.45),('pitch_multiplier',.92+.1*i),('sound_class_override',u.load_asset('/Game/Mahzen/Audio/SC_Efekt')),('allow_spatialization',True),('override_attenuation',True),('attenuation_overrides',q)): c.set_editor_property(n,v)
        _d_et(w,'Ruzgar_%d'%i)
    dis_baslangic(D)
    # yurume agi + oda isareti (esya yeri yok)
    n=_DS.spawn_actor_from_class(u.NavMeshBoundsVolume,u.Vector((gx0+gx1)*50,(gy0+gy1)*50,z+80)); n.set_actor_scale3d(u.Vector((gx1-gx0)/2+.5,(gy1-gy0)/2+.5,2.0)); _d_et(n,'Nav')
    for i,r in enumerate(G):
        t=_DS.spawn_actor_from_class(u.TargetPoint,u.Vector((r[0]+r[2])*50,(r[1]+r[3])*50,z+60)); t.set_editor_property('tags',[u.Name('YHOda|Dış avlu')]); _d_et(t,'Oda_%d'%i)
    for a in _DS.get_all_level_actors():                                          # nav_ayar'in yalniz izgara kismi (muhur kismi oyunda C++ ile)
        if isinstance(a,u.RecastNavMesh):
            NL=[]
            for q in a.get_editor_property('nav_mesh_resolution_params'): q.set_editor_property('cell_size',7.); NL.append(q)
            a.modify(); a.set_editor_property('agent_radius',35.); a.set_editor_property('nav_mesh_resolution_params',NL)
    for a in _DS.get_all_level_actors():
        if a.get_actor_label().startswith('DIS_'): a.add_actor_world_offset(u.Vector(D['ox'],D['oy'],0),False,True)
    u.NavigationSystemV1.get_navigation_system(W.get_editor_world()).on_navigation_bounds_updated(n); u.SystemLibrary.execute_console_command(W.get_editor_world(),'RebuildNavigation')   # yoksa ag hic uretilmiyor
    print('DIS BITTI',ad,'aktor',sum(a.get_actor_label().startswith('DIS_') for a in _DS.get_all_level_actors()),'cephe',len(CEP),'cit',len(CIT),'model yok',sorted(_dyok))
D_AY=1300000.
FC='/Game/Fishermans_Cabin/Meshes/Foliage/'
D_AGAC=tuple('Tree/SM_Fir_Tree_0%d'%i for i in range(1,9))
_dm={}
def D_CAM(): return _dm.setdefault('c',ornek('MI_KK_Dis_Cam','Metal032',Ust=(.006,.008,.011),Alt=(.006,.008,.011),Serit=0.,Boyut=150.,Kir=.2,RozC=.35,Derin=.1))
def D_AH(): return _dm.setdefault('a',ornek('MI_KK_Dis_Kasa','Metal032',Ust=(.035,.033,.030),Alt=(.035,.033,.030),Serit=0.,Boyut=90.,Kir=1.2))
def D_PAS(): return _dm.setdefault('p',ornek('MI_KK_Dis_Pas','Metal032',Ust=(.11,.060,.030),Alt=(.11,.060,.030),Serit=0.,Boyut=120.,Kir=1.6,Boya=.7))
TEL=PH+'modular_chainlink_fence/modular_chainlink_fence/StaticMeshes/modular_chainlink_fence'
def D_CIT(ad,ek,c,a,b,yon,z,M,R):
    k=lambda n,p0,p1,q0,q1,w,m,**o: _d_kutu(n,*((p0,c-w,q0,p1,c+w,q1) if ek=='y' else (c-w,p0,q0,c+w,p1,q1)),m,**o)
    if ad in ('Karakol','Mezbaha'):
        k('CitAlt',a,b,z-14,z+42,.12,M['duv']); n=max(1,round((b-a)/1.86)); g=(b-a)/n
        for i in range(n): t=a+(i+.5)*g; _d_koy(TEL+'_double',*((t,c) if ek=='y' else (c,t)),z+42,0 if ek=='y' else 90,(g/1.91,1,1),'Tel',False)
        for i in range(n+1): t=a+i*g; _d_koy(TEL+'_post',*((t,c) if ek=='y' else (c,t)),z+36,0,1.,'Direk',False)
        e=k('CitEngel',a,b,z,z+420,.05,None); e.static_mesh_component.set_visibility(False); e.static_mesh_component.set_cast_shadow(False); e.set_actor_hidden_in_game(True)
    else:
        k('Duvar',a,b,z-14,z+215,.15,M['duv']); k('DuvarUst',a-.05,b+.05,z+215,z+226,.21,M['duv']); n=max(1,round((b-a)/3.2))
        for i in range(n+1): t=a+(b-a)*i/n; k('Ayak',t-.22,t+.22,z-14,z+240,.22,M['cep'])
        e=k('CitEngel',a,b,z+215,z+420,.05,None); e.static_mesh_component.set_visibility(False); e.static_mesh_component.set_cast_shadow(False); e.set_actor_hidden_in_game(True)
def _d_direk(x,y,z,yaw=0.,g=90000.,renk=(1.,.66,.34)):
    a=_d_koy(AS+'Lamppost_026',x,y,z-10,yaw,(.72,.72,.60),'Direk',True); a.static_mesh_component.set_material(0,D_AH()); a.static_mesh_component.set_material(1,D_AH()); s=math.radians(yaw); _d_isik('s','DirekIsik',x,y,z+430,g,renk,1100.,u.Rotator(0,-90,0),False,62.,18.,1.4)
def _d_kapi(x,y,z):                                                              # kapali buyuk demir kapi (dekor)
    for s,n in ((-1,'left'),(1,'right')): _d_koy(PH+'large_iron_gate/large_iron_gate/StaticMeshes/large_iron_gate_%s_door'%n,x+s*.73,y+.22,z,0,1.,'DemirKapi')
def _d_dal(R,z,x0,y0,x1,y1,n):
    for i in range(n): _d_koy(PH+'dry_branches_medium_01/dry_branches_medium_01/StaticMeshes/dry_branches_medium_01_'+R.choice('abc'),R.uniform(x0,x1),R.uniform(y0,y1),z,R.uniform(0,360),R.uniform(.8,1.4),'Dal',False)
def _d_ot(R,z,L,n,o=(.6,1.1)):
    for i in range(n): r=R.choice(L); _d_koy(FC+R.choice(('Grass/SM_Grass_0%d'%R.randint(1,7),'Grass/SM_Grass_0%d'%R.randint(1,7),'Bush/SM_Bush_0%d'%R.randint(1,9))),R.uniform(r[0],r[2]),R.uniform(r[1],r[3]),z-6,R.uniform(0,360),R.uniform(*o),'Ot',False,3000.)
CAR=PH+'covered_car/covered_car/StaticMeshes/covered_car'
def _d_araba(x,y,z,yaw):
    _d_koy(CAR,x,y,z+13,yaw,1.,'Araba'); 
def _s_karakol(z,M,R):
    _d_kapi(13.5,-11,z); _d_araba(2.2,-6.6,z,8.); _d_araba(20.5,-5.2,z,90.); _d_direk(-3.5,-9.2,z,0.); _d_direk(9.,-9.6,z,0.,60000.); _d_direk(-4.8,14.,z,90.,70000.)
    for x,y in ((23.8,-1.2),(24.6,-1.6),(24.1,-2.2)): _d_koy(PE+'Barrel_01/Barrel_01_1k/StaticMeshes/Barrel_01_1k',x,y,z,R.uniform(0,360))
    _d_sil('KirmiziTepe',8.6,-.45,z+300,z+318,.20,D_PAS()); _d_isik('p','TepeLamba',8.6,-.75,z+305,16000.,(1.,.05,.03),900.,hacim=2.)
    _d_ot(R,z,[(-5.8,1,-5,20),(-5.6,-10.8,24,-10.2),(1.2,1,1.8,8)],34); _d_dal(R,z,-5,-10,24,-1,10)
def _s_mezbaha(z,M,R):
    _d_kapi(14.7,-11,z); _d_direk(3.,-9.4,z,0.,60000.); _d_direk(-8.2,15.,z,90.,60000.); _d_direk(-3.5,35.8,z,0.,50000.)
    for x,y in ((21.,-8.6),(18.,-8.9)): _d_sil('Silo',x,y,z,z+640,2.4,D_PAS()); [ _d_sil('SiloHalka',x,y,z+q,z+q+6,2.46,D_AH()) for q in (90,250,410,570)]
    for i in range(3):                                                             # hayvan agili bolmeleri (gecis yani acik)
        y=2.5+i*5.2
        for q in (45,85,125): _d_kutu('AgilTahta',-8.7,y-.04,z+q-7,-4.6,y+.04,z+q+7,D_PAS())
        for x in (-8.6,-6.6,-4.7): _d_kutu('AgilDirek',x-.07,y-.07,z-5,x+.07,y+.07,z+140,D_AH())
    _d_kutu('Yalak',-8.5,5.,z,-7.6,6.8,z+48,M['duv']); _d_ot(R,z,[(-8.8,.5,-8,19),(-8.8,-10.8,22,-10.2)],22); _d_dal(R,z,-8,-10,-1,18,10); _d_isik('p','KanKirmizi',-4.2,25.,z+260,9000.,(1.,.10,.05),800.,hacim=2.2)
def _s_okul(z,M,R):
    _d_kapi(12.,-12,z); _d_direk(4.,-10.4,z,0.,60000.); _d_direk(-6.8,8.,z,90.,55000.)
    X,Y=-4.4,-6.; p=D_PAS()                                                        # salincak
    for x in (X-1.7,X+1.7):
        for s in (-1,1): a=_d_kutu('SalAyak',x-.035,Y-.035,z,x+.035,Y+.035,z+236,p); a.set_actor_rotation(u.Rotator(s*14,0,0),False); a.add_actor_world_offset(u.Vector(0,s*28,-4),False,False)
    _d_kutu('SalUst',X-1.8,Y-.04,z+226,X+1.8,Y+.04,z+234,p)
    for x,q in ((X-.8,0),(X+.8,9)):
        for s in (-.22,.22): a=_d_kutu('SalZincir',x+s-.008,Y-.008,z+52,x+s+.008,Y+.008,z+228,D_AH(),False)
        _d_kutu('SalOturak',x-.27,Y-.12,z+48,x+.27,Y+.12,z+52,D_AH())
    _d_sil('Bayrak',18.,-6.5,z,z+760,.09,D_AH()); _d_kutu('BayrakTaban',17.5,-7.,z-5,18.5,-6.,z+26,M['duv'])
    for x,y,w in ((22.,-3.4,0),(7.,-9.8,0)): _d_koy(PE+'wooden_picnic_table/wooden_picnic_table_1k/StaticMeshes/wooden_picnic_table_1k',x,y,z,w)
    _d_koy(FC+'Tree/SM_Fir_Tree_03',-5.6,3.4,z-20,40,.8,'Agac',False); _d_kutu('AgacGovde',-5.8,3.2,z,-5.4,3.6,z+250,None).set_actor_hidden_in_game(True)
    _d_ot(R,z,[(-7.8,-11.5,25,-10.8),(-7.7,1,-6.5,11),(-7.,-9,8,-1),(16,-9,25,-2)],70); _d_dal(R,z,-7,-11,25,-1,16)
def _s_otel(z,M,R):
    _d_kapi(20.,-13,z); _d_direk(13.,-10.,z,0.,60000.); _d_direk(27.,-10.,z,0.,60000.); _d_direk(-5.8,12.,z,90.,55000.)
    a=_DS.spawn_actor_from_object(u.load_asset(PH+'horse_statue_01/horse_statue_01/SkeletalMeshes/horse_statue_01'),u.Vector(600,-700,z+70),u.Rotator(0,0,30)); o,e=a.get_actor_bounds(False); a.set_actor_scale3d(u.Vector(*(90./max(e.z,1),)*3)); _d_et(a,'Heykel'); _d_kutu('HeykelTaban',5.4,-7.6,z-5,6.6,-6.4,z+70,M['duv'])
    _d_sil('Havuz',6.,-7.,z-10,z+34,5.6,M['duv']); _d_sil('HavuzBuz',6.,-7.,z-8,z+36,5.0,D_CAM())
    for i,x in enumerate((17.2,22.8)): _d_kutu('Saksi',x-.4,-1.6,z,x+.4,-.8,z+55,M['duv']); _d_koy(FC+'Bush/SM_Bush_0%d'%(3+i),x,-1.2,z+48,i*70,.7,'Saksida',False)
    t=_DS.spawn_actor_from_class(u.TextRenderActor,u.Vector(2000,-24,z+338),u.Rotator(0,0,-90)); c=t.text_render; c.set_text('OTEL'); c.set_world_size(120.); c.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER); c.set_text_render_color(u.Color(r=255,g=40,b=25,a=255)); _d_et(t,'Tabela'); _d_isik('p','TabelaIsik',20.,-1.2,z+360,14000.,(1.,.09,.05),950.,hacim=2.)
    _d_dal(R,z,-6,-12,31,-2,8)
    for i in range(16): r=R.choice(((-6.5,-12.7,31,-12),(-6.8,0,-6.2,22),(-6,-1.2,14,-.5))); b=R.uniform(.8,2.2); a=_DS.spawn_actor_from_object(u.load_asset('/Engine/BasicShapes/Sphere'),u.Vector(R.uniform(r[0],r[2])*100,R.uniform(r[1],r[3])*100,z-6)); a.set_actor_scale3d(u.Vector(b,b*.8,.45)); a.static_mesh_component.set_material(0,M['zem']); a.static_mesh_component.set_collision_profile_name('NoCollision'); _d_et(a,'KarYigini')
D_SUS={'Karakol':_s_karakol,'Mezbaha':_s_mezbaha,'YatiliOkul':_s_okul,'Otel':_s_otel}

def dis(ad,son=None,bekle=1.2):
    """dis_adim'i kare kare yurutur; golgelendirici derlemesi bitmeden ilerlemez"""
    import traceback
    LS=u.get_editor_subsystem(u.LevelEditorSubsystem); LS.editor_set_viewport_realtime(False); g=dis_adim(ad); k=dict(t=0.,n=0)
    def f(dt):
        if g.gi_running or k.get('m'): return                                                         # varlik uretimi ic kare isletiyor
        k['t']+=dt
        if k['t']<(bekle if k['n']<4 else .15): return
        k['t']=0.; k['n']+=1
        try: next(g)
        except StopIteration:
            if EL.k:
                k['m']=1
                try: EL.bosalt(2)
                finally: k['m']=0
                return                                              # malzeme kayitlari sona, ikiserli
            LS.editor_set_viewport_realtime(True)
            u.unregister_slate_post_tick_callback(globals()['_da'])
            if son: son()
        except Exception: u.unregister_slate_post_tick_callback(globals()['_da']); print('DIS HATA',traceback.format_exc()[-1500:]); print('SINA BITTI hata')
    globals()['_da']=u.register_slate_post_tick_callback(f)
