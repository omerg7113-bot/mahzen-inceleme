# Karakola ozel duvar, kapi, yanip sonen floresan (31.12). atmosfer'den SONRA exec edilir. Malzemeler bir kez: cila_malzeme()
YS=r"""float sr=4.2+1.3*frac(Faz*2.7); float c=Zm/sr+Faz*7.3; float ci=floor(c),t=frac(c)*sr; float r1=G.h(float2(fmod(ci,911.0)+3.0,floor(Faz*100.0+.5))); float so=sr-1.9-.5*r1; float yan=1-.45*smoothstep(so-1.15,so-.95,t)*(1-smoothstep(so-.80,so-.55,t)); yan*=1-smoothstep(so,so+.22,t); yan+=.60*smoothstep(sr-.85,sr-.70,t)*(1-smoothstep(sr-.55,sr-.38,t))+smoothstep(sr-.20,sr,t); yan=lerp(.01,1.,saturate(yan)); """   # 4-5,5 sn dongu: yanik, kisilir, soner (~1,2 sn), bir kez yoklar, yanar. Sn'de en cok 2 parlama
CELIK=r"""
float3 L=LP*float3(.45,.40,.38); float3 fn=abs(cross(ddx(L),ddy(L))); float2 h=fn.y>fn.x&&fn.y>fn.z?L.xz:(fn.x>fn.z?L.yz+31:L.xy+57); h+=Tohum*61.0; float2 e=min(L.xz,float2(102.9,208.6)-L.xz);
float g1=G.fbm(h/17.0,5),g2=G.fbm(h/2.4+9,4),g3=G.n(h/.35); float kn=exp(-min(e.x,e.y)/3.5); float al=exp(-L.z/20.0); float el=exp(-dot(L.xz-float2(86,96),L.xz-float2(86,96))/420.0);
float p=g1+.30*(g2-.5)+.16*kn+.20*al+.10*el; float d=p-lerp(.86,.60,Dokul); float m=smoothstep(0,.018,d)*Boya; float ast=smoothstep(-.035,0,d)*Boya*(1-m);
float3 bo=Tint*(.80+.35*g2)*lerp(1,1.12,g3); float3 pas=lerp(float3(.060,.024,.011),float3(.120,.052,.020),g2)*(.30+.45*g1); float3 ce=Metal*(.55+.8*g2); float3 dam=float3(.120,.066,.034)*(.45+.75*G.fbm(float2(h.x*1.6,h.y*.045)+5,5))*(.75+.5*G.n(float2(h.x*5.0,h.y*.3))); pas=lerp(pas,dam*Damar,Ahsap); ce=lerp(ce,dam*Damar,Ahsap);
float3 a=lerp(ce,bo,Boya); a=lerp(a,bo*1.35,ast*.6); a=lerp(a,pas,m*Pas); a=lerp(a,ce,m*(1-Pas)); a=lerp(a,pas,(1-Boya)*smoothstep(.50,.66,g1+.2*(g2-.5))*Pas);
float ak=smoothstep(.55,.74,G.fbm(float2(h.x/1.7,h.y/70.0)+3,4)); a*=lerp(1,float3(.46,.33,.22),ak*.65); float k=smoothstep(.42,.72,G.fbm(h/30.0+21,4)); a*=lerp(1,float3(.48,.44,.36),saturate(k*.55+al*.5));
float ciz=smoothstep(.80,.86,G.n(float2(h.x*.35+h.y*.10,h.y*5.0)))*smoothstep(.52,.62,G.fbm(h/12.0+40,3)); a=lerp(a,ce*1.3,ciz*.55);
float ic=min(min(L.x-8,94.9-L.x),min(L.z-9,199.6-L.z)); float go=step(0,ic)*step(abs(L.y-2.15),4.3); a*=1-.72*go*exp(-max(ic,0)/2.6); a*=1-.30*go; a*=.80; 
Rough=clamp(lerp(.40,.46,Boya)+.42*m+.14*k+.12*(g2-.5)-.08*ak,.25,.95); Met=(1-Ahsap)*saturate((1-Boya)*.75*(1-smoothstep(.50,.66,g1))+ciz*.4); return a;"""
TELCAM=r"""
float3 L=LP*float3(.45,.40,.38); float2 h=L.xz; float2 q=abs(frac(h/1.9)-.5)*1.9; float px=max(fwidth(h.x),fwidth(h.y)); float tel=saturate((1-smoothstep(.05,.09+px,min(q.x,q.y)))*saturate(1.2-px)); float k=G.fbm(h/9.0+5,5); float kir=smoothstep(.38,.70,k);
float cat=1-smoothstep(.0,.006+px*.02,abs(G.fbm(h/16.0+31,3)-.52)); Rough=lerp(.10,.72,saturate(kir+cat*.5)); return lerp(float3(.006,.009,.009),float3(.050,.048,.038),kir)+tel*float3(.05,.05,.048)+cat*.05;"""
def _kutu3(m,x0,x1,y,z0,z1,mi=0):
    o=_GO(); o.set_editor_property('material_id',mi); _GP.append_box(m,o,_T((x0+x1)/2,2.15,z0),x1-x0,y*2,z1-z0)
