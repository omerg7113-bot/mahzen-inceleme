# Odalarin ne odasi oldugunu belli eden doseme. karakol_kur + haritalar_kur'dan SONRA exec edilir.
# 'T:<ad>' = PolyHaven klasorundeki cok parcali takim. Her modelin yaw=0'da on yuzu -Y sayilir (PH on yuzu +Y: 180 eklenir).
YON={'modern_clothes_dryer':270,'bookshelf_short_lowpoly':90,'wooden_bookcases_with_books':180,'fridge':270,'SM_12PumpShotgun':90}
OLC={'modern_clothes_dryer':.00115,'fridge':.155,'simple_table_set':.00095,'big_old_rusted_oven':.55,'gas_bottle':.027,'wine_bottles':.02,'pile_of_clothes':.075,'old_bath':.0016,'rusty_old_butcher_knife':.09,'shampoo_bottle':1.,'SM_Carpet_01':1.}
_B={}; ARKA.add('GothicBed_01_1k')
_K=lambda *a: ['/Game/MutfakKit/'+q for q in a]
TAKIM={'cabinetdoordrawer1':_K('K_AltKapi90','K_AltKapi90_door_01','K_AltKapi90_door_02','K_Tezgah90'),'cabinetsink1':_K('K_AltEvye90','K_AltEvye90_door_01','K_AltEvye90_door_02','K_TezgahEvye90')+[('/Game/MutfakKit/K_Musluk',(0,8,90))],
 'cabinetdrawers1':_K('K_AltCekmece60',*['K_AltCekmece60_drawer_%02d'%i for i in range(1,6)],'K_Tezgah60'),'wallcabinet1':_K('K_UstKapi90','K_UstKapi90_door_01','K_UstKapi90_door_02')}
AFIS=['KAYIP\n\nELİF\n9 YAŞINDA','DİKKAT','DUYURU']
def _sinir(me):
    k=me.get_path_name()
    if k not in _B: b=me.get_bounding_box(); _B[k]=((b.min.x,b.min.y,b.min.z),(b.max.x,b.max.y,b.max.z))
    return _B[k]
