# Mezbaha, okul, otel: genis koridorlu yeni planlar (30.12). karakol_cila'dan SONRA exec edilir.
# Eski doseme kodundaki elle yazilmis (mutlak) konumlar: yeni plan x+70'te durur; x<56 gelen konum eski plandir, odanin kaydigi kadar tasinir.
_EP={h['ad']:{a:r for v in h['katlar'].values() for a,r in v.items()} for h in json.load(open(KOK+'Tools/Haritalar/eski_planlar.json',encoding='utf-8'))}
class Tasi:
    OTE=70.; KORIZIN=()
    def __init__(s,ox,oy):
        super().__init__(ox,oy)
        for r in s.O.values(): r[0]+=s.OTE; r[2]+=s.OTE
        for q in s.h['kapi_yerleri']:
            if q[3]=='d': q[4]+=s.OTE
        E=_EP[s.AD]; s.kay={a:(r[0]-E[a][0],r[1]-E[a][1]) for a,r in s.O.items() if a in E}; s._atla=False
        s.VARIL=tuple((q[0],q[1]+s.kay[q[0]][0],q[2]+s.kay[q[0]][1])+tuple(q[3:]) for q in s.VARIL)
    def _d(s,oda,x): return s.kay.get(oda,(0,0)) if x<56 else (0,0)
    def ekutu(s,oda,ad,x0,y0,z0,x1,y1,z1,m,serbest=False): s._atla=False; dx,dy=s._d(oda,x0); return super().ekutu(oda,ad,x0+dx,y0+dy,z0,x1+dx,y1+dy,z1,m,serbest)
    def cy(s,oda,ad,x,y,*a,**k): dx,dy=s._d(oda,x); return super().cy(oda,ad,x+dx,y+dy,*a,**k)
    def tezgah(s,oda,x0,y0,x1,y1,h=88): s._atla=False; dx,dy=s._d(oda,x0); return super().tezgah(oda,x0+dx,y0+dy,x1+dx,y1+dy,h)
    def ray(s,oda,y,x0,x1,L): dx,dy=s._d(oda,x0); return super().ray(oda,y+dy,x0+dx,x1+dx,[x+dx for x in L])
    def govde(s,oda,x,y): dx,dy=s._d(oda,x); return super().govde(oda,x+dx,y+dy)
    def _yer(s,oda,ad,me,yaw,ol,cx,cy,*a,**k): dx,dy=s._d(oda,cx); return super()._yer(oda,ad,me,yaw,ol,cx+dx,cy+dy,*a,**k)
    # koridor zemini bos
    def _yasak(s,oda,y,z): return oda.startswith('K ') and z<60 and y not in s.KORIZIN
    def dv(s,oda,d,t,y,ol=1.,z=0.,*a,**k):
        s._atla=s._yasak(oda,y,z)
        if not s._atla: return super().dv(oda,d,t,y,ol,z,*a,**k)
    def ort(s,oda,fx,fy,y,yaw=0.,ol=1.,z=0.,*a,**k):
        s._atla=s._yasak(oda,y,z)
        if not s._atla: return super().ort(oda,fx,fy,y,yaw,ol,z,*a,**k)
    def ust(s,*a,**k):
        if not s._atla: return super().ust(*a,**k)
    def duvara(s,oda,y,z=0.,*a,**k):
        if not (oda.startswith('K ') and z<60): return super().duvara(oda,y,z,*a,**k)
    def yere(s,oda,*a,**k):
        if not oda.startswith('K '): return super().yere(oda,*a,**k)
    def devrik(s,oda,*a,**k):
        if not oda.startswith('K '): return super().devrik(oda,*a,**k)
    PPV=Karakol6.PPV
    def ayrinti(s):
        super().ayrinti(); s._acikta()
    def _acikta(s):
        """kavsakta arkasinda duvar olmayan koridor esyasi / sutunce kaldirilir"""
        sil=[]
        for a in s.akt:
            if not isinstance(a,u.StaticMeshActor): continue
            ad=a.get_actor_label(); f=str(a.get_folder_path())
            if not ('Sutunce' in ad or '/Esya/K ' in f): continue
            o,e=a.get_actor_bounds(False); x,y,ex,ey=(o.x-s.ox)/100,(o.y-s.oy)/100,e.x/100,e.y/100; var=False
            for x0,y0,x1,y1,z0,z1 in s._dv:
                if not z0-2<o.z<z1+2: continue
                X=x1-x0>y1-y0; ar=max(y0-(y+ey),(y-ey)-y1) if X else max(x0-(x+ex),(x-ex)-x1); ort=(min(x+ex,x1)-max(x-ex,x0))/(2*ex+1e-6) if X else (min(y+ey,y1)-max(y-ey,y0))/(2*ey+1e-6)
                if ar<.16 and ort>.45: var=True; break
            if not var: sil.append(a)
        print('ACIKTA',len(sil),[a.get_actor_label() for a in sil][:20])
        for a in sil: s.akt.remove(a); S.destroy_actor(a)
