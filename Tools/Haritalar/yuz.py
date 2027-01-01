# 100 iyilestirme katmani (30.12 aksam). uclu'dan SONRA exec edilir. Liste: Docs/Haritalar/100_IYILESTIRME_30_12.md
# Geri alma: harita_yap SINIF satirini Karakol7/Mezbaha7/Okul7/Otel7 yap + Saved/Karakol/yedek_yuz haritalari.
VFX='/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/'; SA='/Game/StarterContent/Audio/'; AU='/Game/Audio/'; PCR='/Game/Pencere/'
YONV={'K':(0,1),'G':(0,-1),'B':(1,0),'D':(-1,0)}
# etiket parcasi -> (ton, renkler). Fenerde patlayan / plastik duran / ayni gorunen modeller
TON2=(('vintage_suitcase',(.95,((.30,.20,.13),(.17,.18,.21),(.33,.29,.21),(.25,.11,.08),(.13,.16,.12)))),('drawer_cabinet',(1.,((.17,.15,.12),(.13,.15,.15),(.21,.19,.15)))),('bleach',(.32,((1,.86,.74),))),('all_purpose',(.30,((1,.9,.8),))),('multi_cleaner',(.34,((.9,.9,.85),))),('gallon',(.40,((1,.95,.8),))),
 ('thermos',(.30,((1,.95,.8),))),('jug_01',(.30,((1,.93,.78),))),('K_Kase',(.30,((1,.93,.8),))),('TabakYigin',(.30,((1,.93,.8),))),('SM_Dishes',(.32,((1,.93,.8),))),('SM_Plate',(.32,((1,.93,.8),))),('tea_set',(.34,((1,.92,.78),))),('ceramic_vase',(.4,((1,.92,.8),))),('K_Kupa',(.32,((1,.93,.8),))),
 ('Fuse_Box',(.22,((.95,1,.92),))),('ArmChair_01',(.30,((1,.80,.58),))),('Sofa_01',(.30,((1,.80,.58),))),('sofa_02',(.32,((1,.82,.62),))),('sofa_03',(.32,((1,.82,.62),))),('wheelchair',(.42,((.85,1,.95),))),('CoffeeCart',(.5,((1,1,.95),))),('Binder',(.15,((1,.9,.74),(.75,.9,1.),(1,.78,.66)))),
 ('standing_picture',(.30,((1,.9,.75),))),('desk_lamp',(.42,((.8,.9,.85),))),('wicker',(.26,((1,.88,.7),))),('SchoolDesk',(.20,((1,.92,.78),))),('SchoolChair',(.55,((1,1,1),(.9,.8,.6)))),('old_bed_frame',(.42,((1,.95,.85),))),('security_camera',(.28,((1,.95,.85),))),('painted_wooden_bench',(.15,((1,.9,.8),))),('metal_toolbox',(.30,((1,.95,.85),))),('pot_enamel',(.35,((1,.95,.85),))),('wooden_bucket',(.45,((1,.95,.85),))),('plastic_crate',(.17,((1,.85,.75),(.8,.9,1.)))),('garden_hose',(.15,((.9,1,.8),))),
 ('rubber_boots',(.26,((1,.95,.7),))),('medical_box',(.24,((1,.95,.85),))),('CashRegister',(.34,((1,.95,.85),))),('microscope',(.45,((1,.95,.85),))),('electric_stove',(.26,((1,.94,.82),))),('vintage_electric_kettle',(.35,((1,.95,.85),))),('WetFloor',(.42,((1,.95,.7),))),('tool_cart',(.28,((.9,1,.85),))),('storage_cart',(.5,((.95,1,.9),))),
 ('hand_truck',(.22,((1,.8,.7),))),('towels',(.24,((1,.9,.74),))),('pile_of_clothes',(.34,((1,.9,.76),(.7,.8,.95)))),('Trash',(.6,((1,1,1),))),('wall_clock',(.34,((1,.94,.8),))),('industrial_pastic',(.16,((.8,.9,1),))),('korean_fire',(.5,((1,.9,.9),))),('_mum',(.40,((1,.85,.62),))),('wooden_ladder',(.34,((1,.9,.75),))),('modern_clothes',(.26,((1,.95,.85),))),
 ('toilet',(.42,((1,.94,.8),))),('rollershutter',(.3,((.9,1,.95),))),('fancy_picture',(.42,((1,.86,.62),(.75,.85,.9)))),('hanging_picture',(.42,((1,.88,.7),(.7,.8,.85)))),('postcard',(.35,((1,.9,.75),))),('clipboard',(.4,((1,.9,.75),))),('notepads',(.3,((1,.9,.7),))),('rubber_duck',(.35,((1,.9,.7),))),('football',(.4,((1,.9,.75),))),('gallinera',(.6,((1,.9,.8),))),('sandalye',(.42,((1,.92,.8),))))
def ortu2_malzeme():
    m=_mat('M_KK_OrtuR'); m.set_editor_property('blend_mode',u.BlendMode.BLEND_MODULATE); m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT); sk=lambda ad,v:(ad,u.MaterialExpressionScalarParameter,dict(parameter_name=ad,default_value=v))
    ok=_cust(m,ORTU_HLSL.replace('Guc)*Ton','Guc)*Ton*Renk'),[('P',u.MaterialExpressionWorldPosition,{}),('N',u.MaterialExpressionVertexNormalWS,{}),('Ob',u.MaterialExpressionObjectPositionWS,{}),sk('Guc',1.),sk('Ton',.4),('Renk',u.MaterialExpressionVectorParameter,dict(parameter_name='Renk',default_value=u.LinearColor(1,1,1,1)))],[('',u.MaterialProperty.MP_EMISSIVE_COLOR)]); ML.recompile_material(m); EL.save_loaded_asset(m)
    a=_mat('M_KK_AyCam'); a.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)      # kirli camin ardinda ay
    ok2=_cust(a,"float k=G.fbm(float2(P.x+P.y,P.z)/31.0,5); float s=G.fbm(float2((P.x+P.y)/5.0,P.z/60.0),4); return float3(.42,.62,1.0)*Guc*lerp(.10,1.0,smoothstep(.30,.72,k))*lerp(.45,1.0,smoothstep(.35,.6,s));",[('P',u.MaterialExpressionWorldPosition,{}),sk('Guc',420.)],[('',u.MaterialProperty.MP_EMISSIVE_COLOR)]); ML.recompile_material(a); EL.save_loaded_asset(a); print('ORTU2',ok,'AYCAM',ok2)
