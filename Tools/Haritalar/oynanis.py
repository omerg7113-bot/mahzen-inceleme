# oynanis('Karakol'): kapi kilidi + lanet adi, oda isaretleri, esya yerleri, anahtar/lanet esyasi, kiz, yurume agi (30.12).
# Haritayi yeniden KURMAZ; 'OY_' etiketli aktorleri silip yeniden koyar. Geri alma: oynanis_sil(). Oyun KAPALIYKEN calistir. Kaydetmez.
import unreal as u, sys, random, importlib
_d=u.SystemLibrary.get_project_directory()+'Tools/Haritalar'
if _d not in sys.path: sys.path.append(_d)
import oynanis_plan; importlib.reload(oynanis_plan)
KLM='/Game/Mahzen/Karakol/'
KANITODA=('Memur odası','Sorgu odası','Kamera odası','Silah odası','Kanıt deposu','Soyunma','Nezarethane','Jeneratör','Eski hücreler','Arşiv','Kapatılan dosya')
KANITMESH=['/Game/PolyHaven/Ev/binder_notebook/binder_notebook_2k/StaticMeshes/binder_notebook_closed','/Game/Fishermans_Cabin/Meshes/Picture_Frames/SM_Picture_Frames_01','/Game/Fab/Walkie_Talkie_-_Raw_Scan/walkie_talkie_raw_scan/StaticMeshes/walkie_talkie_raw_scan','/Game/Dungeon/Medieval_Tavern_Props/Meshes/SM_Pouch_01','/Game/Fishermans_Cabin/Meshes/Notebook/SM_Notebook_01']
YASAKYER={'Karakol':[(1620,70),(4080,495),(2635,3000),(4005,495),(4055,620),(2635,2925),(2760,2925),(1495,1310),(1385,3415),(660,3415),(2385,3425)]}   # esyanin arkasinda kalan, yurunemeyen yerler
KIZODA={'Karakol':'Kazan dairesi'}   # kilitsiz olmali: kiz kilitli kapiyi acamaz (30.12)
KATZ_={'Karakol':{'Bodrum':356.,'Zemin kat':648.}}
_S=u.get_editor_subsystem(u.EditorActorSubsystem)
def oynanis_sil():
    n=0
    for a in _S.get_all_level_actors():
        if a.get_actor_label().startswith('OY_'): _S.destroy_actor(a); n+=1
        elif a.get_actor_label().startswith('KK_Kapi_'):
            for p,v in (('gerekenanahtar',''),('GerekliMuhurAdi',''),('TestModu_KilitsizAc',True),('bKilidiAcildi',True)): a.set_editor_property(p,v)
    print('OY silinen',n)