_BUYUK=lambda t: t.replace('i','İ').replace('ı','I').upper()
class Kimlik:
    ADLAR={}; YENI=(); AFIS=AFIS
    def mesh(s,y):
        if not hasattr(s,'_mc'): s._mc={}; s.yok=set()
        if y not in s._mc:
            try: s._mc[y]=s._mesh(y)
            except Exception: s.yok.add(y); s._mc[y]=u.load_asset('/Engine/BasicShapes/Cube')
        return s._mc[y]
    def _mesh(s,y):
        if y in TAKIM: return [u.load_asset(q) if isinstance(q,str) else (u.load_asset(q[0]),q[1]) for q in TAKIM[y]]
        if y.startswith('T:'):
            ad=y[2:]
            for k in ('Harita','Ev','Tapinak','Mutfak'):
                o=sorted(str(x.package_name) for x in _R.get_assets(u.ARFilter(package_paths=['/Game/PolyHaven/%s/%s'%(k,ad)],recursive_paths=True,class_paths=[u.TopLevelAssetPath('/Script/Engine','StaticMesh')])))
                if ad=='metal_trash_can': o=[q for q in o if '_rust' in q]
                if o: return [u.load_asset(q) for q in o]
            raise Exception('takim yok '+ad)
        return super().mesh(y)
    def _ol(s,y,ol):
        k=OLC.get(y.split('/')[-1],1.); return tuple(q*k for q in ol) if isinstance(ol,tuple) else ol*k
    def _ek(s,y): return 180 if y.startswith(('T:','G_')) or y in TAKIM else YON.get(y.split('/')[-1],0)
    def _yer(s,oda,ad,me,yaw,ol,cx,cy,zt,ust,serbest=False):
        if not isinstance(me,list): r=Bina._yer(s,oda,ad,me,yaw,ol,cx,cy,zt,ust,serbest); s.sonA=[r]; s.sonyaw=yaw; return r
        o3=ol if isinstance(ol,tuple) else (ol,ol,ol); P=[]
        for m in me:
            m,of=m if isinstance(m,tuple) else (m,(0,0,0)); a=S.spawn_actor_from_object(m,u.MathLibrary.greater_greater_vector_rotator(u.Vector(*[of[j]*o3[j] for j in range(3)]),u.Rotator(0,0,yaw)),u.Rotator(0,0,yaw)); a.set_actor_scale3d(u.Vector(*o3)); P.append(a)
        lo,hi=s._birlik(P); c=s.p(cx,cy,0); d=u.Vector(c.x-(lo[0]+hi[0])/2,c.y-(lo[1]+hi[1])/2,zt-lo[2])
        for a in P: a.set_actor_location(a.get_actor_location()+d,False,False); s.kayit(a,oda+'_'+ad.replace('T:',''),'Esya/'+oda)
        ex,ey,ez=[(hi[j]-lo[j])/2 for j in range(3)]; s.koy.append((oda,P[0].get_actor_label(),cx-ex/100,cy-ey/100,cx+ex/100,cy+ey/100,zt,zt+ez*2,ust or serbest)); s.koyA.append(P[0]); s.tk.append(P); s.sonust=(cx,cy,zt+ez*2); s.sonA=P; s.sonyaw=yaw; return P[0]
    def _birlik(s,P):
        lo=[1e9]*3; hi=[-1e9]*3
        for a in P:
            o,e=a.get_actor_bounds(False)
            for j,(c,d) in enumerate(((o.x,e.x),(o.y,e.y),(o.z,e.z))): lo[j]=min(lo[j],c-d); hi[j]=max(hi[j],c+d)
        return lo,hi
    def _ext(s,me,yaw,ol):
        L=me if isinstance(me,list) else [me]; o3=ol if isinstance(ol,tuple) else (ol,ol,ol); lo=[1e9]*3; hi=[-1e9]*3
        for m in L:
            m,of=m if isinstance(m,tuple) else (m,(0,0,0)); a,b=_sinir(m); a=[a[j]+of[j] for j in range(3)]; b=[b[j]+of[j] for j in range(3)]
            for j in range(3): lo[j]=min(lo[j],a[j]); hi[j]=max(hi[j],b[j])
        x,y,z=[(hi[j]-lo[j])*o3[j]/2 for j in range(3)]; c,q=abs(math.cos(math.radians(yaw))),abs(math.sin(math.radians(yaw))); return x*c+y*q,x*q+y*c,z
    def dv(s,oda,d,t,y,ol=1.,z=0.,ek=0.,yaw=0.,bos=.02,serbest=False):
        me=s.mesh(y); ol=s._ol(y,ol); yw={'K':180,'G':0,'B':90,'D':-90}[d]+yaw+(180 if y in ARKA else 0)+s._ek(y); r=s.O[oda]; ex,ey,ez=[q/100 for q in s._ext(me,yw,ol)]; g=KL2+bos+ek
        cx,cy=(r[0]+(r[2]-r[0])*t,(r[1]+g+ey) if d=='K' else r[3]-g-ey) if d in 'KG' else ((r[0]+g+ex) if d=='B' else r[2]-g-ex,r[1]+(r[3]-r[1])*t)
        if y=='G_Poster' or y=='G_PosterKucuk':
            b=y=='G_Poster'; s.yazi(oda,d,t,z+(27 if b else 19),s.AFIS[s.rs.randrange(len(s.AFIS))],5.5 if b else 4,(20,14,12),.02+bos+.006)
        return s._yer(oda,y.split('/')[-1],me,yw,ol,cx,cy,Z[s.K[oda]]+z,z>90,serbest)
    def nokta(s,oda,fx,fy,z,g,renk,cap=500):
        r=s.O[oda]; l=S.spawn_actor_from_class(u.PointLight,s.p(r[0]+(r[2]-r[0])*fx,r[1]+(r[3]-r[1])*fy,Z[s.K[oda]]+z)); q=l.point_light_component; q.set_mobility(u.ComponentMobility.MOVABLE); q.set_editor_property('intensity_units',u.LightUnits.CANDELAS); q.set_intensity(g); q.set_attenuation_radius(cap); q.set_light_color(u.LinearColor(*renk,1)); q.set_cast_shadows(False); q.set_editor_property('source_radius',12.); q.set_editor_property('max_draw_distance',2500.); s.kayit(l,'Nokta_'+oda,'Isik')
    def kazanlar(s,oda,fx,fy):
        m=s.M['metal']; s.M['metal']=ornek('MI_KK_Pas','Rust009',Ust=(.42,.36,.32),Alt=(.42,.36,.32),Serit=0.,Boyut=120.,Kir=1.,Boya=0.); super().kazanlar(oda,fx,fy); s.M['metal']=m; s.nokta(oda,fx,fy+(.25 if fy<.5 else -.25),70,450.,(1.,.42,.12))
    def ort(s,oda,fx,fy,y,yaw=0.,ol=1.,z=0.,serbest=False): r=s.O[oda]; return s._yer(oda,y.split('/')[-1],s.mesh(y),yaw+s._ek(y),s._ol(y,ol),r[0]+(r[2]-r[0])*fx,r[1]+(r[3]-r[1])*fy,Z[s.K[oda]]+z,z>90,serbest)
    def ust(s,y,dx=0.,dy=0.,yaw=0.,ol=1.,t=None):
        x,yy,z=t or s.sonust; k=(s.sonust,s.sonA,s.sonyaw); oda=s.koy[-1][0]; h=s._izle(s.sonA,x+dx,yy+dy,z+3) if t is None else []
        a=s._yer(oda,y.split('/')[-1],s.mesh(y),yaw+s._ek(y),s._ol(y,ol),x+dx,yy+dy,h[0] if h else z,True); 
        if t is None: s.sonust,s.sonA,s.sonyaw=k
        return a
    def _izle(s,P,x,y,z,n=9):
        """P aktorlerinin (x,y) noktasindaki yatay yuzeyleri, ustten alta"""
        w=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world(); c=s.p(x,y,z); o=[]; zz=z
        for i in range(n):
            h=u.SystemLibrary.line_trace_single(w,u.Vector(c.x,c.y,zz),u.Vector(c.x,c.y,zz-400),u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,[],u.DrawDebugTrace.NONE,False)
            if h is None: break
            t=h.to_tuple(); 
            if t[9] not in P: break
            if t[7].z>.8: o.append(t[4].z)
            zz=t[4].z-1.5
        return o
    def raf(s,L,dol=.9,enaz=9.,bas=.06,en=1.,oa=None):
        """son konan rafin/masanin yatay gozlerini L'deki esyalarla doldurur"""
        P,yw=s.sonA,s.sonyaw; lo,hi=s._birlik(P); k=(s.sonust,s.sonA,s.sonyaw); oda=s.koy[-1][0]; X=hi[0]-lo[0]>=hi[1]-lo[1]; a0,a1=(lo[0],hi[0]) if X else (lo[1],hi[1]); W=(a1-a0)/100; der=((hi[1]-lo[1]) if X else (hi[0]-lo[0])); mx,my=(lo[0]+hi[0])/2,(lo[1]+hi[1])/2; ks={}
        for f in (.25,.42,.6,.78):
            q=a0+(a1-a0)*f; x,y=(q,my) if X else (mx,q)
            for z in s._izle(P,(x-s.ox)/100,(y-s.oy)/100,hi[2]+3): ks.setdefault(round(z/3),[]).append(z)
        zs=[]
        for z in sorted(sum(v) / len(v) for v in ks.values() if len(v)>=2):
            if not zs or z-zs[-1]>8: zs.append(z)
        n=0
        for i,z in enumerate(zs):
            if z-Z[s.K[oda]]>215: continue
            bosluk=(zs[i+1] if i+1<len(zs) else Z[s.K[oda]]+YUK-15)-z-3; q=a0/100+W*bas+s.rs.uniform(0,.05)
            if bosluk<enaz: continue
            while q<a1/100-W*bas:
                y=s.rs.choice(L); me=s.mesh(y); o1=s._ol(y,en); ex,ey,ez=s._ext(me,yw+s._ek(y),o1); g=(ex if X else ey)/50
                if s.rs.random()>dol: q+=.18; continue
                if ez*2>bosluk or (ey if X else ex)*2>der*1.05 or q+g>a1/100-W*bas+.03: q+=.09; continue
                c=q+g/2; cx,cy=(c-s.ox/100,(my-s.oy)/100) if X else ((mx-s.ox)/100,c-s.oy/100); s._yer(oda,y.split('/')[-1],me,yw+s._ek(y)+s.rs.uniform(-7,7),o1,cx,cy,z,True); n+=1; q+=g+s.rs.uniform(.02,.07)
        s.sonust,s.sonA,s.sonyaw=k; return n
    def mutfak(s,oda,d,t0,L,ustd=(),ustu=()):
        """duvar boyunca bitisik dizi. L: model adlari"""
        r=s.O[oda]; U=(r[2]-r[0]) if d in 'KG' else (r[3]-r[1]); q=t0*U
        for y in L:
            if isinstance(y,float): q+=y; continue
            yw=(180 if y in ARKA else 0)+s._ek(y); w=s._ext(s.mesh(y),yw,s._ol(y,1.))[0]/50; s.dv(oda,d,(q+w/2)/U,y); q+=w+.005
            if y in ustd: s.dv(oda,d,(q-w/2)/U,'wallcabinet1',z=145)
            if y in ustu: s.ust(*ustu[y])
    def yazi(s,oda,d,t,z,m,boy=18,renk=(12,12,12),bos=.012,yaw=0):
        r=s.O[oda]; g=KL2+bos; x,y=(r[0]+(r[2]-r[0])*t,r[1]+g if d=='K' else r[3]-g) if d in 'KG' else (r[0]+g if d=='B' else r[2]-g,r[1]+(r[3]-r[1])*t)
        return s._yaz(x,y,Z[s.K[oda]]+z,{'K':90,'G':-90,'B':0,'D':180}[d],m,boy,renk,'Yazi_'+oda)
    def _yaz(s,x,y,z,yaw,m,boy,renk,ad):
        a=S.spawn_actor_from_class(u.TextRenderActor,s.p(x,y,z),u.Rotator(0,0,yaw)); c=a.text_render; c.set_text(m); c.set_world_size(boy); c.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER); c.set_vertical_alignment(u.VerticalTextAligment.EVRTA_TEXT_CENTER); c.set_text_render_color(u.Color(b=renk[2],g=renk[1],r=renk[0],a=255)); c.set_cast_shadow(False); s.kayit(a,ad,'Levha'); return a
    def levha(s,oda,d,t,z,m,boy=12,zem='levha',renk=(12,12,12)):
        if 'levha' not in s.M: s.M['levha']=ornek('MI_KK_Levha','PaintedPlaster017',Ust=(.62,.60,.50),Alt=(.62,.60,.50),Serit=0.,Boyut=160.,Kir=.55,RozC=.6)
        r=s.O[oda]; w=(len(m)*boy*.62+boy*1.4)/200; h=boy*.95; i=d in 'KG'; c=(r[1] if d=='K' else r[3]) if i else (r[0] if d=='B' else r[2]); k=1 if d in 'KB' else -1; q=(r[0]+(r[2]-r[0])*t) if i else (r[1]+(r[3]-r[1])*t); a,b=sorted((c+k*KL2,c+k*(KL2+.025))); zz=Z[s.K[oda]]+z
        s.kutu('Levha_'+oda,*((q-w,a,zz-h,q+w,b,zz+h) if i else (a,q-w,zz-h,b,q+w,zz+h)),s.M[zem],'Levha'); s.yazi(oda,d,t,z,m,boy,renk,.032)
    def kapi(s,a,b,i,c,m,z):
        super().kapi(a,b,i,c,m,z)
        for kendi,oteki in ((a,b),(b,a)):
            if oteki.startswith('K '): continue
            r=s.O[kendi]; d=('K' if abs(c-r[1])<.01 else 'G') if i==1 else ('B' if abs(c-r[0])<.01 else 'D'); t=(m-r[0])/(r[2]-r[0]) if i==1 else (m-r[1])/(r[3]-r[1])
            ad=s.ADLAR.get(oteki) or ('MERDİVEN' if oteki.startswith('Merdiven') else _BUYUK(oteki)); s.levha(kendi,d,t,238,ad,15)
    def kur(s):
        s.tk=[]; s.sonA=[]; s.sonyaw=0; super().kur(); s.M['havlu']=ornek('MI_KK_Havlu','Carpet016',Ust=(.52,.50,.44),Alt=(.52,.50,.44),Serit=0.,Boyut=40.,Kir=.7)
        for P in s.tk:                                                             # basi kaldirilan takimlarin parcalari
            if P[0] not in s.akt:
                for a in P[1:]:
                    if a in s.akt: s.akt.remove(a); S.destroy_actor(a)
        for a in s.akt:
            if isinstance(a,u.PointLight) and 'Isik_' in a.get_actor_label(): a.point_light_component.set_attenuation_radius(1250)
        for a in s.akt:                                                            # kucuk esya golge/carpisma yuku olmasin
            if isinstance(a,u.StaticMeshActor) and '/Esya/' in str(a.get_folder_path())+'/':
                _,e=a.get_actor_bounds(False)
                if max(e.x,e.y,e.z)<14: a.static_mesh_component.set_cast_shadow(False); a.static_mesh_component.set_editor_property('ld_max_draw_distance',1800.)
        for a in s.akt:                                                            # isiksiz (unlit) taramalar karanlikta siyah kaliyor; lamba kendi golgesini atmasin
            if not isinstance(a,u.StaticMeshActor): continue
            c=a.static_mesh_component
            if '_Lamba_' in a.get_actor_label(): c.set_cast_shadow(False)
            if c.static_mesh and '/Fab/' in c.static_mesh.get_path_name():
                for i,x in enumerate(c.static_mesh.static_materials):
                    if x.material_interface and 'Unlit' in x.material_interface.get_base_material().get_name(): c.set_material(i,s.M['havlu'] if 'towel' in c.static_mesh.get_name() else s.M['kumas'])
        for a in s.akt:                                                            # ekranlar acik
            if isinstance(a,u.StaticMeshActor) and a.static_mesh_component.static_mesh and a.static_mesh_component.static_mesh.get_name() in ('G_EkranDuvar','G_LCD','G_CRT'):
                for i,x in enumerate(a.static_mesh_component.static_mesh.static_materials):
                    if x.material_interface and x.material_interface.get_name() in ('MI_G_Ekran',): a.static_mesh_component.set_material(i,u.load_asset('/Game/GuvenlikKit/MI_G_Dongu_0%d'%s.rs.randint(1,9)))
        s.eksik()
    def eksik(s): print('MODEL YOK',sorted(s.yok))
    def dekor(s):
        super().dekor(); print('eski dekor tamam')
        for i in [i for i,q in enumerate(s.koy) if q[0] in s.YENI][::-1]:
            a=s.koyA.pop(i); s.koy.pop(i)
            if a in s.akt: s.akt.remove(a); S.destroy_actor(a)
        s.yeni()
    def masatakim(s,oda,fx,fy,yaw=0,san='dining_chair_02_2k',m='dining_table',n=2,ol=1.):
        """masa + iki uzun kenarda n'er sandalye"""
        s.ort(oda,fx,fy,m,yaw,ol); lo,hi=s._birlik(s.sonA); k=(s.sonust,s.sonA,s.sonyaw); X=hi[0]-lo[0]>=hi[1]-lo[1]; cx,cy=s.koy[-1][2]/2+s.koy[-1][4]/2,s.koy[-1][3]/2+s.koy[-1][5]/2; U=(hi[0]-lo[0] if X else hi[1]-lo[1])/100; g=(hi[1]-lo[1] if X else hi[0]-lo[0])/200+.12
        for i in range(n):
            q=-U/2+U*(i+.5)/n
            for e in (-1,1): yw=(0 if e>0 else 180) if X else (90 if e<0 else -90); yw+=s.rs.uniform(-9,9); s._yer(oda,'sandalye',s.mesh(san),yw+180+(180 if san in ARKA else 0)+s._ek(san),s._ol(san,1.),cx+(q if X else e*g),cy+(e*g if X else q),Z[s.K[oda]],True)
        s.sonust,s.sonA,s.sonyaw=k
