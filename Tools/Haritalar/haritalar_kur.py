# Mezbaha, Yatili okul, Otel. Once karakol_kur.py exec edilir (Karakol sinifi taban). KK=Mezbaha(60000,0); KK.kur(); KK.sil()
import gc
_R=u.AssetRegistryHelpers.get_asset_registry()
def _tum():
    t={}
    for q in ('/Game/PolyHaven','/Game/Fishermans_Cabin','/Game/Fab','/Game/OldFurniturePack_01','/Game/MutfakKit','/Game/Dungeon','/Game/ResidentHorrorV1','/Game/Binder','/Game/SM_Notes','/Game/Dungeon/Meshes'):
        for x in _R.get_assets(u.ARFilter(package_paths=[q],recursive_paths=True,class_paths=[u.TopLevelAssetPath('/Script/Engine','StaticMesh')])): t.setdefault(str(x.asset_name),str(x.package_name))
    return t
ARKA={'drawer_cabinet','metal_office_desk','GothicCabinet_01_cabinet','vintage_cabinet_01_body','wooden_bookshelf_worn_1k','painted_wooden_cabinet','painted_wooden_cabinet_02','WoodenTable_03_body','Sofa_01_1k','sofa_03_1k','ArmChair_01_2k','dining_chair_02_2k','GreenChair_01_1k','painted_wooden_bench_1k','vintage_day_bed_1k','SM_Sideboard_Cabinet','SM_Bookcase','K_AltEvye90','K_AltKapi90','K_AltCekmece60','K_Ocak','chinese_cabinet','stovetop','SchoolChair_01_1k','Shelf_01_1k'}
class Bina(Karakol):
    AD=''; KATZ={}; PEN=[]; KAPI={}; GUC=650.; LAMBA='G_FlorLamba'; SONUK=(); RENK={}; ANA=(.80,1.,.90); BODRUM=()
    def __init__(s,ox,oy):
        Z.clear(); Z.update(s.KATZ); KAPIYERI.clear(); KAPIYERI.update(s.KAPI); PENCERE[:]=s.PEN
        s.ox,s.oy=ox,oy; s.h=next(h for h in json.load(open(KOK+'Tools/Haritalar/planlar.json',encoding='utf-8')) if h['ad']==s.AD); s.akt=[]; s.uyari=[]; s.koy=[]; s.koyA=[]; s.kn=[]; s.rs=random.Random(7); s.tum=_tum(); s.sandalye='office_chair'
        s.katlar=sorted(s.KATZ,key=lambda k:s.KATZ[k]); s.O={}; s.K={}
        for k,v in s.h['katlar'].items():
            for a,r in v.items(): s.O[a]=r; s.K[a]=k
    def mesh(s,y):
        if y.startswith('G_'): return u.load_asset(G+y)
        q=y if y.startswith('/') else s.tum.get(y); m=u.load_asset(q) if q else None
        if m is None: raise Exception('model yok '+y)
        return m
    def _yer(s,*a,**k): r=Karakol._yer(s,*a,**k); s.koyA.append(r); return r
    def dv(s,oda,d,t,y,ol=1.,z=0.,ek=0.,yaw=0.,bos=.02,serbest=False): return Karakol.dv(s,oda,d,t,y,ol,z,ek,yaw+(180 if y in ARKA else 0),bos,serbest)
    def ekutu(s,oda,ad,x0,y0,z0,x1,y1,z1,m,serbest=False):
        z=Z[s.K[oda]]; a=s.kutu(oda+'_'+ad,x0,y0,z+z0,x1,y1,z+z1,m,'Esya/'+oda); s.koy.append((oda,a.get_actor_label(),x0,y0,x1,y1,z+z0,z+z1,serbest)); s.koyA.append(a); s.sonust=((x0+x1)/2,(y0+y1)/2,z+z1); return a
    def cy(s,oda,ad,x,y,z0,z1,d,m,serbest=True,yat=None):
        z=Z[s.K[oda]]; me=u.load_asset('/Engine/BasicShapes/Cylinder'); a=S.spawn_actor_from_object(me,s.p(x,y,z+(z0+z1)/2)); a.set_actor_scale3d(u.Vector(d,d,(z1-z0)/100)); a.static_mesh_component.set_material(0,m); s.kayit(a,oda+'_'+ad,'Esya/'+oda); s.koy.append((oda,a.get_actor_label(),x-d/2,y-d/2,x+d/2,y+d/2,z+z0,z+z1,serbest)); s.koyA.append(a); return a
    def malz(s): raise NotImplementedError
    def zem(s,a,k): return s.M['zemin']
    def kur(s):
        s.kup=u.load_asset('/Engine/BasicShapes/Cube')
        s.M=dict(bodrum=ornek('MI_KK_DuvarBodrum','Concrete034',Ust=(.20,.20,.18),Alt=(.10,.105,.10),Serit=0.,Kir=1.,Boyut=260.),beton=ornek('MI_KK_ZeminBeton','Concrete036',Ust=(.16,.155,.14),Alt=(.16,.155,.14),Serit=0.,Boyut=300.,Kir=1.),
          tavan=ornek('MI_KK_Tavan','Plaster002',Ust=(.23,.225,.19),Alt=(.23,.225,.19),Serit=0.,Boyut=260.,Kir=.9),metal=ornek('MI_KK_Metal','Metal032',Ust=(.09,.10,.095),Alt=(.09,.10,.095),Serit=0.,Boyut=90.,Kir=.8),
          kumas=ornek('MI_KK_Kumas','Carpet016',Ust=(.30,.28,.22),Alt=(.30,.28,.22),Serit=0.,Boyut=60.,Kir=1.2),cam=cam()); s.malz()
        for i,k in enumerate(s.katlar): s.kat(k,i==0,i==len(s.katlar)-1)
        for a in s.O:
            if a.startswith('Merdiven') and s.K[a]!=s.katlar[0]:
                alt=s.katlar[s.katlar.index(s.K[a])-1]; s.merdiven(a,Z[alt],alt==s.katlar[0],s.K[a]==s.katlar[-1])
        s.dekor(); s.isik(); s.temizle(); s.denetle(); print('aktor',len(s.akt),'uyari',len(s.uyari)); print('\n'.join(s.uyari[:40]))
    def yon(s,a): r=s.O[a]; return 1 if any(q[0]==s.K[a] and a in (q[1],q[2]) and abs(q[4]-r[2])<.01 for q in s.h['kapi_yerleri']) else -1
    def kat(s,k,ilk,son):
        z=Z[k]; R=s.h['katlar'][k]; mt=s.M['bodrum'] if k in s.BODRUM else s.M['duvar']
        for a,r in R.items():
            mer=a.startswith('Merdiven'); x0,y0,x1,y1=r
            if mer and not ilk: x0,x1=(x1-1.5,x1) if s.yon(a)>0 else (x0,x0+1.5)
            s.kutu('Zemin_'+a,x0,y0,z-(12 if ilk else 6),x1,y1,z,s.M['beton'] if mer else s.zem(a,k))
            if not (mer and not son): s.kutu('Tavan_'+a,r[0],r[1],z+YUK,r[2],r[3],z+YUK+(12 if son else 6),s.M['tavan'])
        hat={}; ac={}
        for a,r in R.items():
            for i in (0,1):
                for c in (r[i],r[i+2]): hat.setdefault((i,c),[]).append((r[1-i],r[3-i]))
        ad=[a for a in R if a.startswith('K ')]
        for i,a in enumerate(ad):
            for b in ad[i+1:]:
                o=s.ortak(a,b)
                if o: ac.setdefault(o[:2],[]).append((o[2]+KL2,o[3]-KL2,0,YUK))
        for a,b in s.h['kapilar']:
            if s.K[a]!=k: continue
            i,c,lo,hi=s.ortak(a,b); m=lo+(hi-lo)*KAPIYERI.get((a,b),.5); ac.setdefault((i,c),[]).append((m-.55,m+.55,0,208)); s.kapi(a,b,i,c,m,z)
        for a,b,f,w,z0,z1 in PENCERE:
            if s.K[a]!=k: continue
            i,c,lo,hi=s.ortak(a,b); m=lo+(hi-lo)*f; ac.setdefault((i,c),[]).append((m-w/2,m+w/2,z0*100,z1*100)); s.pencere(a+'_'+b,i,c,m,w,z+z0*100,z+z1*100)
        n=[0]
        def par(i,c,l,h,z0,z1):
            if h-l<.02 or z1-z0<1: return
            n[0]+=1; q=(c-KL2,l,c+KL2,h) if i==0 else (l,c-KL2,h,c+KL2); s.kutu('Duvar_%s_%d'%(k[:2],n[0]),q[0],q[1],z+z0,q[2],q[3],z+z1,mt)
        for (i,c),L in hat.items():
            L.sort(); B=[]
            for l,h in L:
                if B and l<=B[-1][1]+.01: B[-1][1]=max(B[-1][1],h)
                else: B.append([l,h])
            for l,h in B:
                pos=l-KL2
                for a0,a1,z0,z1 in sorted(q for q in ac.get((i,c),[]) if q[0]>=l-.01 and q[1]<=h+.01):
                    if a0<pos-.01: s.uyari.append('acikliklar cakisiyor %s %s %.2f'%(k,(i,c),a0))
                    par(i,c,pos,a0,0,YUK); par(i,c,a0,a1,0,z0); par(i,c,a0,a1,z1,YUK); pos=a1
                par(i,c,pos,h+KL2,0,YUK)
    def merdiven(s,oda,z,ilk,son):
        x0,y0,x1,y1=s.O[oda]; W=x1-x0; X=(lambda q:x1-q) if s.yon(oda)>0 else (lambda q:x0+q); mt=s.M['beton']; N=8; B=292/16
        def k(n,a,b,v0,v1,za,zb,m=mt): s.kutu('%s_%s'%(oda,n),min(X(a),X(b)),v0,za,max(X(a),X(b)),v1,zb,m,'Merdiven')
        for i in range(N):
            t=z+B*(i+1); k('b1_%d'%i,1.5+.3*i,1.8+.3*i,y0,y0+2.9,z if ilk else max(z-6,t-50) if i else z-6,t); k('b2_%d'%i,3.9-.3*(i+1),3.9-.3*i,y0+3.1,y1,z+146+B*(i+1)-50,z+146+B*(i+1))
        k('sahan',3.9,W,y0,y1,z+126,z+146); k('orta',1.5,3.9,y0+2.9,y0+3.1,z,z+292+(95 if son else -6),s.M['bodrum'])
        if son:
            k('kork_u',1.5,1.56,y0,y0+2.9,z+292+92,z+292+98,s.M['metal'])
            for i in range(13): v=y0+.12+i*.22; k('kork_%d'%i,1.51,1.55,v,v+.03,z+292,z+292+92,s.M['metal'])
    def temizle(s):
        """kapi onunu kapatan, odadan tasan, ic ice gecen esyayi (ustundekilerle) kaldirir"""
        K=s.koy; sil=set()
        def cak(a,b,p): return min(a[4],b[4])-max(a[2],b[2])>p and min(a[5],b[5])-max(a[3],b[3])>p
        for i,q in enumerate(K):
            r=s.O[q[0]]; zt=Z[s.K[q[0]]]; kotu=q[2]<r[0]+.03 or q[3]<r[1]+.03 or q[4]>r[2]-.03 or q[5]>r[3]-.03 or q[7]>zt+YUK
            if not kotu and q[6]-zt<150: kotu=any(kz==zt and min(q[4],a1)-max(q[2],a0)>.02 and min(q[5],b1)-max(q[3],b0)>.02 for kz,a0,b0,a1,b1,k in s.kn)
            if not kotu and not q[8]: kotu=any(j not in sil and w[0]==q[0] and not w[8] and cak(q,w,.03) and min(q[7],w[7])-max(q[6],w[6])>3 for j,w in enumerate(K[:i]))
            if kotu: sil.add(i)
        for i in sorted(sil):
            for j,w in enumerate(K):
                if j>i and w[0]==K[i][0] and cak(K[i],w,0) and w[6]>=K[i][7]-2: sil.add(j)
        from collections import Counter
        print('kaldirilan',len(sil),dict(Counter(K[i][1][3:] for i in sil)))
        for i in sil: a=s.koyA[i]; s.akt.remove(a); S.destroy_actor(a)
        s.koyA=[a for i,a in enumerate(s.koyA) if i not in sil]; s.koy=[a for i,a in enumerate(K) if i not in sil]
    def isik(s):
        me=s.mesh(s.LAMBA); fl=s.LAMBA=='G_FlorLamba'
        def lamba(oda,x,y,yaw,g,renk,golge,sonuk):
            z=Z[s.K[oda]]+YUK; a=S.spawn_actor_from_object(me,u.Vector(0,0,0),u.Rotator(0,0,yaw)); o,e=a.get_actor_bounds(False); c=s.p(x,y,0); a.set_actor_location(u.Vector(c.x-o.x,c.y-o.y,z-(o.z+e.z)),False,False); s.kayit(a,'Lamba_'+oda,'Isik')
            if sonuk: return
            l=S.spawn_actor_from_class(u.PointLight,s.p(x,y,z-(28 if fl else e.z*200/100+8))); q=l.point_light_component; q.set_mobility(u.ComponentMobility.MOVABLE); q.set_editor_property('intensity_units',u.LightUnits.CANDELAS); q.set_intensity(g); q.set_attenuation_radius(900); q.set_light_color(u.LinearColor(*renk,1)); q.set_cast_shadows(golge); q.set_editor_property('source_length',100. if fl else 0.); q.set_editor_property('source_radius',5.); q.set_editor_property('max_draw_distance',3500.); q.set_editor_property('max_distance_fade_range',500.); s.kayit(l,'Isik_'+oda,'Isik')
        for oda,r in s.O.items():
            w,h=r[2]-r[0],r[3]-r[1]; b=s.K[oda] in s.BODRUM; rk=s.RENK.get(oda,s.ANA); g=s.GUC*(.7 if b else 1.)
            if oda.startswith('K '):
                L=max(w,h); n=max(1,round(L/6.5)); ds=[1,1,0,1,1,0][:n]
                for i in range(n): f=(i+.5)/n; lamba(oda,r[0]+w*(f if w>=h else .5),r[1]+h*(.5 if w>=h else f),0 if w>=h else 90,g*.8,rk,i%2==0,not ds[i])
            elif oda.startswith('Merdiven'): lamba(oda,(r[2]-.8 if s.yon(oda)>0 else r[0]+.8),(r[1]+r[3])/2,90,g*.6,rk,False,oda in s.SONUK)
            else:
                nx=2 if w>11.2 and w*h>90 else 1; ny=2 if h>11.2 and w*h>90 else 1
                for i in range(nx):
                    for j in range(ny): lamba(oda,r[0]+w*(i+.5)/nx,r[1]+h*(j+.5)/ny,0,g*.75,rk,i+j==0 and w*h>60,oda in s.SONUK or i+j==1 and nx*ny>1 and w*h>150)
    def boru(s,oda,ek=((.28,.05),(.42,.03))):
        r=s.O[oda]; z=Z[s.K[oda]]+YUK; w=r[2]-r[0]>=r[3]-r[1]
        for dy,d in ek:
            L=(r[2]-r[0] if w else r[3]-r[1])-.3; b=S.spawn_actor_from_object(u.load_asset('/Engine/BasicShapes/Cylinder'),s.p((r[0]+r[2])/2,r[1]+dy,z-14) if w else s.p(r[0]+dy,(r[1]+r[3])/2,z-14),u.Rotator(90,0,0) if w else u.Rotator(0,90,0)); b.set_actor_scale3d(u.Vector(d*2,d*2,L)); b.static_mesh_component.set_material(0,s.M['metal']); s.kayit(b,'Boru_'+oda,'Yapi')
    def kazanlar(s,oda,fx,fy):
        r=s.O[oda]; x=r[0]+(r[2]-r[0])*fx; y=r[1]+(r[3]-r[1])*fy
        for dx,d,h in ((0,1.5,200),(1.9,1.1,180)): s.cy(oda,'Kazan',x+dx,y,0,h,d,s.M['metal'],False); s.cy(oda,'KazanBoru',x+dx,y,h,YUK-1,.2,s.M['metal'])
    def yatak(s,oda,d,t,me='old_bed_frame_1k'):
        s.dv(oda,d,t,me); q=s.koy[-1]
        if me!='old_bed_frame_1k': return
        cx,cy=(q[2]+q[4])/2,(q[3]+q[5])/2; ex,ey=(q[4]-q[2])/2-.05,(q[5]-q[3])/2-.09; s.ekutu(oda,'Silte',cx-ex,cy-ey,44,cx+ex,cy+ey,57,s.M['kumas'],True)
        yx,yy={'K':(0,-ey+.22),'G':(0,ey-.22),'B':(-ex+.22,0),'D':(ex-.22,0)}[d]; a,b=(.3,.17) if d in 'KG' else (.17,.3); s.ekutu(oda,'Yastik',cx+yx-a,cy+yy-b,57,cx+yx+a,cy+yy+b,66,s.M['kumas'],True)
