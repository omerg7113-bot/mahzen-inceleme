# Yeni karakol plani icin mimari + isik (30.12). dolgu'dan SONRA exec edilir.
def _kemer(m,r):
    W,Rk,Zs,D=79.,69.,184.,17.                                                      # yari genislik, ic yaricap, uzengi yuksekligi, yari derinlik
    for s in (-1,1):
        _GP.append_box(m,_GO(),_T(s*(W-5),0,0),10,D*2,Zs-8); _GP.append_box(m,_GO(),_T(s*(W-7),0,Zs-8),14,D*2+6,8); _GP.append_box(m,_GO(),_T(s*(W-6.5),0,0),13,D*2+6,16)
    n=40
    for i in range(n):
        x=-W+(i+.5)*2*W/n; h=Zs+math.sqrt(max(0,Rk*Rk-x*x)); _GP.append_box(m,_GO(),_T(x,0,h),2*W/n+.05,D*2-4,281-h)
    k=13
    for i in range(k):
        a=math.pi*(i+.5)/k; rr=Rk+7.5; q=r.uniform(-.8,.8); _GP.append_box(m,_GO(),u.Transform(u.Vector(math.cos(a)*(Rk-.5),0,Zs+math.sin(a)*(Rk-.5)),u.Rotator(0,math.degrees(a)-90,0),u.Vector(1,1,1)),Rk*math.pi/k*.95,D*2+q+(4 if i==k//2 else 0),13 if i!=k//2 else 17)
def _kemer_genis(m,r):                                                             # 3,4 m koridor: basik kemer, ayaklar uzatilmadan
    W,Rx,Rz,Zs,D=164.,150.,62.,190.,17.
    for s in (-1,1): _GP.append_box(m,_GO(),_T(s*(W-7),0,0),14,D*2,Zs-8); _GP.append_box(m,_GO(),_T(s*(W-9),0,Zs-8),18,D*2+6,8); _GP.append_box(m,_GO(),_T(s*(W-8.5),0,0),17,D*2+6,16)
    n=64
    for i in range(n): x=-W+(i+.5)*2*W/n; h=Zs+Rz*math.sqrt(max(0,1-(x/Rx)**2)); _GP.append_box(m,_GO(),_T(x,0,h),2*W/n+.05,D*2-4,281-h)
    k=21
    for i in range(k):
        a=math.pi*(i+.5)/k; q=r.uniform(-.8,.8); c=(Rx*math.cos(a),Rz*math.sin(a)); ny,nx=c[1]/Rz**2,c[0]/Rx**2; g=math.degrees(math.atan2(ny,nx)); b=[(Rx*math.cos(math.pi*j/k),Rz*math.sin(math.pi*j/k)) for j in (i,i+1)]
        _GP.append_box(m,_GO(),u.Transform(u.Vector(c[0],0,Zs+c[1]-.5),u.Rotator(0,g-90,0),u.Vector(1,1,1)),math.dist(*b)*.96,D*2+q+(4 if i==k//2 else 0),13 if i!=k//2 else 17)
def _titrek(ad,hiz,alt):
    y=KL+'/'+ad
    if EL.does_asset_exist(y): return u.load_asset(y)
    m=_mat(ad); m.set_editor_property('material_domain',u.MaterialDomain.MD_LIGHT_FUNCTION)
    ok=_cust(m,"float t=Zm*%s; float n=.6*G.n(float2(t,3.7))+.4*G.n(float2(t*2.3,9.1)); return lerp(%s,1.0,smoothstep(.2,.75,n)).xxx;"%(hiz,alt),[('Zm',u.MaterialExpressionTime,{})],[('',u.MaterialProperty.MP_EMISSIVE_COLOR)]); ML.recompile_material(m); EL.save_loaded_asset(m); print('TITREK',ad,ok); return m
class Atmosfer:
    DOLG=.22; KAGIT=1.2
    ISK={}; MESALE=(); VARIL=(); ACIL=(); KEMER=('MI_KK_Kemer','Concrete034',(.066,.061,.050),.5)
    PPV=dict(color_contrast=1.10,film_toe=.50,color_saturation=.80)
    def koridor(s,oda,F,W,Y,D=(),civ=1): super().koridor(oda,[],[q for q in W if q[1]>90],[],(),civ)     # koridor zemini BOS: kosarken takilma olmaz
    def _dene(s,oda,n,w,der,z0,z1,kapidan=0.): return None if oda.startswith('K ') and z0<30 and z1>20 else super()._dene(oda,n,w,der,z0,z1,kapidan)
    def ayrinti(s):
        super().ayrinti(); me=_asset('SM_KK_Kemer3',_kemer_genis); tg=ornek(s.KEMER[0],s.KEMER[1],Ust=s.KEMER[2],Alt=s.KEMER[2],Serit=0.,Boyut=150.,Kir=1.3,Leke=1.,Derin=1.,Boya=s.KEMER[3]); n=0; kr=[a for a in s.O if a.startswith('K ')]; L=[]
        for i,a in enumerate(kr):
            for b in kr[i+1:]:
                o=s.ortak(a,b) if s.K[a]==s.K[b] else None
                if o and 1.4<o[3]-o[2]<3.6: L.append((a,o[0],o[1],o[2],o[3]))
        for a in kr:                                                               # uzun kollari da bol
            r=s.O[a]; X=r[2]-r[0]>r[3]-r[1]; U=max(r[2]-r[0],r[3]-r[1]); k=int(U//4.6)
            for i in range(1,k+1):
                c0=(r[0] if X else r[1])+U*i/(k+1); lo,hi=(r[1],r[3]) if X else (r[0],r[2]); zt=Z[s.K[a]]
                duv=lambda c,m: any(z0<zt+50 and z1>zt+80 and ((x0<=c-.3 and x1>=c+.3 and y0-.1<=m<=y1+.1) if X else (y0<=c-.3 and y1>=c+.3 and x0-.1<=m<=x1+.1)) for x0,y0,x1,y1,z0,z1 in s._dv)
                c=next((c0+d for d in (0,.9,-.9,1.8,-1.8) if duv(c0+d,lo) and duv(c0+d,hi)),None)      # iki ayagi da duvara otursun (kavsak agzinda bosta kalmasin)
                if c is not None: L.append((a,0 if X else 1,c,lo,hi))
        K=[]
        for a,i,c,lo,hi in L:
            z=Z[s.K[a]]; m=(lo+hi)/2; x,y=(c,m) if i==0 else (m,c)
            if any(kz==z and x0-.25<x+(.2 if i==0 else (hi-lo)/2) and x1+.25>x-(.2 if i==0 else (hi-lo)/2) and y0-.25<y+(.2 if i==1 else (hi-lo)/2) and y1+.25>y-(.2 if i==1 else (hi-lo)/2) for kz,x0,y0,x1,y1,_ in s.kn): continue
            if any(q[2]==z and math.hypot(q[0]-x,q[1]-y)<1.5 for q in K): continue
            K.append((x,y,z)); bd=s.K[a] in s.BODRUM; s._koy2('Kemer',a,me,(x,y),90 if i==0 else 0,0,s.M['bodrum'] if bd else tg,((hi-lo-.12)/3.28,1,1)); n+=1
        for oda,r in s.O.items():                                                  # odalarda tasiyici kiris + duvar payesi
            if oda.startswith(('K ','Merdiven')): continue
            w,h=r[2]-r[0],r[3]-r[1]; X=w>=h; U=max(w,h); z=Z[s.K[oda]]; bd=s.K[oda] in s.BODRUM; mt=s.M['bodrum'] if bd else tg; k=max(1,round(U/3.2))-1
            for i in range(1,k+1):
                c=(r[0] if X else r[1])+U*i/(k+1); q=(c-.13,r[1]+KL2,c+.13,r[3]-KL2) if X else (r[0]+KL2,c-.13,r[2]-KL2,c+.13)
                a=super(Detay,s).kutu('KirisO',q[0],q[1],z+YUK-24,q[2],q[3],z+YUK,mt,'Ayrinti/'+oda); a.static_mesh_component.set_collision_profile_name('NoCollision')
                for d in ('KG' if X else 'BD'):
                    p=s._yer2(oda,d,U*i/(k+1),.36,.14,0,YUK-26)
                    if p: q=p[2]; super(Detay,s).kutu('Paye',q[0],q[1],z,q[2],q[3],z+YUK-24,mt,'Ayrinti/'+oda); s._engelekle(q,oda,0,YUK)
        for oda,d,t in s.MESALE:   # evin duvar mesalesi
            q=None
            for k in (0,.3,-.3,.6,-.6,.9,-.9,1.3,-1.3,1.7,-1.7,2.2,-2.2,2.8,-2.8): q=q or s._yer2(oda,d,t+k,.3,.22,95,175)
            if not q: print('mesale yeri yok',oda); continue
            nx,ny={'K':(0,1),'G':(0,-1),'B':(1,0),'D':(-1,0)}[d]; z=Z[s.K[oda]]+118; c=s.p(q[0][0],q[0][1],z); s._koy2('Mesale',oda,u.load_asset('/Game/Dungeon/Meshes/Props/SM_Torch_Kisa'),q[0],q[1],118,ol=(1.4,1.4,1.4),golge=False); s._engelekle(q[2],oda,95,175)
            s._alev(oda,c.x+nx*16,c.y+ny*16,c.z+20,1.95); s._kaynak(oda,c.x+nx*36,c.y+ny*36,c.z+40,340,(1.,.36,.10),640.,True,u.load_asset(KL+'/LF_KK_Alev2'),2.6)
        print('KEMER',n)
    def _alev(s,oda,x,y,z,o):
        a=S.spawn_actor_from_class(u.load_class(None,'/Game/Dungeon/Candles/Blueprints/BP_Flame_00.BP_Flame_00_C'),u.Vector(x,y,z)); a.set_actor_scale3d(u.Vector(o,o,o*.77)); s.kayit(a,'Alev_'+oda,'Isik')
    # --- isik ---
    def _kaynak(s,oda,x,y,z,g,rk,m,golge=True,fn=None,hacim=2.2):
        l=S.spawn_actor_from_class(u.PointLight,u.Vector(x,y,z)); q=l.point_light_component; q.set_mobility(u.ComponentMobility.MOVABLE); q.set_editor_property('intensity_units',u.LightUnits.CANDELAS); q.set_intensity(g*15.); q.set_attenuation_radius(m); q.set_light_color(u.LinearColor(*rk,1)); q.set_cast_shadows(golge)
        for n,v in (('source_radius',5.),('soft_source_radius',10.),('max_draw_distance',2600.),('max_distance_fade_range',500.),('volumetric_scattering_intensity',hacim),('specular_scale',.35)): q.set_editor_property(n,v)
        if fn: q.set_light_function_material(fn); q.set_editor_property('light_function_fade_distance',4000.)
        l.set_editor_property('tags',['ElektrikDisi','LanetEsik']); s.kayit(l,'Kaynak_'+oda,'Isik'); return l
    def isik(s):
        super().isik(); fl=_titrek('LF_KK_Bozuk2','2.2','.30'); al=_titrek('LF_KK_Alev2','3.2','.55'); sil=[]; ozet={}
        for a in list(s.akt):
            if not isinstance(a,u.Light): continue
            ad=a.get_actor_label(); q=a.light_component
            if '_Isik_' in ad:                                                     # dolgu: soguk, cok az; yalniz siluet
                q.set_light_color(u.LinearColor(.30,.52,.72,1)); q.set_editor_property('volumetric_scattering_intensity',.6); continue
            if '_Spot_' not in ad: continue
            oda=ad.split('_Spot_')[1]; t=s.ISK.get(oda,'yok'); r=s.O[oda]; p=a.get_actor_location(); X=r[2]-r[0]>=r[3]-r[1]; g=q.intensity
            def ayar(k,rk,dis=None,ic=None,fn=None,hc=2.4):
                q.set_intensity(g*k*1.7); q.set_light_color(u.LinearColor(*rk,1)); q.set_editor_property('volumetric_scattering_intensity',hc)
                if dis: q.set_outer_cone_angle(dis); q.set_inner_cone_angle(ic)
                if fn: q.set_light_function_material(fn); q.set_editor_property('light_function_fade_distance',4000.)
            n=ozet.get(oda,0); ozet[oda]=n+1
            if t=='yok' or t=='ates' or (n and t!='soguk' and not (t=='bozuk' and oda.startswith('K '))): sil.append(a); continue
            if t=='sicak': ayar(.5,(1.,.56,.24),56.,12.)
            elif t=='sorgu': ayar(1.,(1.,.74,.44),34.,16.,hc=4.)
            elif t=='soguk': ayar(.75,(.62,.86,.92),62.,14.)
            elif t=='bozuk': ayar(.6,(.66,.92,.72),60.,12.,fl)
            elif t=='kirmizi': ayar(.75,(1.,.075,.03),64.,16.)
            elif t=='uc': ayar(1.,(.62,.86,.92),50.,10.,fl); c=s.p(r[2]-1.1 if X else (r[0]+r[2])/2,(r[1]+r[3])/2 if X else r[3]-1.1,0); a.set_actor_location(u.Vector(c.x,c.y,p.z),False,False)
            elif t=='hucre': ayar(1.5,(.60,.84,.95),66.,10.,hc=3.5); c=s.p((r[0]+r[2])/2-.2,r[3]-.55,0); a.set_actor_location(u.Vector(c.x,c.y,p.z-10),False,False); a.set_actor_rotation(u.Rotator(0,-38,-90),False)
        for a in sil: s.akt.remove(a); S.destroy_actor(a)
        for oda,x,y,z,m,g,rk in s.VARIL:
            c=s.p(x,y,Z[s.K[oda]]); s._yer(oda,'AtesVarili',s.mesh('T:barrel_03'),0,.82,x,y,c.z,False,True); ust=s.sonust[2]
            [s._alev(oda,c.x+dx,c.y+dy,ust-6,o) for dx,dy,o in ((0,0,5.),(-9,6,3.6),(8,-7,4.))]; s._kaynak(oda,c.x,c.y,ust+38,g,(1.,.42,.12),760.,True,al,3.)
        for oda,d,t in s.ACIL:       # acil cikis lambasi
            r=s.O[oda]; f={'K':(r[0]+(r[2]-r[0])*t,r[1]+.13),'B':(r[0]+.13,r[1]+(r[3]-r[1])*t),'D':(r[2]-.13,r[1]+(r[3]-r[1])*t)}[d]; c=s.p(f[0],f[1],Z[s.K[oda]]+226); w=(.13,.05) if d=='K' else (.05,.13); a=s.kutu('AcilLamba_'+oda,f[0]-w[0],f[1]-w[1],c.z-6,f[0]+w[0],f[1]+w[1],c.z+6,s._acil(),'Isik'); a.static_mesh_component.set_cast_shadow(False); a.static_mesh_component.set_collision_profile_name('NoCollision'); i={'K':(0,22),'B':(22,0),'D':(-22,0)}[d]; s._kaynak(oda,c.x+i[0],c.y+i[1],c.z-6,300,(1.,.06,.025),430.,True,None,2.6)
        for a in s.akt:                                                            # isik butcesinin oda elemesi kose donunce birden yakiyordu
            if isinstance(a,u.Light): a.set_editor_property('tags',['ElektrikDisi','LanetEsik']); a.light_component.set_editor_property('max_draw_distance',1500.)
        for a in s.akt:
            if '_AtesVarili' in a.get_actor_label() and isinstance(a,u.StaticMeshActor): c=a.static_mesh_component; [c.set_material(i,s.M['metal']) for i in range(c.get_num_materials())]
        print('ATMOSFER golgeli',sum(isinstance(a,u.Light) and a.light_component.cast_shadows for a in s.akt),'toplam',sum(isinstance(a,u.Light) for a in s.akt))
    def kur(s):
        super().kur(); n=0
        for a in s.akt:                                                            # koridorda hicbir esya oyuncuyu takmaz
            if isinstance(a,u.StaticMeshActor) and ('/Esya/K ' in str(a.get_folder_path()) or any(k in a.get_actor_label() for k in ('SM_KA_Val','12Pump','bolt_action'))): a.static_mesh_component.set_collision_profile_name('NoCollision'); n+=1
        print('KORIDOR carpismasiz',n)
    def _acil(s):
        y='M_KK_Acil'; k=EL.does_asset_exist(KL+'/'+y); m=_mat(y)
        if not k: m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT); e=ML.create_material_expression(m,u.MaterialExpressionConstant3Vector,-200,0); e.set_editor_property('constant',u.LinearColor(260,12,4,1)); ML.connect_material_property(e,'',u.MaterialProperty.MP_EMISSIVE_COLOR); ML.recompile_material(m); EL.save_loaded_asset(m)
        return m
class Karakol6(Atmosfer,Karakol5):
    MESALE=(('K Bodrum','K',2.2),('K Bodrum 3','K',5.),('K Bodrum 5','K',6.2),('Eski hücreler','K',7.),('K Gizli','K',4.),('Arşiv','B',7.5))
    VARIL=(('Eski hücreler',7.0,21.0,0,'varil',420,None),('Kazan dairesi',10.2,11.2,0,'varil',800,None),('Garaj',42.9,30.4,0,'varil',420,None),('Arşiv',23.8,34.1,0,'varil',420,None))
    ACIL=(('Giriş','K',.72),('K Dirsek','B',.12),('Soyunma','K',.2),('K Ara','B',.9),('K Bodrum 5','K',.85))
    PEN=[('Giriş','Müracaat',.32,3.0,1.0,2.0),('Sorgu odası','Gözlem',.34,2.2,.95,2.05),('Kamera odası','K Orta',.64,3.0,1.0,2.1)]
    KAPI={('Giriş','Müracaat'):.78,('Sorgu odası','Gözlem'):.83,('Kamera odası','K Orta'):.15}
    KANAL=('Garaj','Kazan dairesi','Jeneratör','Depo'); DOLG=.22; KAGIT=1.2
    # oda: (tur, oran x, oran y). sicak=ampul, soguk=floresan, kirmizi=acil, yok=karanlik. Belirtilmeyen oda karanliktir.
    ISK={'Çay ocağı':'sicak','Sorgu odası':'sorgu','Kanıt deposu':'bozuk','Tuvalet':'bozuk','Nezarethane':'hucre','Eski hücreler':'hucre','Garaj':'soguk','Merdiven A':'soguk','Merdiven B':'kirmizi','Silah odası':'kirmizi','K Batı':'sicak','K Orta':'kirmizi','K Doğu':'uc','Kazan dairesi':'ates','Jeneratör':'kirmizi','Kapatılan dosya':'sicak'}   # digerleri karanlik
    def malz(s):
        super().malz(); s.M['duvar']=ornek('MI_KK_Duvar','PaintedPlaster017',Ust=(.105,.098,.072),Alt=(.021,.036,.027),Kir=1.5,Derin=1.0,Serit=122.)
    def hucre(s,oda,yb,xs,bos): x0,y0={'Nezarethane':(6,18.5),'Eski hücreler':(6,13)}[oda]; r=s.O[oda]; super().hucre(oda,yb-y0+r[1],[x-x0+r[0] for x in xs],bos)
    def hikaye(s):
        super().hikaye(); W=[('G_Poster',130),('G_PosterKucuk',140),('G_Pano',130),('T:security_camera_02',218)]; T=[('SM_Fuse_Box_01',145)]
        for k in ('K Dirsek','K Orta','K Ara','K İniş','K Geçit'): s.koridor(k,[],W,[],civ=int(k=='K Orta'))
        for k in ('K Bodrum 2','K Bodrum 3','K Bodrum 4','K Bodrum 5','K Gizli'): s.koridor(k,[],T,[],civ=int(k=='K Bodrum 3'))
        s.iz('K Geçit','Yazilar/MI_KanYazi_Kac',.5,0,0,110,190,False,'G',145); s.surukle('K Geçit',.05,.5,.9,.5,4); s.surukle('K Bodrum 3',.9,.5,.1,.5,4); s.boruhat('K Bodrum 3','G',215)