KITAP=['SM_Books_%02d'%i for i in range(1,15)]
DOSYA=['G_Klasorler','SM_Binder_4_Stack','SM_Binder_8_Stack','SM_Binder_Standard','G_Kutu','G_Kaset']
TEMIZ=['T:bleach_bottle','T:all_purpose_cleaner','T:multi_cleaner_5_litre','T:cleaner_tin_01','T:plastic_bottle_gallon','T:leather_cleaner_can']
ALET=['T:metal_toolbox','T:oil_tin','T:small_oil_can_01','T:metal_jerrycan','T:modified_thermos','T:can_rusted','T:retro_multimeter']
KANIT=['G_Kutu','G_Kaset','T:boombox','T:classic_laptop','T:cassette_player','T:old_gas_mask','T:vintage_radio_transceiver','T:hatchet','G_Klasorler']
CEPHANE=['T:ammo_box','T:ammo_box','SM_ammoBox','T:old_gas_mask']
KAP=['K_Tencere','K_Tava','K_Kase','K_TabakYigin','T:brass_pot_01','T:brass_pot_02','T:pot_enamel_01','T:brass_pan_01']
GIDA=['long_life_food_beans','long_life_food_milk','long_life_food_sardines','long_life_food_tomatoes','T:russian_food_cans_01','T:plastic_bottle_gallon','T:jug_01']
TIP=['T:medical_box','T:plastic_bottle_gallon','T:medical_tape','T:cleaner_tin_01','towels_reality_scan_test']
KIMYA=['chemistry_set_beaker_large','chemistry_set_beaker_med','chemistry_set_bottle_dark_a','chemistry_set_bottle_dark_b','chemistry_set_bottle_dark_c','chemistry_set_bottle_dark_d','chemistry_set_bottle_clear_a']
class Karakol2(Kimlik,Bina):
    AD='Karakol'; KATZ={'Bodrum':356.,'Zemin kat':648.}; BODRUM=('Bodrum',); PEN=list(PENCERE0); KAPI=dict(KAPIYERI0); GUC=1500.; SONUK=()
    RENK={'Çay ocağı':(1.,.72,.42),'Sorgu odası':(1.,.78,.5),'Kapatılan dosya':(1.,.70,.38),'Kazan dairesi':(1.,.62,.32),'Jeneratör':(1.,.14,.07),'Silah odası':(1.,.45,.3)}
    YENI=('Giriş','Bekleme','Müracaat','Çay ocağı','Kanıt deposu','Tuvalet','Temizlik','Soyunma','Silah odası','Garaj','Jeneratör','Depo','Arşiv','Kapatılan dosya','Kazan dairesi','Gözlem')
    def malz(s): s.M['duvar']=ornek("MI_KK_Duvar","PaintedPlaster017",Ust=(.34,.33,.25),Alt=(.075,.135,.10),Kir=1.35,Derin=1.0,Serit=122.); s.M['zemin']=ornek('MI_KK_Zemin','Tiles138',Ust=(.17,.16,.135),Alt=(.17,.16,.135),Serit=0.,Boyut=200.,Kir=.9,RozC=.75); s.M['fayans']=ornek('MI_KK_Fayans','Tiles133A',Ust=(.40,.43,.38),Alt=(.40,.43,.38),Serit=0.,Boyut=160.,Kir=1.,RozC=.8)
    def zem(s,a,k): return s.M['beton'] if k=='Bodrum' or a in ('Garaj','Kanıt deposu') else s.M['fayans'] if a in ('Tuvalet','Çay ocağı') else s.M['zemin']
    def kazan(s): pass
    def jen(s): pass
    def yeni(s):
        D,O,T,R=s.dv,s.ort,s.ust,s.raf; bank='/Game/Dungeon/Meshes/Props/SM_Dungeon_bench'; o='Giriş'
        D(o,'K',.5,'Door_Demir',(.48,.4,.4)); s.levha(o,'K',.5,244,'POLİS KARAKOLU',20); D(o,'B',.16,'G_Pano',z=130); s.levha(o,'B',.16,222,'ARANIYOR',9); D(o,'B',.8,'T:korean_public_payphone_01',z=105); s.levha(o,'B',.8,205,'TELEFON',7); D(o,'K',.2,'G_Poster',z=135); D(o,'K',.8,'G_PosterKucuk',z=140); D(o,'G',.08,'T:korean_fire_extinguisher_01')
        for fx in (.33,.67):
            for fy in (.36,.62): O(o,fx,fy,bank,0,1.15)
        D(o,'K',.08,'T:potted_plant_04'); D(o,'G',.92,'T:metal_trash_can'); D(o,'D',.94,'T:fire_alarm',z=140)
        o='Bekleme'; D(o,'K',.5,'T:television_02',1.25,z=165); s.ekutu(o,'TVraf',2.6,.08,160,3.4,.6,164,s.M['metal'],True); s.levha(o,'K',.5,236,'SIRANIZI BEKLEYİNİZ',9)
        for fy in (.32,.52,.72):
            for fx in (.22,.57): O(o,fx,fy,bank,0,.95)
        O(o,.45,.93,'T:potted_plant_02'); D(o,'B',.1,'T:potted_plant_04'); D(o,'B',.55,'G_Pano',z=125); D(o,'B',.3,'G_Poster',z=135); D(o,'G',.12,'T:metal_trash_can'); D(o,'G',.6,'T:wall_clock',z=200)
        o='Müracaat'; s.masa(o,.3,.3,90); s.masa(o,.3,.62,90) if False else None; s.levha(o,'K',.5,236,'KAYIT VE MÜRACAAT',10)
        for q in (.55,.75): D(o,'K',q,'G_Dolap')
        for q in (.25,.5,.75): D(o,'D',q,'G_Raf')
        D(o,'G',.8,'SM_Keyholder_01',z=150); D(o,'G',.93,'SM_Clothing_Hook_01')
        o='Çay ocağı'; s.mutfak(o,'D',.12,['fridge','cabinetdoordrawer1','cabinetsink1','cabinetdrawers1','T:electric_stove','cabinetdoordrawer1'],ustd=('cabinetdoordrawer1','cabinetdrawers1'),ustu={'cabinetdrawers1':('T:tea_set_01',0,0,90),'T:electric_stove':('K_Caydanlik',0,0)}); T('T:vintage_microwave',0,0,-90); s.masatakim(o,.47,.45,90,n=2); T('K_Kupa',.1,.3); T('K_Kupa',-.1,-.3); T('T:tea_set_01',0,0,90); D(o,'K',.25,'T:chinese_cabinet'); s.levha(o,'D',.5,242,'ÇAYLAR ŞİRKETTEN',8) if False else None; D(o,'G',.8,'T:metal_trash_can'); D(o,'B',.7,'T:wall_clock',z=190)
        o='Kanıt deposu'
        for q in (.17,.5,.83): D(o,'K',q,'T:steel_frame_shelves_03',(.62,.8,.85)); R(KANIT)
        D(o,'B',.45,'T:worn_metal_rack'); R(KANIT); D(o,'B',.72,'T:worn_metal_rack'); R(KANIT); O(o,.52,.55,'G_MasaDemir',0,(1.7,1.4,1)); T('T:machete',-.45,.1,15); T('T:crowbar_01',.1,.2,80); T('T:hatchet',.45,0,40); T('T:baseball_bat',0,-.25,85); s.levha(o,'K',.5,242,'KANITLARA DOKUNMAYIN',10); D(o,'D',.12,'G_KutuBuyuk')
        o='Tuvalet'; zz=Z['Zemin kat']
        tx,ty=s.O[o][0],s.O[o][1]-14
        for i,y in enumerate((14.95,16.35,17.75)): s._yer(o,'toilet',s.mesh('toilet'),90,.17,tx+.55,ty+y,zz,False)
        for i in range(4): y=ty+14.25+i*1.4; s.ekutu(o,'Bolme',tx+.1,y-.02,12,tx+1.6,y+.02,205,s.M['metal'],True)
        for q in (.25,.42): D(o,'G',q,'cabinetsink1'); D(o,'G',q,'old_broken_mirror' if False else 'ornate_mirror_01_2k',.8,z=135)
        D(o,'G',.85,'T:metal_trash_can'); O(o,.62,.3,'T:WetFloorSign_01',30); T('T:plunger',2.,0) if False else None; D(o,'D',.7,'towels_reality_scan_test',.6,z=95)
        o='Temizlik'
        for q in (.3,.62): D(o,'B',q,'T:worn_metal_rack'); R(TEMIZ)
        D(o,'G',.2,'T:plastic_broom'); D(o,'G',.3,'T:wooden_broom'); D(o,'G',.45,'T:dustpan'); O(o,.65,.8,'T:wooden_bucket_01'); O(o,.8,.75,'T:WetFloorSign_01',20); D(o,'D',.85,'T:trashbag'); D(o,'G',.62,'cabinetsink1'); O(o,.62,.25,'T:wooden_ladder') if False else None
        o='Soyunma'
        for q in (.1,.2,.3,.4,.5,.6,.7,.8,.9): D(o,'G',q,'G_Dolap')
        for q in (.15,.25,.35): D(o,'B',q,'G_Dolap')
        for fy in (.45,.66): O(o,.48,fy,bank,0,1.05); T('towels_reality_scan_test',.3,0,20,.7) if fy<.5 else T('T:rubber_boots',-.3,0,10)
        O(o,.72,.78,'pile_of_clothes'); D(o,'D',.8,'SM_Clothing_Hook_01'); D(o,'K',.15,'ornate_mirror_01_2k',z=100)
        o='Silah odası'; r=s.O[o]; s.levha(o,'G',.5,246,'SİLAHLIK - YETKİLİ GİRER',11); s.ekutu(o,'Silahlik',r[0]+.6,r[3]-.16,85,r[2]-.6,r[3]-.09,225,s.M['levha'],True)
        for j,z in enumerate((100,135,170,205)):
            for i in range(4): D(o,'G',.17+i*.22,('T:bolt_action_rifle_7_62','SM_KA_Val_X','SM_12PumpShotgun','T:bolt_action_rifle_7_62')[(i+j)%4],1.15,z=z,ek=.09)
        for q in (.12,.88): D(o,'G',q,'G_KafesDolap') if False else None
        for q in (.35,.55,.75): D(o,'D',q,'T:worn_metal_rack'); R(CEPHANE,en=1.3)
        O(o,.5,.52,'G_MasaDemir',0,(2.,1.4,1)); T('SM_KA_Val_X',-.4,.1,12); T('T:ammo_box',.35,.1,10); T('SM_ammoBox',.05,-.1,40); T('T:bolt_action_rifle_7_62',.35,-.2,4); D(o,'B',.5,'T:old_military_crate'); D(o,'B',.75,'T:wooden_military_crate')
        o='Garaj'; O(o,.55,.56,'T:covered_car',0); D(o,'D',.55,'Door_Demir',(1.1,.4,.44)); D(o,'G',.2,'T:tool_cart'); T('T:metal_toolbox'); D(o,'G',.55,'T:portable_welding_cart'); D(o,'G',.8,'T:metal_tool_chest'); D(o,'K',.45,'T:steel_frame_shelves_03',(.8,.8,.85)); R(ALET)
        for i in range(3): O(o,.88,.06,'T:old_tyre',s.rs.uniform(0,90),z=0) if i==0 else T('T:old_tyre',0,0,30*i)
        D(o,'B',.5,'T:old_tyre'); D(o,'B',.62,'T:tire_pump'); D(o,'B',.72,'T:metal_jerrycan'); D(o,'B',.4,'T:sledgehammer_01',z=100); D(o,'B',.3,'T:pipe_wrench',1.3,z=130); s.levha(o,'K',.5,242,'GARAJ',14)
        o='Jeneratör'; jx,jy=s.O[o][0]-15,s.O[o][1]-2; s.ekutu(o,'Kaide',jx+16.6,jy+5.0,0,jx+19.4,jy+6.6,14,s.M['beton']); s._yer(o,'jen',s.mesh('T:portable_generator'),0,(2.2,1.9,1.9),jx+18,jy+5.8,Z['Bodrum']+14,True); D(o,'K',.25,'T:power_box_01',1.3,z=95); D(o,'K',.5,'T:power_box_01',1.3,z=95); D(o,'K',.75,'G_KafesDolap'); s.levha(o,'K',.38,215,'YÜKSEK GERİLİM',12); [D(o,'D',q,'T:metal_jerrycan' if q<.8 else 'T:metal_jerrycan_green') for q in (.18,.25,.84,.9)]; D(o,'B',.2,'T:propane_tank'); D(o,'B',.8,'T:korean_fire_extinguisher_01'); D(o,'G',.15,'T:tool_cart'); R(ALET)
        o='Depo'
        for q in (.12,.33,.54,.75,.92): D(o,'K',q,'T:steel_frame_shelves_03',(.75,.9,.95)); R(['G_Kutu','T:cardboard_box_01','T:plastic_crate_01','T:plastic_crate_02','T:metal_toolbox','G_Klasorler'])
        for x,y in ((.25,.5),(.42,.55),(.75,.5)): O(o,x,y,'T:cardboard_box_01',s.rs.uniform(0,90),1.3); T('T:cardboard_box_01',.03,0,20)
        O(o,.85,.75,'T:hand_truck',30); O(o,.12,.75,'T:industrial_storage_cart',90)
        o='Arşiv'
        for sat in (.30,.62,.88):
            for q in (.14,.28,.72,.86): O(o,q,sat,'G_Raf',0 if q<.5 else 180)
        D(o,'K',.8,'T:drawer_cabinet'); D(o,'K',.92,'T:drawer_cabinet'); O(o,.5,.76,'T:wooden_ladder_02') if False else None; D(o,'K',.12,'T:metal_office_desk'); T('scene',0,0) if False else T('T:desk_lamp_arm_01',.4,0); T('SM_Binder_Messy',-.2,0); s.levha(o,'K',.12,215,'DOSYA ÇIKARMAK YASAKTIR',7)
        o='Kapatılan dosya'; O(o,.5,.42,'T:metal_office_desk',0,1.1); T('T:desk_lamp_arm_01',.55,.05,20); T('SM_Binder_Messy',-.1,0); T('G_Kaset',-.5,.1); T('T:cassette_player',.25,-.1,15); O(o,.5,.52,'office_chair',10,.36)
        for q in (.25,.5,.75): D(o,'G',q,'G_Pano',1.2,z=110)
        s.yazi(o,'G',.5,232,'O HALA BURADA',26,(120,8,6)); [D(o,'D',q,('G_Poster','G_PosterKucuk')[i%2],z=s.rs.uniform(110,160)) for i,q in enumerate((.2,.32,.45,.58,.7,.82))]; D(o,'K',.2,'T:projector_screen'); O(o,.25,.6,'T:tool_cart',90,.7); T('T:filmstrip_projector_8mm',0,0,0); D(o,'K',.8,'T:drawer_cabinet')
        o='Kazan dairesi'; s.kazanlar(o,.3,.78); [D(o,'K',q,'T:barrel_03') for q in (.1,.18,.26)]; D(o,'K',.5,'T:steel_frame_shelves_03',(.8,.8,.85)); R(ALET); D(o,'B',.4,'T:propane_tank',1.3); D(o,'B',.5,'T:propane_tank',1.3); D(o,'K',.8,'T:tool_cart'); T('T:pipe_wrench',0,0,80); D(o,'D',.2,'T:rusted_spade_01'); s.levha(o,'K',.5,240,'KAZAN',14)
        o='Gözlem'; D(o,'B',.4,'G_MasaDemir',(1.2,1.,1.)); T('T:cassette_player',0,.35,90); T('G_Klasorler',0,-.35,90); O(o,.62,.3,'office_chair',90,.36); O(o,.62,.55,'office_chair',110,.36); D(o,'K',.75,'T:drawer_cabinet'); O(o,.8,.85,'T:vintage_video_camera') if False else None; s.levha(o,'D',.4,150,'SESSİZ OLUN',11)
        o='Sorgu odası'; T('T:cassette_player',t=None) if False else None; D(o,'K',.12,'T:security_camera_01',z=215); D(o,'G',.85,'T:vintage_electric_kettle') if False else None
        o='Memur odası'; D(o,'D',.55,'T:CoffeeCart_01',.8); D(o,'G',.05,'SM_Clothing_Hook_01'); D(o,'K',.85,'T:potted_plant_04'); D(o,'K',.45,'T:wall_clock',z=200); s.levha(o,'B',.7,215,'NÖBETÇİ MEMURLUĞU',9)
        o='Nezarethane'; s.levha(o,'K',.25,215,'NEZARETHANE KURALLARI',8); D(o,'K',.25,'G_Poster',z=125); O(o,.1,.9,'T:wooden_bucket_02'); O(o,.45,.88,'T:wooden_bucket_02')
        o='Kamera odası'; s.nokta(o,.72,.5,170,260.,(.35,.75,1.)); [T('T:television_02',0,0) for _ in ()]; D(o,'K',.12,'T:security_camera_01',z=215); s.levha(o,'D',.5,262,'KAMERA İZLEME',8)