class Mezbaha(Bina):
    AD='Mezbaha'; KATZ={'Tek kat':356.}; SONUK=('Duşlar',); LAMBA='G_FlorLamba'
    PEN=[('Ofis','K Kuzey',.2,2.0,1.0,2.0),('Kesim salonu','K Kuzey',.2,4.0,1.0,2.1),('Kesim salonu','K Güney',.8,4.0,1.0,2.1)]
    RENK={'Kazan dairesi':(1.,.62,.3),'Dondurucu':(.45,.75,1.),'Soğuk depo':(.55,.82,1.),'Bıçak odası':(1.,.14,.07),'Ofis':(1.,.72,.42),'Veteriner':(.85,1.,.92)}
    def malz(s):
        s.M['duvar']=ornek('MI_KK_MezFayans','Tiles133A',Ust=(.42,.41,.34),Alt=(.30,.20,.15),Serit=95.,Boya=.35,Boyut=150.,Kir=1.6,RozC=.7,Derin=1.); s.M['zemin']=ornek('MI_KK_MezZemin','Concrete036',Ust=(.17,.12,.10),Alt=(.17,.12,.10),Serit=0.,Boyut=280.,Kir=1.4,RozC=.45)
        s.M['pas']=ornek('MI_KK_Pas','Rust009',Ust=(.42,.36,.32),Alt=(.42,.36,.32),Serit=0.,Boyut=120.,Kir=1.,Boya=0.); s.M['bez']=ornek('MI_KK_Bez','Carpet016',Ust=(.30,.235,.17),Alt=(.20,.075,.05),Serit=112.,Boyut=70.,Kir=1.3)
    def zem(s,a,k): return s.M['beton'] if a in ('Ağıl','Kazan dairesi') else s.M['zemin']
    def govde(s,oda,x,y):
        """rayda asili, beze sarili govde: sirt sirta iki ortulu parca + kanca"""
        z=Z[s.K[oda]]; me=s.mesh('low_poly_dead_body_covered_game_ready'); yw=s.rs.uniform(0,360); o=s.rs.uniform(.92,1.06); s.cy(oda,'Kanca',x,y,226,262,.025,s.M['metal'])
        for ek in (0,180):
            a=S.spawn_actor_from_object(me,u.Vector(0,0,0),u.Rotator(0,-90,yw+ek)); a.set_actor_scale3d(u.Vector(.76*o,.36,1.15)); a.static_mesh_component.set_material(0,s.M['bez']); q,e=a.get_actor_bounds(False); r=math.radians(yw+ek); c=s.p(x,y,0)
            a.set_actor_location(u.Vector(c.x-q.x,c.y-q.y,z+230-(q.z+e.z)),False,False); a.add_actor_local_offset(u.Vector(0,0,12),False,False); s.kayit(a,oda+'_Karkas','Esya/'+oda); s.koy.append((oda,a.get_actor_label(),x-.2,y-.2,x+.2,y+.2,z+45,z+230,True)); s.koyA.append(a)
    def ray(s,oda,y,x0,x1,L):
        s.ekutu(oda,'Ray',x0,y-.04,262,x1,y+.04,272,s.M['pas'],True)
        for x in L: s.govde(oda,x,y)
    def tezgah(s,oda,x0,y0,x1,y1,h=88):
        s.ekutu(oda,'Tezgah',x0,y0,h-5,x1,y1,h,s.M['metal'])
        for x in (x0+.05,x1-.12):
            for y in (y0+.05,y1-.12): s.ekutu(oda,'Ayak',x,y,0,x+.07,y+.07,h-5,s.M['metal'],True)
        s.sonust=((x0+x1)/2,(y0+y1)/2,Z[s.K[oda]]+h)
    def dekor(s):
        D,O,T=s.dv,s.ort,s.ust; k='Kesim salonu'
        for y,L in ((11.8,(15.6,17.4,19.0,24.8,26.2,28.2)),(13.4,(16.4,18.6,20.4,25.4,27.4)),(17.2,(15.8,17.6,19.6,24.6,26.6,28.4))): s.ray(k,y,14.3,29.7,L)
        for x in (21.2,23.0): s.ekutu(k,'Kolon',x-.15 if x<22 else x,18.4,0,x+.15 if x<22 else x+.3,18.7,YUK-1,s.M['pas'])
        s.ekutu(k,'Oluk',14.6,14.95,0.2,29.4,15.2,1.2,s.M['metal'],True); s.tezgah(k,16.0,18.3,19.2,19.2); T('plastic_crate_01_1k',.9); T('rusty_old_butcher_knife',-.6,0,20,.09); s.tezgah(k,25,18.3,28.2,19.2); T('plastic_crate_02_1k',-.8); D(k,'K',.07,'steel_frame_shelves_02_1k')
        s.masa('Kantar girişi',.2,.75,90); D('Kantar girişi','K',.5,'Door_Demir',(.48,.4,.4)); D('Kantar girişi','D',.2,'G_Dolap'); D('Kantar girişi','B',.15,'G_Pano',z=130); s.ekutu('Kantar girişi','Kantar',13.9,2.6,0,15.9,4.4,7,s.M['metal'],True); s.ekutu('Kantar girişi','KantarDirek',16.0,2.7,0,16.15,2.85,130,s.M['metal']); O('Kantar girişi',.86,.88,'Barrel_01_1k')
        s.masa('Ofis',.5,.4,0); D('Ofis','K',.2,'G_Raf'); D('Ofis','K',.45,'G_Dolap'); D('Ofis','D',.35,'drawer_cabinet'); D('Ofis','K',.75,'G_Pano',z=130); D('Ofis','D',.75,'G_PosterKucuk',z=140)
        s.tezgah('Veteriner',27.2,3.0,29.2,3.9); T('metal_toolbox',.6); D('Veteriner','K',.2,'G_Dolap'); D('Veteriner','K',.3,'G_Dolap'); D('Veteriner','K',.6,'steel_frame_shelves_02_1k'); D('Veteriner','B',.4,'cabinetsink1',yaw=0); O('Veteriner',.62,.42,'metal_stool_01_1k'); O('Veteriner',.85,.75,'wheelchair_01_2k',40)
        for x in (2.9,5.8,8.7):                                                     # agil bolmeleri
            for zz in (35,75,115): s.ekutu('Ağıl','Cit',x-.03,.1,zz,x+.03,4.4,zz+8,s.M['pas'],True)
            for y in (.15,2.2,4.35): s.ekutu('Ağıl','Citdirek',x-.05,y-.05,0,x+.05,y+.05,130,s.M['pas'],True)
        for x in (1.0,4.3): s.ekutu('Ağıl','Yalak',x,.2,0,x+1.3,.7,40,s.M['beton'])
        O('Ağıl',.15,.8,'wooden_crate_02_crate',20); O('Ağıl',.3,.88,'Barrel_02_1k'); O('Ağıl',.85,.85,'wooden_bucket_01')
        for y in (13.4,18.4): s.ekutu('Bayıltma','Kanal',1.2,y,0,8.6,y+.12,125,s.M['pas'])
        s.ray('Bayıltma',16,.4,11.0,(2.4,4.6)); O('Bayıltma',.9,.9,'plastic_crate_03_1k'); D('Bayıltma','B',.5,'power_box_01_box',z=120)
        s.kazanlar('Kazan dairesi',.25,.7); O('Kazan dairesi',.85,.85,'gas_bottle' if False else 'Barrel_01_1k'); O('Kazan dairesi',.75,.9,'Barrel_02_1k'); D('Kazan dairesi','G',.6,'G_Raf'); D('Kazan dairesi','D',.75,'metal_office_desk'); T('metal_toolbox')
        for q in (.1,.19,.28,.37,.46,.55,.64,.73): D('Soyunma','G',q,'G_Dolap')
        for q in (.35,.45,.55,.65): D('Soyunma','B',q,'G_Dolap')
        O('Soyunma',.55,.55,'painted_wooden_bench_1k',0,1.3); O('Soyunma',.55,.75,'painted_wooden_bench_1k',0,1.3); T('towel_hp' if False else 'cardboard_box_01_1k')
        for y in (24.6,28.0): s.ekutu('Duşlar','Bolme',21.3,y,0,22.9,y+.06,195,s.M['metal'])
        for q in (.15,.45,.62,.88): D('Duşlar','D',q,'Shower_Column',z=70)
        s.ekutu('Duşlar','Gider',20.2,24,0.2,20.5,29,1,s.M['metal'],True); O('Duşlar',.2,.85,'wooden_stool_01_1k')
        s.tezgah('Bıçak odası',25.6,25.4,29.6,26.5); T('rusty_old_butcher_knife',-1,0,10,.09); T('rusty_old_butcher_knife',.3,.1,-25,.09); T('metal_toolbox',1.4)
        for q in (.1,.24,.38,.62,.76): D('Bıçak odası','G',q,'G_KafesDolap')
        for q in (.25,.4,.55): D('Bıçak odası','B',q,'rusty_old_butcher_knife',.1,z=130,yaw=90)
        for x in (35,38.2,41.4): s.ekutu('Soğuk depo','Ray',x-.04,.2,262,x+.04,8.8,272,s.M['pas'],True); [s.govde('Soğuk depo',x,y) for y in (1.6,2.9,6.0,7.4)]
        D('Soğuk depo','D',.5,'steel_frame_shelves_03')
        for y in (11.4,14.2): s.tezgah('Paketleme',35.2,y,40.6,y+1.0); T('plastic_crate_01_1k',-1.8); T('plastic_crate_02_1k',.2,0,10); T('cardboard_box_01_1k',1.8,0,15)
        for q in (.15,.5,.85): D('Paketleme','D',q,'steel_frame_shelves_03')
        O('Paketleme',.12,.88,'cardboard_box_01_1k'); T('cardboard_box_01_1k',.03,0,20); O('Paketleme',.2,.85,'cardboard_box_01_1k',30)
        for y in (22.6,25.0,27.4): s.ray('Dondurucu',y,33.4,43.7,[34.6+1.55*i for i in range(6) if (i+int(y))%5])
        D('Dondurucu','D',.5,'steel_frame_shelves_03'); D('Dondurucu','G',.7,'steel_frame_shelves_03'); O('Dondurucu',.5,.93,'low_poly_dead_body_covered_game_ready')
        for a in ('K Kuzey','K Güney','Kazan dairesi','Dondurucu'): s.boru(a)
        D('K Kuzey','G',.08,'G_YasakLevha',z=150); D('K Güney','G',.49,'G_YasakLevha',z=150); D('K Batı','B',.15,'Barrel_01_1k'); O('K Doğu',.8,.12,'plastic_crate_03_1k')