AYAR={'MI_KK_Pas':dict(Ust=(.135,.115,.10),Alt=(.135,.115,.10)),'MI_KK_Bez':dict(Ust=(.080,.052,.038),Alt=(.060,.020,.014),Serit=0.,Kan=1.,Kir=1.6,Leke=1.),'MI_KK_Saman':dict(Ust=(.120,.085,.035),Alt=(.120,.085,.035))}
AYAR.update({k:dict(Ust=v,Alt=v) for k,v in {'MI_KK_Fayans':(.115,.120,.100),'MI_KK_OkulFayans':(.100,.115,.105),'MI_KK_OtelFayans':(.105,.110,.095)}.items()}); AYAR['MI_KK_MezFayans']=dict(Ust=(.130,.126,.104),Alt=(.095,.066,.050))
TON2=tuple((k,(min(.58,t*1.7) if t<.6 else t,R)) for k,(t,R) in TON2)+(('cardboard',(.42,((1,.9,.75),))),('propane',(.45,((1,.85,.75),))),('potted_plant',(.55,((1,.95,.85),))),('portable_generator',(.42,((1,.92,.8),))))
ACIK.update({q:min(.6,v*1.35) for q,v in ACIK.items() if v<.45})
_ornek7=ornek
def ornek(ad,tex,**k): return _ornek7(ad,tex,**{**k,**AYAR.get(ad,{})})
def _orad(t,r): return 'MI_KK_OR_%d_%d%d%d'%(round(t*100),*[round(q*100) for q in r])
class Yuz:
    LEVHAZ=(.030,.040,.036); LEVHAY=(196,190,160); AYPEN=8; TAHTA=.45; PERDE=False; SONLAR=(); YUKSEK={}; GOK=(); SARKAN=(); KACAN=(); SALINCAK=(); FARE=(); DAMLA=(); BUHAR=(); TOZ=(); UGULTU=((AU+'Ortam/Ortam_Magara',.35),); CIZIRTI=.10; ATES=.42; UZAK=(); KOVA=(); DUV={}
    # ---- tabela: beyaz kagit yerine koyu emaye, acik yazi ----
    def levha(s,oda,d,t,z,m,boy=12,zem='levha',renk=(12,12,12)):
        if zem=='levha':
            if 'levhaK' not in s.M: s.M['levhaK']=ornek('MI_KK_LevhaK_'+type(s).__name__[:-1],'Metal032',Ust=s.LEVHAZ,Alt=s.LEVHAZ,Serit=0.,Boyut=90.,Kir=1.1,Leke=.7,Derin=.5,Boya=1.)
            zem='levhaK'; renk=s.LEVHAY
        super().levha(oda,d,t,z,m,boy,zem,renk)
    # ---- yer iznin damga gibi tekrari ----
    def surukle(s,oda,x0,y0,x1,y1,n=3):
        r=s.O[oda]; W,H=r[2]-r[0],r[3]-r[1]; w=math.degrees(math.atan2((y1-y0)*H,(x1-x0)*W)); L=math.hypot((x1-x0)*W,(y1-y0)*H)*100; n=max(2,min(n,round(L/260))); k=s.rs.sample(range(1,6),min(5,n))+[1+s.rs.randrange(5) for _ in range(max(0,n-5))]; f=0.
        for i in range(n): c=(i+.5)/n; q=s.rs.uniform(-.012,.012); s.iz(oda,'MI_Kan_Surukleme_%d'%k[i],x0+(x1-x0)*c+q*(H>W),y0+(y1-y0)*c+q*(W>=H),w+s.rs.uniform(-5,5)+180*(i%2),L/n*s.rs.uniform(1.55,1.9),s.rs.uniform(38,58)*(1-.45*c))
        s.iz(oda,'MI_Kan_Birikinti_%d'%(1+len(oda)%3),x0,y0,s.rs.uniform(0,360),95,95)
    # ---- duvar kaplamasi: odalar birbirinden ayrilsin ----
    def kapla2(s,oda,h0,h1,m,d=.012):
        if oda not in s.O: return
        r=s.O[oda]; ac={q:[] for q in 'KGBD'}; zz=Z[s.K[oda]]
        for z,a0,b0,a1,b1,k in s.kn:
            if z!=zz or oda not in k.split('/'): continue
            cx,cy=(a0+a1)/2,(b0+b1)/2; i=a1-a0<b1-b0
            for q,c in (('K',r[1]),('G',r[3])):
                if abs(cy-c)<.02 and i: ac[q].append((cx-.62,cx+.62,215,None))
            for q,c in (('B',r[0]),('D',r[2])):
                if abs(cx-c)<.02 and not i: ac[q].append((cy-.62,cy+.62,215,None))
        for a,b,f,w,z0,z1 in s.PEN:
            if oda not in (a,b) or a not in s.O or b not in s.O: continue
            i,c,lo,hi=s.ortak(a,b); mm=lo+(hi-lo)*f; q=('K' if abs(c-r[1])<.02 else 'G') if i==1 else ('B' if abs(c-r[0])<.02 else 'D'); ac[q].append((mm-w/2-.04,mm+w/2+.04,z1*100+4,z0*100-4))
        for q in 'KGBD':
            a,b=(r[0],r[2]) if q in 'KG' else (r[1],r[3]); c={'K':r[1]+KL2,'G':r[3]-KL2-d,'B':r[0]+KL2,'D':r[2]-KL2-d}[q]; p=a+KL2; L=[]
            for l,h,ust,alt in sorted(ac[q]): L+=[(p,l,h0,h1),(l,h,max(ust,h0),h1)]+([(l,h,h0,min(alt,h1))] if alt else []); p=h
            for l,h,z0,z1 in L+[(p,b-KL2,h0,h1)]:
                if h-l>.02 and z1-z0>1: e=s.kutu('Kaplama_'+oda,*((l,c,zz+z0,h,c+d,zz+z1) if q in 'KG' else (c,l,zz+z0,c+d,h,zz+z1)),m); e.static_mesh_component.set_collision_profile_name('NoCollision'); e.static_mesh_component.set_cast_shadow(False); s.sayac['duvar']=s.sayac.get('duvar',0)+1
    def dm(s,ad,tex,ust,alt=None,**k): return ornek('MI_KK_D_'+ad,tex,Ust=ust,Alt=alt or ust,**{**dict(Serit=122. if alt else 0.,Boyut=200.,Kir=1.4,Leke=.95,Derin=.6,Soyuk=.42,Boya=1.),**k})
    # ---- dis duvar penceresi + ay isigi ----
    def dis(s,oda,d,t):
        r=s.O[oda]; X=d in 'KG'; b=(r[0] if X else r[1])+t; c={'K':r[1]-.4,'G':r[3]+.4,'B':r[0]-.4,'D':r[2]+.4}[d]; x,y=(b,c) if X else (c,b); k=s.K[oda]
        return k not in s.BODRUM and not any(q[0]<x<q[2] and q[1]<y<q[3] for a,q in s.O.items() if s.K[a]==k)
    def aypencere(s,oda,d,ts,tahta=None):
        r=s.O[oda]; U=(r[2]-r[0]) if d in 'KG' else (r[3]-r[1]); zz=Z[s.K[oda]]
        for t in ts:
            t=U*t
            if not s.dis(oda,d,t): continue
            q=s._yer2(oda,d,t,1.16,.22,92,238)
            if not q: continue
            nx,ny=YONV[d]; (x,y),yw,k=q; L=lambda ad: u.load_asset(PCR+ad); o=lambda a: (x+nx*a,y+ny*a)
            if 'pervaz' not in s.M: s.M['pervaz']=ornek('MI_KK_PencereAhsap','WoodFloor051',Ust=(.060,.048,.036),Alt=(.060,.048,.036),Serit=0.,Boyut=90.,Kir=1.3,Leke=.9,Derin=.9,Boya=.3)
            s._koy2('AyKasa',oda,L('SM_PencereSabit_Kasa'),o(0),yw,163,s.M['pervaz'])
            for n in 'AB':
                a=s._koy2('AyKanat',oda,L('SM_PencereSabit_Kanat_'+n),o(.045),yw,163); a.static_mesh_component.set_cast_shadow(False)
            c=(x-.42,min(y,y+ny*.012),x+.42,max(y,y+ny*.012)) if d in 'KG' else (min(x,x+nx*.012),y-.42,max(x,x+nx*.012),y+.42); g=s.kutu('AyCam_'+oda,c[0],c[1],zz+104,c[2],c[3],zz+222,u.load_asset(KL+'/M_KK_AyCam'),'Isik'); g.static_mesh_component.set_collision_profile_name('NoCollision'); g.static_mesh_component.set_cast_shadow(False)
            th=s.rs.random()<s.TAHTA if tahta is None else tahta
            if th: s._koy2('AyTahta',oda,L('SM_Pencere_Tahta'),o(.20),yw,163,s._ah())
            elif s.PERDE: [s._koy2('Perde2',oda,L('SM_Perde_'+n),o(.02),yw+180,163,s._kumas(None),(.62,1.,.80)) for n in ('Sag','Sol')]
            s._engelekle(k,oda,92,238); p=s.p(x+nx*.20,y+ny*.20,zz+215); l=S.spawn_actor_from_class(u.SpotLight,p,u.Rotator(0,-38,{'K':90,'G':-90,'B':0,'D':180}[d])); e=l.spot_light_component; e.set_mobility(u.ComponentMobility.MOVABLE); e.set_editor_property('intensity_units',u.LightUnits.CANDELAS); e.set_intensity(20000. if th else 46000.); e.set_attenuation_radius(620.); e.set_outer_cone_angle(44.); e.set_inner_cone_angle(8.); e.set_light_color(u.LinearColor(.34,.55,1.,1)); e.set_cast_shadows(False)
            for n,v in (('max_draw_distance',1500.),('max_distance_fade_range',400.),('volumetric_scattering_intensity',1.6),('specular_scale',.3)): e.set_editor_property(n,v)
            l.set_editor_property('tags',['ElektrikDisi','LanetEsik']); s.kayit(l,'Ay_'+oda,'Isik'); s.sayac['pencere']=s.sayac.get('pencere',0)+1; return True
    def pencereler(s):
        n=0; K=[a for a in s.O if a.startswith('K ')]; D=[a for a in s.O if not a.startswith(('K ','Merdiven','Asans'))]
        for a in K:                                                                # koridor sonu: uzaktan gorunen ay
            r=s.O[a]
            for d in ('BD' if r[2]-r[0]>r[3]-r[1] else 'KG'):
                if s.aypencere(a,d,(.5,.42,.58,.3,.7),False): n+=1
        for a in s.rs.sample(D,len(D)):
            if a in s.PENSIZ: continue
            for d in s.rs.sample('KGBD',4):
                if n<s.AYPEN+4 and s.aypencere(a,d,(.5,.35,.65,.22,.78)): n+=1; break
    PENSIZ=()
    def koridor_son(s):
        """dis duvara bakmayan koridor sonuna ilgi noktasi"""
        for i,a in enumerate([a for a in s.O if a.startswith('K ')]):
            r=s.O[a]; X=r[2]-r[0]>r[3]-r[1]; U=(r[3]-r[1]) if X else (r[2]-r[0]); d='BD' if X else 'KG'
            for j,q in enumerate(d):
                for dn in range(12):
                  y,z,o=s.SONLAR[(i*2+j+dn//3)%len(s.SONLAR)]; tt=(.5,.32,.68)[dn%3]; ex=s._ext(s.mesh(y),0 if q in 'KG' else 90,s._ol(y,o)); w=2*max(ex[0],ex[1])/100; h=2*ex[2]; k=s._yer2(a,q,U*tt,min(w,1.6)+.05,.10,max(z,40),min(z+h,250))
                  if k and not s._kapiyakin(k[2],Z[s.K[a]],.1): s.dv(a,q,tt,y,o,z=z,serbest=True); s._engelekle(k[2],a,max(z,40),min(z+h,250)); s.sayac['son']=s.sayac.get('son',0)+1; break
    # ---- akis ----
    def malz(s):                                                                   # butun malzemeler sahne bosken hazirlanir
        super().malz(); s.M['pervaz']=ornek('MI_KK_PencereAhsap','WoodFloor051',Ust=(.060,.048,.036),Alt=(.060,.048,.036),Serit=0.,Boyut=90.,Kir=1.3,Leke=.9,Derin=.9,Boya=.3); s._ah(); s.M['suz']=ornek('MI_KK_SuZemin','Concrete034',Ust=(.055,.055,.048),Alt=(.055,.055,.048),Serit=0.,Boyut=260.,Kir=1.4,Leke=1.,Derin=.8,Islak=1.7); ornek('MI_KK_Pas','Rust009',Serit=0.,Boyut=120.,Kir=1.,Boya=0.)
        for _,(t,R) in TON2: [_mi(_orad(t,r),'M_KK_OrtuR',dict(Ton=t),dict(Renk=r)) for r in R]
    def yeni(s):
        s.sayac={}; s.say={}; super().yeni()
    def hikaye(s):
        for o,L in s.DUV.items():
            for q in L: s.kapla2(o,*q)
        s._engel(); s.pencereler(); super().hikaye(); s.koridor_son(); s.odalar()
    def odalar(s): pass
    def daire(s,oda,fx,fy,y,n,yr,ol=1.,bos=()):
        r=s.O[oda]; cx,cy=r[0]+(r[2]-r[0])*fx,r[1]+(r[3]-r[1])*fy
        for i in range(n):
            if i in bos: continue
            a=2*math.pi*i/n; x,yy=cx+math.cos(a)*yr,cy+math.sin(a)*yr
            if not s._bos(x-.24,yy-.24,x+.24,yy+.24,Z[s.K[oda]]+2,Z[s.K[oda]]+90): continue
            s._yer(oda,'halka',s.mesh(y),math.degrees(a)+90+180*(y in ARKA)+s._ek(y)+s.rs.uniform(-8,8)+180,s._ol(y,ol),x+(0),yy,Z[s.K[oda]],True); s._en.append((x-.25,yy-.25,x+.25,yy+.25,Z[s.K[oda]],Z[s.K[oda]]+90))
        return cx,cy
    # ---- tavan ----
    def _ic(s,oda,o): r=s.O[oda]; x,y=(o.x-s.ox)/100,(o.y-s.oy)/100; return r[0]-.02<=x<=r[2]+.02 and r[1]-.02<=y<=r[3]+.02
    def yukselt(s,oda,dz):
        zt=Z[s.K[oda]]+YUK; r=s.O[oda]; mt=s.KM
        for a in list(s.akt):
            ad=a.get_actor_label()[3:]; o,e=a.get_actor_bounds(False); L=isinstance(a,u.Light); p=a.get_actor_location(); c=p if L else o
            if not s._ic(oda,c) or not zt-130<c.z<zt+30: continue
            if L:
                if ad.startswith(('Spot_','Isik_','Kaynak_')) and p.z>zt-90 and not ad.startswith('Kaynak_'): a.set_actor_location(p+u.Vector(0,0,dz),False,False); q=a.light_component; q.set_intensity(q.intensity*((YUK+dz)/YUK)**1.5); q.set_attenuation_radius(q.attenuation_radius+dz)
            elif ad.startswith(('Tavan_'+oda,'KirisO','Lamba_','Ampul_','Ag_','Kanal_')): a.set_actor_location(p+u.Vector(0,0,dz),False,False)
            elif ad.startswith('Paye'): q=a.get_actor_scale3d(); a.set_actor_scale3d(u.Vector(q.x,q.y,q.z+dz/100)); a.set_actor_location(p+u.Vector(0,0,dz/2),False,False)
            elif 'handelier' in ad: a.set_actor_location(p+u.Vector(0,0,dz*.6),False,False)
        for a in s.akt:                                                            # paye merkezleri yukaridaki z kosuluna girmez
            if a.get_actor_label()=='KK_Paye' and s._ic(oda,a.get_actor_location()) and abs(a.get_actor_bounds(False)[0].z+a.get_actor_bounds(False)[1].z-(zt-24))<2: q=a.get_actor_scale3d(); p=a.get_actor_location(); a.set_actor_scale3d(u.Vector(q.x,q.y,q.z+dz/100)); a.set_actor_location(p+u.Vector(0,0,dz/2),False,False)
        for x0,y0,x1,y1 in ((r[0],r[1],r[2],r[1]+KL2),(r[0],r[3]-KL2,r[2],r[3]),(r[0],r[1],r[0]+KL2,r[3]),(r[2]-KL2,r[1],r[2],r[3])): s.kutu('UstDuvar_'+oda,x0,y0,zt,x1,y1,zt+dz,mt)
        for a in [a for a in s.akt if a.get_actor_label().endswith('_Ray') and s._ic(oda,a.get_actor_location())]:
            o,e=a.get_actor_bounds(False)
            for f in (-.9,-.3,.3,.9): s.cy2(oda,(o.x+(e.x*f if e.x>e.y else 0)-s.ox)/100,(o.y+(e.y*f if e.y>e.x else 0)-s.oy)/100,o.z,zt+dz,.03)
        s.ek[oda]=dz; s.sayac['yuksek']=s.sayac.get('yuksek',0)+1
    def cy2(s,oda,x,y,z0,z1,d): a=S.spawn_actor_from_object(u.load_asset('/Engine/BasicShapes/Cylinder'),s.p(x,y,(z0+z1)/2)); a.set_actor_scale3d(u.Vector(d,d,(z1-z0)/100)); a.static_mesh_component.set_material(0,s.M['metal']); a.static_mesh_component.set_collision_profile_name('NoCollision'); return s.kayit(a,'Cubuk_'+oda,'Ayrinti/'+oda)
    def gok(s,oda,fx,fy,w,h,g=52000.):
        """tavanda cokme: delik + kopuk demirler + ay huzmesi + altinda moloz"""
        a=next(a for a in s.akt if a.get_actor_label()=='KK_Tavan_'+oda); o,e=a.get_actor_bounds(False); m=a.static_mesh_component.get_material(0); r=s.O[oda]; zz=Z[s.K[oda]]; z0,z1=o.z-e.z,o.z+e.z; cx,cy=r[0]+(r[2]-r[0])*fx,r[1]+(r[3]-r[1])*fy; X0,Y0,X1,Y1=cx-w/2,cy-h/2,cx+w/2,cy+h/2; s.akt.remove(a); S.destroy_actor(a)
        for q in ((r[0],r[1],X0,r[3]),(X1,r[1],r[2],r[3]),(X0,r[1],X1,Y0),(X0,Y1,X1,r[3])): s.kutu('Tavan_'+oda+'_p',q[0],q[1],z0,q[2],q[3],z1,m)
        N=lambda b:(b.static_mesh_component.set_collision_profile_name('NoCollision'),b)[1]
        for q in ((X0-.1,Y0-.1,X1+.1,Y0),(X0-.1,Y1,X1+.1,Y1+.1),(X0-.1,Y0,X0,Y1),(X1,Y0,X1+.1,Y1)): N(s.kutu('GokSaft',q[0],q[1],z0+1,q[2],q[3],z1+70,s.KM))
        c=N(s.kutu('Gok',X0-.1,Y0-.1,z1+70,X1+.1,Y1+.1,z1+72,u.load_asset(KL+'/M_KK_AyCam'),'Isik')); c.static_mesh_component.set_cast_shadow(False)
        for i in range(14):                                                        # kirik dudak
            k=s.rs.choice('KGBD'); b=s.rs.uniform(.18,.55); t=s.rs.random(); p={'K':(X0+w*t,Y0),'G':(X0+w*t,Y1),'B':(X0,Y0+h*t),'D':(X1,Y0+h*t)}[k]; q=N(s.kutu('GokKirik',p[0]-b/2,p[1]-b/2,z0-s.rs.uniform(1,5),p[0]+b/2,p[1]+b/2,z1-1,s.KM)); q.set_actor_rotation(u.Rotator(s.rs.uniform(-9,9),s.rs.uniform(-9,9),s.rs.uniform(0,90)),False)
        for i in range(5):                                                         # donati demirleri
            y=Y0+h*(i+.5)/5; L=w*s.rs.choice((1.,1.,.45,.6)); q=N(s.kutu('Demir',X0,y-.008,z0+3,X0+L,y+.008,z0+4.6,s.M['metal'])); q.set_actor_rotation(u.Rotator(0,s.rs.uniform(-9,2),s.rs.uniform(-4,4)),False)
        l=S.spawn_actor_from_class(u.SpotLight,s.p(cx,cy,z1+58),u.Rotator(0,-90,0)); e=l.spot_light_component; e.set_mobility(u.ComponentMobility.MOVABLE); e.set_editor_property('intensity_units',u.LightUnits.CANDELAS); e.set_intensity(g*4); e.set_attenuation_radius(z1-zz+420); e.set_outer_cone_angle(34.); e.set_inner_cone_angle(16.); e.set_light_color(u.LinearColor(.36,.56,1.,1)); e.set_cast_shadows(True)
        for n,v in (('max_draw_distance',2600.),('max_distance_fade_range',500.),('volumetric_scattering_intensity',4.),('specular_scale',.35),('source_radius',6.)): e.set_editor_property(n,v)
        l.set_editor_property('tags',['ElektrikDisi','LanetEsik']); s.kayit(l,'Gok_'+oda,'Isik'); sv=u.load_asset(KL+'/MI_KK_SivaMoloz')
        for i in range(7): b=s.rs.uniform(1.5,2.9); s._koy2('GokMoloz',oda,u.load_asset(MK+'/SM_KK_Moloz%d'%(i%4)),(cx+s.rs.gauss(0,w*.24),cy+s.rs.gauss(0,h*.24)),s.rs.uniform(0,360),0,sv,(b,b,b*.8),False)
        s.fx(VFX+'Water/P_Water_Dripping_A',cx+.4,cy-.3,z0-4,.45); s.fx('/Game/StarterContent/Particles/P_Ambient_Dust',cx,cy,zz+160,.5); s.sayac['gok']=s.sayac.get('gok',0)+1
    # ---- yasayan ortam ----
    def fx(s,y,x,yy,z,o=1.,ad='Efekt'):
        m=u.load_asset(y)
        if not m: s.yok.add(y); return
        a=S.spawn_actor_from_object(m,s.p(x,yy,z)); a.set_actor_scale3d(u.Vector(o,o,o)); 
        for c in a.get_components_by_class(u.PrimitiveComponent): c.set_editor_property('ld_max_draw_distance',2200.)
        s.sayac['efekt']=s.sayac.get('efekt',0)+1; return s.kayit(a,ad,'Efekt')
    def canlan(s,a,tur,genlik=4.,frek=.22,piv=None,faz=-1.,yon=0.,bagli=(),**k):
        """duran esyayi kendi kendine hareket eden esyaya cevirir"""
        c=a.static_mesh_component; o,e=a.get_actor_bounds(False); T=a.get_actor_transform(); w=a.get_actor_rotation().yaw; P=piv or (u.Vector(o.x,o.y,o.z+e.z) if tur=='SARKAC' else u.Vector(o.x,o.y,o.z-e.z))
        b=S.spawn_actor_from_class(u.KoridorHareketli,P,u.Rotator(0,0,0 if tur=='SARKAC' else w+yon)); q=b.get_component_by_class(u.StaticMeshComponent); q.set_static_mesh(c.static_mesh); q.set_world_transform(T,False,False)
        for i in range(c.get_num_materials()): q.set_material(i,c.get_material(i))
        q.set_overlay_material(c.get_editor_property('overlay_material')); q.set_cast_shadow(c.cast_shadow); q.set_force_disable_nanite(bool(c.get_editor_property('overlay_material'))); b.set_editor_property('tur',getattr(u.KorHareketTuru,tur))
        for n,v in dict(genlik=genlik,frekans=frek,faz=faz,**k).items(): b.set_editor_property(n,v)
        for x in bagli:
            if isinstance(x,u.StaticMeshActor): x.static_mesh_component.set_mobility(u.ComponentMobility.MOVABLE)
            R=u.AttachmentRule.KEEP_WORLD; x.attach_to_actor(b,'',R,R,R,False)
        ad=a.get_actor_label(); f=a.get_folder_path(); s.akt.remove(a); S.destroy_actor(a); b.set_actor_label(ad+'_Canli'); b.set_folder_path(f); s.akt.append(b); s.sayac[tur]=s.sayac.get(tur,0)+1; return b
    def bul(s,oda,*p): return [a for a in s.akt if isinstance(a,u.StaticMeshActor) and a.get_actor_label().startswith('KK_'+oda+'_') and any(q in a.get_actor_label() for q in p)]
    def fare(s,oda):
        r=s.O[oda]
        for _ in range(40):
            x=s.rs.choice((r[0]+.35,r[2]-.35)) if s.rs.random()<.5 else s.rs.uniform(r[0]+.4,r[2]-.4); y=s.rs.uniform(r[1]+.4,r[3]-.4) if x in (r[0]+.35,r[2]-.35) else s.rs.choice((r[1]+.35,r[3]-.35)); z=Z[s.K[oda]]
            if not s._bos(x-.18,y-.18,x+.18,y+.18,z+1,z+18): continue
            a=S.spawn_actor_from_class(u.SkeletalMeshActor,s.p(x,y,z),u.Rotator(0,0,s.rs.uniform(0,360))); c=a.skeletal_mesh_component; c.set_skeletal_mesh_asset(u.load_asset('/Game/Hayvanlar/Fare2/A_Fare_Bekle')); o,e=a.get_actor_bounds(False); k=11./max(e.x,e.y,.01); a.set_actor_scale3d(u.Vector(k,k,k)); c.set_editor_property('animation_mode',u.AnimationMode.ANIMATION_SINGLE_NODE); d=u.SingleAnimationPlayData(); d.set_editor_property('anim_to_play',u.load_asset('/Game/Hayvanlar/Fare2/A_Fare_Bekle_Anim')); d.set_editor_property('saved_looping',True); d.set_editor_property('saved_playing',True); d.set_editor_property('saved_position',s.rs.uniform(0,1)); c.set_editor_property('animation_data',d); c.set_collision_profile_name('NoCollision'); c.set_editor_property('ld_max_draw_distance',1500.)
            o,e=a.get_actor_bounds(False); a.add_actor_world_offset(u.Vector(0,0,z-(o.z-e.z)),False,False); s.kayit(a,'Fare_'+oda,'Efekt'); s.sayac['fare']=s.sayac.get('fare',0)+1; return
    def ses(s,y,vol,p=None,uzak=900.,perde=1.):
        w=u.load_asset(y)
        if not w: s.yok.add(y); return
        a=S.spawn_actor_from_class(u.AmbientSound,p or u.Vector(s.ox,s.oy,Z[s.katlar[-1]]+100)); c=a.audio_component; c.set_editor_property('sound',w); c.set_editor_property('volume_multiplier',vol); c.set_editor_property('pitch_multiplier',perde)
        c.set_editor_property('sound_class_override',u.load_asset('/Game/Mahzen/Audio/SC_Efekt'))
        if p is None: c.set_editor_property('allow_spatialization',False)
        else:
            c.set_editor_property('allow_spatialization',True); c.set_editor_property('override_attenuation',True); q=u.SoundAttenuationSettings()
            for n,v in (('attenuation_shape_extents',u.Vector(120,0,0)),('falloff_distance',uzak),('distance_algorithm',u.AttenuationDistanceModel.NATURAL_SOUND),('enable_occlusion',True),('occlusion_volume_attenuation',.35)):
                try: q.set_editor_property(n,v)
                except Exception as ex: s.uyari.append('ses %s'%n)
            c.set_editor_property('attenuation_overrides',q)
        s.sayac['ses']=s.sayac.get('ses',0)+1; return s.kayit(a,'Ses_'+y.split('/')[-1],'Ses')
    def rasgele_ses(s,L,a0,a1,m0,m1,sev):
        a=S.spawn_actor_from_class(u.AmbiyansTesadufi,s.p(0,0,Z[s.katlar[-1]]+100)); a.set_editor_property('sesler',[u.load_asset(q) for q in L]); a.set_editor_property('sonum',u.load_asset(AU+'Att_Ugultu'))
        for n,v in dict(min_aralik=a0,max_aralik=a1,min_mesafe=m0,max_mesafe=m1,seviye=sev,perde_min=.82,perde_max=1.12).items(): a.set_editor_property(n,v)
        s.kayit(a,'SesRasgele','Ses')
    def yasam(s):
        mer=lambda o:((s.O[o][0]+s.O[o][2])/2,(s.O[o][1]+s.O[o][3])/2)
        for oda in s.SARKAN:                                                       # sallanan lamba: isigi da birlikte sallanir
            B=lambda p:[a for a in s.akt if a.get_actor_label().split('_',2)[1:]==[p,oda]]; L,Sp=B('Lamba'),B('Spot')+B('Isik')
            if not L or not Sp: print('SARKAN yok',oda); continue
            l=min(L,key=lambda a:min((a.get_actor_bounds(False)[0]-q.get_actor_location()).length() for q in Sp)); o,e=l.get_actor_bounds(False); T=u.Vector(o.x,o.y,o.z+e.z+30); s.canlan(l,'SARKAC',3.4,.24,T,bagli=[q for q in Sp+B('Ampul') if (q.get_actor_location()-o).length()<120])
        for oda,y,n in s.KACAN:
            for a in s.bul(oda,y)[:n]: s.canlan(a,'GOZDEN_KACAN',yon=90. if y not in ('office_chair',) else 0.,menzil_min=190.,maks_kayma=70.,kayma_hizi=11.,donme_hizi=26.)
        for oda,y in s.SALINCAK:
            for a in s.bul(oda,y)[:1]: s.canlan(a,'SALINCAK',5.5,.30)
        for o in s.FARE: s.fare(o)
        for o,x,y in s.DAMLA:
            r=s.O[o]; c=(r[0]+(r[2]-r[0])*x,r[1]+(r[3]-r[1])*y); s.fx(VFX+'Water/P_Water_Dripping_A',*c,Z[s.K[o]]+YUK-6+s.ek.get(o,0),.35); m=u.load_asset(KANY+'MI_Su_%d'%(1+len(o)%4)); s.iz(o,'MI_Su_%d'%(1+len(o)%4),x,y,s.rs.uniform(0,360),130,130) if m else None
        for o,x,y,z,k in s.BUHAR: r=s.O[o]; s.fx('/Game/StarterContent/Particles/P_Steam_Lit',r[0]+(r[2]-r[0])*x,r[1]+(r[3]-r[1])*y,Z[s.K[o]]+z,k*.4); s.ses(SA+'Steam01',.16,s.p(r[0]+(r[2]-r[0])*x,r[1]+(r[3]-r[1])*y,Z[s.K[o]]+z),800.)
        for o in s.TOZ: s.fx('/Game/StarterContent/Particles/P_Ambient_Dust',*mer(o),Z[s.K[o]]+150,.6)
        for a in [a for a in s.akt if '_AtesVarili' in a.get_actor_label()]: o,e=a.get_actor_bounds(False); x,y=(o.x-s.ox)/100,(o.y-s.oy)/100; s.fx(VFX+'Sparks/P_Embers_A',x,y,o.z+e.z+8,.5); s.ses(SA+'Fire01',s.ATES,u.Vector(o.x,o.y,o.z+e.z),1100.)
        for a in [a for a in s.akt if a.get_actor_label().startswith('KK_Mesale')][:5]: s.ses(SA+'Fire01',s.ATES*.45,a.get_actor_location(),650.,1.12)
    def sesler(s):
        for y,v in s.UGULTU: s.ses(y,v)
        n=0
        for a in [a for a in s.akt if '_Spot_' in a.get_actor_label()]:
            o=a.get_actor_label().split('_Spot_')[1]
            if s.ISK.get(o) in ('yanson','bozuk') and n<9: s.ses(SA+('Light01' if n%2 else 'Light02'),s.CIZIRTI,a.get_actor_location(),720.,.9+.03*(n%5)); n+=1
        s.rasgele_ses([AU+'Uretilen/AnaMenu_Damla'],4.,11.,250.,900.,.30); s.rasgele_ses([AU+q for q in s.UZAK],22.,55.,900.,2400.,.42)
    # ---- renk ve sadelik ----
    def renkler(s):
        mi={}; n=0; o=u.load_asset(KL+'/M_KK_OrtuR'); km=s.KM
        for a in s.akt:
            if not isinstance(a,u.StaticMeshActor) or not a.static_mesh_component.static_mesh: continue
            c=a.static_mesh_component; ad=a.get_actor_label(); y=ad+c.static_mesh.get_name(); t=next((v for k,v in TON2 if k in y),None)
            if ad.startswith('KK_Kiris') and c.get_material(0)==s.M['tavan']: c.set_material(0,km); continue
            if t is None or not c.get_materials() or ('drawer_cabinet' not in y and any(m and m.get_name().startswith('MI_KK') for m in c.get_materials())) or any(m and m.get_blend_mode() in (u.BlendMode.BLEND_TRANSLUCENT,u.BlendMode.BLEND_ADDITIVE) for m in c.get_materials()): continue
            r=s.rs.choice(t[1]); k=(t[0],r)
            if k not in mi: mi[k]=u.load_asset(KL+'/'+_orad(t[0],r))
            c.set_overlay_material(mi[k]); c.set_overlay_material_max_draw_distance(0.); n+=1
        say={}; sil=[]
        for a in s.akt:                                                            # ayni duvar esyasinin yan yana tekrari
            if not isinstance(a,u.StaticMeshActor): continue
            ad=a.get_actor_label(); f=str(a.get_folder_path())
            for k,en in (('Fuse_Box',1),('security_camera',1),('G_Poster',3),('wall_clock',99)):
                if k in ad and '/Esya/' in f: say[(f,k)]=say.get((f,k),0)+1; sil+=[a] if say[(f,k)]>en else []
            if ad.startswith('KK_Ag_K '): sil.append(a)
        for a in set(sil): s.akt.remove(a); S.destroy_actor(a)
        g=0
        for a in s.akt:                                                            # hiz: el kadar esyanin golgesi gorunmuyor
            if isinstance(a,u.StaticMeshActor) and ('/Esya/' in str(a.get_folder_path())+'/' or 'Radyator' in a.get_actor_label()):
                _,e=a.get_actor_bounds(False); q=a.static_mesh_component
                if max(e.x,e.y,e.z)<24 and q.cast_shadow: q.set_cast_shadow(False); g+=1
                if max(e.x,e.y,e.z)<14: q.set_editor_property('ld_max_draw_distance',1400.)
        nn=0
        for a in s.akt:                                                            # Nanite modelde ortu malzemesi CIZILMIYOR (30.12): 630 esyanin 543'u hic koyulmamisti
            if isinstance(a,u.StaticMeshActor) and a.static_mesh_component.get_editor_property('overlay_material'): a.static_mesh_component.set_force_disable_nanite(True); nn+=1
        print('RENK nanitesiz',nn,n,'cesit',len(mi),'silinen',len(sil),'golgesiz',g)
    def esik(s):
        K=[a for a in s.O if a.startswith('K ')]
        for i,a in enumerate(K):
            for b in K[i+1:]:
                o=s.ortak(a,b) if s.K[a]==s.K[b] else None
                if o: z=Z[s.K[a]]; q=(o[1]-.10,o[2]+KL2,o[1]+.10,o[3]-KL2) if o[0]==0 else (o[2]+KL2,o[1]-.10,o[3]-KL2,o[1]+.10); e=s.kutu('Esik',q[0],q[1],z-2,q[2],q[3],z+.8,s.KM,'Ayrinti'); e.static_mesh_component.set_collision_profile_name('NoCollision'); e.static_mesh_component.set_cast_shadow(False); s.sayac['esik']=s.sayac.get('esik',0)+1
    def su(s,oda,g=1.7):
        a=next(a for a in s.akt if a.get_actor_label()=='KK_Zemin_'+oda); a.static_mesh_component.set_material(0,s.M['suz']); s.sayac['su']=s.sayac.get('su',0)+1
    def kur(s):
        s.ek={}; super().kur(); s.KM=u.load_asset(KL+'/'+s.KEMER[0]); s.renkler(); s.esik()
        for o,dz in s.YUKSEK.items(): s.yukselt(o,dz)
        for q in s.GOK: s.gok(*q)
        for o in s.KOVA: s.su(o)
        s.yasam(); s.ozel(); s.sesler(); print('YUZ',s.AD,s.sayac,'yok',sorted(s.yok))
    def ozel(s): pass
    def ayar(s,ad,**k):
        y=KL+'/'+ad
        if not EL.does_asset_exist(y): return
        m=u.load_asset(y); [ML.set_material_instance_vector_parameter_value(m,q,u.LinearColor(*v,1)) if isinstance(v,tuple) else ML.set_material_instance_scalar_parameter_value(m,q,v) for q,v in k.items()]; ML.update_material_instance(m); EL.save_loaded_asset(m)
UZ=lambda *a: tuple(a)
class Karakol8(Yuz,Karakol7):
    LEVHAZ=(.016,.026,.048); LEVHAY=(205,200,175); AYPEN=7; YUKSEK={'Giriş':130,'Garaj':190,'Nezarethane':110}; GOK=(('Garaj',.55,.52,2.4,1.9),('K İniş',.5,.55,1.5,1.7,34000.)); PENSIZ=('Sorgu odası','Kamera odası','Garaj','K İniş')
    SONLAR=(('G_Pano',118,1.),('T:fire_alarm',140,1.6),('G_Poster',120,1.),('T:wall_clock',190,1.2)); SARKAN=('Sorgu odası','K Güney','Kapatılan dosya'); KACAN=(('Kamera odası','office_chair',1),('Giriş','monobloc',2),('Arşiv','drawer_cabinet',0)); FARE=('Eski hücreler','Depo','K Bodrum 3','Arşiv','Nezarethane','Kazan dairesi')
    DAMLA=(('K Bodrum',.4,.35),('Eski hücreler',.6,.3),('Tuvalet',.5,.5),('K Bodrum 3',.7,.6),('Arşiv',.35,.6)); BUHAR=(('Kazan dairesi',.42,.62,150,.8),); TOZ=('Arşiv','Kanıt deposu','Memur odası'); UGULTU=((AU+'Ortam/Ortam_Magara',.30),(SA+'Starter_Wind06',.07)); UZAK=('Mobilya/Mob_Metal_Ac_1','Mobilya/Mob_Metal_Kapat_1','SFX/doorClose_1','Uretilen/Kapi_Vurma_1','Eylem/Zincir','SFX/impactMetal_medium_001','Uretilen/AnaMenu_Gicirti2'); KOVA=('Arşiv','Eski hücreler')
    def malz(s):
        super().malz(); f=s.M['fayans']; b=s.dm('KarBeton','Concrete034',(.060,.062,.058),Boyut=260.,Soyuk=0.); mt=s.dm('KarSac','Metal032',(.040,.047,.046),Boyut=120.,Soyuk=0.); a=s.dm('KarAhsap','WoodFloor051',(.075,.050,.032),Boyut=130.,Boya=0.,Soyuk=0.); s.DUV={'Tuvalet':[(0,175,f)],'Çay ocağı':[(0,150,f)],'Sorgu odası':[(0,YUK,b)],'Silah odası':[(0,YUK,mt)],'Memur odası':[(0,108,a)],'Müracaat':[(0,108,a)],'Kamera odası':[(0,YUK,s.dm('KarKamera','Plaster002',(.050,.058,.060),(.022,.028,.032)))]}
    def odalar(s):
        G=s.uygula; G('Bekleme',F=['T:korean_public_payphone_01','T:vintage_cabinet_01','T:metal_trash_can'],Y=[('T:vintage_suitcase',['T:vintage_suitcase']),'pile_of_clothes'],D=['T:plastic_monobloc_chair_01']*2); s.iz('Bekleme','MI_Kan_Birikinti_3',.55,.45,30,140,140)
        G('Müracaat',Y=['T:trashbag'],D=['office_chair'][:0],U=['T:vintage_telephone_wall_clock'][:0] or ['T:cigarette_pack','K_Kupa','T:clipboard'],en=3); G('Soyunma',F=['T:vintage_crutches_01'],Y=['pile_of_clothes']); G('Eski hücreler',Y=['SM_Skeleton_Pile_01']); s.yere('Nezarethane','low_poly_dead_body_covered_game_ready',1.,ara=.35); s.iz('K Orta','MI_Kan_Akinti_4',.5,0,0,150,90,False,'K',140)
        G('Gözlem',W=[('G_Pano',118)]); G('Memur odası',D=['T:modern_arm_chair_01'],Y=['T:trashbag'])
class Mezbaha8(Yuz,Mezbaha7):
    LEVHAZ=(.060,.012,.010); LEVHAY=(205,195,165); AYPEN=6; YUKSEK={'Kesim salonu':190,'Ağıl':120}; GOK=(('Kesim salonu',.5,.5,2.6,1.7),('Ağıl',.35,.45,1.9,1.6)); PENSIZ=('Soğuk depo','Dondurucu','Kesim salonu')
    SONLAR=(('SM_Torture_Devices_Chains',105,1.1),('T:garden_hose_wall_mounted_01',110,1.),('T:bull_head',150,1.),('T:rusted_hacksaw',145,1.4)); SARKAN=('K Ara','Bayıltma','Soyunma'); KACAN=(('Soyunma','wooden_stool',1),('Veteriner','stool',1)); FARE=('Ağıl','Kazan dairesi','Paketleme','Soyunma','K Arka','Kesim salonu')
    DAMLA=(('Duşlar',.5,.45),('Soğuk depo',.6,.5),('K Arka',.3,.5),('Kesim salonu',.7,.6)); BUHAR=(('Kazan dairesi',.45,.45,150,.8),('Soğuk depo',.5,.85,10,.9),('Dondurucu',.25,.2,10,1.)); TOZ=('Ağıl','Paketleme'); UGULTU=(('/Game/Dungeon/Audio/S_Cave_Audio',.22),(AU+'Ortam/Ortam_Magara',.20)); UZAK=('Eylem/Zincir','SFX/impactMetal_medium_000','SFX/impactMetal_medium_001','Mobilya/Mob_Metal_Kapat_2','Uretilen/AnaMenu_Gicirti3','SFX/doorClose_2')
    def malz(s):
        super().malz(); pn=s.dm('MezPanel','Metal032',(.085,.092,.088),Boyut=160.,Kan=.5,Soyuk=0.); a=s.dm('MezTahta','WoodFloor051',(.085,.062,.042),Boyut=150.,Boya=0.,Soyuk=0.); t=s.dm('MezBeton','Concrete034',(.055,.050,.044),Boyut=260.,Soyuk=0.); s.DUV={'Soğuk depo':[(0,YUK,pn)],'Dondurucu':[(0,YUK,pn)],'Ağıl':[(0,175,a),(175,YUK,t)],'Kazan dairesi':[(0,YUK,t)],'Ofis':[(0,105,a),(105,YUK,s.dm('MezOfis','PaintedPlaster017',(.115,.105,.080)))],'Paketleme':[(0,YUK,s.dm('MezPaket','PaintedPlaster017',(.090,.092,.080),(.060,.022,.016)))]}
    def odalar(s):
        G=s.uygula; G('Veteriner',F=['T:vintage_cabinet_01','T:metal_office_desk','T:medical_box'],U=KASAP_U,en=5,W=[('G_Pano',118)]); G('Duşlar',Y=['pile_of_clothes','T:rubber_boots']); G('Bayıltma',C=['T:wooden_bucket_02']); s.iz('Bayıltma','MI_Kan_Sicrama_3',.45,0,0,170,170,False,'K',130); G('Ofis',D=['T:metal_stool_01'],Y=['T:trashbag'])
        s.yere('Soğuk depo','low_poly_dead_body_covered_game_ready',1.,ara=.3); G('Ağıl',Y=['T:compost_bag_02','T:dry_branches_medium_01']); G('Paketleme',C=['T:industrial_storage_cart'])
    def ozel(s):                                                                   # kancadaki govdeler hafifce sallanir
        th=s.dm('MezCit','WoodFloor051',(.060,.045,.032),Boyut=90.,Boya=0.,Soyuk=0.)
        for a in s.akt:
            if isinstance(a,u.StaticMeshActor):
                ad=a.get_actor_label(); c=a.static_mesh_component
                if 'Cit' in ad and c.get_material(0)==s.M['pas']: c.set_material(0,th)
                elif 'KantarDirek' in ad or 'KantarKadran' in ad: c.set_material(0,s.M['pas'])
        L=[a for a in s.akt if a.get_actor_label().endswith('_Karkas')]; P=[L[i:i+2] for i in range(0,len(L)-1,2)]
        for i,(a,b) in enumerate(P):
            if i%2: continue
            o,e=a.get_actor_bounds(False); q,_=b.get_actor_bounds(False); m=(o+q)*.5; T=u.Vector(m.x,m.y,o.z+e.z+34); f=s.rs.uniform(0,6); g=s.rs.uniform(1.2,2.6); [s.canlan(x,'SARKAC',g,.17,T,f) for x in (a,b)]
class Okul8(Yuz,Okul7):
    LEVHAZ=(.016,.040,.034); LEVHAY=(215,208,180); AYPEN=10; YUKSEK={'Spor salonu':300,'Kapatılan oda':110}; GOK=(('Spor salonu',.45,.5,3.0,2.4,70000.),('Erkek yatakhanesi',.5,.5,1.9,1.6,36000.)); PENSIZ=('Kapatılan oda','Ortak duş','Kütüphane')
    SONLAR=(('G_Pano',118,1.),('T:fancy_picture_frame_02',130,1.3),('SM_Broken_Mirror' if False else 'T:ornate_mirror_01',105,1.2),('T:wall_clock',190,1.2)); SARKAN=('K Orta','Etüt','Müzik odası','K Batı üst'); KACAN=(('Revir','wheelchair',1),('Müzik odası','sandalye',2),('Sınıf 2','sandalye',2),('Giriş','painted_wooden_chair',1)); SALINCAK=(('Kapatılan oda','Rockingchair'),); FARE=('Yemekhane','Malzeme odası','Mutfak','Bavul odası','Ortak duş','Laboratuvar')
    DAMLA=(('Ortak duş',.4,.4),('K Güney üst',.6,.5),('Çamaşırhane',.6,.4),('K Kuzey üst',.3,.4)); BUHAR=(('Ortak duş',.8,.3,5,.7),); TOZ=('Kütüphane','Kapatılan oda','Bavul odası','Müzik odası'); UGULTU=((SA+'Starter_Wind05',.16),(AU+'Ortam/Ortam_Magara',.16)); UZAK=('SFX/footstep_wood_001','SFX/doorClose_1','SFX/doorOpen_2','Uretilen/AnaMenu_Gicirti1','Uretilen/AnaMenu_Gicirti3','Mobilya/Mob_Dolap_Kapat_1','Uretilen/Kapi_Vurma_2','Mobilya/Mob_Cekmece_Kapat_2')
    def malz(s):
        super().malz(); f=s.M['fayans']; D=s.dm; a=D('OkAhsap','WoodFloor051',(.080,.050,.030),Boyut=130.,Boya=0.,Soyuk=0.); s.DUV={'Kız yatakhanesi':[(0,YUK,D('OkKiz','PaintedPlaster017',(.150,.112,.100),(.105,.050,.048),Serit=131.))],'Erkek yatakhanesi':[(0,YUK,D('OkErkek','PaintedPlaster017',(.125,.130,.115),(.028,.050,.088),Serit=131.))],'Müdür odası':[(0,118,a),(118,YUK,D('OkMudur','Wallpaper002A',(.050,.070,.050),Boyut=160.,Soyuk=.3))],'Kütüphane':[(0,YUK,D('OkKitap','PaintedPlaster017',(.110,.085,.055),(.055,.032,.020)))],'Spor salonu':[(0,170,a),(170,YUK,D('OkSpor','PaintedPlaster017',(.125,.115,.085)))],
            'Kapatılan oda':[(0,YUK,D('OkYanik','Concrete034',(.030,.026,.023),Boyut=240.,Leke=1.,Soyuk=.6))],'Mutfak':[(0,175,f)],'Laboratuvar':[(0,150,f)],'Ortak duş':[(0,YUK,f)],'Müzik odası':[(0,100,a),(100,YUK,D('OkMuzik','Wallpaper001A',(.110,.060,.040),Boyut=170.,Soyuk=.35))],'Belletmen':[(0,YUK,D('OkBel','PaintedPlaster017',(.120,.115,.080),(.050,.058,.032)))],'Sınıf 2':[(0,YUK,D('OkSinif2','PaintedPlaster017',(.105,.100,.090),(.055,.050,.046),Serit=131.))],'Malzeme odası':[(0,YUK,D('OkMalz','Concrete034',(.070,.066,.058),Boyut=260.,Soyuk=0.))],'Yemekhane':[(0,YUK,D('OkYemek','PaintedPlaster017',(.140,.128,.080),(.085,.058,.022),Serit=131.))]}
    def odalar(s):
        G=s.uygula; s.daire('Spor salonu',.45,.5,'SchoolChair_01_1k',10,2.0,bos=(2,)); s.mumlar('Spor salonu',.45,.5,9,.7,('T:rubber_duck_toy',2.,0)); G('Malzeme odası',F=['T:drawer_cabinet','T:metal_tool_chest','T:wooden_military_crate'],Y=['T:trashbag','T:old_tyre'],U=ALET_U,en=4,D=['SchoolChair_01_1k']*2); s.yere('Kapatılan oda','T:Rockingchair_01',1.,ara=.4)
        G('Kız yatakhanesi',W=[('T:ornate_mirror_01',110)],Y=[('T:vintage_suitcase',['T:vintage_suitcase'])]); s.iz('Kız yatakhanesi','MI_Kan_Akinti_2',.5,0,0,150,90,False,'K',135); G('Belletmen',W=[('SM_Keyholder_01',150)],F=['T:sofa_03']); G('Etüt',F=['wooden_bookshelf_worn_1k'],Y=[('SM_Books_05',['SM_Books_06'])]*2,W=[('G_Pano',118)])
        G('Revir',F=['T:vintage_crutches_01','T:vintage_cabinet_01'],W=[('G_Poster',130)]); G('Müzik odası',F=['T:scandinavian_masonry_heater'][:0]+['T:chinese_console_table'],U=['T:Ukulele_01','T:portable_cassette_player'],en=2); G('Kütüphane',Y=[('SM_Books_02',['SM_Books_09'])]*3,D=['dining_chair_02_2k']); G('Laboratuvar',F=['T:vintage_cabinet_01'],W=[('G_Poster',130),('T:fancy_picture_frame_01',150)]); G('Bavul odası',Y=['pile_of_clothes',('T:vintage_suitcase',['T:vintage_suitcase','T:vintage_suitcase'])]*2)
class Otel8(Yuz,Otel7):
    LEVHAZ=(.075,.050,.020); LEVHAY=(22,14,8); AYPEN=8; PERDE=True; TAHTA=.2; YUKSEK={'Oda 4':110}; GOK=(('Oda 3',.5,.45,1.7,1.5,34000.),); PENSIZ=('Kat hizmetleri','Servis geçidi','Mutfak','Oda 3')
    SONLAR=(('T:fancy_picture_frame_02',130,1.6),('T:ornate_mirror_01',105,1.2),('T:hanging_picture_frame_03',130,1.5),('T:lion_head',160,1.)); SARKAN=('K Odalar','Oda 1','Personel odası','K Bodrum Batı'); KACAN=(('Oda 2','ArmChair_01',1),('Balo salonu','sandalye',3),('Lobi','chinese_armchair',1)); SALINCAK=(('Oda 4','Rockingchair'),); FARE=('Kömürlük','Şarap mahzeni','Mutfak','Çamaşırhane','K Bodrum')
    DAMLA=(('K Bodrum Arka',.4,.4),('Çamaşırhane',.6,.6),('K Odalar',.7,.5),('Şarap mahzeni',.7,.8)); BUHAR=(('Kazan dairesi',.35,.45,150,.8),('Çamaşırhane',.2,.15,90,.6)); TOZ=('Balo salonu','Oda 6','Lobi'); UGULTU=((AU+'Ortam/Ortam_Magara',.22),(SA+'Starter_Wind06',.09)); UZAK=('Uretilen/AnaMenu_Gicirti1','Uretilen/AnaMenu_Gicirti2','SFX/footstep_wood_003','SFX/doorClose_2','Mobilya/Mob_Dolap_Ac_2','Uretilen/Kapi_Vurma_3','Mobilya/Mob_Kapak_Kapat_1'); KOVA=('Çamaşırhane',)
    def kagit(s,ad,ze,de,yr=.40):
        y=KL+'/MI_KK_OtelD_'+ad; m=u.load_asset(y) if EL.does_asset_exist(y) else EL.duplicate_asset(KL+'/MI_KK_OtelDesen2',y)
        for q,v in (('Zemin',ze),('Desen',de)): ML.set_material_instance_vector_parameter_value(m,q,u.LinearColor(*v,1))
        ML.set_material_instance_scalar_parameter_value(m,'Yirtik',yr); ML.update_material_instance(m); EL.save_loaded_asset(m); return m
    def malz(s):
        super().malz(); W=s.kagit; H=97; s.DUV={'Oda 1':[(H,YUK,W('Yesil',(.026,.060,.040),(.150,.140,.070)))],'Oda 2':[(H,YUK,W('Mavi',(.024,.042,.075),(.120,.130,.120)))],'Oda 3':[(H,YUK,W('Hardal',(.135,.088,.026),(.060,.030,.014),.55))],'Oda 4':[(H,YUK,W('Mor',(.060,.026,.058),(.165,.120,.090)))],'Oda 6':[(H,YUK,W('Yanik',(.022,.018,.016),(.060,.030,.020),.75))],'Lobi':[(H,YUK,W('Lobi',(.020,.045,.034),(.200,.150,.065),.25))],'Restoran':[(H,YUK,W('Restoran',(.070,.040,.022),(.170,.120,.060)))],'Resepsiyon ofisi':[(H,YUK,s.dm('OtOfis','PaintedPlaster017',(.110,.095,.062)))],'Kat hizmetleri':[(H,YUK,s.dm('OtHizmet','PaintedPlaster017',(.105,.108,.088)))],'Servis geçidi':[(0,YUK,s.M['fayans'])]}
    def odalar(s):
        G=s.uygula; s.yere('Oda 4','low_poly_dead_body_covered_game_ready',1.,ara=.3); G('Lobi',F=['T:sofa_03','T:potted_plant_02']); s.iz('Lobi','MI_Kan_Akinti_1',.5,0,0,150,90,False,'G',140); G('Personel odası',D=['painted_wooden_chair_01_2k'],W=[('G_Pano',118)]); G('Servis geçidi',Y=['T:plastic_crate_01']); G('Kömürlük',C=['T:wooden_bucket_02'],F=['T:barrel_stove'][:0])
        G('Oda 1',W=[('SM_Clothing_Hook_01',160)]); G('Oda 2',U=['T:vintage_video_camera','T:vintage_radio_transceiver','T:cassette_player'],en=4); G('Oda 3',Y=['T:dry_branches_medium_01']); G('Şarap mahzeni',Y=['T:wooden_crate_02','SM_Skeleton_Pile_03']); G('Balo salonu',Y=['T:trashbag'],D=['dining_chair_02_2k']*2); G('Resepsiyon ofisi',D=['T:chinese_armchair']); G('Restoran',D=['dining_chair_02_2k']*2)