class Mezbaha2(Kimlik,Mezbaha):
    SONUK=()
    GUC=1500.; YENI=('Kantar girişi','Veteriner','Soyunma','Bıçak odası','Paketleme','Ofis','Kazan dairesi'); ADLAR={'Kantar girişi':'KANTAR - GİRİŞ','Veteriner':'VETERİNER KONTROL','Bıçak odası':'BIÇAK ODASI'}
    def yeni(s):
        D,O,T,R=s.dv,s.ort,s.ust,s.raf; bank='painted_wooden_bench_1k'
        o='Kantar girişi'; D(o,'K',.5,'Door_Demir',(.48,.4,.4)); s.levha(o,'K',.5,244,'BELEDİYE MEZBAHASI',16); s.ekutu(o,'Kantar',13.6,3.0,0,15.8,5.0,8,s.M['metal'],True); s.ekutu(o,'KantarDirek',14.67,2.77,0,14.73,2.83,140,s.M['metal']); s.cy(o,'KantarKadran',14.7,2.86,140,143,.01,s.M['metal']); D(o,'B',.12,'T:hand_truck'); D(o,'K',.12,'T:rubber_boots'); D(o,'K',.2,'T:rubber_boots'); D(o,'D',.15,'G_Dolap'); D(o,'D',.27,'G_Dolap'); D(o,'B',.85,'G_Pano',z=130); D(o,'D',.8,'T:metal_office_desk',.85); T('T:vintage_telephone_wall_clock',0,.3,-90); T('SM_Binder_Standard',0,-.2,-90); s.levha(o,'D',.8,215,'KANTAR FİŞİ ALINIZ',8); D(o,'G',.1,'T:industrial_storage_cart',.8)
        o='Ofis'; s.masa(o,.5,.4,0); [ (D(o,'K',q,'G_Raf')) for q in (.15,.35)]; D(o,'K',.6,'T:drawer_cabinet'); D(o,'K',.8,'T:drawer_cabinet'); D(o,'D',.3,'T:vintage_cabinet_01',.8); D(o,'D',.75,'G_Pano',z=130); D(o,'B',.2,'SM_Clothing_Hook_01'); D(o,'K',.5,'T:wall_clock',z=205); s.levha(o,'D',.75,222,'KESİM ÇİZELGESİ',8); D(o,'G',.08,'T:potted_plant_04')
        o='Veteriner'; s.tezgah(o,27.2,3.2,29.4,4.2); T('SM_Beef',-.3,0,20,1.4); T('T:medical_box',.75,.1); D(o,'K',.12,'T:worn_metal_rack'); R(TIP+KIMYA); D(o,'K',.27,'T:worn_metal_rack'); R(TIP+KIMYA); D(o,'K',.5,'T:metal_office_desk',.9); T('T:vintage_microscope',-.4,0,180); T('T:chemistry_set',.25,0,180,.8); D(o,'B',.35,'cabinetsink1'); D(o,'B',.22,'cabinetdoordrawer1'); O(o,.62,.72,'T:metal_stool_01'); D(o,'K',.75,'G_Poster',z=130); s.levha(o,'K',.5,225,'MUAYENE EDİLMEMİŞ ET GEÇEMEZ',9); D(o,'G',.12,'T:trashbag'); D(o,'G',.85,'T:tool_cart',.8); R(TIP)
        o='Soyunma'
        for q in (.1,.2,.3,.4,.5,.6,.7,.8,.9): D(o,'G',q,'G_Dolap')
        for q in (.35,.45,.55,.65,.75): D(o,'B',q,'G_Dolap')
        for fy in (.5,.72): O(o,.58,fy,bank,0,1.2); T('towels_reality_scan_test',.35,0,10,.7)
        for q in (.75,.87): D(o,'D',q,'T:rubber_boots')
        O(o,.45,.35,'pile_of_clothes'); D(o,'K',.12,'ornate_mirror_01_2k',z=100); D(o,'K',.85,'SM_Clothing_Hook_01')
        o='Bıçak odası'; r=s.O[o]; s.tezgah(o,25.4,25.4,29.8,26.5); T('T:metal_toolbox',1.7); [T('rusty_old_butcher_knife',x,.1,w) for x,w in ((-1.8,10),(-1.2,-20),(-.6,5),(.0,30),(.6,-8))]; T('T:wooden_cutting_board',1.1,0); s.ekutu(o,'BicakPano',r[0]+1.2,r[3]-.16,110,r[2]-1.2,r[3]-.09,215,s.M['levha'],True)
        for j,z in enumerate((120,165)):
            for i in range(8): D(o,'G',.17+i*.094,('rusty_old_butcher_knife','T:machete','rusty_old_butcher_knife','T:fish_knife','T:hatchet')[(i+j*2)%5],z=z,ek=.09)
        s.levha(o,'G',.5,238,'HER BIÇAK YERİNE ASILACAK',10); D(o,'K',.12,'cabinetsink1'); D(o,'K',.25,'cabinetdrawers1'); [ (D(o,'B',q,'T:worn_metal_rack'),R(['T:metal_toolbox','T:handsaw_wood','T:bolt_cutters_01','T:sledgehammer_01','T:oil_tin'])) for q in (.35,.7)]; D(o,'K',.85,'T:tool_cart'); O(o,.9,.85,'T:drill_press_01',1) if False else None
        o='Paketleme'
        for y in (11.4,14.2): 
            s.tezgah(o,35.2,y,40.6,y+1.0); T('T:plastic_crate_01',-2.); T('SM_Beef',-1.1,0,15,1.3); T('SM_Beef',-.3,0,-20,1.3); T('T:cardboard_box_01',.9,0,8); T('T:plastic_crate_02',2.,0,10)
        for q in (.15,.4,.65,.88): D(o,'D',q,'T:steel_frame_shelves_03',(.8,.9,.95)); R(['T:cardboard_box_01','T:plastic_crate_01','T:plastic_crate_03','G_Kutu'],1.)
        for x,y in ((.1,.9),(.18,.86),(.1,.1),(.19,.12)): O(o,x,y,'T:cardboard_box_01',s.rs.uniform(-15,15),1.4); T('T:cardboard_box_01',.02,0,15,1.3)
        O(o,.28,.88,'T:hand_truck',20); O(o,.8,.5,'T:industrial_storage_cart',90); s.levha(o,'D',.5,250,'PAKETLEME VE SEVK',14)
        o='Kazan dairesi'; s.kazanlar(o,.25,.7); [D(o,'B',q,'T:barrel_03') for q in (.1,.18,.26)]; D(o,'K',.2,'T:portable_generator',1.4); D(o,'G',.55,'T:steel_frame_shelves_03',(.8,.8,.85)); R(ALET); [D(o,'G',q,'T:propane_tank',1.4) for q in (.72,.77,.82)]; D(o,'D',.8,'T:tool_cart'); T('T:pipe_wrench'); D(o,'D',.6,'T:power_box_01',1.3,z=95); O(o,.75,.45,'T:hand_truck',50); s.levha(o,'G',.55,240,'KAZAN DAİRESİ',13); D(o,'D',.93,'T:rusted_spade_01')
        o='Ağıl'
        for x,y in ((.1,.55),(.6,.8),(.75,.6),(.9,.9)): O(o,x,y,'T:wicker_basket_01' if x<.2 else 'T:wooden_bucket_01',10)
        for x,y in ((1.4,2.2),(4.3,2.6),(7.2,2.0),(10.2,2.6)): s.ekutu(o,'Saman',x-.8,y-.6,0,x+.8,y+.6,6,s.M['saman'],True)
        for i,(x,y) in enumerate(((1.0,10.6),(2.2,10.7),(1.6,10.65))): s.ekutu(o,'Balya',x-.55,y-.35,0 if i<2 else 45,x+.55,y+.35,45 if i<2 else 90,s.M['saman'],i==2)
        D(o,'G',.85,'T:rusted_spade_01'); D(o,'D',.8,'T:bull_head',z=165); s.levha(o,'D',.8,235,'CANLI HAYVAN AĞILI',12); D(o,'D',.92,'T:wooden_ladder')
        o='Bayıltma'; s.levha(o,'B',.5,215,'BAYILTMA KABİNİ',14); D(o,'G',.85,'T:propane_tank',1.4); D(o,'D',.15,'T:sledgehammer_01',z=100); O(o,.9,.75,'T:tool_cart',90); T('T:sledgehammer_01',0,0,80); D(o,'B',.8,'SM_Torture_Devices_Chains',z=110)
        o='Kesim salonu'; D(o,'K',.25,'T:worn_metal_rack'); R(['rusty_old_butcher_knife','T:plastic_crate_01','T:pot_enamel_01']); D(o,'G',.93,'cabinetsink1'); D(o,'G',.08,'T:rubber_boots'); O(o,.06,.2,'T:industrial_storage_cart',90); T('SM_Beef',0,0,0,1.2); s.levha(o,'D',.15,225,'KESİM SALONU',16); s.levha(o,'B',.15,225,'ZEMİN KAYGANDIR',11); O(o,.55,.86,'T:WetFloorSign_01',40)
        o='Duşlar'; s.levha(o,'D',.3,232,'DEZENFEKTE OLMADAN GEÇME',7); D(o,'K',.1,'towels_reality_scan_test'); D(o,'B',.85,'T:bleach_bottle')
        o='Soğuk depo'; s.levha(o,'D',.5,262,'SOĞUK DEPO  +2°C',9); D(o,'K',.1,'T:hand_truck'); D(o,'G',.12,'T:plastic_crate_01'); T('T:plastic_crate_01')
        o='Dondurucu'; s.levha(o,'K',.15,225,'DONDURUCU  -18°C',14); D(o,'K',.9,'T:plastic_crate_03')
    def malz(s): super().malz(); s.M['saman']=ornek('MI_KK_Saman','Carpet016',Ust=(.46,.33,.12),Alt=(.46,.33,.12),Serit=0.,Boyut=45.,Kir=.8)
