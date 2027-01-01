# Mimari ayrinti + daginiklik + eskitme (29.12 gece). sinema'dan SONRA exec edilir.
# Supurgelik, pervaz, kiris, sutunce, radyator, menfez, elektrik borusu, havalandirma, moloz, kagit, cop, akinti izi, kapi cesitleri, esya kiri.
MK=KL+'/Mesh'; _GP=u.GeometryScript_Primitives; _GO=u.GeometryScriptPrimitiveOptions
def _asset(ad,uret,sert=True):
    y=MK+'/'+ad
    if EL.does_asset_exist(y): return u.load_asset(y)
    m=u.DynamicMesh(); r=random.Random(sum(map(ord,ad))); uret(m,r)
    if sert: u.GeometryScript_Normals.set_per_face_normals(m)
    else: u.GeometryScript_Normals.recompute_normals(m,u.GeometryScriptCalculateNormalsOptions())
    o=u.GeometryScriptCreateNewStaticMeshAssetOptions(); o.set_editor_property('enable_collision',False); o.set_editor_property('enable_nanite',False)
    q=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(m,y,o); a=q[0] if isinstance(q,tuple) else q; EL.save_loaded_asset(a); return a
def _T(x,y,z,p=0,yw=0,r=0,o=1.): return u.Transform(u.Vector(x,y,z),u.Rotator(r,p,yw),u.Vector(o,o,o))
def _moloz(m,r):
    for i in range(95):
        b=abs(r.gauss(0,1)); y=min(46,1.5+b*13); s=max(.5,r.expovariate(.55))*(1.25 if y<16 else .7); s=min(s,7.5)
        _GP.append_box(m,_GO(),_T(r.gauss(0,27),y,s*.10,r.uniform(-16,16),r.uniform(0,360),r.uniform(-16,16)),s*r.uniform(.7,1.6),s*r.uniform(.6,1.1),s*r.uniform(.22,.5))
def _komur(m,r):                                                                   # komur yigini: koni bicimli, iri ve ufak parcalar
    for i in range(620):
        t=r.random()**.62; a=r.uniform(0,6.283); R=118*t; h=78*(1-t)**.85*(.9+.2*math.sin(a*3+1)); s=r.uniform(7,19)*(1.15 if t>.55 else 1)
        _GP.append_box(m,_GO(),_T(R*math.cos(a),R*math.sin(a),h+r.uniform(-7,4)-s*.3,r.uniform(-70,70),r.uniform(0,360),r.uniform(-70,70)),s*r.uniform(.7,1.3),s*r.uniform(.6,1.),s*r.uniform(.5,.9))
    for i in range(70):
        a=r.uniform(0,6.283); R=r.uniform(112,165); s=r.uniform(3,8); _GP.append_box(m,_GO(),_T(R*math.cos(a),R*math.sin(a),-s*.1,r.uniform(-30,30),r.uniform(0,360),r.uniform(-30,30)),s,s*.8,s*.7)
def _kagitlar(m,r):
    for i in range(r.randint(5,8)):
        t=u.DynamicMesh(); _GP.append_rectangle_xy(t,_GO(),u.Transform(),21,29.7,6,8); w=u.GeometryScriptMathWarpOptions(); w.set_editor_property('magnitude',r.uniform(.3,1.3)); w.set_editor_property('frequency',r.uniform(.03,.10)); w.set_editor_property('frequency_shift',r.uniform(0,6))
        u.GeometryScript_MeshDeformers.apply_math_warp_to_mesh(t,u.Transform(),u.GeometryScriptMathWarpType.SIN_WAVE1D,w)
        u.GeometryScript_MeshEdits.append_mesh(m,t,_T(r.gauss(0,34),r.gauss(0,26),1.4+i*.12,0,r.uniform(0,360)))