class Okul(Bina):
    AD='Yatılı okul'; KATZ={'Zemin kat':356.,'Üst kat':648.}; SONUK=('Malzeme odası','Bavul odası','Merdiven B üst')
    PEN=[('Sınıf 1','K Kuzey',.2,2.4,1.,2.),('Müdür odası','K Kuzey',.2,1.8,1.,2.),('Yemekhane','K Güney',.2,3.,1.,2.),('Laboratuvar','K Güney',.8,2.6,1.,2.),('Sınıf 2','K Güney üst',.2,2.4,1.,2.),('Belletmen','K Güney üst',.2,2.4,1.,2.)]
    RENK={'Müdür odası':(1.,.7,.4),'Kütüphane':(1.,.72,.42),'Kapatılan oda':(1.,.14,.07),'Belletmen':(1.,.72,.42),'Müzik odası':(1.,.75,.48)}
    def malz(s):
        s.M['duvar']=ornek('MI_KK_OkulDuvar','PaintedPlaster017',Ust=(.40,.37,.27),Alt=(.055,.105,.14),Kir=1.35,Derin=1.,Serit=135.); s.M['zemin']=ornek('MI_KK_OkulKaro','Tiles138',Ust=(.20,.18,.14),Alt=(.20,.18,.14),Serit=0.,Boyut=190.,Kir=1.,RozC=.7)
        s.M['parke']=ornek('MI_KK_OkulParke','WoodFloor051',Ust=(.24,.19,.15),Alt=(.24,.19,.15),Serit=0.,Boyut=240.,Kir=1.,Boya=0.); s.M['fayans']=ornek('MI_KK_OkulFayans','Tiles133A',Ust=(.24,.27,.25),Alt=(.24,.27,.25),Serit=0.,Boyut=150.,Kir=1.3,RozC=.7); s.M['tahta']=ornek('MI_KK_KaraTahta','Plaster001',Ust=(.012,.03,.022),Alt=(.012,.03,.022),Serit=0.,Boyut=200.,Kir=.5)
    def zem(s,a,k): return s.M['fayans'] if a in ('Mutfak','Ortak duş','Çamaşırhane','Revir','Laboratuvar') else s.M['zemin'] if a.startswith('K ') or a in ('Giriş','Yemekhane') else s.M['parke']
    def sinif(s,oda):
        r=s.O[oda]; s.ekutu(oda,'Tahta',r[0]+KL2+.02,r[1]+2.2,95,r[0]+KL2+.06,r[1]+5.8,215,s.M['tahta'],True); s.ekutu(oda,'TahtaRaf',r[0]+KL2+.02,r[1]+2.2,90,r[0]+KL2+.14,r[1]+5.8,94,s.M['parke'],True)
        s.ort(oda,.17,.22,'metal_office_desk',90)
        for i in range(4):
            for j in range(4):
                x=r[0]+3.7+i*1.55; y=r[1]+1.3+j*1.75; e=s.rs.uniform(-7,7); z=Z[s.K[oda]]
                if x>r[2]-1.1: continue
                s._yer(oda,'Sira',s.mesh('SchoolDesk_01_1k'),90+e,1.,x,y,z,False)
                if s.rs.random()<.9: s._yer(oda,'Sandalye',s.mesh('SchoolChair_01_1k'),90+e*3,.85,x+.68,y+s.rs.uniform(-.08,.08),z,False)
        s.dv(oda,'D',.2,'Shelf_01_1k'); s.dv(oda,'D',.85,'G_Pano',z=130); s.dv(oda,'B',.5,'wall_clock',z=228)
    def dekor(s):
        D,O,T=s.dv,s.ort,s.ust
        D('Giriş','K',.5,'Door_Demir',(.5,.4,.4)); D('Giriş','B',.2,'G_Pano',z=130); D('Giriş','D',.2,'painted_wooden_bench_1k'); D('Giriş','D',.45,'painted_wooden_bench_1k'); D('Giriş','B',.82,'vintage_grandfather_clock_01_body'); D('Giriş','D',.75,'T:fancy_picture_frame_02',z=140); O('Giriş',.5,.5,'SM_Rug_01',90,1.2,serbest=True)
        s.sinif('Sınıf 1'); s.sinif('Sınıf 2')
        for q in (.2,.5,.8): s.yatak('Revir','K',q)
        D('Revir','B',.65,'G_Dolap'); D('Revir','B',.8,'cabinetsink1'); O('Revir',.75,.75,'wheelchair_01_2k',200); D('Revir','G',.3,'drawer_cabinet')
        O('Müdür odası',.6,.35,'metal_office_desk',0); T('day_1_desklamp' if False else 'vintage_oil_lamp',.7); T('G_Telefon',-.6); O('Müdür odası',.6,.18,'GreenChair_01_1k',0); O('Müdür odası',.6,.62,'dining_chair_02_2k',180); D('Müdür odası','D',.3,'wooden_bookshelf_worn_1k'); D('Müdür odası','D',.6,'drawer_cabinet'); D('Müdür odası','K',.2,'vintage_cabinet_01_body'); D('Müdür odası','K',.6,'T:fancy_picture_frame_01',z=160); O('Müdür odası',.6,.4,'SM_Carpet_01',0,1,serbest=True)
        s.ekutu('Müzik odası','Sahne',.4,24.6,0,7.6,27.7,22,s.M['parke'],True); O('Müzik odası',.3,.9,'SM_Sideboard_Cabinet',180,(1,1.3,1.5),z=22)
        for i in range(3):
            for j in range(3): O('Müzik odası',.25+.22*i,.32+.12*j,'painted_wooden_chair_01_2k',s.rs.uniform(-12,12))
        D('Müzik odası','B',.15,'wooden_bookshelf_worn_1k'); D('Müzik odası','K',.6,'vintage_cabinet_01_body')
        for q in (.06,.2,.34,.66,.8,.94): D('Kütüphane','K',q,'wooden_bookshelf_worn_1k'); D('Kütüphane','G',q,'wooden_bookshelf_worn_1k')
        O('Kütüphane',.3,.5,'dining_table',0); T('vintage_oil_lamp',.4); O('Kütüphane',.72,.5,'dining_table',0); T('binder_notebook_closed'); 
        for x in (.25,.35,.67,.77): O('Kütüphane',x,.36,'dining_chair_02_2k',0); O('Kütüphane',x,.64,'dining_chair_02_2k',180)
        O('Öğretmenler',.4,.45,'dining_table',0,1.2); T('boombox_1k'); [O('Öğretmenler',x,y,'dining_chair_02_2k',w) for x,y,w in ((.3,.27,0),(.5,.27,0),(.3,.65,180),(.5,.65,180))]; D('Öğretmenler','K',.8,'drawer_cabinet'); D('Öğretmenler','K',.92,'G_Dolap'); D('Öğretmenler','G',.85,'Shelf_01_1k'); D('Öğretmenler','G',.4,'G_Pano',z=130); D('Öğretmenler','G',.65,'Sofa_01_1k')
        for i in range(3):
            for j in (.3,.72): O('Yemekhane',.2+.27*i,j,'painted_wooden_table_2k',90,.8); O('Yemekhane',.2+.27*i-.095,j,'painted_wooden_bench_1k',90,(1.4,.8,.6)); O('Yemekhane',.2+.27*i+.095,j,'painted_wooden_bench_1k',90,(1.4,.8,.6))
        for q,m in ((.15,'K_AltKapi90'),(.28,'K_AltEvye90'),(.41,'K_AltKapi90'),(.56,'K_Ocak'),(.7,'stovetop'),(.85,'K_AltKapi90')): D('Mutfak','G',q,m)
        O('Mutfak',.5,.45,'wooden_table_02_1k',0,(1.6,1.2,1)); T('K_Tencere',-.4); T('K_Kase',.3); D('Mutfak','D',.4,'steel_frame_shelves_02_1k'); D('Mutfak','D',.6,'steel_frame_shelves_02_1k')
        for i in range(3):
            for j in (.38,.66): O('Laboratuvar',.22+.26*i,j,'metal_office_desk',0,.85); T('ceramic_vase_01_1k' if i%2 else 'brass_vase_03_1k',.3); T('wooden_bucket_01' if False else 'binder_notebook_closed',-.4); O('Laboratuvar',.22+.26*i,j+.11,'metal_stool_01_1k',0,.75)
        for q in (.15,.35,.65,.85): D('Laboratuvar','G',q,'steel_frame_shelves_03' if q in (.35,) else 'G_Dolap')
        for y0 in (.35,): 
            for d in (0,1): x=36.6 if d==0 else 49.2; s.ekutu('Spor salonu','Pota',x,5.2,170,x+.06,6.8,265,s.M['kumas'],True)
        for i in range(4): s.ekutu('Spor salonu','Tribun',38.5+i*0,.15+i*.7,0,47.5,.85+i*.7,(4-i)*32,s.M['parke'])
        O('Spor salonu',.85,.8,'SM_Rope_Tire_01'); O('Spor salonu',.75,.88,'painted_wooden_bench_1k',10); s.ekutu('Spor salonu','Minder',38,9.6,0,40,10.8,18,s.M['kumas']); s.ekutu('Spor salonu','Minder',38.1,9.7,18,40.1,10.9,36,s.M['kumas'],True)
        for q in (.15,.4,.7): D('Malzeme odası','G',q,'steel_frame_shelves_03' if q==.4 else 'G_Raf')
        O('Malzeme odası',.75,.4,'wooden_military_crate',15); O('Malzeme odası',.8,.65,'cardboard_box_01_1k')
        for o in ('Kız yatakhanesi','Erkek yatakhanesi'):
            n=6 if o[0]=='K' else 5
            for i in range(n): s.yatak(o,'K',(i+.5)/n); s.yatak(o,'G',(i+.5)/n)
            r=s.O[o]
            for i in range(1,n): D(o,'K',i/n,'side_table_tall_01_2k'); D(o,'G',i/n,'side_table_tall_01_2k')
        for i in range(3):
            for j in (.3,.68): O('Etüt',.2+.3*i,j,'SchoolDesk_01_1k',0,1.1); O('Etüt',.2+.3*i,j+.1,'SchoolChair_01_1k',180,.85)
        D('Etüt','K',.5,'Shelf_01_1k'); D('Etüt','G',.8,'G_Dolap')
        for i in range(5): x=12.2+i*1.9; s.ekutu('Ortak duş','Bolme',x,13.0,0,x+.06,14.7,195,s.M['metal']); s.cy('Ortak duş','Dus',x+.95,13.9,205,YUK-1,.05,s.M['metal']); s.cy('Ortak duş','Baslik',x+.95,13.9,198,205,.2,s.M['metal'])
        s.ekutu('Ortak duş','Orta',12.2,13.85,0,19.86,13.93,195,s.M['metal'],True); D('Ortak duş','B',.5,'cabinetsink1'); D('Ortak duş','B',.25,'cabinetsink1'); O('Ortak duş',.93,.15,'old_bath',0,.0016)
        for q in (.12,.24,.36,.48,.6): D('Çamaşırhane','K',q,'cabinetsink1' if q>.4 else 'barrel_stove_1k'); 
        s.ekutu('Çamaşırhane','Ip',22.4,14.6,205,32.4,14.62,206,s.M['metal'],True); [s.ekutu('Çamaşırhane','Carsaf',x,14.59,60,x+1.3,14.63,205,s.M['kumas'],True) for x in (23.4,25.6,28.6)]; D('Çamaşırhane','G',.3,'steel_frame_shelves_03'); O('Çamaşırhane',.8,.8,'SM_Hung_Clothes_Set_01' if False else 'wooden_bucket_02')
        for x,y,w in ((.2,.3,10),(.4,.25,80),(.7,.3,30),(.25,.6,160),(.8,.6,100),(.55,.75,45)): O('Bavul odası',x,y,'vintage_suitcase_01_bottom' if x<.5 else 'vintage_suitcase_02_bottom',w); T('vintage_suitcase_01_top',0,0,w+8) if False else None
        for q in (.2,.45,.8): D('Bavul odası','G',q,'G_Raf')
        s.yatak('Belletmen','D',.35); O('Belletmen',.35,.5,'metal_office_desk',0); T('vintage_oil_lamp',.6); O('Belletmen',.35,.64,'dining_chair_02_2k',180); D('Belletmen','G',.4,'painted_wooden_cabinet'); D('Belletmen','G',.7,'G_Dolap'); D('Belletmen','G',.2,'G_Pano',z=130)
        O('Kapatılan oda',.5,.55,'old_bed_frame_1k',0); O('Kapatılan oda',.75,.3,'Rockingchair_01_2k',210); O('Kapatılan oda',.25,.85,'SchoolDesk_01_1k',10); O('Kapatılan oda',.5,.9,'vintage_cabinet_01_body',180); D('Kapatılan oda','B',.4,'ornate_mirror_01_2k',z=120); O('Kapatılan oda',.25,.2,'wheelchair_01_2k',60); [D('Kapatılan oda','B',q,'G_PosterKucuk',z=s.rs.uniform(110,170)) for q in (.55,.62,.7,.8)]
        for a in ('K Kuzey','K Güney','K Kuzey üst','K Güney üst'): s.boru(a)
        for a,d,L in (('K Güney','K',(.08,.12,.16,.62,.66,.70)),('K Güney üst','K',(.62,.66,.7,.74)),('K Kuzey üst','G',(.62,.66,.7))): [D(a,d,q,'G_Dolap') for q in L]
        D('K Kuzey','G',.7,'T:fancy_picture_frame_02',z=140); D('K Kuzey','G',.85,'G_Pano',z=130); D('K Kuzey üst','G',.15,'G_Poster',z=140)