def _mil(m,x,z,r,y,mi=2):
    o=_GO(); o.set_editor_property('material_id',mi); _GP.append_cylinder(m,o,u.Transform(u.Vector(x,2.15-y,z),u.Rotator(90,0,0),u.Vector(1,1,1)),r,y*2,12)
def _kapi_ortak(m):
    W,H=102.9,208.6
    for x0,x1,z0,z1 in ((0,8,0,H),(W-8,W,0,H),(8,W-8,0,9),(8,W-8,H-9,H)): _kutu3(m,x0,x1,4.6,z0,z1)
    _kutu3(m,72,99,5.2,82,117,2); _kutu3(m,79,97,6.35,88,90.6,2); _mil(m,95,89.3,2.3,6.0); _mil(m,95,100,1.3,5.6)                 # kilit kutusu, kol, gobek
    for z in (24,104,184):
        o=_GO(); o.set_editor_property('material_id',2); _GP.append_cylinder(m,o,_T(1.7,2.15,z-7),1.7,14,12); _kutu3(m,1,15,5.0,z-5,z+5,2)   # mentese
def _cerceve(m,x0,x1,z0,z1,y,k=2.6,mi=0):
    for a in ((x0-k,x1+k,z0-k,z0),(x0-k,x1+k,z1,z1+k),(x0-k,x0,z0,z1),(x1,x1+k,z0,z1)): _kutu3(m,a[0],a[1],y,a[2],a[3],mi)
def _bitir(m): u.GeometryScript_MeshTransforms.scale_mesh(m,u.Vector(1/.45,1/.40,1/.38),u.Vector(0,0,0),True)
def _kapi_celik(m,r):
    W,H=102.9,208.6; _kapi_ortak(m); x0,x1,z0,z1=71,88,122,188
    for a in ((8,x0,9,H-9),(x1,W-8,9,H-9),(x0,x1,9,z0),(x0,x1,z1,H-9)): _kutu3(m,a[0],a[1],2.6,a[2],a[3])
    _cerceve(m,x0,x1,z0,z1,5.0); _kutu3(m,x0,x1,1.2,z0,z1,1); _kutu3(m,9,W-9,4.0,10,31,2)                                        # telli cam, tekmelik
    _cerceve(m,24,78,42,70,4.6,2.2)
    for i in range(8): _kutu3(m,24,78,4.3,43+i*3.4,44.6+i*3.4)                                                                   # havalandirma izgarasi
    _kutu3(m,16,64,6.1,155,171,2)                                                                                                # lanet askiliginin oturdugu lama
def _kapi_hucre(m,r):
    W,H=102.9,208.6; _kapi_ortak(m); x0,x1,z0,z1=70,90,126,152
    for a in ((8,x0,9,H-9),(x1,W-8,9,H-9),(x0,x1,9,z0),(x0,x1,z1,H-9)): _kutu3(m,a[0],a[1],2.8,a[2],a[3])
    _cerceve(m,x0,x1,z0,z1,5.2,2.6,2)
    for x in (74,78,82,86): o=_GO(); o.set_editor_property('material_id',2); _GP.append_cylinder(m,o,_T(x,2.15,z0),.8,z1-z0,10)
    for z in (14,60,190): _kutu3(m,8,W-8,5.0,z,z+7,0); [_mil(m,x,z+3.5,1.1,5.6) for x in range(14,96,10)]
    _cerceve(m,22,62,92,114,5.2,2.4,2); _kutu3(m,22,62,4.5,92,114); _mil(m,42,96,1.4,5.8); _kutu3(m,16,64,6.1,155,171,2)           # yemek kapagi, lama
    for x in (4,W-4):
        for z in range(14,204,14): _mil(m,x,z,.9,5.2)