def _carsaf(m,r):
    N,H=40,30; _GP.append_rectangle_xy(m,_GO(),u.Transform(),100,100,N,H); v=u.GeometryScript_MeshQueries.get_all_vertex_positions(m,False); v=v[0] if isinstance(v,tuple) and not isinstance(v[0],u.DynamicMesh) else v[1]
    L=u.GeometryScript_List.convert_vector_list_to_array(v); f=[r.uniform(0,6) for _ in range(4)]; O=[]
    for p in L:
        t=(50-p.y)/100; g=.25+.75*t; y=(math.sin(p.x*.21+f[0]+t*.8)*3.2+math.sin(p.x*.47+f[1])*1.4+math.sin(p.x*.09+f[2]+t*1.7)*3.)*g; alt=(math.sin(p.x*.12+f[3])*2.2+(p.x/50)*2.)*t; O.append(u.Vector(p.x*(1-.05*t),y,p.y+alt))
    u.GeometryScript_MeshEdits.set_all_mesh_vertex_positions(m,u.GeometryScript_List.convert_array_to_vector_list(O))
def _radyator(m,r):
    for i in range(15):
        x=-42+i*6
        for y in (5.5,11.5): _GP.append_cylinder(m,_GO(),_T(x,y,15),2.1,54,10)
        for z in (15,64): _GP.append_box(m,_GO(),_T(x,8.5,z),5.2,9.5,6)
    for z in (18,67): _GP.append_cylinder(m,_GO(),u.Transform(u.Vector(-48,8.5,z),u.Rotator(0,-90,0),u.Vector(1,1,1)),1.7,96,10)
    for x in (-36,36): _GP.append_box(m,_GO(),_T(x,8.5,0),4,8,16)
    _GP.append_cylinder(m,_GO(),_T(48,8.5,0),1.4,20,10); _GP.append_cylinder(m,_GO(),_T(48,8.5,16),2.6,6,10)
def _anahtar(m,r):
    _GP.append_box(m,_GO(),_T(0,1.4,-6),8.5,2.8,12); _GP.append_box(m,_GO(),_T(0,3.1,-3),4.2,.9,6); _GP.append_cylinder(m,_GO(),_T(0,1.5,5.5),1.1,154,10)
    for z in (45,100,145): _GP.append_box(m,_GO(),_T(0,1.2,z),5,2.6,1.8)
KAPI_HLSL=r'''
float3 c=Renk; float3 o=Orm; float l=dot(c,float3(.3,.59,.11));
float3 ah=c*float3(.62,.56,.50); float g1=G.fbm(UV*float2(9,9)+Tohum,5); float g2=G.fbm(UV*float2(60,14)+Tohum,3); float3 a=lerp(ah*Tint*2.0,Tint*(.55+1.5*l),Boya); float R=lerp(o.g,.62,Boya);
float d=g1+.12*(g2-.5)-lerp(.80,.56,Dokul); float m=smoothstep(0,.014,d)*Boya; float3 alt=lerp(ah*.55,float3(.085,.034,.014)*(.5+1.4*g2),Pas); a*=1-.45*exp(-pow(d/.012,2))*Boya; a=lerp(a,alt,m); R=lerp(R,.90,m);
float k=smoothstep(.44,.72,G.fbm(UV*float2(5,3)+Tohum+7,5)); a*=lerp(1,float3(.42,.37,.29),k*.7); float ak=smoothstep(.56,.72,G.fbm(float2(UV.x*70,UV.y*2.4)+Tohum,4)); a*=lerp(1,float3(.40,.30,.20),ak*.55); a*=.72+.5*G.fbm(UV*34+3,3); Rough=clamp(R+.12*k,.28,.95); return a;'''
ORTU_HLSL=r'''
float3 n=abs(N); float2 h=n.z>n.x&&n.z>n.y?P.xy:(n.x>n.y?float2(P.y+91,P.z):P.xz); bool ust=N.z>.6; float t=frac(dot(Ob,float3(.0137,.0211,.0093)));
float a=G.fbm(h/21.0+t*40,5); float b=G.fbm(h/3.1+t*17,3); float k=smoothstep(.40,.70,a+.16*(b-.5)); float ak=ust?0:smoothstep(.54,.72,G.fbm(float2(h.x/2.6,h.y/46.0)+t*9,4)); float nk=smoothstep(.62,.70,b)*smoothstep(.45,.6,a);
float3 r=lerp(float3(.80,.76,.68),float3(.44,.37,.27),k); r*=lerp(1,float3(.52,.42,.30),ak*.75); r*=1-.45*nk; return lerp(float3(1,1,1),r,Guc)*Ton;'''
def _cust(m,kod,G_,cik,oz=()):
    ML.delete_all_material_expressions(m); cu=ML.create_material_expression(m,u.MaterialExpressionCustom,-300,0); I=[]; E=[]
    for i,(ad,cls,oz1) in enumerate(G_):
        e=ML.create_material_expression(m,cls,-900,i*140)
        for q,v in oz1.items(): e.set_editor_property(q,v)
        k=u.CustomInput(); k.set_editor_property('input_name',ad); I.append(k); E.append((ad,e))
    cu.set_editor_property('inputs',I); cu.set_editor_property('code',GUR+kod); cu.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3); o=[]
    for ad in oz: w=u.CustomOutput(); w.set_editor_property('output_name',ad); w.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1); o.append(w)
    cu.set_editor_property('additional_outputs',o); ok=[ML.connect_material_expressions(e,'',cu,ad) for ad,e in E]+[ML.connect_material_property(cu,c,p) for c,p in cik]; return all(ok)