class Mezbaha7(Tasi,Cila,Atmosfer,Mezbaha5):
    PEN=[('Ofis','K Kuzey',.2,2.0,1.0,2.0),('Kesim salonu','K Kuzey',.2,4.0,1.0,2.1),('Kesim salonu','K Güney',.8,4.0,1.0,2.1)]
    ISK={'Kantar girişi':'yanson','Ofis':'sicak','Kesim salonu':'soguk','Ağıl':'sicak','Bayıltma':'yanson','Kazan dairesi':'ates','Soyunma':'yanson','Duşlar':'soguk','Bıçak odası':'kirmizi','Soğuk depo':'soguk','Paketleme':'yanson','Dondurucu':'soguk','K Kuzey':'yanson','K Güney':'yanson','K Doğu':'yanson','K Ara':'yanson','K Arka':'yanson','K Batı':'kirmizi','K İniş':'sicak'}
    VARIL=(('Kazan dairesi',10.2,20.9,0,'varil',800,None),('Ağıl',10.7,5.3,0,'varil',420,None)); ACIL=(('K Arka','B',.5),('Paketleme','K',.25),('Bıçak odası','K',.12))
    HUCRE=('Soğuk depo','Dondurucu','Kazan dairesi','Bayıltma'); KAPIM=([(.110,.115,.104),(.095,.104,.100),(.120,.112,.092)],dict(Dokul=.72),'Mez',{},None); KEMER=('MI_KK_KemerMez','Concrete034',(.080,.075,.062),.5)
    def malz(s): super().malz(); s.M['duvar']=ornek('MI_KK_MezKaro','PaintedPlaster017',Ust=(.120,.112,.088),Alt=(.150,.150,.128),Kir=1.7,Serit=211.)
    def hikaye(s):
        super().hikaye(); W=[('T:garden_hose_wall_mounted_01',110),('SM_Fuse_Box_01',145),('SM_Torture_Devices_Chains',105),('T:security_camera_02',218)]
        for q in ('K Ara','K İniş','K Arka'): s.koridor(q,[],W,[],civ=int(q=='K Arka'))
        s.surukle('K Arka',.1,.5,.9,.5,5); s.surukle('K Ara',.5,.1,.5,.9,4); s.boruhat('K Arka','G',225); s.iz('K Güney','Yazilar/MI_KanYazi_Kac',.35,0,0,120,210,False,'G',150)
class Okul7(Tasi,Cila,Atmosfer,Okul5):
    KORIZIN=('G_Dolap',); KAPI={('Giriş','Sınıf 1'):.1,('Kapatılan oda','Sınıf 2'):.91,('Etüt','K Kuzey üst'):.37}
    ISK={'Giriş':'yanson','Revir':'soguk','Müdür odası':'sicak','Sınıf 1':'yanson','Kütüphane':'sicak','Yemekhane':'yanson','Mutfak':'soguk','Laboratuvar':'yanson','Spor salonu':'soguk','Müzik odası':'sicak','Merdiven A':'soguk','Merdiven B':'kirmizi','K Kuzey':'yanson','K Güney':'yanson','K Orta':'yanson','K Batı':'sicak','K Doğu':'kirmizi',
      'K Kuzey üst':'yanson','K Güney üst':'yanson','K Doğu üst':'yanson','K Batı üst':'kirmizi','K Orta üst':'sicak','Kapatılan oda':'kirmizi','Ortak duş':'yanson','Çamaşırhane':'soguk','Kız yatakhanesi':'soguk','Erkek yatakhanesi':'yanson','Belletmen':'sicak','Sınıf 2':'soguk'}
    VARIL=(('Spor salonu',48.9,10.9,0,'varil',600,None),); ACIL=(('K Kuzey','B',.5),('Yemekhane','K',.93),('Kapatılan oda','B',.5))
    KAPIMESH=('Okul','Okul'); KAPIM=([(.075,.092,.088),(.105,.098,.070),(.060,.080,.086)],dict(Ahsap=1.,Dokul=.62),'Okul',{},None); KEMER=('MI_KK_KemerOkul','Concrete034',(.085,.080,.062),.6)
    def malz(s): super().malz(); s.M['duvar']=ornek('MI_KK_OkulKaroDuvar','PaintedPlaster017',Ust=(.150,.138,.098),Alt=(.030,.058,.064),Kir=1.4,Serit=131.)
    def hikaye(s): super().hikaye(); s.iz('K Orta üst','Yazilar/MI_KanYazi_ArkanaBakma',.5,0,0,120,230,False,'B',150)