def _kapi_okul(m,r):                                                               # boyali ahsap okul kapisi: ustte iki telli cam, altta iki ayna
    W,H=102.9,208.6
    for a in ((0,11,0,H),(W-11,W,0,H),(11,W-11,0,20),(11,W-11,H-13,H),(11,W-11,84,116),(46,57,20,84),(46,57,116,H-13)): _kutu3(m,a[0],a[1],4.6,a[2],a[3])
    for x0,x1 in ((11,46),(57,W-11)):
        _kutu3(m,x0,x1,2.2,20,84); _kutu3(m,x0+5,x1-5,3.6,26,78); _kutu3(m,x0,x1,1.0,116,H-13,1); _kutu3(m,x0,x1,2.6,154,157)
    _kutu3(m,46,57,6.1,155,171,2); _kutu3(m,82,97,5.2,84,115,2); _kutu3(m,83,97,6.35,88,90.4,2); _mil(m,94,89.2,2.2,6.0); _mil(m,94,99,1.2,5.6); _kutu3(m,5,W-5,4.9,3,17,2)
    for z in (24,104,184): o=_GO(); o.set_editor_property('material_id',2); _GP.append_cylinder(m,o,_T(1.6,2.15,z-6),1.6,12,12)
def _kapi_otel(m,r):                                                               # koyu ahsap otel kapisi: kabartma aynalar, pirinc takim
    W,H=102.9,208.6; S_=((0,24),(94,24),(118,78))
    for a in ((0,12,0,H),(W-12,W,0,H),(46,57,0,H),(12,W-12,0,20),(12,W-12,H-12,H),(12,W-12,80,92),(12,W-12,118,128)): _kutu3(m,a[0],a[1],4.4,a[2],a[3])
    for x0,x1 in ((12,46),(57,W-12)):
        for z0,z1 in ((20,80),(92,118),(128,H-12)):
            _kutu3(m,x0,x1,1.8,z0,z1); _cerceve(m,x0+2.2,x1-2.2,z0+2.2,z1-2.2,3.5,2.2); _kutu3(m,x0+6,x1-6,3.2,z0+6,z1-6); _kutu3(m,x0+8.5,x1-8.5,3.9,z0+8.5,z1-8.5)
    _kutu3(m,46.5,56.5,6.1,156,170,2); _kutu3(m,87,97,5.2,80,120,2); _mil(m,92,96,2.7,6.3); _mil(m,92,96,1.3,6.35); _kutu3(m,14,W-14,4.8,4,15,2)
    for z in (24,104,184): o=_GO(); o.set_editor_property('material_id',2); _GP.append_cylinder(m,o,_T(1.5,2.15,z-6),1.5,12,12)
def _slot(me,L):
    for i,x in enumerate(L):
        if i<len(me.static_materials): me.set_material(i,x)
        else: me.add_material(x)
def _mi(ad,ana,sk=(),ve=()):
    y=KL+'/'+ad; mi=u.load_asset(y) if EL.does_asset_exist(y) else u.AssetToolsHelpers.get_asset_tools().create_asset(ad,KL,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew()); ML.set_material_instance_parent(mi,u.load_asset(KL+'/'+ana))
    for q,v in dict(sk).items(): ML.set_material_instance_scalar_parameter_value(mi,q,v)
    for q,v in dict(ve).items(): ML.set_material_instance_vector_parameter_value(mi,q,u.LinearColor(*v,1))
    ML.update_material_instance(mi); EL.save_loaded_asset(mi); return mi