class Otel(Bina):
    AD='Otel'; KATZ={'Bodrum':64.,'Zemin kat':356.,'1. kat':648.}; BODRUM=('Bodrum',); LAMBA='SM_Lamp_05'; ANA=(1.,.70,.40); SONUK=('Kömürlük','Servis geçidi','Oda 2'); GUC=1150.
    PEN=[('Restoran','Lobi',.2,2.2,.9,2.1),('Resepsiyon ofisi','Lobi',.2,2.4,1.,2.)]; KAPI={('Restoran','Lobi'):.75,('Resepsiyon ofisi','Lobi'):.8}
    RENK={'Oda 6':(1.,.14,.07),'Çamaşırhane':(.8,1.,.9),'Mutfak':(.8,1.,.9),'Personel odası':(.8,1.,.9),'Asansör':(.8,1.,.9),'Asansör üst':(.8,1.,.9),'Asansör bodrum':(.8,1.,.9)}
    def malz(s):
        s.M['duvar']=u.load_asset(KL+'/MI_KK_OtelDesen'); s.M['zemin']=ornek('MI_KK_OtelHali','Carpet016',Ust=(.36,.06,.05),Alt=(.36,.06,.05),Serit=0.,Boyut=120.,Kir=1.1,Boya=.8)
        s.M['parke']=ornek('MI_KK_OtelParke','WoodFloor040',Ust=(.22,.17,.13),Alt=(.22,.17,.13),Serit=0.,Boyut=240.,Kir=.9,Boya=0.,RozC=.7); s.M['karo']=ornek('MI_KK_OtelKaro','Tiles107',Ust=(.17,.16,.135),Alt=(.17,.16,.135),Serit=0.,Boyut=200.,Kir=1.1,RozC=.6)
    def zem(s,a,k): return s.M['beton'] if k=='Bodrum' else s.M['karo'] if a in ('Lobi','Mutfak','Servis geçidi') else s.M['metal'] if a.startswith('Asansör') else s.M['zemin'] if a.startswith('K ') else s.M['parke']
    def oda(s,o,yd,yt,ters=False):
        D,O,T=s.dv,s.ort,s.ust; s.yatak(o,yd,yt,'GothicBed_01_1k'); f=1.15/(s.O[o][2]-s.O[o][0]) if yd in 'KG' else 1.15/(s.O[o][3]-s.O[o][1]); D(o,yd,yt-f,'side_table_01_2k'); T('vintage_oil_lamp'); D(o,yd,yt+f,'side_table_01_2k')
        D(o,'B' if ters else 'D',.3 if yd=='G' else .75,'GothicCabinet_01_cabinet'); O(o,.5,.5,'SM_Carpet_01',0,1.,serbest=True); D(o,'D' if ters else 'B',.75 if yd=='G' else .28,'WoodenTable_03_body'); T('mantel_clock_01'); D(o,'D' if ters else 'B',.75 if yd=='G' else .28,'ornate_mirror_01_2k',z=125); O(o,.8 if ters else .2,.5,'ArmChair_01_2k',s.rs.uniform(0,360)); D(o,yd,yt,'T:fancy_picture_frame_01',z=190); O(o,.62,.55,'vintage_suitcase_01_bottom',s.rs.uniform(0,90))
    def dekor(s):
        D,O,T=s.dv,s.ort,s.ust
        D('Lobi','K',.5,'Door_Demir',(.5,.4,.4)); s.ekutu('Lobi','Banko',21.6,2.6,0,22.2,6.6,108,s.M['parke']); s.ekutu('Lobi','BankoUst',21.5,2.5,108,22.3,6.7,113,s.M['parke']); T('vintage_telephone_wall_clock_1k' if False else 'G_Telefon',0,.8); T('binder_notebook',0,-.4,90); D('Lobi','D',.45,'wooden_display_shelves_01' if False else 'Shelf_01_1k')
        O('Lobi',.25,.3,'Sofa_01_1k',0); O('Lobi',.25,.62,'Sofa_01_1k',180); O('Lobi',.25,.46,'CoffeeTable_01_1k',0,.8); O('Lobi',.25,.46,'SM_Carpet_01',0,1.,serbest=True); D('Lobi','B',.08,'vintage_grandfather_clock_01_body'); O('Lobi',.08,.9,'potted_plant_01_pot'); T('potted_plant_01_leaves'); D('Lobi','K',.2,'T:fancy_picture_frame_02',z=140); D('Lobi','K',.8,'T:fancy_picture_frame_02',z=140)
        for x in (17.2,23.4): s.cy('Lobi','Sutun',x,7.6,0,YUK-1,.42,s.M['tavan'],False)
        for x,y in ((.25,.25),(.72,.25),(.25,.66),(.68,.62)):
            O('Restoran',x,y,'round_wooden_table_01',0,.8); T('brass_candleholder_01'); [O('Restoran',x+dx,y+dy,'dining_chair_02_2k',w+s.rs.uniform(-15,15)) for dx,dy,w in ((.11,0,90),(-.11,0,-90),(0,.1,180))]
        D('Restoran','K',.5,'vintage_cabinet_01_body'); D('Restoran','B',.5,'T:fancy_picture_frame_02',z=150)
        s.masa('Resepsiyon ofisi',.6,.35,0); D('Resepsiyon ofisi','K',.2,'drawer_cabinet'); D('Resepsiyon ofisi','D',.6,'wooden_bookshelf_worn_1k'); D('Resepsiyon ofisi','D',.25,'G_Pano',z=130); D('Resepsiyon ofisi','K',.75,'G_Raf')
        s.ekutu('Balo salonu','Sahne',6.4,19.4,0,16.6,21.7,35,s.M['parke'],True); [s.ekutu('Balo salonu','Perde',x,21.55,35,x+.9,21.7,270,s.M['zemin'],True) for x in (6.5,7.5,14.6,15.6)]
        for i in range(4): D('Balo salonu','B',.12+.14*i,'dining_chair_02_2k'); D('Balo salonu','D',.12+.1*i,'dining_chair_02_2k')
        O('Balo salonu',.3,.3,'round_wooden_table_01'); O('Balo salonu',.75,.45,'round_wooden_table_01'); T('brass_candleholder_01'); O('Balo salonu',.55,.55,'dining_chair_02_2k',70); O('Balo salonu',.5,.85,'gallinera_chair_1k',180,z=35)
        D('Servis geçidi','G',.5,'Shelf_01_1k'); O('Servis geçidi',.25,.2,'cardboard_box_01_1k',12)
        for q,m in ((.08,'K_AltKapi90'),(.16,'K_AltEvye90'),(.24,'K_AltKapi90'),(.33,'K_Ocak'),(.42,'stovetop'),(.5,'stovetop'),(.6,'K_AltKapi90'),(.68,'K_AltKapi90')): D('Mutfak','G',q,m)
        for x in (.35,.65): O('Mutfak',x,.45,'wooden_table_02_1k',0,(2.,1.3,1.05)); T('K_Tencere',-.5); T('K_Kase',.2); T('K_TabakYigin',.6)
        D('Mutfak','D',.3,'steel_frame_shelves_03'); D('Mutfak','D',.75,'steel_frame_shelves_02_1k'); D('Mutfak','K',.12,'chinese_cabinet' if False else 'Shelf_01_1k')
        s.oda('Oda 1','K',.5); s.oda('Oda 2','K',.5); s.oda('Oda 3','K',.5); s.oda('Oda 4','G',.5); s.oda('Oda 6','G',.5,True); O('Oda 6',.25,.3,'Rockingchair_01_2k',150); D('Oda 6','D',.5,'G_PosterKucuk',z=140); D('Oda 6','D',.55,'G_Poster',z=130)
        for q in (.3,.6): D('Kat hizmetleri','G',q,'steel_frame_shelves_02_1k')
        s.ekutu('Kat hizmetleri','Araba',21.0,16,20,22.2,16.6,95,s.M['kumas']); O('Kat hizmetleri',.85,.8,'wooden_bucket_01'); O('Kat hizmetleri',.7,.85,'wooden_bucket_02')
        for q in (.1,.2,.3,.4,.5): D('Çamaşırhane','K',q,'cabinetsink1' if q>.3 else 'barrel_stove_1k')
        [s.ekutu('Çamaşırhane','Carsaf',x,5.6,55,x+1.5,5.64,212,s.M['kumas'],True) for x in (7.6,9.8,12.6)]; s.ekutu('Çamaşırhane','Ip',6.2,5.61,212,16.8,5.63,213,s.M['metal'],True); O('Çamaşırhane',.8,.35,'wooden_table_02_1k'); D('Çamaşırhane','G',.2,'steel_frame_shelves_03')
        s.kazanlar('Kazan dairesi',.3,.28); D('Kazan dairesi','K',.85,'G_Raf'); O('Kazan dairesi',.85,.8,'Barrel_01_1k')
        O('Kömürlük',.2,.75,'wooden_bucket_01'); D('Kömürlük','D',.8,'G_Raf')
        for d in 'BD': [D('Şarap mahzeni',d,q,'wine_barrel_01',1.05,yaw=0) for q in (.2,.34,.48,.62,.76,.9)]
        for x in (.38,.62): [O('Şarap mahzeni',x,y,'wooden_barrels_01_barrel01') for y in (.4,.52,.64,.76)]
        D('Şarap mahzeni','G',.5,'Shelf_01_1k')
        s.yatak('Personel odası','D',.35); s.yatak('Personel odası','D',.7); [D('Personel odası','G',q,'G_Dolap') for q in (.1,.16,.22,.28)]; O('Personel odası',.35,.45,'wooden_table_02_1k'); T('boombox_1k'); O('Personel odası',.35,.6,'painted_wooden_chair_01_2k',180); O('Personel odası',.35,.3,'painted_wooden_chair_01_2k',0)
        s.boru('K Bodrum'); s.boru('Çamaşırhane')
        for a in ('K Zemin','K Odalar'):
            for q in (.09,.3,.52,.9): D(a,'K' if a=='K Odalar' and q in (.3,.9) else 'G',q,'T:fancy_picture_frame_01' if q!=.52 else 'T:fancy_picture_frame_02',z=145)
            D(a,'G',.4 if a=='K Zemin' else .06,'side_table_tall_01_2k'); T('brass_vase_01_2k')