class Okul2(Kimlik,Okul):
    SONUK=(); GUC=1500.; YENI=('Bavul odası','Revir','Müzik odası','Mutfak','Laboratuvar','Spor salonu','Malzeme odası','Çamaşırhane','Etüt','Giriş','Öğretmenler','Kütüphane','Müdür odası'); ADLAR={'Ortak duş':'DUŞLAR','Öğretmenler':'ÖĞRETMENLER ODASI','Etüt':'ETÜT ODASI','Belletmen':'BELLETMEN ODASI'}
    def malz(s): super().malz(); s.M['top']=ornek('MI_KK_Top','Carpet016',Ust=(.55,.20,.05),Alt=(.55,.20,.05),Serit=0.,Boyut=60.,Kir=.7)
    def yeni(s):
        D,O,T,R=s.dv,s.ort,s.ust,s.raf; bank='painted_wooden_bench_1k'; BEYAZ=(170,175,165)
        o='Giriş'; D(o,'K',.5,'Door_Demir',(.5,.4,.4)); s.levha(o,'K',.5,244,'YATILI BÖLGE OKULU',16); D(o,'B',.2,'G_Pano',z=130); s.levha(o,'B',.2,222,'OKUL PANOSU',8); D(o,'D',.2,bank); D(o,'D',.45,bank); D(o,'B',.82,'T:vintage_grandfather_clock_01'); D(o,'K',.18,'T:worn_metal_rack'); R(['T:brass_goblets','T:football','T:brass_vase_02','T:standing_picture_frame_01']); s.levha(o,'K',.18,222,'KUPALARIMIZ',7); D(o,'K',.85,'T:potted_plant_04'); O(o,.5,.45,'SM_Rug_01',90,1.2,serbest=True); D(o,'D',.8,'T:hanging_picture_frame_03',z=140); D(o,'G',.12,'T:korean_fire_extinguisher_01')
        for o,m in (('Sınıf 1','8 x 7 = 56\\nBUGÜN YOK: ELİF'),('Sınıf 2','ELLERİNİ KALDIRMA\\nO DUYUYOR')):
            r=s.O[o]; s._yaz(r[0]+KL2+.075,r[1]+4,Z[s.K[o]]+158,0,m.replace('\\n','<br>') if False else m.replace('\\n','\n'),26,BEYAZ,'Tahta'); D(o,'D',.35,'T:drawer_cabinet'); O(o,.1,.88,'T:standing_chalkboard_01',60); O(o,.17,.22,'T:magnifying_glass_01') if False else None;  D(o,'G' if o[-1]=='1' else 'G',.25,'G_Poster',z=135); D(o,'D',.6,'SM_Clothing_Hook_01')
        o='Revir'
        for q in (.18,.5,.82): s.yatak(o,'K',q)
        for x in (2.7,5.35): s.ekutu(o,'PerdeRay',x-.015,.1,212,x+.015,2.9,215,s.M['metal'],True); s.ekutu(o,'Perde',x-.012,.2,30,x+.012,2.6,212,s.M['kumas'],True)
        D(o,'B',.62,'T:worn_metal_rack'); R(TIP+KIMYA); D(o,'B',.8,'cabinetsink1'); D(o,'B',.92,'cabinetdrawers1'); T('T:medical_box',0,0,90); O(o,.68,.72,'wheelchair_01_2k',200); D(o,'G',.35,'T:metal_office_desk',.9); T('T:medical_box',.4,0); T('SM_Binder_Standard',-.2,0); D(o,'G',.6,'T:vintage_crutches_01'); D(o,'G',.8,'T:tool_cart',.8); R(TIP); s.levha(o,'G',.35,225,'REVİR',16); D(o,'D',.85,'T:metal_trash_can')
        o='Müdür odası'; O(o,.5,.38,'antique_desk',180,1.15); T('G_Telefon',-.55,0); T('T:desk_lamp_arm_01',.55,0); T('SM_Binder_Standard',0,0); T('T:horse_head',.3,.1,ol=.5); O(o,.5,.2,'GreenChair_01_1k',0); [O(o,x,.6,'ArmChair_01_2k',w) for x,w in ((.36,165),(.64,195))]; [ (D(o,'D',q,'wooden_bookcases_with_books')) for q in (.35,.7)]; D(o,'B',.3,'T:GothicCabinet_01',.9); D(o,'K',.5,'T:fancy_picture_frame_01',z=150); D(o,'K',.25,'T:fancy_picture_frame_01',z=150); D(o,'K',.75,'T:hanging_picture_frame_03',z=150); O(o,.5,.45,'SM_Carpet_01',0,1.1,serbest=True); D(o,'B',.62,'T:vintage_grandfather_clock_01'); D(o,'K',.92,'T:potted_plant_02'); s.levha(o,'K',.5,240,'MÜDÜR',12)
        o='Müzik odası'; s.ekutu(o,'Sahne',.4,24.6,0,7.6,27.7,22,s.M['parke'],True); r=s.O[o]; s.ekutu(o,'Tahta',r[0]+2.4,r[3]-KL2-.05,95,r[0]+5.6,r[3]-KL2-.01,205,s.M['tahta'],True); s._yaz(r[0]+4,r[3]-KL2-.065,Z[s.K[o]]+165,-90,'DO  RE  Mİ  FA  SOL',22,BEYAZ,'Tahta'); s._yaz(r[0]+4,r[3]-KL2-.065,Z[s.K[o]]+128,-90,'KORO: SALI 14.00',17,BEYAZ,'Tahta')
        O(o,.2,.88,'SM_Sideboard_Cabinet',180,(1,1.3,1.5),z=22); T('T:cassette_player'); O(o,.78,.86,'dining_chair_02_2k',0,z=22); T('T:Ukulele_01',0,0,70); O(o,.5,.84,'T:projector_screen',0,.8,z=22) if False else None
        for i in range(3):
            for j in range(4): O(o,.25+.22*i,.3+.12*j,'painted_wooden_chair_01_2k',s.rs.uniform(-10,10),serbest=True)
        [D(o,'B',q,'T:Ukulele_01',1.3,z=135) for q in (.12,.17,.22,.27)]; s.levha(o,'B',.2,222,'MÜZİK ODASI',12); D(o,'K',.6,'T:vintage_cabinet_01'); R(KITAP+['T:boombox','T:Megaphone_01','T:cassette_player']); D(o,'D',.5,'T:boombox',1.2,z=0) if False else None; D(o,'K',.2,'wooden_bookshelf_worn_1k'); R(KITAP)
        o='Kütüphane'
        for q in (.1,.3,.7,.9): D(o,'K',q,'wooden_bookcases_with_books'); D(o,'G',q,'wooden_bookcases_with_books')
        for x in (.28,.72): s.masatakim(o,x,.5,0); T('T:book_encyclopedia_set_01',-.2,0); T('T:vintage_oil_lamp',.4,0); T('SM_Books_01',.05,.1)
        O(o,.5,.5,'SM_Globe_01',0,2.) if False else None; s.levha(o,'B',.5,215,'SESSİZ OLUNUZ',14); D(o,'B',.2,'T:wooden_ladder')
        o='Öğretmenler'; s.masatakim(o,.38,.5,0,n=3,ol=1.25); T('T:tea_set_01',.4,0); T('SM_Binder_Messy',-.4,0); T('SM_Books_03',0,.1); s.mutfak(o,'K',.70,['cabinetdoordrawer1','cabinetsink1'],ustu={'cabinetdoordrawer1':('K_Caydanlik',0,0)}); [D(o,'G',q,'G_Dolap') for q in (.72,.78,.84,.9)]; D(o,'G',.38,'G_Pano',1.2,z=130); s.levha(o,'G',.38,230,'NÖBET ÇİZELGESİ',9); D(o,'G',.12,'Sofa_01_1k',.8); D(o,'K',.15,'T:drawer_cabinet'); D(o,'K',.3,'SM_Clothing_Hook_01'); D(o,'K',.45,'T:wall_clock',z=200)
        o='Mutfak'; s.mutfak(o,'G',.04,['fridge','cabinetdoordrawer1','cabinetsink1','cabinetdrawers1','T:electric_stove','T:electric_stove'],ustd=('cabinetdoordrawer1','cabinetdrawers1'),ustu={'T:electric_stove':('K_Tencere',0,0),'cabinetdrawers1':('T:pot_enamel_01',0,0)}); D(o,'D',.62,'big_old_rusted_oven'); O(o,.46,.45,'wooden_table_02_1k',0,(1.6,1.2,1)); T('T:wooden_cutting_board',0,0); T('rusty_old_butcher_knife',.15,0,60,.6); T('T:brass_pot_02',-.6,0); T('K_TabakYigin',.6,0); [ (D(o,'D',q,'T:worn_metal_rack'),R(KAP+GIDA)) for q in (.15,.35)]; D(o,'K',.15,'T:compost_bag_02'); s.levha(o,'G',.5,246,'MUTFAK - ELLERİNİZİ YIKAYIN',9)
        o='Yemekhane'; s.levha(o,'G',.5,232,'YEMEKHANE',18); [O(o,.2+.27*i,j,'K_TabakYigin',z=78,serbest=True) if False else None for i in range(3) for j in (.3,.72)]
        for q in [q for q in s.koy if q[0]==o and 'painted_wooden_table' in q[1]]: x,y=(q[2]+q[4])/2,(q[3]+q[5])/2; [s._yer(o,n,s.mesh(n),s.rs.uniform(0,90),1.,x+a,y+b,q[7],True) for n,a,b in (('K_Kase',-.15,-.4),('K_Kase',.12,.35),('K_Kupa',.1,-.1),('T:jug_01',-.05,.08))]
        D(o,'D',.2,'cabinetdoordrawer1'); T('K_TabakYigin'); D(o,'D',.31,'cabinetdrawers1'); T('T:brass_pot_01')
        o='Laboratuvar'; r=s.O[o]
        for i in range(3):
            for j in (.36,.66): O(o,.2+.28*i,j,'T:metal_office_desk',0,.85); T(('T:vintage_microscope','T:industrial_microscope')[(i+int(j*2))%2],-.45,0,0); T('T:chemistry_set',.2,0,0,.75) if (i+int(j*2))%2==0 else (T('T:bunsen_burner',.15,0),T('chemistry_set_beaker_large',.4,0)); O(o,.2+.28*i,j+.12,'T:metal_stool_01',0,.8)
        for q in (.12,.3,.7,.88): D(o,'G',q,'T:worn_metal_rack'); R(KIMYA,1.,enaz=6)
        s.ekutu(o,'Tahta',r[2]-KL2-.05,r[1]+2.2,95,r[2]-KL2-.01,r[1]+5.6,205,s.M['tahta'],True); s._yaz(r[2]-KL2-.065,r[1]+3.9,Z[s.K[o]]+155,180,'H2O + NaCl',28,BEYAZ,'Tahta'); s.levha(o,'D',.49,225,'FEN LABORATUVARI',12); D(o,'B',.2,'cabinetsink1'); D(o,'B',.32,'cabinetdrawers1'); D(o,'D',.88,'T:korean_fire_extinguisher_01'); D(o,'G',.5,'G_Poster',z=135)
        o='Spor salonu'
        for x in (36.1,49.85): k=1 if x<40 else -1; s.ekutu(o,'Pota',min(x,x+k*.05),5.1,165,max(x,x+k*.05),6.9,268,s.M['levha'],True); s.cy(o,'Cember',x+k*.35,6,200,203,.5,s.M['top']); s.cy(o,'File',x+k*.35,6,165,200,.42,s.M['kumas'])
        for q0,q1 in (((36.6,2.6),(49.4,2.7)),((36.6,9.4),(49.4,9.5)),((36.6,2.6),(36.7,9.4)),((49.3,2.6),(49.4,9.4)),((42.95,2.6),(43.05,9.4))): s.ekutu(o,'Cizgi',q0[0],q0[1],0,q1[0],q1[1],.4,s.M['levha'],True)
        for i in range(3): s.ekutu(o,'Tribun',38.5,.15+i*.7,0,47.5,.85+i*.7,(3-i)*34,s.M['parke'])
        s.ekutu(o,'Minder',44.4,10.0,0,46.8,11.4,14,s.M['kumas']); s.ekutu(o,'Minder',44.5,10.05,14,46.9,11.45,28,s.M['kumas'],True); D(o,'D',.8,'T:industrial_storage_cart'); T('football_inflated',.2,.3,0,1.1); T('T:american_football',-.1,-.3)
        for x,y in ((40.2,6.8),(45.8,4.6),(47.6,8.2)): s._yer(o,'top',s.mesh('football_inflated'),s.rs.uniform(0,90),1.15,x,y,Z[s.K[o]],False)
        s.levha(o,'G',.72,235,'SPOR SALONU',20); D(o,'D',.12,'SM_Rope_Tire_01') if False else None; [D(o,'G',q,bank) for q in (.86,.94)] if False else None; D(o,'G',.55,'T:wall_clock',z=215)
        o='Malzeme odası'; [ (D(o,'G',q,'T:steel_frame_shelves_03',(.8,.8,.9)),R(['football_inflated','football_deflated','T:american_football','T:baseball_01','T:cardboard_box_01','T:Megaphone_01','T:plastic_crate_01'])) for q in (.2,.5,.8)]; [D(o,'D',q,'T:baseball_bat',z=0) for q in (.2,.26,.32)]; O(o,.75,.35,'T:wicker_basket_02',0,1.4); T('football_inflated'); s.ekutu(o,'Minder',41.6,12.2,0,43.6,12.5,150,s.M['kumas']); s.levha(o,'G',.5,242,'SPOR MALZEMELERİ',9)
        o='Çamaşırhane'; s.mutfak(o,'K',.05,['modern_clothes_dryer']*5+[.1,'cabinetsink1','cabinetdoordrawer1']); s.ekutu(o,'Ip',22.4,15.4,205,32.0,15.42,206,s.M['metal'],True); [s.ekutu(o,'Carsaf',x,15.39,60,x+1.3,15.43,205,s.M['kumas'],True) for x in (23.4,25.4,29.2)]; [ (D(o,'G',q,'T:steel_frame_shelves_03',(.8,.8,.85)),R(['towels_reality_scan_test','T:bleach_bottle','T:multi_cleaner_5_litre'],1.)) for q in (.3,.8)]; O(o,.55,.45,'T:wicker_basket_02',0,1.6); O(o,.60,.5,'pile_of_clothes'); O(o,.35,.42,'T:wicker_basket_01',30,1.6); O(o,.28,.6,'pile_of_clothes',70); O(o,.45,.68,'wooden_table_02_1k'); T('towels_reality_scan_test',-.3,0); T('towels_reality_scan_test',.35,0,40); s.levha(o,'K',.3,215,'ÇAMAŞIRHANE',13)
        o='Etüt'
        for i in range(3):
            for j in (.3,.66): O(o,.2+.3*i,j,'SchoolDesk_01_1k',0,1.); T('SM_Books_%02d'%(i+2)); O(o,.2+.3*i,j+.1,'SchoolChair_01_1k',180,.85,serbest=True)
        D(o,'K',.25,'wooden_bookcases_with_books'); D(o,'K',.75,'wooden_bookcases_with_books'); D(o,'G',.2,'T:drawer_cabinet'); D(o,'G',.8,'G_Pano',z=130); s.levha(o,'G',.5,225,'ETÜT 19.00 - 21.00',10); D(o,'G',.5,'T:wall_clock',z=170)
        o='Ortak duş'; s.levha(o,'D',.8,220,'DUŞ 5 DAKİKADIR',9); D(o,'B',.8,'towels_reality_scan_test'); O(o,.45,.88,'T:rubber_duck_toy'); D(o,'G',.12,'T:shampoo_bottle') if False else None
        o='Bavul odası'; s.levha(o,'G',.5,232,'BAVUL EMANETİ',12)
        for d,q in (('G',.2),('G',.55),('B',.15),('B',.85),('D',.2),('D',.55)): D(o,d,q,'T:steel_frame_shelves_03',(.8,.8,.9)); R(['T:vintage_suitcase'],1.,en=.62,bas=.02)
        for x,y,w in ((.4,.4,10),(.58,.5,80),(.42,.62,150)): O(o,x,y,'T:vintage_suitcase',w,.8)
        for a in s.akt:
            if a.get_actor_label().startswith(('KK_Ortak duş_Bolme','KK_Ortak duş_Orta')): a.static_mesh_component.set_material(0,s.M['fayans'])
        s.nokta('Spor salonu',.5,.5,265,1500.,(.8,1.,.9),1300); [s.nokta('Kütüphane',x,.5,190,420.,(1.,.72,.42),700) for x in (.28,.72)]
        for o in ('Kız yatakhanesi','Erkek yatakhanesi'): s.levha(o,'B' if o[0]=='K' else 'D',.25,220,'IŞIKLAR 22.00\'DE SÖNER',9)
        o='Belletmen'; s.levha(o,'D',.6,215,'NÖBETÇİ BELLETMEN',9); D(o,'B',.3,'T:television_02',z=110) if False else None; D(o,'B',.25,'SM_Keyholder_01',z=140)