RKT=dict(soguk=(.62,.86,.92),sicak=(1.,.56,.24),kirmizi=(1.,.09,.04),yesil=(.66,.92,.72))
def cila_malzeme():
    MP=u.MaterialProperty; sk=lambda ad,v:(ad,u.MaterialExpressionScalarParameter,dict(parameter_name=ad,default_value=v)); vk=lambda ad,v:(ad,u.MaterialExpressionVectorParameter,dict(parameter_name=ad,default_value=u.LinearColor(*v,1))); LP=('LP',u.MaterialExpressionLocalPosition,{}); Zm=('Zm',u.MaterialExpressionTime,{})
    def son(m,ok): ML.recompile_material(m); EL.save_loaded_asset(m); print('CILA',m.get_name(),ok,ML.get_statistics(m).num_pixel_shader_instructions)
    yuzeyler_kur()
    m=_mat('M_KK_Celik'); son(m,_cust(m,CELIK,[LP,sk('Boya',1.),sk('Dokul',.5),sk('Pas',1.),sk('Tohum',0.),sk('Ahsap',0.),vk('Damar',(1.,1.,1.)),vk('Metal',(.105,.108,.108)),vk('Tint',(.05,.07,.06))],[('',MP.MP_BASE_COLOR),('Rough',MP.MP_ROUGHNESS),('Met',MP.MP_METALLIC)],('Rough','Met')))
    m=_mat('M_KK_TelCam'); son(m,_cust(m,TELCAM,[LP],[('',MP.MP_BASE_COLOR),('Rough',MP.MP_ROUGHNESS)],('Rough',)))
    m=_mat('LF_KK_YanSon'); m.set_editor_property('material_domain',u.MaterialDomain.MD_LIGHT_FUNCTION); son(m,_cust(m,YS+'return yan.xxx;',[Zm,sk('Faz',0.)],[('',MP.MP_EMISSIVE_COLOR)]))
    m=_mat('M_KK_Tup'); ok=_cust(m,YS+'return Renk*Guc*lerp(1,yan,Bozuk);',[Zm,sk('Faz',0.),sk('Guc',0.),sk('Bozuk',0.),vk('Renk',(1,1,1))],[('',MP.MP_EMISSIVE_COLOR)]); e=ML.create_material_expression(m,u.MaterialExpressionConstant3Vector,-300,400); e.set_editor_property('constant',u.LinearColor(.10,.10,.085,1)); son(m,ok and ML.connect_material_property(e,'',MP.MP_BASE_COLOR))
    for i in range(10): _mi('LF_KK_YanSon_%d'%i,'LF_KK_YanSon',dict(Faz=i*.37+.11))
    for ad,_u in (('SM_KK_KapiCelik',_kapi_celik),('SM_KK_KapiHucre',_kapi_hucre),('SM_KK_KapiOkul',_kapi_okul),('SM_KK_KapiOtel',_kapi_otel)):
        me=_asset(ad,lambda m,r:(_u(m,r),_bitir(m))); SM=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
        if not SM.get_simple_collision_count(me): SM.add_simple_collisions(me,u.ScriptCollisionShapeType.BOX)
        _slot(me,[_mi('MI_KK_Celik_0','M_KK_Celik'),u.load_asset(KL+'/M_KK_TelCam'),_mi('MI_KK_CelikCiplak','M_KK_Celik',dict(Boya=0.,Pas=.9))]); EL.save_loaded_asset(me); b=me.get_bounding_box(); print('CILA',ad,b.min,b.max,len(me.static_materials),SM.get_simple_collision_count(me),me.get_num_sections(0))