def detay_malzeme():
    W='/Game/Fab/Wooden_Door/Door_Door_'; ST=u.MaterialSamplerType; m=_mat('M_KK_Kapi'); sk=lambda ad,v:(ad,u.MaterialExpressionScalarParameter,dict(parameter_name=ad,default_value=v)); orm=u.load_asset(W+'OcclusionRoughnessMetallic')
    ok=_cust(m,KAPI_HLSL,[('UV',u.MaterialExpressionTextureCoordinate,{}),('Renk',u.MaterialExpressionTextureSample,dict(texture=u.load_asset(W+'BaseColor'),sampler_type=ST.SAMPLERTYPE_VIRTUAL_COLOR)),('Orm',u.MaterialExpressionTextureSample,dict(texture=orm,sampler_type=ST.SAMPLERTYPE_COLOR if orm.get_editor_property('srgb') else ST.SAMPLERTYPE_MASKS if 'MASKS' in str(orm.get_editor_property('compression_settings')) else ST.SAMPLERTYPE_LINEAR_COLOR)),sk('Boya',1.),sk('Dokul',.5),sk('Pas',1.),sk('Tohum',0.),('Tint',u.MaterialExpressionVectorParameter,dict(parameter_name='Tint',default_value=u.LinearColor(.1,.12,.1,1)))],[('',u.MaterialProperty.MP_BASE_COLOR),('Rough',u.MaterialProperty.MP_ROUGHNESS)],('Rough',))
    t=ML.create_material_expression(m,u.MaterialExpressionTextureSample,-300,500); t.set_editor_property('texture',u.load_asset(W+'Normal')); t.set_editor_property('sampler_type',ST.SAMPLERTYPE_NORMAL if 'NORMALMAP' in str(u.load_asset(W+'Normal').get_editor_property('compression_settings')) else ST.SAMPLERTYPE_LINEAR_COLOR); ML.connect_material_property(t,'RGB',u.MaterialProperty.MP_NORMAL)
    ML.recompile_material(m); EL.save_loaded_asset(m); print('MALZEME kapi',ok,ML.get_statistics(m).num_pixel_shader_instructions)
    m=_mat('M_KK_Ortu'); m.set_editor_property('blend_mode',u.BlendMode.BLEND_MODULATE); m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    ok=_cust(m,ORTU_HLSL,[('P',u.MaterialExpressionWorldPosition,{}),('N',u.MaterialExpressionVertexNormalWS,{}),('Ob',u.MaterialExpressionObjectPositionWS,{}),sk('Guc',.85),sk('Ton',1.)],[('',u.MaterialProperty.MP_EMISSIVE_COLOR)]); ML.recompile_material(m); EL.save_loaded_asset(m); print('MALZEME ortu',ok,ML.get_statistics(m).num_pixel_shader_instructions)