class Otel2(Kimlik,Otel):
    SONUK=(); GUC=2300.; YENI=('Lobi','Restoran','Resepsiyon ofisi','Mutfak','Kat hizmetleri','Çamaşırhane','Şarap mahzeni','Personel odası','Kazan dairesi','Balo salonu','Servis geçidi','Kömürlük'); ADLAR={'Kat hizmetleri':'KAT HİZMETLERİ','Oda 1':'1','Oda 2':'2','Oda 3':'3','Oda 4':'4','Oda 6':'6'}
    def malz(s): super().malz(); s.M['fayans']=ornek('MI_KK_OtelFayans','Tiles133A',Ust=(.34,.36,.32),Alt=(.34,.36,.32),Serit=0.,Boyut=150.,Kir=1.1,RozC=.7); s.M['pirinc']=ornek('MI_KK_Pirinc','Metal032',Ust=(.52,.36,.12),Alt=(.52,.36,.12),Serit=0.,Boyut=90.,Kir=.5)
    def zem(s,a,k): return s.M['fayans'] if a in ('Mutfak',) else super().zem(a,k)
    def kaplama(s,oda,h,m,d=.012):
        """odanin duvarlarini (kapi/pencere bosluklari haric) h cm'ye kadar kaplar"""
        r=s.O[oda]; ac={q:[] for q in 'KGBD'}
        for z,a0,b0,a1,b1,k in s.kn:
            if z!=Z[s.K[oda]] or oda not in k.split('/'): continue
            cx,cy=(a0+a1)/2,(b0+b1)/2; i=a1-a0<b1-b0
            for q,c in (('K',r[1]),('G',r[3])):
                if abs(cy-c)<.02 and i: ac[q].append(cx)
            for q,c in (('B',r[0]),('D',r[2])):
                if abs(cx-c)<.02 and not i: ac[q].append(cy)
        for q in 'KGBD':
            a,b=(r[0],r[2]) if q in 'KG' else (r[1],r[3]); p=a+KL2; c={'K':r[1]+KL2,'G':r[3]-KL2-d,'B':r[0]+KL2,'D':r[2]-KL2-d}[q]
            for m0,m1,z0 in [w for k in sorted(ac[q]) for w in ((None,k-.62,0),(k-.62,k+.62,215))]+[(None,b-KL2,0)]:
                x0=p if m0 is None else m0; zz=Z[s.K[oda]]
                if m1-x0>.02 and h>z0: s.kutu('Kaplama_'+oda,*((x0,c,zz+z0,m1,c+d,zz+h) if q in 'KG' else (c,x0,zz+z0,c+d,m1,zz+h)),m)
                p=m1
    def yeni(s):
        D,O,T,R=s.dv,s.ort,s.ust,s.raf; s.kaplama('Mutfak',YUK,s.M['fayans']); s.kaplama('Personel odası',YUK,s.M['tavan']) if False else None
        o='Lobi'; D(o,'K',.5,'Door_Demir',(.5,.4,.4)); s.levha(o,'K',.5,246,'GRAND OTEL',22,'pirinc'); s.ekutu(o,'Banko',21.6,2.4,0,22.2,6.6,106,s.M['parke']); s.ekutu(o,'BankoUst',21.5,2.3,106,22.35,6.7,111,s.M['pirinc']); T('G_Telefon',0,.9,90); T('T:CashRegister_01',0,-1.1,90,.75); T('binder_notebook',0,-.2,90); T('T:desk_lamp_arm_01',0,1.6); T('T:brass_goblets',0,.4,90,.5) if False else None
        s.ekutu(o,'AnahtarPano',24.86,1.0,125,24.91,3.2,205,s.M['parke'],True); s.levha(o,'D',.22,222,'RESEPSİYON',13,'pirinc'); [D(o,'D',(1.25+.42*i)/9.5,'SM_Keys_01',1.4,z=140+j*30,ek=.06) for i in range(5) for j in (0,1)]; D(o,'D',.8,'T:chinese_cabinet',.85)
        O(o,.25,.28,'Sofa_01_1k',180); O(o,.25,.62,'Sofa_01_1k',0); O(o,.25,.45,'CoffeeTable_01_1k',0,.8); T('T:tea_set_01',0,0); O(o,.25,.45,'SM_Carpet_01',0,1.,serbest=True); O(o,.08,.45,'ArmChair_01_2k',90); D(o,'B',.12,'T:vintage_grandfather_clock_01'); D(o,'K',.12,'T:potted_plant_02',1.2); D(o,'G',.08,'T:potted_plant_04',1.2); D(o,'K',.22,'T:fancy_picture_frame_02',z=140); D(o,'K',.78,'T:fancy_picture_frame_02',z=140); [O(o,x,y,'T:vintage_suitcase',w,.8) for x,y,w in ((.56,.62,80),(.6,.3,70))]
        for x in (17.2,): s.cy(o,'Sutun',x,7.6,0,YUK-1,.42,s.M['tavan'],False)
        o='Restoran'; s.levha(o,'K',.5,240,'RESTORAN',15,'pirinc')
        for x,y in ((.25,.27),(.66,.27),(.25,.7),(.62,.66)):
            O(o,x,y,'round_wooden_table_01',0,.85); r=s.O[o]; cx,cy=r[0]+9*x,r[1]+9.5*y; T('brass_candleholder_01',0,0); [T(n,a,b) for n,a,b in (('SM_Plate',.32,0),('SM_Plate',-.32,0),('SM_Cup_01',.2,.22),('SM_Cup_01',-.2,-.22))]
            for w,dx,dy in ((90,-.85,0),(-90,.85,0),(180,0,-.85),(0,0,.85)): s._yer(o,'sandalye',s.mesh('dining_chair_02_2k'),w+s.rs.uniform(-12,12),1.,cx+dx,cy+dy,Z[s.K[o]],True)
        D(o,'K',.5,'T:vintage_cabinet_01'); R(['T:wine_bottles_01','SM_Dishes_01','T:brass_goblets','K_TabakYigin','SM_Bottle_01','SM_Bottle_02'],en=.9); D(o,'B',.5,'T:CoffeeCart_01',.8); D(o,'B',.8,'T:fancy_picture_frame_02',z=150); D(o,'B',.2,'T:fancy_picture_frame_01',z=150); D(o,'K',.1,'T:potted_plant_02'); O(o,.92,.9,'T:standing_chalkboard_01',45); O(o,.45,.48,'SM_Carpet_01',0,1.2,serbest=True)
        o='Resepsiyon ofisi'; s.masa(o,.6,.35,0); D(o,'K',.2,'T:drawer_cabinet'); D(o,'K',.4,'T:drawer_cabinet'); D(o,'D',.65,'wooden_bookcases_with_books'); D(o,'D',.3,'G_Pano',z=130); D(o,'K',.75,'G_Raf'); O(o,.3,.75,'T:vintage_suitcase',20,.8); s.levha(o,'D',.3,225,'KAYIP EŞYA',9); D(o,'G',.12,'G_KafesDolap'); D(o,'B',.8,'SM_Keyholder_01',z=140)
        o='Balo salonu'; s.ekutu(o,'Sahne',6.4,19.4,0,16.6,21.7,35,s.M['parke'],True); [s.ekutu(o,'Perde',x,21.45,35,x+.9,21.7,272,s.M['zemin'],True) for x in (6.4,7.2,8.0,14.1,14.9,15.7)]; s.ekutu(o,'PerdeUst',6.4,21.3,240,16.6,21.72,275,s.M['zemin'],True); s.levha(o,'G',.5,232,'YILBAŞI BALOSU',20,'pirinc')
        r=s.O[o]
        for x,y in ((.2,.18),(.2,.52),(.82,.3),(.82,.6)):
            O(o,x,y,'round_wooden_table_01',0,.9); cx,cy=r[0]+11*x,r[1]+9.5*y; T('brass_candleholder_01'); T('SM_Cup_01',.25,.1); T('SM_Bottle_01',-.2,.1)
            for w,dx,dy in ((90,-.9,0),(-90,.9,0),(180,0,-.9),(0,0,.9)): s._yer(o,'sandalye',s.mesh('dining_chair_02_2k'),w+s.rs.uniform(-20,20),1.,cx+dx,cy+dy,Z[s.K[o]],True)
        O(o,.5,.82,'gallinera_chair_1k',180,z=35); O(o,.3,.84,'SM_Sideboard_Cabinet',180,(1,1.3,1.4),z=35); T('T:cassette_player'); O(o,.62,.83,'T:Ukulele_01',20,1.2,z=35); O(o,.5,.4,'SM_Carpet_01',0,1.5,serbest=True)
        for x in (.3,.7): me=O(o,x,.42,'T:Chandelier_02',1,z=0,serbest=True); P=s.sonA; lo,hi=s._birlik(P); [a.add_actor_world_offset(u.Vector(0,0,Z[s.K[o]]+YUK-hi[2]),False,False) for a in P]; q=s.koy[-1]; s.koy[-1]=q[:6]+(q[6]+Z[s.K[o]]+YUK-hi[2],Z[s.K[o]]+YUK-1,True)
        o='Servis geçidi'; D(o,'B',.75,'T:CoffeeCart_01',.75); D(o,'G',.5,'T:worn_metal_rack'); R(KAP); D(o,'D',.15,'T:plastic_crate_01'); T('T:plastic_crate_01'); s.levha(o,'G',.5,225,'SERVİS',10)
        o='Mutfak'; s.mutfak(o,'G',.03,['fridge','cabinetdoordrawer1','cabinetsink1','cabinetdrawers1','T:electric_stove','T:electric_stove','T:electric_stove','cabinetdoordrawer1','cabinetdrawers1','cabinetsink1','cabinetdoordrawer1'],ustd=('cabinetdoordrawer1','cabinetdrawers1'),ustu={'T:electric_stove':('K_Tencere',0,0),'cabinetdrawers1':('T:brass_pot_01',0,0)})
        for x in (.33,.66): O(o,x,.46,'wooden_table_02_1k',0,(1.9,1.3,1.05)); [T(n,a,b,w,k) for n,a,b,w,k in (('T:wooden_cutting_board',-.2,0,10,1.),('rusty_old_butcher_knife',-.1,.05,50,.6),('K_TabakYigin',.7,0,0,1.),('T:brass_pot_02',-.8,.1,0,1.),('SM_Beef',.25,0,20,1.),('T:yellow_onion',.05,.25,0,1.))]
        [ (D(o,'D',q,'T:worn_metal_rack'),R(KAP+GIDA)) for q in (.2,.45,.7)]; D(o,'K',.12,'big_old_rusted_oven'); D(o,'K',.28,'T:compost_bag_02'); D(o,'K',.8,'T:plastic_crate_02'); T('T:plastic_crate_02'); s.levha(o,'K',.12,225,'MUTFAK',12)
        o='Kat hizmetleri'; [ (D(o,'G',q,'T:steel_frame_shelves_03',(.8,.8,.85)),R(['towels_reality_scan_test','towels_reality_scan_test','T:bleach_bottle','T:all_purpose_cleaner','T:multi_cleaner_5_litre'],1.)) for q in (.27,.7)]; O(o,.32,.5,'T:tool_cart',90); T('towels_reality_scan_test',0,.25); T('T:all_purpose_cleaner',0,-.35); D(o,'B',.12,'T:plastic_broom'); D(o,'B',.2,'T:wooden_broom'); D(o,'B',.75,'T:wooden_bucket_01'); O(o,.4,.75,'pile_of_clothes',0,.8); O(o,.75,.3,'T:WetFloorSign_01',20)
        o='Çamaşırhane'; s.mutfak(o,'K',.04,['modern_clothes_dryer']*6+[.1,'cabinetsink1','cabinetdoordrawer1']); s.ekutu(o,'Ip',6.2,5.61,212,16.0,5.63,213,s.M['metal'],True); [s.ekutu(o,'Carsaf',x,5.6,55,x+1.5,5.64,212,s.M['kumas'],True) for x in (6.6,8.6,12.6)]; O(o,.72,.72,'wooden_table_02_1k'); T('towels_reality_scan_test',-.3,0); T('towels_reality_scan_test',.35,0,40); D(o,'G',.2,'T:steel_frame_shelves_03',(.9,.8,.9)); R(['towels_reality_scan_test','T:bleach_bottle'],1.); O(o,.35,.33,'T:wicker_basket_02',0,1.7); O(o,.45,.36,'pile_of_clothes'); O(o,.62,.33,'T:wicker_basket_01',0,1.7); s.levha(o,'K',.35,215,'ÇAMAŞIRHANE',14)
        o='Şarap mahzeni'
        for d in 'BD': [D(o,d,q,'T:wine_barrel_01',1.05) for q in (.14,.28,.42,.56,.70,.84)]
        for x in (.34,.66): [ (O(o,x,y,'T:steel_frame_shelves_03',90,(.75,.8,.8)),R(['T:wine_bottles_01','SM_Bottle_01','SM_Bottle_02','T:wine_bottles_01'],1.)) for y in (.45,.72)]
        O(o,.5,.62,'T:wooden_barrels_01',0) if False else O(o,.5,.7,'round_wooden_table_01',0,.7); T('SM_Bottle_01',.1,0); T('SM_Cup_01',-.15,.1); T('brass_candleholder_01',0,.15); D(o,'G',.5,'T:wine_bottles_01') if False else None; s.levha(o,'G',.5,225,'ŞARAP MAHZENİ',14); [D(o,'G',q,'T:wooden_crate_02') for q in (.38,.62)]
        o='Personel odası'; [s.yatak(o,'D',q) for q in (.2,.5,.8)]; [D(o,'G',q,'G_Dolap') for q in (.1,.16,.22,.28,.34)]; s.masatakim(o,.33,.5,0,'painted_wooden_chair_01_2k','wooden_table_02_1k'); T('T:boombox',.3,0); T('K_Kupa',-.3,.1); T('T:cigarette_pack',-.1,-.1); s.mutfak(o,'K',.06,['cabinetdoordrawer1','cabinetsink1'],ustu={'cabinetdoordrawer1':('K_Caydanlik',0,0)}); D(o,'G',.5,'SM_Clothing_Hook_01'); D(o,'B',.3,'T:television_02',z=0) if False else None; O(o,.68,.88,'pile_of_clothes',0,.8); s.levha(o,'G',.22,225,'PERSONEL',11)
        o='Kazan dairesi'; s.kazanlar(o,.3,.3); D(o,'K',.85,'T:worn_metal_rack'); R(ALET); [D(o,'B',q,'T:propane_tank',1.4) for q in (.1,.17)]; D(o,'D',.2,'T:tool_cart'); T('T:pipe_wrench'); D(o,'D',.85,'T:barrel_03'); D(o,'G',.15,'T:power_box_01',1.3,z=95); s.levha(o,'K',.6,240,'KAZAN DAİRESİ',12)
        s.M['komur']=ornek('MI_KK_Komur','Concrete034',Ust=(.022,.022,.024),Alt=(.022,.022,.024),Serit=0.,Boyut=60.,Kir=0.,Leke=0.,Boya=1.,RozC=1.6,Derin=1.6); rk=_asset('SM_KK_KomurYigin',_komur).get_path_name().split('.')[0]; q=u.get_editor_subsystem(u.StaticMeshEditorSubsystem); km=u.load_asset(rk); (None if q.get_simple_collision_count(km) else (q.add_simple_collisions(km,u.ScriptCollisionShapeType.NDOP10_Z),EL.save_loaded_asset(km)))
        for x,y,o1 in ((.27,.2,1.),(.73,.2,.9)): O('Kömürlük',x,y,rk,s.rs.uniform(0,360),o1,serbest=True).static_mesh_component.set_material(0,s.M['komur'])
        s.M['kabin']=ornek('MI_KK_Kabin','Metal032',Ust=(.24,.25,.25),Alt=(.24,.25,.25),Serit=0.,Boyut=110.,Kir=.9,RozC=.8)
        for o in ('Asansör','Asansör üst','Asansör bodrum'):
            s.kaplama(o,YUK,s.M['kabin']); r=s.O[o]; [s.ekutu(o,'Tutamak',*q,s.M['pirinc'],True) for q in ((r[0]+.15,r[3]-.16,92,r[2]-.15,r[3]-.12,97),(r[0]+.12,r[1]+.9,92,r[0]+.16,r[3]-.15,97))]; s.ekutu(o,'Pano',r[2]-.11,r[1]+.75,105,r[2]-.082,r[1]+1.1,165,s.M['pirinc'],True); s._yaz(r[2]-.125,r[1]+.925,Z[s.K[o]]+135,180,'2\n1\nZ\nB',9,(12,12,12),'Yazi_kabin'); s.levha(o,'G',.5,215,'EN FAZLA 4 KİŞİ',8,'pirinc')
        o='Kömürlük'; D(o,'D',.55,'T:rusted_spade_01'); O(o,.35,.6,'T:industrial_storage_cart',90,.8); s.levha(o,'D',.7,220,'KÖMÜRLÜK',12); D(o,'B',.12,'T:barrel_stove')
        for i,o in enumerate(('Oda 1','Oda 2','Oda 3','Oda 4','Oda 6')):
            D(o,'G' if i<3 else 'K',.12,'SM_Clothing_Hook_01'); D(o,'B' if i==4 else 'D',.92 if i<3 else .1,'T:chinese_screen_panels'); O(o,.62,.72 if i<3 else .3,'T:vintage_suitcase',s.rs.uniform(0,90),.8)
        s.yazi('Oda 6','G' if False else 'B',.35,150,'6',70,(120,8,6)); s.levha('Asansör','G',.5,150,'ARIZALI',14)