class Cila:
    HUCRE=(); YANRENK=(.66,.90,.86); KAPIMESH=('Celik','Hucre'); KAPIM=([(.050,.066,.058),(.060,.064,.062),(.040,.058,.060)],{},'',{},None)   # (renkler, skaler, ek, vektor, metal rengi)
    def isik(s):
        asil=s.ISK; s.ISK={k:('bozuk' if v=='yanson' else v) for k,v in asil.items()}; super().isik(); s.ISK=asil; lam=[a for a in s.akt if '_Lamba_' in a.get_actor_label()]; yanan=set(); n=0
        for a in s.akt:
            if '_Spot_' not in a.get_actor_label(): continue
            oda=a.get_actor_label().split('_Spot_')[1]; t=asil.get(oda,'yok'); q=a.light_component; p=a.get_actor_location(); rk='sicak' if t in ('sicak','sorgu') or t=='yanson' and s.YANRENK[0]>.9 else 'kirmizi' if t=='kirmizi' else 'soguk'; faz=0.
            if t=='yanson': FZ=s.__dict__.setdefault('_fz',{}); n=FZ.setdefault(oda,len(FZ)+1); faz=(n%10)*.37+.11; q.set_light_function_material(u.load_asset(KL+'/LF_KK_YanSon_%d'%(n%10))); q.set_editor_property('light_function_fade_distance',4000.); q.set_light_color(u.LinearColor(*s.YANRENK,1)); q.set_intensity(q.intensity*(2.6 if oda.startswith('K ') else 1.8))
            L=[b for b in lam if b.get_actor_label().split('_Lamba_')[1]==oda and b not in yanan]
            if not L: print('LAMBASIZ',oda); continue
            if s.LAMBA!='G_FlorLamba':                                             # abajur: icinde ampul
                e=S.spawn_actor_from_object(u.load_asset('/Engine/BasicShapes/Sphere'),p+u.Vector(0,0,13)); e.set_actor_scale3d(u.Vector(.085,.085,.085)); c=e.static_mesh_component; c.set_material(0,_mi('MI_KK_Tup_%s_%d'%(rk,n%10 if faz else 99),'M_KK_Tup',dict(Faz=faz,Guc=170.,Bozuk=float(t=='yanson')),dict(Renk=RKT[rk]))); c.set_cast_shadow(False); c.set_collision_profile_name('NoCollision'); s.kayit(e,'Ampul_'+oda,'Isik'); yanan.add(e); continue
            b=min(L,key=lambda b:(b.get_actor_location()-p).length()); yanan.add(b); c=b.get_actor_location(); b.set_actor_location(u.Vector(p.x,p.y,c.z-(14 if oda in ('K Kuzey','K Güney','K Bodrum') else 0)),False,False); b.static_mesh_component.set_cast_shadow(False)
            b.static_mesh_component.set_material(3,_mi('MI_KK_Tup_%s_%d'%(rk,n%10 if faz else 99),'M_KK_Tup',dict(Faz=faz,Guc=170.,Bozuk=float(t=='yanson')),dict(Renk=RKT[rk])))
        sn=_mi('MI_KK_Tup_Sonuk','M_KK_Tup'); k=0
        for b in (lam if s.LAMBA=='G_FlorLamba' else ()):
            if b in yanan: continue
            b.static_mesh_component.set_material(3,sn)
            if s.rs.random()<.35: c=b.get_actor_location(); w=b.get_actor_rotation(); b.set_actor_location_and_rotation(u.Vector(c.x,c.y,c.z-11),u.Rotator(0,s.rs.choice((-10,10)),w.yaw),False,False); k+=1        # tek ucundan sarkan olu lamba
        print('LAMBA yanan',len(yanan),'yanip sonen',n,'sarkan',k)
    def kur(s):
        super().kur(); R,M_,ek,ve,cp=s.KAPIM; K=[_mi('MI_KK_Celik%s_%d'%(ek,i),'M_KK_Celik',dict(dict(Boya=1.,Dokul=(.35,.55,.75)[i%3],Tohum=i*1.7,Pas=1.),**M_),dict(ve,Tint=R[i//3])) for i in range(9)]; P=[_mi('MI_KK_CelikH_%d'%i,'M_KK_Celik',dict(Boya=1.,Dokul=.80,Tohum=20+i*1.7,Pas=1.),dict(Tint=(.040,.046,.042))) for i in range(3)]; n=[0,0]
        ce,hu=(u.load_asset(MK+'/SM_KK_Kapi'+x) for x in s.KAPIMESH); cam=u.load_asset(KL+'/M_KK_TelCam'); cip=_mi('MI_KK_CelikCiplak'+ek,'M_KK_Celik',dict(Boya=0.,Pas=.9 if not cp else .15),dict(Metal=cp) if cp else {})
        for a in s.akt:
            ad=a.get_actor_label()
            if not ad.startswith('KK_Kapi_'): continue
            H=any('_'+o in ad for o in s.HUCRE)
            for c in a.get_components_by_class(u.StaticMeshComponent):
                if c.get_name().startswith('kap'): a.modify(); c.modify(); c.set_static_mesh(hu if H else ce); c.set_material(0,s.rs.choice(P if H else K)); c.set_material(1,cam); c.set_material(2,cip); n[H]+=1
        for a in [a for a in s.akt if 'SM_Binder_Standard' in a.get_actor_label()]: s.akt.remove(a); S.destroy_actor(a)     # yesil klasor
        print('KAPI celik',n[0],'hucre',n[1])
class Karakol7(Cila,Karakol6):
    ISK=dict(Karakol6.ISK,**{'K Kuzey':'yanson','K Ara':'yanson','K Güney':'yanson','K Bodrum 3':'yanson','Giriş':'yanson','Soyunma':'yanson','Tuvalet':'yanson','Kanıt deposu':'yanson','K Doğu':'yanson','K Dirsek':'yanson','K Geçit':'yanson','K İniş':'yanson','K Bodrum 4':'yanson','K Bodrum 5':'yanson'})
    HUCRE=('Nezarethane','Eski hücreler','Silah odası','Kapatılan dosya','Jeneratör')
    def malz(s): super().malz(); s.M['duvar']=ornek('MI_KK_DuvarBriket','PaintedPlaster017',Ust=(.112,.110,.086),Alt=(.018,.036,.029),Kir=1.4,Serit=122.)
