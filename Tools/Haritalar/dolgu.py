# Hikaye + yogunluk katmani (30.12). detay'dan SONRA exec edilir. Her odaya: duvar esyasi (F), duvara asili (W), yerde obek (Y), masa ustu (U), olay (kan/barikat/devrik).
# Ilkeler: her oda "burada ne oldu" sorusuna cevap verir; esya duvar dibinde obeklenir, orta yurunur kalir; cikmaz/civili kapi; ilgi noktasinda tek sicak isik.
YON.update({'exterior_aircon_unit_rusted':180,'rollershutter_door':180,'rollershutter_door_graffiti':180,'rollershutter_window_01':180,'modular_airduct_circular_fan':180,'SM_Fuse_Box_01':180,'SM_Clock_01':180,'SM_Keyholder_01':180,'fancy_picture_frame_01':180,'fancy_picture_frame_02':180,'ornate_mirror_01_2k':180})
YATIK={'T:machete','T:hatchet','T:fish_knife','T:baseball_bat','T:crowbar_01','T:service_pistol','T:picke_dirty_01'}
ACIK={'Binder':0.22,'drawer_cabinet':0.20,'wooden_display_shelves':0.17,'monobloc':0.23,'Cardboard':0.25,'cardboard':0.25,'G_Kutu':0.28,'metal_office_desk':0.28,'Masa':0.30,'steel_frame':0.28,'fridge':0.28,'wooden_crate':0.28,'compressor':0.33,'wicker':0.30,'towels':0.28,'modern_arm_chair':0.28,'chinese_':0.33,'wooden_stool':0.30,'wooden_ladder':0.28,'rollershutter':0.25,'aircon':0.28,'suitcase':0.36,'carved_wooden':0.28,'utility_box':0.30,'nightstand':0.33,'commode':0.33,'simple_table':0.30,'desk':0.30,'horse_head':0.22,'office_chair':.5,'rubber_boots':.45,'Binder':.6,'K_Buz':.25,'ArmChair_01':.4,'metal_stool':.4,'painted_wooden_bench':.4,'electric_stove':.35,'SchoolDesk':.6,'school_desk':.6,'plastic_container':.5,'pastic_container':.5,'television':.7}
_FL='/Game/PolyHaven/Harita/flood_lights'
KANY='/Game/assetler/Kan/'
KT=['SM_Cardboard_Boxes_01a','SM_Cardboard_Boxes_02a','SM_Cardboard_Boxes_03','SM_Cardboard_Boxes_04','SM_Cardboard_Boxes_05','SM_Cardboard_Boxes_06']
EV_U=['SM_Binder_Standard','SM_Binder_Messy','T:clipboard','T:office_notepads','T:stationery_supplies','T:vintage_stapler','K_Kupa','T:cigarette_pack','T:round_spectacles','T:binder_notebook','SM_Books_05','T:standing_picture_frame_02','T:modified_thermos']
ALET_U=['T:adjustable_wrench','T:pliers','T:screwdriver','T:screwdrivers_02','T:wooden_hammer_01','T:cross_pein_hammer','T:vintage_hand_drill','T:rusted_hacksaw','T:tongue_groove_pliers','T:ratchet_wrench','T:lubricant_spray','T:measuring_tape_01','T:brass_blowtorch','T:garden_gloves_01','T:Drill_01','T:pastic_torch_6v']
MUT_U=['T:brass_pan_01','K_Kase','K_Kupa','K_TabakYigin','T:wooden_spoon','T:wooden_bowl_01','T:fish_knife','T:yellow_onion','T:lemon','T:jug_01','T:plastic_thermos','SM_Bottle_01','T:can_rusted']
OTEL_U=['T:cigarette_case','T:vintage_pocket_watch','T:vintage_lighter','T:standing_picture_frame_02','T:brass_candleholders','T:postcard_set_01','SM_Glasses_11','SM_Bottle_02','T:ceramic_vase_02','T:round_spectacles','T:carved_wooden_elephant','SM_Books_11','T:pocket_watch']
OKUL_U=['SM_Books_02','SM_Books_06','SM_Books_10','T:binder_notebook','T:stationery_supplies','T:office_notepads','T:food_apple_01','T:round_spectacles','T:magnifying_glass_01','T:rubber_duck_toy']
KASAP_U=['rusty_old_butcher_knife','T:fish_knife','T:machete','T:pot_enamel_01','T:clipboard','T:garden_gloves_01','SM_Dishes_05','T:can_rusted','T:hatchet']
MUMLAR=['SM_Candle_01','SM_Candle_03','SM_Candle_04','SM_Candle_05','SM_Candle_02']
MASA=('masa','desk','table','Masa','tezgah','Tezgah','nightstand','commode','Commode','drawer_cabinet','K_Tezgah','Banko','Sideboard','cabinetdoor','cabinetdrawers','console','CoffeeTable','tea_table','tool_chest','side_table')
class Dolgu:
    BOYLAM=1.
    def mesh(s,y):
        if y=='FENERAYAK':
            if not hasattr(s,'_fa'): s._fa=[x.get_asset() for x in _R.get_assets(u.ARFilter(package_paths=[_FL],recursive_paths=True,class_paths=[u.TopLevelAssetPath('/Script/Engine','StaticMesh')])) if '_standing_double_a_' in str(x.asset_name)]
            return s._fa
        return super().mesh(y)
    def _mesh(s,y):
        if y=='T:service_pistol': return [s.tum_yukle(q) for q in ('service_pistol_pistol_a','service_pistol_slide_a','service_pistol_trigger_a','service_pistol_hammer_a')]
        return super()._mesh(y)
    def tum_yukle(s,ad): return u.load_asset(s.tum[ad])
    # ---- yer bulma ----
    def _kapiyakin(s,q,z,p=.45): return any(kz==z and q[0]<x1+p and q[2]>x0-p and q[1]<y1+p and q[3]>y0-p for kz,x0,y0,x1,y1,k in s.kn)
    def _yat(s,y): return y in YATIK and not getattr(s,'_asili',False)
    def _yer(s,oda,ad,me,yaw,ol,cx,cy,zt,ust,serbest=False):
        r=super()._yer(oda,ad,me,yaw,ol,cx,cy,zt,ust,serbest)
        if 'T:'+ad.replace('T:','') in YATIK and not getattr(s,'_asili',False): s._yatir(list(s.sonA),me,ol,cx,cy,zt)
        return r
    def _yatir(s,P,me,ol,cx,cy,zt):
        """yan yatirir: once yerel eksende tam 90, sonra yaw (sinir kutusu siki kalir)"""
        e=s._ext(me,0,ol); L=u.Rotator(0,90,0) if e[0]<e[1] else u.Rotator(90,0,0); piv=P[0].get_actor_location()
        for a in P: W=a.get_actor_rotation(); d=u.MathLibrary.less_less_vector_rotator(a.get_actor_location()-piv,W); R=u.MathLibrary.compose_rotators(L,W); a.set_actor_location_and_rotation(piv+u.MathLibrary.greater_greater_vector_rotator(d,R),R,False,False)
        lo,hi=s._birlik(P); c=s.p(cx,cy,0); d=u.Vector(c.x-(lo[0]+hi[0])/2,c.y-(lo[1]+hi[1])/2,zt-lo[2]); [a.add_actor_world_offset(d,False,False) for a in P]
        g=s.koy[-1]; s.koy[-1]=g[:2]+(cx-(hi[0]-lo[0])/200,cy-(hi[1]-lo[1])/200,cx+(hi[0]-lo[0])/200,cy+(hi[1]-lo[1])/200,zt,zt+hi[2]-lo[2],g[8]); s.sonust=(cx,cy,zt+hi[2]-lo[2]); return hi[2]-lo[2]
    def _olcu(s,y,yaw,ol):
        if s._yat(y):
            e=s._ext(s.mesh(y),0,s._ol(y,ol)); x,yy,z=(e[2],e[1],e[0]) if e[0]<e[1] else (e[0],e[2],e[1]); c,q=abs(math.cos(math.radians(yaw))),abs(math.sin(math.radians(yaw))); return (x*c+yy*q)/100,(x*q+yy*c)/100,z
        e=s._ext(s.mesh(y),yaw+s._ek(y)+(180 if y in ARKA else 0),s._ol(y,ol)); return e[0]/100,e[1]/100,e[2]
    def duvara(s,oda,y,z=0.,ol=1.,yan=None,bos=.02,ek=0.,dene=26,yaw=0.,serbest=False):
        """y'yi bos bir duvar parcasina koyar; yan: ('K',t0,t1) sinirlar"""
        s._asili=z>60
        try: return s._duvara(oda,y,z,ol,yan,bos,ek,dene,yaw,serbest)
        finally: s._asili=False
    def _duvara(s,oda,y,z,ol,yan,bos,ek,dene,yaw,serbest):
        if y in s.yok: return
        r=s.O[oda]; zt=Z[s.K[oda]]
        for _ in range(dene):
            d=yan[0] if yan else s.rs.choice('KGBD'); X=d in 'KG'; U=(r[2]-r[0]) if X else (r[3]-r[1]); ex,ey,ez=s._olcu(y,{'K':180,'G':0,'B':90,'D':-90}[d]+yaw,ol); a,b=(ex,ey) if X else (ey,ex)
            if y in s.yok or 2*a>U-.4: return
            t=s.rs.uniform(a+.16,U-a-.16) if not yan or len(yan)<3 else U*s.rs.uniform(yan[1],yan[2]); q=s._yer2(oda,d,t,2*a+.05,2*b+bos+ek+.04,z,z+2*ez+1)
            if not q or (z<205 and s._kapiyakin(q[2],zt,.85)): continue
            s.dv(oda,d,t/U,y,ol,z=z,bos=bos,ek=ek,yaw=yaw,serbest=serbest); s._engelekle(q[2],oda,z,z+2*ez); s.dsay+=1; return d,t/U,q[2]
    def yere(s,oda,y,ol=1.,yaw=None,kose=False,ara=.78,dene=30,ust=(),tam=None):
        """odanin icine; kose=True duvar dibi/kosede obek, False: cevresinde yurume payi birakir. ust: ustune yigilacaklar"""
        r=s.O[oda]; zt=Z[s.K[oda]]
        for _ in range(dene):
            w=s.rs.uniform(0,360) if yaw is None else yaw; ex,ey,ez=s._olcu(y,w,ol)
            if y in s.yok: return
            if tam: x,yy=r[0]+(r[2]-r[0])*tam[0],r[1]+(r[3]-r[1])*tam[1]
            elif kose:
                x=s.rs.choice((r[0]+.12+ex+s.rs.uniform(0,.9),r[2]-.12-ex-s.rs.uniform(0,.9))); yy=s.rs.choice((r[1]+.12+ey+s.rs.uniform(0,.35),r[3]-.12-ey-s.rs.uniform(0,.35)))
            else: x=s.rs.uniform(r[0]+ex+.9,max(r[0]+ex+.9,r[2]-ex-.9)); yy=s.rs.uniform(r[1]+ey+.9,max(r[1]+ey+.9,r[3]-ey-.9))
            q=(x-ex-.02,yy-ey-.02,x+ex+.02,yy+ey+.02); p=0. if kose or tam or ez<9 else ara
            if q[0]<r[0]+.1 or q[1]<r[1]+.1 or q[2]>r[2]-.1 or q[3]>r[3]-.1 or s._kapiyakin(q,zt): 
                if tam: return
                continue
            if not s._bos(q[0]-p,q[1]-p,q[2]+p,q[3]+p,zt+(1 if ez<9 else 0),zt+max(2*ez,30)):
                if tam: return
                continue
            a=s._yer(oda,y.split('/')[-1],s.mesh(y),w+s._ek(y),s._ol(y,ol),x,yy,zt,False,ez<4); s._engelekle(q,oda,0,2*ez); s.dsay+=1
            for v in ust: s.ust(v,s.rs.uniform(-.05,.05),s.rs.uniform(-.05,.05),s.rs.uniform(-25,25))
            return x,yy,a
    def devrik(s,oda,y,ol=1.,sayi=1):
        """yan yatmis sandalye/tabure"""
        for _ in range(sayi):
            k=s.yere(oda,y,ol,ara=.6)
            if not k: return
            h=s._yatir(list(s.sonA),s.mesh(y),s._ol(y,ol),k[0],k[1],Z[s.K[oda]]); s._engelekle(s.koy[-1][2:6],oda,0,h)
    def ustler(s,oda,L,en=3):
        """odadaki masa/tezgah ustlerine kucuk esya serper"""
        n=0
        for P in list(s.tk)+[[a] for q,a in zip(s.koy,s.koyA) if q[0]==oda]:
            ad=P[0].get_actor_label() if P[0] in s.akt else ''
            if not ad.startswith('KK_'+oda+'_') or not any(m in ad for m in MASA) or P[0] in s._ustlu: continue
            lo,hi=s._birlik(P); zt=Z[s.K[oda]]
            if not 38<hi[2]-zt<150 or hi[0]-lo[0]<35 or hi[1]-lo[1]<30: continue
            s._ustlu.add(P[0]); k=0
            for _ in range(16):
                if k>=en: break
                x,yy=(s.rs.uniform(lo[0]+14,hi[0]-14)-s.ox)/100,(s.rs.uniform(lo[1]+12,hi[1]-12)-s.oy)/100; h=s._izle(P,x,yy,hi[2]+3)
                if not h or not 38<h[0]-zt<118: continue
                y=s.rs.choice(L); w=s.rs.uniform(0,360); ex,ey,ez=s._olcu(y,w,1.)
                if y in s.yok or max(ex,ey)>.28: continue
                q=(x-ex-.015,yy-ey-.015,x+ex+.015,yy+ey+.015)
                if any(q[0]<e[2] and q[2]>e[0] and q[1]<e[3] and q[3]>e[1] and e[5]>h[0]+1.5 and e[4]<h[0]+2*ez and e[5]-h[0]<60 for e in s._en): continue
                if any(not (g:=s._izle(P,qx,qy,hi[2]+3)) or abs(g[0]-h[0])>1.5 for qx,qy in ((q[0],q[1]),(q[2],q[1]),(q[0],q[3]),(q[2],q[3]))): continue
                s._yer(oda,y.split('/')[-1],s.mesh(y),w+s._ek(y),s._ol(y,1.),x,yy,h[0],True,True); s._en.append((*q,h[0],h[0]+2*ez)); k+=1; n+=1
        s.dsay+=n
    # ---- olaylar ----
    def iz(s,oda,mi,x,y,w,boy,en,yer=True,d=None,z=130):
        """kan izi: yer=True zemine (x,y orani); False duvara (d, x=t orani, z cm)"""
        r=s.O[oda]; m=u.load_asset(KANY+mi)
        if not m: s.yok.add(mi); return
        if yer: p=s.p(r[0]+(r[2]-r[0])*x,r[1]+(r[3]-r[1])*y,Z[s.K[oda]]); a=S.spawn_actor_from_class(u.DecalActor,p,u.Rotator(0,-90,w))
        else:
            h=boy/2; z0,z1=max(z-h,4),min(z+h,YUK-6); q=None
            for e in [d]+[k for k in 'GKBD' if k!=d]:                               # kapi, pencere, esya olmayan duvar parcasi
                U=(r[2]-r[0]) if e in 'KG' else (r[3]-r[1])
                for t in [U*x]+[U*k/14 for k in range(1,14)]:
                    q=q or s._yer2(oda,e,t,min(en/100*.8,U-.5),.12,max(z0,60),z1)
                if q: d=e; break
            if not q: s.say2['yersiz_iz']=s.say2.get('yersiz_iz',0)+1; return
            a=S.spawn_actor_from_class(u.DecalActor,s.p(q[0][0],q[0][1],Z[s.K[oda]]+z),u.Rotator(90,0,{'K':-90,'G':90,'B':180,'D':0}[d])); s._engelekle(q[2],oda,z0,z1); boy,en=en,boy
        c=a.decal; c.set_decal_material(m); c.set_editor_property('decal_size',u.Vector(10,en/2,boy/2)); c.set_editor_property('fade_screen_size',.01); s.kayit(a,'Kan_'+oda,'Ayrinti/'+oda); s.dsay+=1
    def surukle(s,oda,x0,y0,x1,y1,n=3):
        """yerde suruklenme izi (oran), sonunda birikinti"""
        r=s.O[oda]; W,H=r[2]-r[0],r[3]-r[1]; w=math.degrees(math.atan2((y1-y0)*H,(x1-x0)*W)); L=math.hypot((x1-x0)*W,(y1-y0)*H)*100
        for i in range(n): f=(i+.5)/n; s.iz(oda,'MI_Kan_Surukleme_%d'%(1+(i+len(oda))%5),x0+(x1-x0)*f,y0+(y1-y0)*f,w,L/n*1.15,60)
        s.iz(oda,'MI_Kan_Birikinti_%d'%(1+len(oda)%3),x0,y0,s.rs.uniform(0,360),120,120)
    def tahta(s,oda,d,t,z,boy,aci):
        r=s.O[oda]; X=d in 'KG'; c={'K':r[1]+KL2+.11,'G':r[3]-KL2-.11,'B':r[0]+KL2+.11,'D':r[2]-KL2-.11}[d]; b=(r[0]+(r[2]-r[0])*t) if X else (r[1]+(r[3]-r[1])*t)
        a=S.spawn_actor_from_object(s.kup,s.p(*((b,c) if X else (c,b)),Z[s.K[oda]]+z),u.Rotator(0,aci,0 if X else 90)); a.set_actor_scale3d(u.Vector(boy/100,.028,.15)); a.static_mesh_component.set_material(0,s._ah()); a.static_mesh_component.set_collision_profile_name('NoCollision'); s.kayit(a,'Tahta_'+oda,'Ayrinti/'+oda)
    def _ah(s): return ornek('MI_KK_Tahta','WoodFloor051',Ust=(.17,.125,.085),Alt=(.17,.125,.085),Serit=0.,Boyut=110.,Kir=1.3,Leke=.9,Derin=.9,Boya=0.)
    def civili(s,oda,yan=None,y='Door_Pas'):
        """acilmayan, tahta cakilmis kapi (cikmaz)"""
        ol=(.42,.4,.385) if y.startswith('Door') else 1.; k=s.duvara(oda,y,0,ol,yan,bos=.0,dene=40)
        if not k: return
        d,t,q=k
        for z,a in ((62,s.rs.uniform(-9,9)),(112,s.rs.uniform(-14,14)),(158,s.rs.uniform(-9,9))): s.tahta(oda,d,t,z,s.rs.uniform(118,138),a)
        s.say2['civili']=s.say2.get('civili',0)+1
    def mumlar(s,oda,x,y,n=7,yr=.55,ici=None):
        """yerde mum halkasi + los sicak isik"""
        r=s.O[oda]; W,H=r[2]-r[0],r[3]-r[1]; zt=Z[s.K[oda]]
        Q=sorted(((i/20,j/20) for i in range(2,19) for j in range(2,19)),key=lambda q:((q[0]-x)*W)**2+((q[1]-y)*H)**2); k=yr+.12
        q=next((q for q in Q if r[0]+W*q[0]-k>r[0]+.15 and r[0]+W*q[0]+k<r[2]-.15 and r[1]+H*q[1]-k>r[1]+.15 and r[1]+H*q[1]+k<r[3]-.15 and s._bos(r[0]+W*q[0]-k,r[1]+H*q[1]-k,r[0]+W*q[0]+k,r[1]+H*q[1]+k,zt+2,zt+150)),None)
        if not q: s.say2['yersiz_mum']=1; return
        x,y=q; cx,cy=r[0]+W*x,r[1]+H*y; s._engelekle((cx-k,cy-k,cx+k,cy+k),oda,0,100); s.dsay+=n
        for i in range(n):
            a=2*math.pi*i/n; m=s.rs.choice(MUMLAR); s._yer(oda,'mum',s.mesh(m),0,1.6,cx+math.cos(a)*yr,cy+math.sin(a)*yr,Z[s.K[oda]],False,True)
        if ici: s._yer(oda,'ayin_'+ici[0],s.mesh(ici[0]),ici[2]+s._ek(ici[0]),s._ol(ici[0],ici[1]),cx,cy,Z[s.K[oda]],False,True)
        s.nokta(oda,x,y,32,60,(1.,.48,.16),480); return x,y
    def ayakfener(s,oda,yan=None,g=420,renk=(1.,.86,.62)):
        k=s.yere(oda,'FENERAYAK',1.,kose=True)
        if k: r=s.O[oda]; s.nokta(oda,(k[0]-r[0])/(r[2]-r[0]),(k[1]-r[1])/(r[3]-r[1]),172,g,renk,750)
    def boruhat(s,oda,d,z=205):
        """duvar boyunca kalin endustriyel boru + dirsekle inis"""
        r=s.O[oda]; X=d in 'KG'; U=(r[2]-r[0]) if X else (r[3]-r[1]); m=s.mesh('modular_industrial_pipes_01_pipe02'); n=int((U-.5)/1.96); c={'K':r[1]+.24,'G':r[3]-.24,'B':r[0]+.24,'D':r[2]-.24}[d]
        for i in range(n):
            b=(r[0] if X else r[1])+.25+1.96*(i+.5); q=(b-.98,c-.12,b+.98,c+.12) if X else (c-.12,b-.98,c+.12,b+.98)
            if not s._bos(*q,Z[s.K[oda]]+z-14,Z[s.K[oda]]+z+14): continue
            a=S.spawn_actor_from_object(m,u.Vector(0,0,0),u.Rotator(0,90,0 if X else 90)); o,e=a.get_actor_bounds(False); a.set_actor_location(s.p(*((b,c) if X else (c,b)),Z[s.K[oda]]+z)-o,False,False); a.static_mesh_component.set_collision_profile_name('NoCollision'); s.kayit(a,'EndBoru_'+oda,'Ayrinti/'+oda); s._engelekle(q,oda,z-12,z+12); s.dsay+=1
    # ---- odaya uygula ----
    def uygula(s,oda,F=(),W=(),Y=(),U=None,en=3,D=(),C=()):
        """F: duvar dibi, W: (ad,z[,olcek]) asili, Y: kose obekleri (alt,[ustler]), C: ic mekan parcalari, D: devrilenler"""
        if oda not in s.O: print('ODA YOK',oda); return
        n0=s.dsay
        for q in F: q=q if isinstance(q,tuple) else (q,1.); s.duvara(oda,q[0],0,q[1])
        for q in C: q=q if isinstance(q,tuple) else (q,1.); s.yere(oda,q[0],q[1])
        for q in W: s.duvara(oda,q[0],q[1],q[2] if len(q)>2 else 1.,serbest=False)
        for q in Y: q=q if isinstance(q,tuple) else (q,()); s.yere(oda,q[0],1.,kose=True,ust=q[1])
        for q in D: s.devrik(oda,q)
        if U: s.ustler(oda,U,en)
        s.say2[oda]=s.dsay-n0
    def koliler(s,n): return [(s.rs.choice(KT[:1]+KT[2:4]),[s.rs.choice(KT) for _ in range(s.rs.randint(0,2))]) for _ in range(n)]
    def koridor(s,oda,F,W,Y,D=(),civ=1):
        n=max(1,round(max(s.O[oda][2]-s.O[oda][0],s.O[oda][3]-s.O[oda][1])/9))
        for _ in range(civ): s.civili(oda)
        for _ in range(n):
            if F: s.duvara(oda,s.rs.choice(F))
            for _ in range(2):
                w=s.rs.choice(W); s.duvara(oda,w[0],w[1],w[2] if len(w)>2 else 1.)
            if Y: q=s.rs.choice(Y); q=q if isinstance(q,tuple) else (q,()); s.yere(oda,q[0],1.,kose=True,ust=q[1])
        for q in D: s.devrik(oda,q)
    def yeni(s):
        super().yeni(); s.dsay=0; s.say2={}; s._ustlu=set(); s.tk2=None; s._engel(); s.hikaye(); print('DOLGU',s.dsay,s.say2)
    def _eskit(s):
        super()._eskit(); n=0; mi={}
        kb=lambda ad,r:ornek('MI_KK_'+ad,'Plaster002',Ust=r,Alt=r,Serit=0.,Boyut=90.,Kir=1.5,Leke=1.,Derin=.25,Boya=1.); BY={'bleach_bottle':kb('KirliBeyaz',(.14,.13,.10)),'SM_Globe_01':kb('EskiBoya',(.115,.105,.080)),'monobloc':kb('KirliBeyaz',(.14,.13,.10)),'fridge':kb('KirliBeyaz',(.14,.13,.10)),'towels':kb('KirliBez',(.13,.115,.085)),'gothic_statue':kb('KoyuTas',(.050,.048,.043)),'painted_wooden_chair':kb('EskiBoya',(.115,.105,.080)),'wooden_table_02':s._ah(),'dining_table':s._ah(),'simple_table':s._ah(),'nightstand':s._ah()}
        for a in s.akt:                                                            # fenerde patlayan bembeyaz modeller: malzemesi degisir
            if isinstance(a,u.StaticMeshActor):
                for k,m in BY.items():
                    if k in a.get_actor_label()+a.static_mesh_component.static_mesh.get_name(): c=a.static_mesh_component; [c.set_material(i,m) for i in range(c.get_num_materials())]; c.set_overlay_material(None)
        for a in s.akt:
            if not isinstance(a,u.StaticMeshActor): continue
            ad=a.get_actor_label()+a.static_mesh_component.static_mesh.get_name(); t=next((v for k,v in ACIK.items() if k in ad),None); c=a.static_mesh_component
            if t is None or not c.get_editor_property('overlay_material'): continue
            if t not in mi:
                y=KL+'/MI_KK_Ortu_%d'%round(t*100); m=u.load_asset(y) if EL.does_asset_exist(y) else u.AssetToolsHelpers.get_asset_tools().create_asset(y.split('/')[-1],KL,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
                ML.set_material_instance_parent(m,u.load_asset(KL+'/M_KK_Ortu')); ML.set_material_instance_scalar_parameter_value(m,'Ton',t); ML.set_material_instance_scalar_parameter_value(m,'Guc',1.); ML.update_material_instance(m); EL.save_loaded_asset(m); mi[t]=m
            c.set_overlay_material(mi[t]); n+=1
        print('KOYULTULAN',n); s.aglar()
    def aglar(s):
        """tavan koselerine orumcek agi karti (doku: sol ust kose bagli)"""
        n=0; m=u.load_asset('/Game/Dungeon/Materials/M_Cobweb'); me=u.load_asset('/Engine/BasicShapes/Plane')
        for oda,r in s.O.items():
            if oda.startswith(('Merdiven','Asans')): continue
            K=[(r[0]+KL2+.02,r[1]+KL2+.02,1,1),(r[2]-KL2-.02,r[1]+KL2+.02,-1,1),(r[0]+KL2+.02,r[3]-KL2-.02,1,-1),(r[2]-KL2-.02,r[3]-KL2-.02,-1,-1)]; s.rs.shuffle(K)
            for cx,cy,ix,iy in K[:3 if s.K[oda] in s.BODRUM else 2]:
                b=s.rs.uniform(.7,1.15); ac=math.radians(s.rs.uniform(18,62)); A=u.Vector(ix*math.cos(ac),iy*math.sin(ac),0); R=u.MathLibrary.make_rot_from_xy(A,u.Vector(0,0,-1)); c=s.p(cx,cy,Z[s.K[oda]]+YUK-1)
                a=S.spawn_actor_from_object(me,c+A*(b*50)+u.Vector(0,0,-b*36),R); a.set_actor_scale3d(u.Vector(b,b*.72,1)); q=a.static_mesh_component; q.set_material(0,m); q.set_collision_profile_name('NoCollision'); q.set_cast_shadow(False); s.kayit(a,'Ag_'+oda,'Ayrinti/'+oda); n+=1
        print('AG',n)
    def kur(s):
        super().kur()
        for a in s.akt:                                                            # asili/ince esya oyuncuyu takmasin
            if isinstance(a,u.StaticMeshActor) and any(k in a.get_actor_label() for k in ('_mum','_ayin','rollershutter','Door_Pas')):
                if 'mum' in a.get_actor_label() or 'ayin' in a.get_actor_label(): a.static_mesh_component.set_collision_profile_name('NoCollision')
class Karakol5(Dolgu,Karakol4):
    def hikaye(s):
        G=s.uygula; ks=s.koliler; sn='T:plastic_monobloc_chair_01'; af=[('G_Poster',130),('G_PosterKucuk',140),('T:fancy_picture_frame_01',150)]
        # Giris: aceleyle terk edilmis; banklar barikat, disari cikilamamis
        s.surukle('Giriş',.22,.75,.42,.22); G('Giriş',F=['T:drawer_cabinet','T:metal_office_desk','T:utility_box_01',sn,sn],W=af+[('T:security_camera_02',218),('T:wall_clock',205)],Y=ks(2)+['T:vintage_suitcase'],D=[sn,sn],U=EV_U)
        s.ayakfener('Giriş')
        G('Bekleme',F=['T:CoffeeCart_01',sn,sn,'wooden_bookshelf_worn_1k'],W=af+[('T:security_camera_02',218)],Y=['T:vintage_suitcase','T:trashbag'],D=[sn],U=EV_U); s.iz('Bekleme','MI_Kan_Sicrama_2',.5,0,0,120,120,False,'G',120)
        G('Müracaat',F=['T:drawer_cabinet','T:metal_office_desk','wooden_bookshelf_worn_1k'],W=af+[('T:vintage_telephone_wall_clock',150),('SM_Keyholder_01',150)],Y=ks(2),U=EV_U,en=5,D=['office_chair'] if False else [])
        s.iz('Memur odası','MI_Kan_Birikinti_1',.52,.55,40,150,150); G('Memur odası',F=['T:drawer_cabinet','T:drawer_cabinet','T:metal_trash_can','T:modern_arm_chair_01','wooden_bookshelf_worn_1k'],W=af+[('G_Pano',125),('T:security_camera_02',218),('SM_Fuse_Box_01',145)],Y=ks(3),U=EV_U+['T:service_pistol','T:portable_cassette_player'],en=6)
        G('Çay ocağı',F=['T:wooden_stool_01','T:planter_pot_clay'],W=[('T:hanging_picture_frame_03',150),('SM_Clock_01',190)],Y=['T:compost_bag_02','T:plastic_crate_01'],U=MUT_U,en=4,D=['T:wooden_stool_02'])
        G('Kamera odası',F=['T:drawer_cabinet','T:utility_box_01'],W=[('SM_Fuse_Box_01',140),('G_PosterKucuk',140)],Y=ks(1),U=EV_U+['T:portable_cassette_player','T:vintage_radio_transceiver'],en=5)
        s.iz('Sorgu odası','MI_Kan_Sicrama_4',.55,.45,20,130,130); s.iz('Sorgu odası','MI_Kan_Akinti_2',.3,0,0,130,90,False,'G',125); G('Sorgu odası',F=['T:drawer_cabinet'],W=[('T:industrial_wall_sconce',190)],U=['T:cigarette_pack','T:cassette_player','K_Kupa','T:clipboard'],en=3)
        G('Gözlem',F=['T:metal_stool_02'],W=[('T:wall_clock',195)],Y=ks(1),U=EV_U+['T:portable_cassette_player'],en=4)
        G('Kanıt deposu',F=[('T:worn_metal_rack',1.),'T:wooden_military_crate'],W=[('SM_Fuse_Box_01',145)],Y=ks(3),U=['T:service_pistol','T:vintage_lighter','T:vintage_pocket_watch','T:picke_dirty_01','T:clipboard'],en=5)
        s.iz('Tuvalet','MI_Kan_Birikinti_2',.35,.6,0,140,140); s.iz('Tuvalet','MI_Kan_Akinti_4',.5,0,0,150,80,False,'D',130); G('Tuvalet',F=['T:plastic_container','T:wooden_bucket_01'],Y=['T:trashbag'])
        G('Temizlik',F=['T:drain_cleaner','T:worn_metal_rack','T:industrial_pastic_container'],W=[('T:garden_hose_wall_mounted_01',110),('SM_Fuse_Box_01',145)],Y=['T:compost_bag_02','T:wooden_bucket_02']+ks(1),U=TEMIZ)
        s.surukle('Nezarethane',.2,.8,.75,.12,4); s.iz('Nezarethane','Yazilar/MI_KanYazi_SeniGoruyor',.72,0,0,120,240,False,'G',150); G('Nezarethane',F=['T:wooden_stool_01','T:drawer_cabinet'],W=[('T:security_camera_02',218)],Y=['T:trashbag'],D=['T:metal_stool_01'],U=EV_U)
        G('Soyunma',F=['T:wooden_stool_01','T:Ottoman_01'],W=[('G_PosterKucuk',140),('T:wall_clock',205)],Y=['T:rubber_boots','T:vintage_suitcase'],D=['T:wooden_stool_02'],U=EV_U)
        G('Silah odası',F=['T:old_military_crate','T:wooden_military_crate','T:metal_tool_chest'],W=[('T:security_camera_02',218)],Y=[('T:ammo_box',['T:ammo_box'])]*2,U=['T:service_pistol','T:signal_flashlight','T:binoculars','T:vintage_binocular','T:ammo_box'],en=6)
        s.duvara('Garaj','rollershutter_door',0,1.,('G',)); G('Garaj',F=['T:old_drill_press','T:old_military_compressor','T:utility_box_01','T:ladder_sectioned_01'],W=[('T:rusted_hacksaw',140),('T:garden_hose_wall_mounted_01',110)],Y=[('T:old_tyre',['T:old_tyre','T:old_tyre']),'T:plastic_jerrycan','T:plastic_jerrycan'],U=ALET_U,en=7); s.iz('Garaj','MI_Kan_Surukleme_2',.2,.45,90,240,70)
        G('Jeneratör',F=['T:utility_box_02','T:old_military_compressor'],W=[('SM_Fuse_Box_01',145),('SM_Fuse_Box_01',145),('modular_airduct_circular_fan',215)],Y=['T:plastic_jerrycan','T:plastic_jerrycan','T:oil_tin'],U=ALET_U,en=5); s.boruhat('Jeneratör','G')
        G('Depo',F=['T:wooden_military_crate','T:ladder_sectioned_01','T:worn_metal_rack'],Y=ks(7),W=[('SM_Fuse_Box_01',145)],U=ALET_U)
        s.boruhat('Kazan dairesi','D'); G('Kazan dairesi',F=['T:old_drill_press','T:utility_box_01','T:worn_metal_rack'],W=[('modular_airduct_circular_fan',215),('SM_Fuse_Box_01',145)],Y=['T:compost_bag_02','T:plastic_jerrycan','T:barrel_03'],U=ALET_U,en=6)
        s.surukle('Eski hücreler',.2,.75,.8,.1,4); s.iz('Eski hücreler','Yazilar/MI_KanYazi_Kac',.5,0,0,130,220,False,'G',150); G('Eski hücreler',F=['SM_Dungeon_bench','SM_Dungeon_wc'],W=[('SM_Torture_Devices_Chains',100),('SM_Torture_Devices_Chains',100)],Y=['SM_Skeleton_Pile_04','T:wooden_bucket_02'])
        G('Arşiv',F=['T:drawer_cabinet','T:drawer_cabinet','T:wooden_ladder_02'],Y=ks(8),U=EV_U,en=5)
        # Kapatilan dosya: sorusturmaciyi ele geciren takinti
        s.mumlar('Kapatılan dosya',.32,.32,8,.6,('T:standing_picture_frame_02',1.3,20)); s.iz('Kapatılan dosya','Yazilar/MI_KanYazi_OBurada',.5,0,0,120,260,False,'B',150); G('Kapatılan dosya',F=['T:drawer_cabinet','T:modern_arm_chair_01'],W=[('G_Poster',130),('G_PosterKucuk',150),('G_PosterKucuk',110),('G_Pano',130)],Y=ks(4),U=EV_U+['T:vintage_lighter','T:portable_cassette_player'],en=8)
        kF=['T:drawer_cabinet','T:utility_box_01',sn,'SM_Dungeon_bench','T:metal_trash_can','wooden_bookshelf_worn_1k']; kW=af+[('T:korean_fire_extinguisher_01',0),('SM_Fuse_Box_01',145),('G_Pano',130),('T:security_camera_02',218)]
        for k in ('K Kuzey','K Güney','K Batı','K Doğu'): s.koridor(k,kF,kW,ks(2)+['T:trashbag'],[sn] if k in ('K Kuzey','K Güney') else ())
        s.koridor('K Bodrum',['T:utility_box_01','T:barrel_03','T:worn_metal_rack'],[('SM_Fuse_Box_01',145),('SM_Torture_Devices_Chains',105)],ks(1)+['T:compost_bag_02'],civ=2); s.boruhat('K Bodrum','G',215); s.surukle('K Güney',.62,.5,.22,.6,5)
class Mezbaha5(Dolgu,Mezbaha4):
    def hikaye(s):
        G=s.uygula; ks=s.koliler; ka=['T:plastic_crate_01','T:plastic_crate_02','T:plastic_crate_03']; kz=lambda n:[(s.rs.choice(ka),[s.rs.choice(ka) for _ in range(s.rs.randint(0,2))]) for _ in range(n)]; EL_=[('T:garden_hose_wall_mounted_01',110),('SM_Fuse_Box_01',145),('G_PosterKucuk',140)]
        G('Kantar girişi',F=['T:hand_truck','T:utility_box_01','T:barrel_03'],W=EL_+[('T:security_camera_02',218),('SM_Clothing_Hook_01',30)][:1],Y=kz(3)+['T:rubber_boots'],U=EV_U,en=5,D=['T:metal_stool_01']); s.surukle('Kantar girişi',.75,.7,.5,.25)
        G('Ofis',F=['T:modern_arm_chair_01','wooden_bookshelf_worn_1k','T:metal_trash_can'],W=[('T:fancy_picture_frame_01',150),('G_Poster',130)],Y=ks(3),U=EV_U+['T:bull_head']*3,en=7)
        G('Veteriner',F=['T:industrial_pastic_container','T:utility_box_01'],W=EL_,Y=kz(2)+['T:trashbag'],U=KASAP_U+TIP,en=5); s.iz('Veteriner','MI_Kan_Birikinti_3',.52,.5,0,170,170)
        # Kesim salonu: isin yarim kaldigi an; kancalar dolu, zemin suruklenmis
        for i in range(3): s.yere('Kesim salonu','T:industrial_storage_cart',1.,ara=.7)
        for d in 'KG': s.boruhat('Kesim salonu',d,225)
        s.surukle('Kesim salonu',.22,.7,.8,.35,6); s.surukle('Kesim salonu',.6,.8,.35,.3,4); s.ayakfener('Kesim salonu',g=520,renk=(.85,.95,1.))
        G('Kesim salonu',F=['T:worn_metal_rack','T:barrel_03','T:barrel_03','T:utility_box_02','T:industrial_pastic_container',('T:tool_cart',.9)],W=EL_+[('SM_Torture_Devices_Chains',105),('SM_Torture_Devices_Chains',105),('T:machete',140),('modular_airduct_circular_fan',215)],Y=kz(5)+['T:trashbag','T:rubber_boots'],C=['T:wooden_bucket_02','T:wooden_bucket_01'],U=KASAP_U,en=6)
        s.iz('Ağıl','MI_Kan_Surukleme_4',.8,.75,90,300,80); G('Ağıl',F=['T:wooden_ladder','T:barrel_03','T:seeding_tray_01','T:rusted_spade_01','T:wooden_bucket_02'],W=[('SM_Torture_Devices_Chains',105),('T:rusted_hacksaw',140),('T:wooden_lantern_01',150)],Y=['T:compost_bag_02','T:compost_bag_02','T:dry_branches_medium_01','T:bark_debris_01','SM_Skeleton_Pile_04'])
        G('Bayıltma',F=['T:old_military_compressor','T:utility_box_01','T:propane_tank','T:worn_metal_rack'],W=EL_+[('SM_Torture_Devices_Chains',105),('modular_airduct_circular_fan',215)],Y=kz(3),U=KASAP_U); s.boruhat('Bayıltma','G',225); s.surukle('Bayıltma',.4,.5,.9,.4,4)
        s.boruhat('Kazan dairesi','K',215); G('Kazan dairesi',F=['T:old_drill_press','T:old_military_compressor','T:utility_box_02','T:barrel_03'],W=[('SM_Fuse_Box_01',145),('T:rusted_hacksaw',140),('modular_airduct_circular_fan',215)],Y=['T:plastic_jerrycan','T:plastic_jerrycan','T:compost_bag_02'],U=ALET_U,en=7)
        G('Soyunma',F=['T:wooden_stool_01','T:industrial_pastic_container'],W=[('G_PosterKucuk',140),('T:wall_clock',205)],Y=['T:rubber_boots','T:rubber_boots','T:vintage_suitcase'],D=['T:wooden_stool_02'],U=EV_U); s.iz('Soyunma','Yazilar/MI_KanYazi_ArkanaBakma',.5,0,0,120,240,False,'D',150)
        G('Duşlar',F=['T:industrial_pastic_container','T:wooden_stool_01'],W=[('T:garden_hose_wall_mounted_01',110)],Y=['T:trashbag'],D=['T:wooden_stool_02']); s.iz('Duşlar','MI_Kan_Akinti_3',.5,0,0,160,90,False,'D',140); s.iz('Duşlar','MI_Kan_Birikinti_1',.5,.5,0,160,160)
        G('Bıçak odası',F=['T:bench_vice_01' if False else 'T:metal_tool_chest','T:worn_metal_rack','T:metal_trash_can'],W=EL_[1:],Y=kz(3),U=KASAP_U+['T:rusted_hacksaw'],en=6); s.iz('Bıçak odası','MI_Kan_Sicrama_6',.5,.7,30,160,160)
        G('Soğuk depo',F=['T:worn_metal_rack','T:industrial_storage_cart'],W=[('modular_airduct_circular_fan',215),('modular_airduct_circular_fan',215),('SM_Fuse_Box_01',145)],Y=kz(6)); s.surukle('Soğuk depo',.3,.4,.7,.85,4)
        G('Paketleme',F=['T:hand_truck','T:utility_box_01','T:industrial_storage_cart'],W=EL_+[('T:wall_clock',205)],Y=ks(6)+kz(2),U=['T:clipboard','T:measuring_tape_01','T:garden_gloves_01','T:stationery_supplies'],en=4,D=['T:metal_stool_01']); s.duvara('Paketleme','rollershutter_door',0,1.,('D',))
        # Dondurucu: hayvan olmayan kalintilar
        G('Dondurucu',F=['T:worn_metal_rack','T:worn_metal_rack'],W=[('modular_airduct_circular_fan',215)],Y=kz(5)+['SM_Skeleton_Pile_01','SM_Skeleton_Pile_03']); s.mumlar('Dondurucu',.82,.85,7,.55,('SM_Skull_00',1.,30)); s.iz('Dondurucu','Yazilar/MI_KanYazi_Ritual',.75,0,0,130,240,False,'G',150)
        kF=['T:barrel_03','T:industrial_storage_cart','T:utility_box_01','T:hand_truck','T:industrial_pastic_container']; kW=EL_+[('T:korean_fire_extinguisher_01',0),('T:security_camera_02',218)]
        for k in ('K Kuzey','K Güney','K Batı','K Doğu'): s.koridor(k,kF,kW,kz(2)+['T:trashbag'])
        s.surukle('K Güney',.7,.5,.3,.55,5); s.surukle('K Doğu',.5,.8,.5,.2,3)
class Okul5(Dolgu,Okul4):
    def hikaye(s):
        G=s.uygula; ks=s.koliler; sc='SchoolChair_01_1k'; res=[('T:hanging_picture_frame_03',150),('T:fancy_picture_frame_01',150),('G_PosterKucuk',140),('G_Poster',130)]
        G('Giriş',F=['wooden_bookshelf_worn_1k','T:painted_wooden_bench','T:horse_statue_01' if False else 'T:lion_head'],W=res+[('T:fancy_picture_frame_01',150),('T:wall_clock',205)],Y=['T:vintage_suitcase','T:vintage_suitcase'],D=['painted_wooden_chair_01_2k'],U=OKUL_U); s.surukle('Giriş',.75,.7,.45,.25)
        for o in ('Sınıf 1','Sınıf 2'): G(o,F=['wooden_bookshelf_worn_1k','wooden_bookshelf_worn_1k','T:drawer_cabinet','T:metal_trash_can'],W=res+[('T:wall_clock',205),('SM_Clothing_Hook_01',30)][:1],Y=['T:vintage_suitcase']+ks(1),D=[sc,sc,sc],U=OKUL_U,en=2)
        s.iz('Sınıf 2','Yazilar/MI_KanYazi_DontLookBehind',.55,0,0,120,260,False,'G',160); s.iz('Sınıf 2','MI_Kan_Birikinti_2',.6,.5,0,150,150)
        G('Müdür odası',F=['T:chinese_console_table','T:sofa_02','T:Shelf_01' if False else 'T:vintage_cabinet_01'],W=[('T:hanging_picture_frame_03',150),('T:fancy_picture_frame_02',150),('T:mantel_clock_01',150)][:2],U=OKUL_U[:7]+['T:cigarette_case','T:vintage_pocket_watch','T:standing_picture_frame_02','T:horse_head','T:horse_head'],en=6,Y=ks(1))
        G('Revir',F=['T:industrial_pastic_container','T:wooden_stool_01','T:drawer_cabinet'],W=res[2:]+[('T:wall_clock',205)],Y=['T:trashbag']+ks(1),U=TIP+['T:clipboard','T:round_spectacles'],en=5,D=['T:metal_stool_01']); s.iz('Revir','MI_Kan_Birikinti_3',.7,.35,0,130,130); s.iz('Revir','MI_Kan_Akinti_1',.5,0,0,120,80,False,'D',130)
        G('Müzik odası',F=['T:vintage_grandfather_clock_01','wooden_bookshelf_worn_1k','T:drawer_cabinet'],W=res,Y=ks(3),D=['painted_wooden_chair_01_2k']*3,U=OKUL_U+['T:portable_cassette_player']); s.ayakfener('Müzik odası')
        G('Kütüphane',F=['T:drawer_cabinet'],W=res[:2],Y=[('SM_Books_05',['SM_Books_06','SM_Books_01'])]*4+ks(2),U=OKUL_U,en=5,D=['dining_chair_02_2k'])
        G('Öğretmenler',F=['T:modern_arm_chair_01','wooden_bookshelf_worn_1k','T:potted_plant_01'],W=res,Y=ks(2),U=EV_U+OKUL_U,en=6)
        G('Yemekhane',F=['T:industrial_storage_cart','T:metal_trash_can','T:painted_wooden_cabinet'],W=res+[('T:wall_clock',205),('T:korean_fire_extinguisher_01',0)],Y=['T:plastic_crate_01','T:compost_bag_02'],U=MUT_U,en=3,D=['painted_wooden_chair_01_2k']); s.surukle('Yemekhane',.5,.5,.5,.9,4)
        G('Mutfak',F=['T:worn_metal_rack','T:barrel_03'],W=[('T:korean_fire_extinguisher_01',0)],Y=['T:compost_bag_02','T:plastic_crate_02','T:trashbag'],U=MUT_U,en=5)
        G('Laboratuvar',F=['T:drawer_cabinet','T:worn_metal_rack'],W=res[2:],Y=ks(1),U=KIMYA+['T:round_spectacles','T:clipboard'],en=3,D=['T:metal_stool_01']); s.iz('Laboratuvar','MI_Kan_Sicrama_5',.5,.5,0,130,130)
        # Spor salonu: kurtarma bekleyenlerin siginagi
        G('Spor salonu',F=['T:ladder_sectioned_01','T:utility_box_01','T:worn_metal_rack','T:tool_cart',sc,sc],W=[('T:korean_fire_extinguisher_01',0),('T:security_camera_02',218),('G_Poster',130)],Y=ks(5)+['T:vintage_suitcase','T:vintage_suitcase','pile_of_clothes'],D=[sc,sc,sc],U=EV_U); s.ayakfener('Spor salonu',g=650); s.surukle('Spor salonu',.72,.7,.5,.4,5)
        for x,y,w in ((38.2,10.7,0),(39.6,10.7,6),(41.0,10.6,-4),(47.6,10.6,3)):
            x+=s.O['Spor salonu'][0]-36; y+=s.O['Spor salonu'][1]
            if s._bos(x-.42,y-.95,x+.42,y+.95,Z['Zemin kat'],Z['Zemin kat']+15): s.ekutu('Spor salonu','YerYatagi',x-.4,y-.92,0,x+.4,y+.92,9,s.M['kumas']); s._en.append((x-.4,y-.92,x+.4,y+.92,Z['Zemin kat'],Z['Zemin kat']+10))
        G('Malzeme odası',F=['T:wooden_ladder','wooden_bookshelf_worn_1k'],Y=ks(3),W=[('SM_Fuse_Box_01',145)])
        # Kapatilan oda: ayin
        k=s.mumlar('Kapatılan oda',.5,.5,11,1.1,('gallinera_chair_1k',1.,180)) or (.5,.5); s.iz('Kapatılan oda','MI_Kan_Birikinti_1',k[0],k[1],0,200,200); s.iz('Kapatılan oda','Yazilar/MI_KanYazi_LeaveTheSeals',.5,0,0,130,280,False,'G',155); G('Kapatılan oda',F=['old_bed_frame_1k','wooden_bookshelf_worn_1k','T:drawer_cabinet','T:vintage_cabinet_01'],W=res+[('T:ornate_mirror_01',120)],Y=ks(4)+['pile_of_clothes','T:vintage_suitcase'],D=[sc,sc],U=OKUL_U)
        for o in ('Kız yatakhanesi','Erkek yatakhanesi'): G(o,F=['T:painted_wooden_nightstand','T:painted_wooden_nightstand','T:drawer_cabinet','T:painted_wooden_cabinet'],W=res,Y=['T:vintage_suitcase','T:vintage_suitcase','pile_of_clothes'],D=['painted_wooden_chair_01_2k'],U=OKUL_U+['T:alarm_clock_01'],en=3)
        s.surukle('Kız yatakhanesi',.5,.5,.8,.9,4)
        G('Etüt',F=['T:metal_trash_can','T:potted_plant_01'],W=res,Y=ks(2),D=[sc,sc],U=OKUL_U,en=2)
        s.iz('Ortak duş','MI_Kan_Akinti_5',.55,0,0,170,100,False,'G',140); s.surukle('Ortak duş',.6,.7,.3,.3,4); G('Ortak duş',F=['T:industrial_pastic_container','T:painted_wooden_bench','T:wooden_stool_01'],Y=['T:trashbag','pile_of_clothes'],D=['T:wooden_stool_02'])
        G('Çamaşırhane',F=['T:barrel_03','T:worn_metal_rack','T:industrial_storage_cart','T:utility_box_01',('T:steel_frame_shelves_03',.8)],W=[('SM_Fuse_Box_01',145),('T:garden_hose_wall_mounted_01',110),('T:wall_clock',205)],Y=['pile_of_clothes','pile_of_clothes','T:wicker_basket_02','T:wicker_basket_01']+ks(2),C=['T:industrial_storage_cart','T:wicker_basket_02'],U=TEMIZ+['towels_reality_scan_test'],en=4); s.boruhat('Çamaşırhane','G',225)
        G('Bavul odası',F=['T:wooden_ladder_02'],Y=[('T:vintage_suitcase',['T:vintage_suitcase'])]*4,W=[('SM_Fuse_Box_01',145)])
        G('Belletmen',F=['T:modern_arm_chair_01','T:vintage_cabinet_01','T:drawer_cabinet'],W=res,Y=ks(1)+['pile_of_clothes'],U=EV_U+['T:portable_cassette_player','T:vintage_lighter'],en=6)
        kF=['T:painted_wooden_bench','wooden_bookshelf_worn_1k','T:metal_trash_can',sc]; kW=res+[('G_Pano',130),('T:korean_fire_extinguisher_01',0),('T:wall_clock',205)]
        for k in [k for k in s.O if k.startswith('K ')]:
            for _ in range(3 if s.O[k][2]-s.O[k][0]>15 else 0):
                q=s.duvara(k,'G_Dolap')                                              # dolap sirasi
                if q: U_=(s.O[k][2]-s.O[k][0]) if q[0] in 'KG' else (s.O[k][3]-s.O[k][1]); [s.duvara(k,'G_Dolap',yan=(q[0],q[1]+i*.46/U_,q[1]+i*.46/U_),dene=1) for i in range(1,6)]
            s.koridor(k,kF,kW,ks(1)+['T:vintage_suitcase'],[sc])
        s.surukle('K Güney üst',.3,.5,.65,.55,6)
class Otel5(Dolgu,Otel4):
    def hikaye(s):
        G=s.uygula; ks=s.koliler; tb=[('T:fancy_picture_frame_01',150),('T:fancy_picture_frame_02',150),('T:hanging_picture_frame_03',150),('T:hanging_picture_frame_03',150)]; ap=('T:industrial_wall_sconce',185); bv=('T:vintage_suitcase',['T:vintage_suitcase'])
        G('Lobi',F=['T:chinese_console_table','T:sofa_02','T:chinese_armchair','T:lion_head','T:GothicCommode_01'],W=tb+[('T:ornate_mirror_01',110),('T:wall_clock',205)],Y=[bv,bv,'T:vintage_suitcase'],U=OTEL_U,en=5,D=['T:chinese_armchair']); s.nokta('Lobi',.25,.45,150,330,(1.,.66,.36),750); s.surukle('Lobi',.55,.7,.5,.2,4)
        G('Restoran',F=['T:chinese_console_table','T:GothicCommode_01','T:potted_plant_01'],W=tb,Y=['T:wooden_crate_02'],U=OTEL_U+['SM_Plate','SM_Glasses_12','T:fish_knife'],en=5,D=['dining_chair_02_2k']); s.nokta('Restoran',.3,.7,120,260,(1.,.58,.28),700); s.nokta('Restoran',.7,.3,120,260,(1.,.58,.28),700); s.iz('Restoran','MI_Kan_Birikinti_2',.66,.45,0,150,150)
        G('Resepsiyon ofisi',F=['T:modern_arm_chair_01','T:GothicCabinet_01','T:drawer_cabinet'],W=tb[:2]+[('SM_Fuse_Box_01',145)],Y=[bv]+ks(2),U=EV_U+OTEL_U,en=6)
        G('Balo salonu',F=['T:chinese_console_table','T:sofa_02','T:chinese_armchair','T:chinese_armchair','T:lion_head','T:GothicCommode_01'],W=tb+[('T:ornate_mirror_01',110),ap,ap,ap],Y=['T:wooden_crate_02'],U=OTEL_U+['SM_Glasses_12','SM_Bottle_01','T:wine_bottles_01'],en=5,D=['dining_chair_02_2k']*3); s.nokta('Balo salonu',.22,.35,190,1500,(1.,.58,.28),900); s.nokta('Balo salonu',.8,.45,190,1500,(1.,.58,.28),900); s.nokta('Balo salonu',.5,.85,170,500,(1.,.30,.16),600); s.surukle('Balo salonu',.5,.45,.45,.1,4)
        G('Servis geçidi',F=['T:industrial_storage_cart'],W=[('SM_Fuse_Box_01',145)],Y=['T:trashbag'],U=MUT_U)
        G('Mutfak',F=['T:worn_metal_rack','T:barrel_03','T:industrial_pastic_container'],W=[('T:brass_pan_01',140),('T:korean_fire_extinguisher_01',0),('T:wall_clock',205)],Y=['T:compost_bag_02','T:plastic_crate_01','T:trashbag','T:wooden_crate_02'],U=MUT_U,en=5); s.iz('Mutfak','MI_Kan_Sicrama_3',.5,.6,0,150,150)
        G('Kat hizmetleri',F=['T:industrial_storage_cart','T:wooden_ladder'],W=[('SM_Fuse_Box_01',145)],Y=['pile_of_clothes','T:wicker_basket_02'],U=TEMIZ)
        G('Çamaşırhane',F=['T:barrel_03','T:worn_metal_rack','T:industrial_storage_cart','T:utility_box_01'],W=[('SM_Fuse_Box_01',145),('T:garden_hose_wall_mounted_01',110)],Y=['pile_of_clothes','pile_of_clothes','T:wicker_basket_01']+ks(1),U=TEMIZ,en=4); s.boruhat('Çamaşırhane','G',225); s.surukle('Çamaşırhane',.7,.4,.4,.85,4)
        s.boruhat('Kazan dairesi','G',225); G('Kazan dairesi',F=['T:old_drill_press','T:utility_box_02','T:old_military_compressor','T:barrel_03'],W=[('modular_airduct_circular_fan',215),('T:rusted_hacksaw',140)],Y=['T:plastic_jerrycan','T:compost_bag_02'],U=ALET_U,en=6)
        G('Kömürlük',F=['T:rusted_spade_01','T:barrel_03','T:wooden_ladder'],W=[('T:wooden_lantern_01',150)],Y=['T:compost_bag_02','T:dry_branches_medium_01','T:compost_bag_02','SM_Skeleton_Pile_04'])
        G('Şarap mahzeni',F=['T:wooden_crate_02','T:wooden_ladder_02','T:wine_barrel_01'],W=[('SM_Torture_Devices_Chains',105)],Y=['T:wooden_crate_01','T:wooden_crate_02'],U=['SM_Glasses_12','SM_Bottle_02','T:vintage_lighter'],en=4); s.mumlar('Şarap mahzeni',.5,.3,8,.6,('SM_Skull_02',1.,10))
        G('Personel odası',F=['T:painted_wooden_cabinet','T:modern_arm_chair_01','T:vintage_cabinet_01','T:drawer_cabinet'],W=[('G_PosterKucuk',140),('T:fancy_picture_frame_01',150),('T:wall_clock',205)],Y=['pile_of_clothes',bv]+ks(2),U=EV_U+OTEL_U,en=6)
        # Musteri odalari: her birinin ayri konugu
        ort=dict(W=tb+[('T:ornate_mirror_01',110),ap],U=OTEL_U,en=5)
        G('Oda 1',F=['T:chinese_console_table','T:chinese_armchair','T:painted_wooden_cabinet','T:GothicCommode_01'],Y=[bv,'pile_of_clothes'],D=['dining_chair_02_2k'],**ort)                                   # aceleyle toplanan
        G('Oda 2',F=['T:sofa_02','T:GothicCabinet_01','T:drawer_cabinet','T:chinese_tea_table'],Y=ks(3)+['T:vintage_suitcase'],C=['T:vintage_video_camera'],**ort)                                            # gizlice kayit yapan
        G('Oda 3',F=['T:BarberShopChair_01','T:chinese_console_table','T:GothicCommode_01','T:chinese_armchair'],Y=[bv],**ort); s.iz('Oda 3','MI_Kan_Birikinti_3',.6,.6,0,170,170); s.surukle('Oda 3',.6,.55,.5,.9,4)   # berber koltugu
        G('Oda 4',F=['T:chinese_console_table','T:sofa_02','T:vintage_grandfather_clock_01','T:Rockingchair_01','T:GothicCabinet_01'],Y=['pile_of_clothes','T:vintage_suitcase'],D=['dining_chair_02_2k'],**ort)
        s.mumlar('Oda 6',.32,.38,10,.8,('gothic_statue_2k',.42,0)); s.iz('Oda 6','Yazilar/MI_KanYazi_ISeeYou',.6,0,0,130,260,False,'G',155); G('Oda 6',F=['T:GothicCabinet_01','T:chinese_console_table','T:GothicCommode_01'],Y=[bv],D=['dining_chair_02_2k'],**ort)
        kF=['T:chinese_console_table','T:chinese_armchair','T:potted_plant_01','T:side_table_tall_01','T:GothicCommode_01']; kW=tb+[ap,ap,('T:ornate_mirror_01',110)]
        for k in ('K Zemin','K Odalar'):
            for _ in range(2): s.koridor(k,kF,kW,[bv,'T:vintage_suitcase'],['T:chinese_armchair'],civ=1)
            for q in [i for i in s.koy if i[0]==k and any(n in i[1] for n in ('console','side_table','Commode'))]: r=s.O[k]; s.nokta(k,((q[2]+q[4])/2-r[0])/(r[2]-r[0]),((q[3]+q[5])/2-r[1])/(r[3]-r[1]),q[7]-Z[s.K[k]]+45,70,(1.,.55,.24),380)
            s.ustler(k,OTEL_U,3)
        s.koridor('K Bodrum',['T:barrel_03','T:utility_box_01','T:wooden_crate_02','T:industrial_storage_cart'],[('SM_Fuse_Box_01',145),('SM_Torture_Devices_Chains',105)],ks(1)+['T:compost_bag_02'],civ=2); s.boruhat('K Bodrum','K',225); s.surukle('K Odalar',.75,.5,.4,.45,6)