class Otel7(Tasi,Cila,Atmosfer,Otel5):
    YANRENK=(1.,.60,.30); KANAL=('Bodrum',); LAMBRI=True; KAPI=dict(Otel5.KAPI,**{}); KAPI[('Oda 4','K Odalar Arka')]=.9; KAPI[('Oda 6','K Odalar Doğu')]=.2
    ISK={'Lobi':'yanson','Restoran':'sicak','Resepsiyon ofisi':'sicak','Balo salonu':'sicak','Mutfak':'soguk','Servis geçidi':'kirmizi','Çamaşırhane':'yanson','Kazan dairesi':'ates','Kömürlük':'kirmizi','Şarap mahzeni':'sicak','Personel odası':'yanson','Merdiven A':'sicak','Merdiven B':'kirmizi','Merdiven A üst':'sicak','Merdiven B üst':'kirmizi','Oda 1':'sicak','Oda 2':'yanson','Oda 3':'sicak','Oda 4':'yanson','Oda 6':'kirmizi',
      'K Zemin':'yanson','K Zemin Batı':'sicak','K Zemin Doğu':'kirmizi','K Zemin Arka':'yanson','K Odalar':'yanson','K Odalar Batı':'kirmizi','K Odalar Doğu':'sicak','K Odalar Arka':'yanson','K Bodrum':'yanson','K Bodrum Batı':'sicak','K Bodrum Doğu':'kirmizi','K Bodrum Arka':'yanson'}
    VARIL=(('Kazan dairesi',24.3,8.8,0,'varil',800,None),); ACIL=(('K Bodrum Arka','B',.5),('K Zemin Arka','D',.5),('K Odalar Arka','B',.5))
    KAPIMESH=('Otel','Otel'); KAPIM=([(.05,.03,.02)]*3,dict(Boya=0.,Ahsap=1.),'Otel',dict(Damar=(.62,.50,.42)),(.200,.130,.045)); KEMER=('MI_KK_KemerOtel','WoodFloor051',(.075,.043,.026),0.)
    def hikaye(s):
        super().hikaye(); tb=[('T:fancy_picture_frame_01',150),('T:fancy_picture_frame_02',150),('T:hanging_picture_frame_03',150),('T:industrial_wall_sconce',185)]; T=[('SM_Fuse_Box_01',145),('SM_Torture_Devices_Chains',105)]
        for q in s.O:
            if q.startswith('K ') and q not in ('K Zemin','K Odalar','K Bodrum'): s.koridor(q,[],T if 'Bodrum' in q else tb,[],civ=int(q.endswith('Arka')))
        s.surukle('K Zemin Arka',.2,.5,.8,.5,5); s.surukle('K Bodrum Arka',.8,.5,.3,.5,5); s.iz('K Odalar Arka','Yazilar/MI_KanYazi_DontLookBehind',.4,0,0,120,260,False,'G',155)
    def ayrinti(s):
        super().ayrinti(); m=ornek('MI_KK_Lambri','WoodFloor051',Ust=(.070,.040,.025),Alt=(.070,.040,.025),Serit=0.,Boyut=140.,Kir=1.2,Leke=.9,Derin=.9,Boya=0.); n=0; ha=[s.O[a] for a in s.O if a=='Mutfak' or a.startswith(('Asans','Servis'))]; tb=set(Z[k] for k in s.katlar if k not in s.BODRUM)
        for x0,y0,x1,y1,z0,z1 in list(s._dv):
            if z0 not in tb or z1-z0<90 or any(x0<r[2]-.1 and x1>r[0]+.1 and y0<r[3]+.1 and y1>r[1]-.1 or x0<r[2]+.1 and x1>r[0]-.1 and y0<r[3]-.1 and y1>r[1]+.1 for r in ha): continue
            X=x1-x0>y1-y0; U=(x1-x0) if X else (y1-y0)
            def k(a,b,h0,h1,d):
                q=(x0+a,y0-d,x0+b,y1+d) if X else (x0-d,y0+a,x1+d,y0+b); e=super(Detay,s).kutu('Lambri',q[0],q[1],z0+h0,q[2],q[3],z0+h1,m,'Ayrinti/Lambri'); e.static_mesh_component.set_collision_profile_name('NoCollision'); e.static_mesh_component.set_cast_shadow(False)
            k(0,U,0,92,.010); k(0,U,92,97,.030); k(0,U,78,86,.020); n+=1; c=max(1,round(U/.62))
            if U>.3: [k(U*i/c-.035 if 0<i<c else (0 if i==0 else U-.07),U*i/c+.035 if 0<i<c else (.07 if i==0 else U),11,78,.020) for i in range(c+1)]
        print('LAMBRI',n)
        for a in s.akt:
            if isinstance(a,u.StaticMeshActor) and 'utunce' in a.get_actor_label() and a.static_mesh_component.get_material(0)==s.M['duvar']: a.static_mesh_component.set_material(0,m)