def _kapimi(ad,tint,**k):
    y=KL+'/MI_KK_Kapi_'+ad; mi=u.load_asset(y) if EL.does_asset_exist(y) else u.AssetToolsHelpers.get_asset_tools().create_asset('MI_KK_Kapi_'+ad,KL,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    ML.set_material_instance_parent(mi,u.load_asset(KL+'/M_KK_Kapi')); ML.set_material_instance_vector_parameter_value(mi,'Tint',u.LinearColor(*tint,1))
    for q,v in k.items(): ML.set_material_instance_scalar_parameter_value(mi,q,v)
    ML.update_material_instance(mi); EL.save_loaded_asset(mi); return mi
AD_='/Game/PolyHaven/Harita/modular_airduct_rectangular_01/modular_airduct_rectangular_01/StaticMeshes/modular_airduct_rectangular_01_'
class Detay:
    PPV=dict(color_contrast=1.05,film_toe=.42,color_saturation=.72); DKAPI=((.10,.12,.10),.55); KANAL=(); RADYATOR=True; SUPUR=('MI_KK_Supur','Metal032',(.028,.030,.027)); COP=('T:trashbag','T:can_rusted','T:metal_trash_can'); KAGIT=1.
    def kutu(s,ad,x0,y0,z0,x1,y1,z1,m,kl='Yapi'):
        a=super().kutu(ad,x0,y0,z0,x1,y1,z1,m,kl)
        if ad.startswith('Duvar_'):
            if not hasattr(s,'_dv'): s._dv=[]
            s._dv.append((x0,y0,x1,y1,z0,z1))
        return a
    # --- yer bulma ---
    def _engel(s):
        s._en=[]
        for a in s.akt:
            ad=a.get_actor_label()
            if isinstance(a,(u.Light,u.TextRenderActor)) or ad.startswith(('KK_Duvar_','KK_Kaplama_','KK_Zemin_','KK_Tavan_','KK_Kapi_')): continue
            o,e=a.get_actor_bounds(False); s._en.append(((o.x-e.x-s.ox)/100,(o.y-e.y-s.oy)/100,(o.x+e.x-s.ox)/100,(o.y+e.y-s.oy)/100,o.z-e.z,o.z+e.z))
        s._en+=[(x0,y0,x1,y1,kz,kz+215) for kz,x0,y0,x1,y1,k in s.kn]                  # kapi onu (bp_kapi'nin tetik kutusu sinirlari sisiriyor)
    def _bos(s,x0,y0,x1,y1,z0,z1): return not any(x0<q[2] and x1>q[0] and y0<q[3] and y1>q[1] and z0<q[5] and z1>q[4] for q in s._en)
    def _yer2(s,oda,d,t,w,der,z0,z1,duvar=True):
        """duvar boyunca t konumu (m, sol koseden): bos ve arkasi duvarsa (merkez x,y duvar yuzunde, yaw) doner"""
        r=s.O[oda]; z=Z[s.K[oda]]; X=d in 'KG'; U=r[2]-r[0] if X else r[3]-r[1]
        if t-w/2<.12 or t+w/2>U-.12: return
        c={'K':r[1],'G':r[3],'B':r[0],'D':r[2]}[d]; i=1 if d in 'KB' else -1; f=c+i*KL2; b=(r[0] if X else r[1])+t; q=(b-w/2,min(f,f+i*der),b+w/2,max(f,f+i*der)); q=q if X else (q[1],q[0],q[3],q[2])
        if duvar:
            for v in (b-w/2,b,b+w/2):
                for zz in (z0+1,(z0+z1)/2,z1-1):
                    px,py=(v,c) if X else (c,v)
                    if not any(k[0]-.01<=px<=k[2]+.01 and k[1]-.01<=py<=k[3]+.01 and k[4]<=z+zz<=k[5] for k in s._dv): return
        if not s._bos(q[0],q[1],q[2],q[3],z+z0,z+z1): return
        return ((b,f) if X else (f,b)),{'K':0,'G':180,'B':-90,'D':90}[d],q
    def _koy2(s,ad,oda,me,p,yaw,z,m=None,ol=(1,1,1),golge=True,kat=False):
        a=S.spawn_actor_from_object(me,s.p(p[0],p[1],Z[s.K[oda]]+z),u.Rotator(0,0,yaw)); a.set_actor_scale3d(u.Vector(*ol)); c=a.static_mesh_component
        if m:
            for i in range(max(1,c.get_num_materials())): c.set_material(i,m)
        c.set_collision_profile_name('NoCollision'); c.set_cast_shadow(golge); s.kayit(a,ad+'_'+oda,'Ayrinti/'+oda); s.say[ad]=s.say.get(ad,0)+1; return a
    def _engelekle(s,q,oda,z0,z1): z=Z[s.K[oda]]; s._en.append((*q,z+z0,z+z1))
    def _dene(s,oda,n,w,der,z0,z1,kapidan=0.):
        """rastgele n dener, bulursa doner"""
        r=s.O[oda]
        for _ in range(n):
            d=s.rs.choice('KGBD'); U=(r[2]-r[0]) if d in 'KG' else (r[3]-r[1]); q=s._yer2(oda,d,s.rs.uniform(.15+w/2,max(.2+w/2,U-.15-w/2)),w,der,z0,z1)
            if q: return q
    def ayrinti(s):
        s.say={}; s._engel(); kup=s.kup; R=s.rs; sp=ornek(s.SUPUR[0],s.SUPUR[1],Ust=s.SUPUR[2],Alt=s.SUPUR[2],Serit=0.,Boyut=110.,Kir=1.1,Leke=.8,Derin=.6); siva=ornek('MI_KK_SivaMoloz','Concrete034',Ust=(.105,.095,.078),Alt=(.105,.095,.078),Serit=0.,Boyut=60.,Kir=.4,Leke=0.,Derin=.6,Boya=.6); kg=[ornek('MI_KK_YerKagit%d'%i,'Plaster002',Ust=c,Alt=c,Serit=0.,Boyut=40.,Kir=.9,Leke=0.,Derin=.2,Boya=1.) for i,c in enumerate(((.30,.27,.20),(.22,.19,.13)))]
        for m in kg: m.get_editor_property('base_property_overrides')
        me=lambda ad,f,sert=True: _asset(ad,f,sert); ML_=[me('SM_KK_Moloz%d'%i,_moloz) for i in range(4)]; KG_=[me('SM_KK_Kagit%d'%i,_kagitlar,False) for i in range(3)]; rad=me('SM_KK_Radyator',_radyator); an=me('SM_KK_Anahtar',_anahtar); boya=ornek('MI_KK_Radyator','Metal032',Ust=(.16,.155,.125),Alt=(.16,.155,.125),Serit=0.,Boyut=80.,Kir=1.2,Leke=.8,Derin=.5,Boya=1.)
        # supurgelik + tavan pervazi: her duvar parcasinin iki yuzu
        taban=set(Z[k] for k in s.katlar); tavan=set(v+YUK for v in taban)
        for x0,y0,x1,y1,z0,z1 in list(s._dv):
            X=x1-x0>y1-y0; bod=any(abs(Z[k]-z0)<150 and k in s.BODRUM for k in s.katlar if Z[k]<=z0+1 and z0<Z[k]+YUK)
            for var,h0,h1,d in ((z0 in taban and not bod,z0,z0+11,.016),(z1 in tavan,z1-7,z1,.028)):
                if not var: continue
                q=(x0,y0-d,x1,y1+d) if X else (x0-d,y0,x1+d,y1); a=super().kutu('Pervaz',q[0],q[1],h0,q[2],q[3],h1,sp,'Ayrinti/Pervaz'); a.static_mesh_component.set_collision_profile_name('NoCollision'); a.static_mesh_component.set_cast_shadow(False); s.say['pervaz']=s.say.get('pervaz',0)+1
        for oda,r in s.O.items():
            if oda.startswith(('Merdiven','Asans')): continue
            z=Z[s.K[oda]]; w,h=r[2]-r[0],r[3]-r[1]; kor=oda.startswith('K '); bod=s.K[oda] in s.BODRUM; X=w>=h; U=max(w,h); cev=2*(w+h)
            if kor:                                                                # kiris + sutunce
                n=max(1,round(U/6.5))
                for f in [i/n for i in range(1,n)]+[(4*i+k)/(4*n) for i in range(n) for k in (1,3)]:
                    c=(r[0]+w*f) if X else (r[1]+h*f); q=(c-.11,r[1]+KL2,c+.11,r[3]-KL2) if X else (r[0]+KL2,c-.11,r[2]-KL2,c+.11)
                    a=super().kutu('Kiris',q[0],q[1],z+YUK-15,q[2],q[3],z+YUK,s.M['bodrum'] if bod else s.M['tavan'],'Ayrinti/'+oda); a.static_mesh_component.set_collision_profile_name('NoCollision'); s.say['kiris']=s.say.get('kiris',0)+1
                    if bod: continue
                    for d in ('KG' if X else 'BD'):
                        k=s._yer2(oda,d,U*f,.24,.05,0,YUK-16)
                        if k: q=k[2]; a=super().kutu('Sutunce',q[0],q[1],z,q[2],q[3],z+YUK-15,s.M['duvar'],'Ayrinti/'+oda); a.static_mesh_component.set_collision_profile_name('NoCollision'); s._engelekle(q,oda,0,YUK); s.say['sutunce']=s.say.get('sutunce',0)+1
            if (kor and s.K[oda] in s.KANAL) or oda in s.KANAL:                      # havalandirma kanali
                o=.6; m=u.load_asset(AD_+'double_01'); b=m.get_bounding_box(); L=1.2*o; n=int((U-.6)/L)
                for i in range(n):
                    c=(r[0] if X else r[1])+.3+L*(i+.5); q=(c,r[3]-.42) if X else (r[2]-.42,c); yw=90 if X else 0; a=S.spawn_actor_from_object(m,u.Vector(0,0,0),u.Rotator(0,0,yw)); a.set_actor_scale3d(u.Vector(o,o,o)); v,e=a.get_actor_bounds(False); p=s.p(q[0],q[1],z+YUK-4-e.z); a.set_actor_location(p-v,False,False); a.static_mesh_component.set_collision_profile_name('NoCollision'); s.kayit(a,'Kanal_'+oda,'Ayrinti/'+oda); s.say['kanal']=s.say.get('kanal',0)+1
            if s.RADYATOR and not bod and (not kor or U>12):
                for _ in range(1 if w*h<70 else 2):
                    k=s._dene(oda,30,1.1,.17,0,95)
                    if k: s._koy2('Radyator',oda,rad,k[0],k[1],0,boya); s._engelekle(k[2],oda,0,95)
            for _ in range(1+(w*h>90)):                                             # menfez
                k=s._dene(oda,25,.5,.07,222,262)
                if k:
                    a=s._koy2('Menfez',oda,u.load_asset(AD_+('vent_01' if R.random()<.6 else 'vent_closed_01')),k[0],k[1]+180,0,ol=(.8,.8,.8)); v,e=a.get_actor_bounds(False); q=k[2]; a.set_actor_location(a.get_actor_location()+s.p((q[0]+q[2])/2,(q[1]+q[3])/2,z+242)-v,False,False); s._engelekle(q,oda,222,262)
            # moloz: dokulen sivanin dibine; cop ve kagit kose/duvar dibine
            for _ in range(int(cev/(3.2 if bod or kor else 4.2))):
                k=s._dene(oda,12,.7,.30,0,6)
                if k: o=R.uniform(.7,1.35); s._koy2('Moloz',oda,R.choice(ML_),k[0],k[1],0,siva,(o,o,o),False)
            for _ in range(round(w*h/28*s.KAGIT)):
                x,y=R.uniform(r[0]+.5,r[2]-.5),R.uniform(r[1]+.5,r[3]-.5)
                if s._bos(x-.4,y-.4,x+.4,y+.4,z,z+8): s._koy2('Kagit',oda,R.choice(KG_),(x,y),R.uniform(0,360),0,R.choice(kg),golge=False)
            for _ in range(1+(cev>40)):
                k=s._dene(oda,14,.62,.62,0,95)
                if k and any(kz==z and k[2][0]<x1+.45 and k[2][2]>x0-.45 and k[2][1]<y1+.45 and k[2][3]>y0-.45 for kz,x0,y0,x1,y1,_k in s.kn): k=None   # kapi kanadinin acilma alani
                if k and R.random()<.8:
                    y=R.choice(s.COP); q=k[2]
                    try: s._yer(oda,'Cop',s.mesh(y),R.uniform(0,360),1.,(q[0]+q[2])/2,(q[1]+q[3])/2,z,False,True); s._engelekle(q,oda,0,95); s.say['cop']=s.say.get('cop',0)+1
                    except Exception as ex: s.uyari.append('cop %s %s'%(y,str(ex)[:60]))
            for _ in range(int(cev/9)):                                             # tavandan suzulen akinti izi
                g=R.uniform(.9,1.9); k=s._dene(oda,10,g,.03,150,268)
                if k:
                    m=u.load_asset('/Game/AmbientCG/%s/MI_%s'%((R.choice(('Leaking004','Leaking005','Leaking007','Leaking012A','Leaking014B')),)*2)); H=R.uniform(150,250); a=S.spawn_actor_from_class(u.DecalActor,s.p(k[0][0],k[0][1],z+YUK-H/2-6),u.Rotator(0,0,k[1]-90)); c=a.decal; c.set_decal_material(m); c.set_editor_property('decal_size',u.Vector(9,g*50,H/2)); c.set_editor_property('fade_screen_size',.02); s.kayit(a,'Akinti_'+oda,'Ayrinti/'+oda); s.say['akinti']=s.say.get('akinti',0)+1
        # kapi yanlarinda anahtar + boru
        for kz,x0,y0,x1,y1,k in s.kn:
            X=(x1-x0)<(y1-y0); cx,cy=(x0+x1)/2,(y0+y1)/2
            for oda in k.split('/'):
                if oda not in s.O or oda.startswith(('Merdiven','Asans')) : continue
                r=s.O[oda]; d=('K' if abs(cy-r[1])<.05 else 'G') if X else ('B' if abs(cx-r[0])<.05 else 'D')
                for yn in R.sample((.8,-.8),2)+R.sample((1.0,-1.0),2)+[1.25,-1.25]:
                    q=s._yer2(oda,d,(cx-r[0] if X else cy-r[1])+yn,.12,.05,112,276)
                    if q: s._koy2('Anahtar',oda,an,q[0],q[1],122,sp); s._engelekle(q[2],oda,110,280); break
        print('AYRINTI',s.say)
    def _cap(s):
        """asili carsaf/perde levhalarini kivrimli kumasa cevirir"""
        n=0; L=[_asset('SM_KK_Carsaf%d'%i,_carsaf,False) for i in range(3)]
        for a in list(s.akt):
            ad=a.get_actor_label()
            if not isinstance(a,u.StaticMeshActor) or not (ad.endswith('_Carsaf') or ad.endswith('_Perde')): continue
            o,e=a.get_actor_bounds(False); X=e.x>e.y; m=a.static_mesh_component.get_material(0); b=S.spawn_actor_from_object(L[n%3],o,u.Rotator(0,0,0 if X else 90)); b.set_actor_scale3d(u.Vector(max(e.x,e.y)/50,1.,e.z/50)); c=b.static_mesh_component; c.set_material(0,s._kumas(m)); c.set_collision_profile_name('NoCollision'); s.akt.remove(a); S.destroy_actor(a); b.set_actor_label(ad); b.set_folder_path('Karakol/Esya/Kumas'); s.akt.append(b); n+=1
        print('KUMAS',n)
    def _kumas(s,m):
        y=KL+'/MI_KK_AsiliKumas'; k=ornek('MI_KK_AsiliKumas','Carpet016',Ust=(.17,.165,.15),Alt=(.17,.165,.15),Serit=0.,Boyut=45.,Kir=1.2,Leke=.55,Derin=.6,Boya=1.); o=k.get_editor_property('base_property_overrides'); o.set_editor_property('override_two_sided',True); o.set_editor_property('two_sided',True); k.set_editor_property('base_property_overrides',o); ML.update_material_instance(k); EL.save_loaded_asset(k); return k
    def _eskit(s):
        """temiz duran hazir modellere carpan kir ortusu"""
        o=u.load_asset(KL+'/M_KK_Ortu'); n=0
        for a in s.akt:
            if not isinstance(a,u.StaticMeshActor) or not a.static_mesh_component.static_mesh or '/Esya/' not in str(a.get_folder_path())+'/': continue
            c=a.static_mesh_component; L=[m for m in c.get_materials() if m]
            if not L or all(m.get_name().startswith(('MI_KK','M_KK')) for m in L) or any(m.get_blend_mode() in (u.BlendMode.BLEND_TRANSLUCENT,u.BlendMode.BLEND_ADDITIVE) for m in L): continue
            _,e=a.get_actor_bounds(False)
            if max(e.x,e.y,e.z)<9: continue
            c.set_overlay_material(o); c.set_overlay_material_max_draw_distance(2200.); n+=1
        print('ESKITILEN',n)
    def kur(s):
        super().kur(); s.ayrinti(); s._cap(); s._eskit(); K=[_kapimi(type(s).__name__[:-1]+str(i),s.DKAPI[0],Boya=s.DKAPI[1],Dokul=d,Tohum=float(i*7),Pas=s.DKAPI[2]) for i,d in enumerate((.35,.55,.75))]
        for a in s.akt:
            ad=a.get_actor_label()
            if ad.startswith('KK_Kapi_'):
                for c in a.get_components_by_class(u.StaticMeshComponent):
                    if c.get_name().startswith('kap'): a.modify(); c.modify(); c.set_material(0,s.rs.choice(K))
            elif ad.startswith(('KK_Zemin_','KK_Tavan_')) and ad[9:] in s.O:
                r=s.O[ad[9:]]; v=[s.ox+r[0]*100+7,s.oy+r[1]*100+7,s.ox+r[2]*100-7,s.oy+r[3]*100-7]
                if ad[9:].startswith('K '):
                    if r[2]-r[0]>r[3]-r[1]: v[0]-=90000; v[2]+=90000
                    else: v[1]-=90000; v[3]+=90000
                a.modify(); c=a.static_mesh_component; c.modify(); [c.set_default_custom_primitive_data_float(i,q) for i,q in enumerate(v)]
class Karakol4(Detay,Karakol3): DKAPI=((.105,.125,.105),1.,1.); KANAL=('Bodrum','Garaj'); DOLG=8.
class Mezbaha4(Detay,Mezbaha3): DKAPI=((.23,.235,.21),1.,1.); KANAL=tuple(Z)+('Zemin','Zemin kat','Kesim salonu','Soğuk depo'); RADYATOR=False; KAGIT=.35; DOLG=6.
class Okul4(Detay,Okul3): DKAPI=((.23,.215,.155),1.,0.); KANAL=('Mutfak',); DOLG=7.5; KAGIT=1.3
class Otel4(Detay,Otel3): DKAPI=((.50,.36,.27),0.,0.); KANAL=('Bodrum',); SUPUR=('MI_KK_SupurAhsap','WoodFloor051',(.075,.040,.024)); DOLG=4.8; KAGIT=.6