def oynanis(ad,tohum=7):
    if u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(): print('OY HATA oyun acik'); return
    W=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    if W.get_name()!=ad: print('OY HATA acik harita',W.get_name()); return
    oynanis_sil(); R=random.Random(tohum); h,A,L,en=oynanis_plan.plan(ad); Z=KATZ_[ad]; SL=u.SystemLibrary; T=u.TraceTypeQuery.TRACE_TYPE_QUERY1; D=u.DrawDebugTrace.NONE
    akt=_S.get_all_level_actors(); kapi={a.get_actor_label():a for a in akt if a.get_actor_label().startswith('KK_Kapi_')}
    def koy(c,et,k,yon=0.,tag=()):
        a=_S.spawn_actor_from_class(c,k,u.Rotator(0,0,yon)); a.set_actor_label('OY_'+et)
        if tag: a.set_editor_property('tags',[u.Name(t) for t in tag])
        return a
    # 1) kapilar
    yok=[]
    for (k,a,b),ank in A.items():
        d=kapi.get('KK_Kapi_%s_%s'%(a,b)) or kapi.get('KK_Kapi_%s_%s'%(b,a))
        if not d: yok.append((a,b)); continue
        ln=L[(k,a,b)]
        d.set_editor_property('gerekenanahtar',ank+' anahtarı' if ank else ''); d.set_editor_property('GerekliMuhurAdi',ln+' mührü' if ln else '')
        for p in ('TestModu_KilitsizAc','bKilidiAcildi'): d.set_editor_property(p,not ank)
    # 2) oda isaretleri + esya yerleri
    kapali=list(kapi.values()); sayi={}
    def iz(x,y,a,b): 
        q=SL.line_trace_single(W,u.Vector(x,y,a),u.Vector(x,y,b),T,False,kapali,D,True)
        return q.to_tuple() if q else None
    def bos(x,y,z): return SL.capsule_trace_single(W,u.Vector(x,y,z+92),u.Vector(x,y,z+93),34,86,T,False,kapali,D,True) is None
    for kat,odalar in h['katlar'].items():
        z=Z[kat]
        for o,(x0,y0,x1,y1) in odalar.items():
            if o.startswith('Merdiven'): continue
            kor=o.startswith('K '); aday=[]; yer=[]; x=x0*100+45
            while x<x1*100-40:
                y=y0*100+45
                while y<y1*100-40:
                    if bos(x,y,z): aday.append((x,y))
                    if not kor:
                        q=iz(x,y,z+150,z-20)
                        if q and q[0] and q[7].z>.95 and 35<q[4].z-z<125 and any(bos(x+dx,y+dy,z) for dx,dy in ((75,0),(-75,0),(0,75),(0,-75))): yer.append(u.Vector(x,y,q[4].z+4))
                    y+=25
                x+=25
            if not aday: print('OY oda bos yer yok',o); continue
            if o==h['cikis']: yer=[]
            if not kor:
                for i,(x,y) in enumerate(R.sample(aday,min(6,len(aday)))): koy(u.TargetPoint,'Oda_%s_%d'%(o,i),u.Vector(x,y,z+60),tag=('YHOda|'+o,))
                sec=[]; R.shuffle(yer)
                for v in yer+[u.Vector(x,y,z+6) for x,y in R.sample(aday,min(8,len(aday)))]:
                    if any(abs(v.x-a_)<70 and abs(v.y-b_)<70 for a_,b_ in YASAKYER.get(ad,())): continue
                    if o!=h['cikis'] and len(sec)<6 and all((v-s).length()>90 for s in sec): sec.append(v)
                for i,v in enumerate(sec): koy(u.TargetPoint,'Yer_%s_%d'%(o,i),v,tag=('YHYer',))
                if o in KANITODA: 
                    for i,v in enumerate(sec[:3]): koy(u.TargetPoint,'Kanit_%s_%d'%(o,i),v+u.Vector(0,0,1),tag=('YHKanit|'+o,))
                    if len(sec)<4: print('OY uyari az yer',o,len(sec))
                    for a_ in [a for a in _S.get_all_level_actors() if a.get_actor_label().startswith('OY_Yer_%s_'%o)][:3]: _S.destroy_actor(a_)
                sayi[o]='%d/%d'%(sum(v.z-z>30 for v in sec),len(sec))
            if o==h['basla']: koy(u.TargetPoint,'Baslangic',u.Vector(aday[len(aday)//2][0],aday[len(aday)//2][1],z+60),tag=('YHBaslangic',))
            if o==KIZODA.get(ad,h['kiz']): kizyer=u.Vector(aday[len(aday)//2][0],aday[len(aday)//2][1],z+92)
    # 3) merdiven baglari: her uc, merdiven kapisinin merdiven yanindaki bos nokta
    for a,b in h['dikey']:
        for uc in (a,b):
            kat=next(k for k,o in h['katlar'].items() if uc in o); x0,y0,x1,y1=[v*100 for v in h['katlar'][kat][uc]]; q=next(q for q in h['kapi_yerleri'] if uc in q[1:3])
            kx,ky=q[4]*100,q[5]*100; ort=(x0+x1)/2,(y0+y1)/2
            px,py=(kx+(110 if ort[0]>kx else -110),ky) if q[3]=='d' else (kx,ky+(110 if ort[1]>ky else -110))
            koy(u.TargetPoint,'Merdiven_'+uc,u.Vector(px,py,Z[kat]+60),tag=('YHMerdiven|'+a,'YHOda|'+a))
    # 4) anahtar ve lanet esyalari (yerlerini oyun basinda kod dagitir)
    b0=h['katlar'][next(k for k,o in h['katlar'].items() if h['basla'] in o)][h['basla']]; ambar=u.Vector((b0[0]+b0[2])*50,(b0[1]+b0[3])*50,Z['Zemin kat']+60)
    KS=u.EditorAssetLibrary.load_blueprint_class('/Game/bm_key'); NS=u.EditorAssetLibrary.load_blueprint_class('/Game/blueprint/neckale')
    for i,o in enumerate(sorted({v for v in A.values() if v and v!=h['cikis']})):
        a=koy(KS,'Anahtar_'+o,ambar+u.Vector(i*12,0,0)); a.set_editor_property('anahtarısmı',o+' anahtarı'); a.set_editor_property('KatmanNo',0)
    for i,o in enumerate(en):
        a=koy(NS,'Lanet_'+o,ambar+u.Vector(i*12,30,0)); a.set_editor_property('anahtarısmı',o+' mührü')
    # 4b) dava: pano, araba, kanit gorunumleri
    if ad=='Karakol':
        bp=u.Vector(1360,1586,812); pm=next((a for a in akt if a.get_actor_label()=='OY_Pano'),None)
        t=koy(u.StaticMeshActor,'Pano',u.Vector(1360,1588.5,812)); c=t.static_mesh_component; c.set_static_mesh(u.load_asset('/Engine/BasicShapes/Cube')); t.set_actor_scale3d(u.Vector(2.2,.03,1.5)); m=u.load_asset(KLM+'MI_KK_G_Ahsap'); m and c.set_material(0,m); c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        dv=koy(u.KarakolDava,'Dava',bp,-90.)
        dv.set_editor_property('YaziTipi',u.load_asset(KLM+'F_KK_Tabela')); L_=[u.load_asset(p) for p in KANITMESH]; print('OY kanit modeli',[bool(x) for x in L_]); dv.set_editor_property('KanitMesh',L_)
        for c in dv.get_components_by_class(u.StaticMeshComponent):
            if c.get_name().startswith('Kagit'): c.set_material(0,pano_kagit())
        ar=[a for a in akt if a.get_actor_label()=='KK_Garaj_covered_car']; bb=[a.get_actor_bounds(False) for a in ar]
        lo=[min(getattr(o,k)-getattr(e,k) for o,e in bb) for k in 'xyz']; hi=[max(getattr(o,k)+getattr(e,k) for o,e in bb) for k in 'xyz']
        dv.set_editor_property('ArabaYeri',u.Vector(*[(p+q)/2 for p,q in zip(lo,hi)])); dv.set_editor_property('ArabaYari',u.Vector(*[(q-p)/2 for p,q in zip(lo,hi)]))
    # 5) kiz + yurume agi
    koy(u.EditorAssetLibrary.load_blueprint_class('/Game/blueprint/kızyurume'),'Kiz',kizyer)
    T_=[r for o in h['katlar'].values() for r in o.values()]; x0,y0,x1,y1=min(r[0] for r in T_)*100,min(r[1] for r in T_)*100,max(r[2] for r in T_)*100,max(r[3] for r in T_)*100
    za,zb=min(Z.values())-60,max(Z.values())+330
    n=koy(u.NavMeshBoundsVolume,'Nav',u.Vector((x0+x1)/2,(y0+y1)/2,(za+zb)/2)); n.set_actor_scale3d(u.Vector((x1-x0)/200+1,(y1-y0)/200+1,(zb-za)/200)); s=n.get_actor_bounds(False)
    print('OY BITTI kapi',len(kapi),'eslesmeyen',yok,'lanet',len(en),'yer (mobilya ustu/toplam)',sayi); print('OY nav yari boy',s[1])
def nav_ayar():
    # Oyun yaricapi hep 35 yapar. 99 cm'lik kapi 10'luk karede 0-1 kare birakiyordu (9 kapi kesik); 7'de en az 3 kalir.
    for a in _S.get_all_level_actors():
        if isinstance(a,u.RecastNavMesh):
            L=[]
            for q in a.get_editor_property('nav_mesh_resolution_params'): q.set_editor_property('cell_size',7.); L.append(q)
            a.modify(); a.set_editor_property('agent_radius',35.); a.set_editor_property('nav_mesh_resolution_params',L)
            print('OY NAV',[q.get_editor_property('cell_size') for q in a.get_editor_property('nav_mesh_resolution_params')])
    # Muhur yalniz mahzende: bu haritalarda muhur parcalari kapi bosluguna engel olmasin
    n=0
    for a in _S.get_all_level_actors():
        if a.get_class().get_name().startswith('bp_kap'):
            for b in a.get_components_by_class(u.StaticMeshComponent):
                if b.get_name().startswith('Muhur'):
                    b.modify(); b.set_collision_profile_name('NoCollision'); b.set_editor_property('can_ever_affect_navigation',False); n+=1
    print('OY MUHUR kapatilan',n)

# Kamera odasi: 6 kamera -> 6 ekran. Sira onemli: panoya asilan her kanit SONDAN birini sondurur.
KAMERA=('K Orta','K Batı','K İniş','Nezarethane','Giriş','Memur odası')
def kamera_kur():
    A=_S.get_all_level_actors(); w=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world(); T=u.TraceTypeQuery.TRACE_TYPE_QUERY1
    for a in A:
        if a.get_actor_label().startswith(('OY_Kam','OY_Ag')): _S.destroy_actor(a)
    A=_S.get_all_level_actors(); Y=[a for a in A if a.get_actor_label()=='KK_EkranYuzu' and a.get_actor_bounds(False)[0].x>2900 and 1000<a.get_actor_bounds(False)[0].y<1400]
    P=lambda a: a.get_actor_bounds(False)[0]
    sira=sorted([a for a in Y if P(a).x>2990 and P(a).z<850],key=lambda a:P(a).y)+[a for a in Y if P(a).x<2990 and abs(P(a).y-1228)<8]
    canli=ekran_malz(); siyah=u.load_asset(KLM+'MI_KK_G_Siyah')
    for a in Y: a.modify(); a.static_mesh_component.set_material(0,siyah); a.tags=[t for t in a.tags if not str(t).startswith('GVN_')]
    for i,o in enumerate(KAMERA):
        g=next(a for a in A if a.get_actor_label().startswith('KK_'+o+'_security_camera')); p=P(g); p=u.Vector(p.x,p.y,p.z-14)
        L=[]
        for k in range(24):
            r=u.Rotator(0,-14,k*15); q=p+r.get_forward_vector()*30; h=u.SystemLibrary.line_trace_single(w,q,q+r.get_forward_vector()*2500,T,False,[g],u.DrawDebugTrace.NONE,True); L.append(h.to_tuple()[3] if h else 2500.)
        k=max(range(24),key=lambda k:min(L[k],900)*2+min(L[k-1],900)+min(L[(k+1)%24],900)); r=u.Rotator(0,-14,k*15)
        c=_S.spawn_actor_from_class(u.CameraActor,p+r.get_forward_vector()*30,r); c.set_actor_label('OY_Kam_'+o); c.tags=['GVN_CAM_%02d'%(i+1)]; c.camera_component.set_editor_property('field_of_view',88.); c.camera_component.set_editor_property('constrain_aspect_ratio',False)
        e=sira[i]; e.static_mesh_component.set_material(0,canli); e.tags=list(e.tags)+['GVN_EKRAN_%02d'%(i+1)]
        print('OY KAMERA',o,'yon',k*15,'acik',round(L[k]))
    n=_S.spawn_actor_from_class(u.GuvenlikKameraAgi,u.Vector(2735,1220,900)); n.set_actor_label('OY_Ag'); n.set_editor_property('MaksAktif',2); print('OY KAMERA BITTI ekran',len(Y))

def pano_kagit():
    # Fener dogrudan vurunca beyaz kagit patliyordu: ayni kagidin koyu, sararmis hali
    p=KLM+'MI_KK_PanoKagit'; L=u.EditorAssetLibrary
    if L.does_asset_exist(p): return u.load_asset(p)
    m=L.duplicate_asset(KLM+'MI_KK_G_Kagit2',p); M=u.MaterialEditingLibrary
    for k in ('Ust','Alt'): M.set_material_instance_vector_parameter_value(m,k,u.LinearColor(.088,.074,.048,1))
    M.set_material_instance_scalar_parameter_value(m,'Leke',.45); L.save_asset(p); return m

def ekran_malz():
    # Evdeki malzeme parlakligi 1'e kesiyor; yeni haritalarin isik olceginde siyah kaliyor. Kopyaya Isik carpani.
    p=KLM+'M_KK_Cctv'; L=u.EditorAssetLibrary; M=u.MaterialEditingLibrary
    if L.does_asset_exist(p): return u.load_asset(p)
    m=L.duplicate_asset('/Game/Mahzen/Materials/M_CctvCrt',p); e=M.get_material_property_input_node(m,u.MaterialProperty.MP_EMISSIVE_COLOR)
    c=M.create_material_expression(m,u.MaterialExpressionMultiply,600,0); k=M.create_material_expression(m,u.MaterialExpressionScalarParameter,400,200); k.set_editor_property('parameter_name','Isik'); k.set_editor_property('default_value',450.)
    M.connect_material_expressions(e,'',c,'A'); M.connect_material_expressions(k,'',c,'B'); M.connect_material_property(c,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    M.recompile_material(m); L.save_asset(p); return m
