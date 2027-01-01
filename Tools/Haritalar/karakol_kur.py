# Karakolu kurar. Editorde: exec(open(...).read(),globals()); KK=Karakol(OX,OY); KK.kur()  ; KK.sil() ile kaldirir. Harita KAYDETMEZ.
# Kat yukseklikleri evle ayni (356 / 648): oyun kodunun kat siniri 550.
import unreal as u, json, math, random, os
S=u.get_editor_subsystem(u.EditorActorSubsystem); ML=u.MaterialEditingLibrary; EL=u.EditorAssetLibrary
KOK=u.SystemLibrary.get_project_directory(); KL='/Game/Mahzen/Karakol'
Z={'Bodrum':356.0,'Zemin kat':648.0}; YUK=280.0; KL2=0.07
G='/Game/GuvenlikKit/'
HLSL='''float3 n=abs(N); float3 q=P/Boyut; float2 uv; float3 T,B;
if(n.z>n.x&&n.z>n.y){uv=q.xy;T=float3(1,0,0);B=float3(0,1,0);} else if(n.x>n.y){uv=float2(q.y,-q.z);T=float3(0,1,0);B=float3(0,0,-1);} else {uv=float2(q.x,-q.z);T=float3(1,0,0);B=float3(0,0,-1);}
float2 dx=ddx(uv),dy=ddy(uv);
float3 c=Renk.SampleGrad(RenkSampler,uv,dx,dy).rgb; float2 nn=Normal.SampleGrad(NormalSampler,uv,dx,dy).rg*2-1; nn.y=-nn.y; float r=Roz.SampleGrad(RozSampler,uv,dx,dy).r;
float2 uk=uv*0.137+0.31; float k1=dot(Renk.SampleGrad(RenkSampler,uk,dx*.137,dy*.137).rgb,.3333); float k2=Roz.SampleGrad(RozSampler,uk.yx*1.7,dx*.23,dy*.23).r;
float lum=dot(c,float3(.3,.59,.11)); float h=fmod(P.z-Taban+2920.0,292.0); float duvar=step(n.z,.5);
float alt=duvar*step(h,Serit); float cizgi=duvar*step(abs(h-Serit),2.2)*step(1,Serit); float sup=duvar*step(h,9)*step(1,Serit);
float3 tint=lerp(Ust,Alt,alt); float3 a=lerp(c*tint*1.7,tint*(.45+1.1*lum),Boya);
a=lerp(a,float3(.018,.018,.016),max(cizgi*.8,sup*.85));
float kir=saturate(Kir*(smoothstep(.35,.75,k2)*.55+duvar*exp(-h/28.0)*.75+duvar*smoothstep(225,285,h)*.35*k2)); a*=lerp(1,float3(.34,.30,.24),kir);
Rough=saturate(r*RozC+kir*.18); Nor=normalize(N+(T*nn.x+B*nn.y)*Derin); return a;'''
def malzeme():
    y=KL+'/M_KK_Yuzey'
    if EL.does_asset_exist(y): return u.load_asset(y)
    m=u.AssetToolsHelpers.get_asset_tools().create_asset('M_KK_Yuzey',KL,u.Material,u.MaterialFactoryNew()); m.set_editor_property('tangent_space_normal',False)
    E=lambda c,x,yy: ML.create_material_expression(m,c,x,yy)
    cu=E(u.MaterialExpressionCustom,-300,0); gir=[]; bag=[]
    def ek(ad,e,cik=''): i=u.CustomInput(); i.set_editor_property('input_name',ad); gir.append(i); bag.append((e,cik,ad))
    ek('P',E(u.MaterialExpressionWorldPosition,-900,-400)); ek('N',E(u.MaterialExpressionVertexNormalWS,-900,-300))
    for i,(ad,t) in enumerate((('Renk','/Game/AmbientCG/PaintedPlaster017/T_PaintedPlaster017_Color'),('Normal','/Game/AmbientCG/PaintedPlaster017/T_PaintedPlaster017_NormalGL'),('Roz','/Game/AmbientCG/PaintedPlaster017/T_PaintedPlaster017_Roughness'))):
        e=E(u.MaterialExpressionTextureObjectParameter,-900,-200+i*160); tx=u.load_asset(t); e.set_editor_property('parameter_name',ad); e.set_editor_property('texture',tx)
        cs=tx.get_editor_property('compression_settings'); srgb=tx.get_editor_property('srgb')
        e.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_NORMAL if cs==u.TextureCompressionSettings.TC_NORMALMAP else (u.MaterialSamplerType.SAMPLERTYPE_COLOR if srgb else (u.MaterialSamplerType.SAMPLERTYPE_MASKS if cs==u.TextureCompressionSettings.TC_MASKS else u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR))); ek(ad,e)
    for i,(ad,v) in enumerate((('Boyut',220.),('Serit',122.),('Taban',356.),('Boya',1.),('Kir',.8),('RozC',.9),('Derin',.7))):
        e=E(u.MaterialExpressionScalarParameter,-900,320+i*80); e.set_editor_property('parameter_name',ad); e.set_editor_property('default_value',v); ek(ad,e)
    for i,(ad,v) in enumerate((('Ust',(.42,.40,.31)),('Alt',(.055,.10,.075)))):
        e=E(u.MaterialExpressionVectorParameter,-900,900+i*160); e.set_editor_property('parameter_name',ad); e.set_editor_property('default_value',u.LinearColor(*v,1)); ek(ad,e)
    cu.set_editor_property('inputs',gir); cu.set_editor_property('code',HLSL); cu.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
    o=[]
    for ad,t in (('Rough',u.CustomMaterialOutputType.CMOT_FLOAT1),('Nor',u.CustomMaterialOutputType.CMOT_FLOAT3)): q=u.CustomOutput(); q.set_editor_property('output_name',ad); q.set_editor_property('output_type',t); o.append(q)
    cu.set_editor_property('additional_outputs',o)
    for e,c,ad in bag:
        if not ML.connect_material_expressions(e,c,cu,ad): print('baglanmadi',ad)
    ML.connect_material_property(cu,'',u.MaterialProperty.MP_BASE_COLOR); ML.connect_material_property(cu,'Rough',u.MaterialProperty.MP_ROUGHNESS); ML.connect_material_property(cu,'Nor',u.MaterialProperty.MP_NORMAL)
    ML.recompile_material(m); EL.save_asset(y); return m
def ornek(ad,tex,**k):
    y=KL+'/'+ad; mi=u.load_asset(y) if EL.does_asset_exist(y) else u.AssetToolsHelpers.get_asset_tools().create_asset(ad,KL,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    ML.set_material_instance_parent(mi,malzeme())
    for p,s in (('Renk','Color'),('Normal','NormalGL'),('Roz','Roughness')): ML.set_material_instance_texture_parameter_value(mi,p,u.load_asset('/Game/AmbientCG/%s/T_%s_%s'%(tex,tex,s)))
    for p,v in k.items():
        if isinstance(v,tuple): ML.set_material_instance_vector_parameter_value(mi,p,u.LinearColor(*v,1))
        else: ML.set_material_instance_scalar_parameter_value(mi,p,v)
    ML.update_material_instance(mi); EL.save_asset(y); return mi
def cam():
    y=KL+'/M_KK_Cam'
    if EL.does_asset_exist(y): return u.load_asset(y)
    m=u.AssetToolsHelpers.get_asset_tools().create_asset('M_KK_Cam',KL,u.Material,u.MaterialFactoryNew()); m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('translucency_lighting_mode',u.TranslucencyLightingMode.TLM_SURFACE)
    for v,p in (((.02,.03,.028),u.MaterialProperty.MP_BASE_COLOR),): e=ML.create_material_expression(m,u.MaterialExpressionConstant3Vector,-300,0); e.set_editor_property('constant',u.LinearColor(*v,1)); ML.connect_material_property(e,'',p)
    for v,p in ((.22,u.MaterialProperty.MP_OPACITY),(.08,u.MaterialProperty.MP_ROUGHNESS)): e=ML.create_material_expression(m,u.MaterialExpressionConstant,-300,200); e.set_editor_property('r',v); ML.connect_material_property(e,'',p)
    ML.recompile_material(m); EL.save_asset(y); return m
KAPIYERI={('Giriş','Müracaat'):.78,('Sorgu odası','Gözlem'):.86,('Memur odası','K Kuzey'):.2,('Kamera odası','K Kuzey'):.15,('Kamera odası','K Güney'):.15}   # duvar boyunca oran
PENCERE=[('Giriş','Müracaat',.32,3.0,1.0,2.0),('Sorgu odası','Gözlem',.4,2.8,.95,2.05),('Memur odası','K Kuzey',.65,4.2,1.0,2.1),('Kamera odası','K Kuzey',.62,3.0,1.0,2.1),('Kamera odası','K Güney',.62,3.0,1.0,2.1)]
PENCERE0=list(PENCERE); KAPIYERI0=dict(KAPIYERI)
class Karakol:
    def __init__(s,ox,oy): s.ox,s.oy=ox,oy; s.h=next(h for h in json.load(open(KOK+'Tools/Haritalar/planlar.json',encoding='utf-8')) if h['ad']=='Karakol'); s.akt=[]; s.uyari=[]; s.koy=[]; s.kn=[]; s.rs=random.Random(5)
    def p(s,x,y,z): return u.Vector(s.ox+x*100,s.oy+y*100,z)
    def kayit(s,a,ad,kl): a.set_actor_label('KK_'+ad); a.set_folder_path('Karakol/'+kl); s.akt.append(a); return a
    def kutu(s,ad,x0,y0,z0,x1,y1,z1,m,kl='Yapi'):
        a=S.spawn_actor_from_object(s.kup,s.p((x0+x1)/2,(y0+y1)/2,(z0+z1)/2)); a.set_actor_scale3d(u.Vector(x1-x0,y1-y0,(z1-z0)/100)); a.static_mesh_component.set_material(0,m); return s.kayit(a,ad,kl)
    def kur(s):
        s.kup=u.load_asset('/Engine/BasicShapes/Cube')
        s.M=dict(duvar=ornek("MI_KK_Duvar","PaintedPlaster017",Ust=(.34,.33,.25),Alt=(.075,.135,.10),Kir=1.35,Derin=1.0),bodrum=ornek('MI_KK_DuvarBodrum','Concrete034',Ust=(.20,.20,.18),Alt=(.10,.105,.10),Serit=0.,Kir=1.,Boyut=260.),
          fayans=ornek('MI_KK_Fayans','Tiles133A',Ust=(.40,.43,.38),Alt=(.40,.43,.38),Serit=0.,Boyut=160.,Kir=1.,RozC=.8),
          zemin=ornek('MI_KK_Zemin','Tiles138',Ust=(.17,.16,.135),Alt=(.17,.16,.135),Serit=0.,Boyut=200.,Kir=.9,RozC=.75),
          beton=ornek('MI_KK_ZeminBeton','Concrete036',Ust=(.16,.155,.14),Alt=(.16,.155,.14),Serit=0.,Boyut=300.,Kir=1.),
          tavan=ornek('MI_KK_Tavan','Plaster002',Ust=(.23,.225,.19),Alt=(.23,.225,.19),Serit=0.,Boyut=260.,Kir=.9),
          metal=ornek('MI_KK_Metal','Metal032',Ust=(.09,.10,.095),Alt=(.09,.10,.095),Serit=0.,Boyut=90.,Kir=.8),cam=cam())
        s.O={}; s.K={}
        for k,v in s.h['katlar'].items():
            for a,r in v.items(): s.O[a]=r; s.K[a]=k
        for k in s.h['katlar']: s.kat(k)
        s.merdiven('Merdiven A',+1); s.merdiven('Merdiven B',-1); s.dekor(); s.isik(); s.denetle()
        print('aktor',len(s.akt),'uyari',len(s.uyari)); print('\n'.join(s.uyari[:60]))
    def ortak(s,a,b):
        A,B=s.O[a],s.O[b]
        for i in (0,1):
            for c in (A[i],A[i+2]):
                if abs(c-(B[i+2] if c==A[i] else B[i]))<.01:
                    j=1-i; lo,hi=max(A[j],B[j]),min(A[j+2],B[j+2])
                    if hi-lo>.5: return i,c,lo,hi
    def kat(s,k):
        z=Z[k]; R=s.h['katlar'][k]; bod=k=='Bodrum'
        for a,r in R.items():
            mer=a.startswith('Merdiven'); isl=a in ('Tuvalet','Temizlik','Çay ocağı','Soyunma')
            zm=s.M['beton'] if bod or mer or a in ('Garaj','Kanıt deposu') else s.M['zemin']
            x0,y0,x1,y1=r
            if mer and not bod: x0,x1=(x1-1.5,x1) if x0<1 else (x0,x0+1.5)
            s.kutu('Zemin_'+a,x0,y0,z-12,x1,y1,z,zm); 
            if not (mer and bod): s.kutu('Tavan_'+a,r[0],r[1],z+YUK,r[2],r[3],z+YUK+(6 if bod else 12),s.M['tavan'])
        hat={}
        for a,r in R.items():
            for i in (0,1):
                for c in (r[i],r[i+2]): hat.setdefault((i,c),[]).append((r[1-i],r[3-i]))
        ac={}; ad=[a for a in R if a.startswith('K ')]
        for i,a in enumerate(ad):
            for b in ad[i+1:]:
                o=s.ortak(a,b)
                if o: ac.setdefault(o[:2],[]).append((o[2]+KL2,o[3]-KL2,0,YUK))
        for a,b in s.h['kapilar']:
            if s.K[a]!=k: continue
            i,c,lo,hi=s.ortak(a,b); f=KAPIYERI.get((a,b),.5); m=lo+(hi-lo)*f; ac.setdefault((i,c),[]).append((m-.55,m+.55,0,208)); s.kapi(a,b,i,c,m,z)
        for a,b,f,w,z0,z1 in PENCERE:
            if s.K[a]!=k: continue
            i,c,lo,hi=s.ortak(a,b); m=lo+(hi-lo)*f; ac.setdefault((i,c),[]).append((m-w/2,m+w/2,z0*100,z1*100)); s.pencere(a+'_'+b,i,c,m,w,z+z0*100,z+z1*100)
        n=0
        def par(i,c,l,h,z0,z1):
            nonlocal n
            if h-l<.02 or z1-z0<1: return
            n+=1; m=s.M['bodrum'] if bod else s.M['duvar']; q=(c-KL2,l,c+KL2,h) if i==0 else (l,c-KL2,h,c+KL2)
            s.kutu('Duvar_%s_%d'%(k[0],n),q[0],q[1],z+z0,q[2],q[3],z+z1,m)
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
    def kapi(s,a,b,i,c,m,z):
        kl=u.load_asset('/Game/StarterContent/Props/SM_DoorFrame'); f=S.spawn_actor_from_object(kl,s.p(m,c,z-5) if i==1 else s.p(c,m,z-5),u.Rotator(0,0,-90 if i==1 else 0)); f.set_actor_scale3d(u.Vector(.6,1.1,1.0)); f.static_mesh_component.set_material(0,s.M['metal']); s.kayit(f,'Cerceve_%s_%s'%(a,b),'Kapi')
        d=S.spawn_actor_from_class(s.kapisinif(),s.p(m,c,z)+u.Vector(-52,-1,0) if i==1 else s.p(c,m,z)+u.Vector(.6,-52,0),u.Rotator(0,0,0 if i==1 else 90)); d.set_actor_scale3d(u.Vector(.45,.4,.38)); s.kayit(d,'Kapi_%s_%s'%(a,b),'Kapi')
        s.kn.append((z,)+((m-.55,c-.95,m+.55,c+.95) if i==1 else (c-.95,m-.55,c+.95,m+.55))+(a+'/'+b,))
    def kapisinif(s):
        if not hasattr(s,'_k'): s._k=next(a for a in S.get_all_level_actors() if a.get_class().get_name()=='bp_kap\u0131_C').get_class()
        return s._k
    def pencere(s,ad,i,c,m,w,z0,z1):
        q=lambda l,h,d:(l,c-d,h,c+d) if i==1 else (c-d,l,c+d,h)
        def k(n,l,h,d,a,b,mt): r=q(l,h,d); s.kutu('Pencere_%s_%s'%(ad,n),r[0],r[1],a,r[2],r[3],b,mt,'Pencere')
        mt=s.M['metal']; k('cam',m-w/2,m+w/2,.008,z0,z1,s.M['cam']); k('a',m-w/2,m+w/2,.09,z0,z0+5,mt); k('u',m-w/2,m+w/2,.09,z1-5,z1,mt)
        n=max(2,round(w/1.0)); 
        for j in range(n+1): x=m-w/2+w*j/n; x=min(max(x,m-w/2+.025),m+w/2-.025); k('d%d'%j,x-.025,x+.025,.05,z0,z1,mt)
    def merdiven(s,oda,yon):
        x0,y0,x1,y1=s.O[oda]; z=Z['Bodrum']; X=(lambda q:x1-q) if yon>0 else (lambda q:x0+q); mt=s.M['beton']; N=8; B=292/16
        def k(n,a,b,v0,v1,za,zb,m=mt): s.kutu('%s_%s'%(oda,n),min(X(a),X(b)),v0,za,max(X(a),X(b)),v1,zb,m,'Merdiven')
        for i in range(N):
            k('b1_%d'%i,1.5+.3*i,1.8+.3*i,y0,y0+2.9,z,z+B*(i+1)); k('b2_%d'%i,3.9-.3*(i+1),3.9-.3*i,y0+3.1,y1,max(z,z+146+B*(i+1)-50),z+146+B*(i+1))
        k('sahan',3.9,6,y0,y1,z+126,z+146); k('orta',1.5,3.9,y0+2.9,y0+3.1,z,z+292+95,s.M['bodrum'])
        k('kork_u',1.5,1.56,y0,y0+2.9,z+292+92,z+292+98,s.M['metal'])
        for i in range(13): v=y0+.12+i*.22; k('kork_%d'%i,1.51,1.55,v,v+.03,z+292,z+292+92,s.M['metal'])
    # --- esya: on yuz -Y. duvar: K(y0) G(y1) B(x0) D(x1)
    def mesh(s,y): return u.load_asset(y if y.startswith('/') else G+y)
    def _yer(s,oda,ad,me,yaw,ol,cx,cy,zt,ust,serbest=False):
        a=S.spawn_actor_from_object(me,u.Vector(0,0,0),u.Rotator(0,0,yaw)); a.set_actor_scale3d(u.Vector(*ol) if isinstance(ol,tuple) else u.Vector(ol,ol,ol)); o,e=a.get_actor_bounds(False)
        c=s.p(cx,cy,0); a.set_actor_location(u.Vector(c.x-o.x,c.y-o.y,zt-(o.z-e.z)),False,False); s.kayit(a,oda+'_'+ad,'Esya/'+oda)
        s.koy.append((oda,a.get_actor_label(),cx-e.x/100,cy-e.y/100,cx+e.x/100,cy+e.y/100,zt,zt+e.z*2,ust or serbest)); s.sonust=(cx,cy,zt+e.z*2); return a
    def dv(s,oda,d,t,y,ol=1.,z=0.,ek=0.,yaw=0.,bos=.02,serbest=False):
        me=s.mesh(y); yw={'K':180,'G':0,'B':90,'D':-90}[d]+yaw; r=s.O[oda]
        a=S.spawn_actor_from_object(me,u.Vector(0,0,0),u.Rotator(0,0,yw)); a.set_actor_scale3d(u.Vector(*ol) if isinstance(ol,tuple) else u.Vector(ol,ol,ol)); _,e=a.get_actor_bounds(False); S.destroy_actor(a); ex,ey=e.x/100,e.y/100; g=KL2+bos+ek
        cx,cy=(r[0]+(r[2]-r[0])*t,(r[1]+g+ey) if d=='K' else r[3]-g-ey) if d in 'KG' else ((r[0]+g+ex) if d=='B' else r[2]-g-ex,r[1]+(r[3]-r[1])*t)
        return s._yer(oda,y.split('/')[-1],me,yw,ol,cx,cy,Z[s.K[oda]]+z,z>90,serbest)
    def ort(s,oda,fx,fy,y,yaw=0.,ol=1.,z=0.,serbest=False): r=s.O[oda]; return s._yer(oda,y.split('/')[-1],s.mesh(y),yaw,ol,r[0]+(r[2]-r[0])*fx,r[1]+(r[3]-r[1])*fy,Z[s.K[oda]]+z,z>90,serbest)
    def ust(s,y,dx=0.,dy=0.,yaw=0.,ol=1.,t=None): x,yy,z=t or s.sonust; k=s.sonust; oda=s.koy[-1][0]; a=s._yer(oda,y.split('/')[-1],s.mesh(y),yaw,ol,x+dx,yy+dy,z,True); s.sonust=k if t is None else s.sonust; return a
    def masa(s,oda,fx,fy,yaw,san=True):
        s.ort(oda,fx,fy,'G_MasaDemir',yaw,(1.35,1.2,1)); t=s.sonust; c,q=math.cos(math.radians(yaw)),math.sin(math.radians(yaw)); R=lambda a,b:(a*c-b*q,a*q+b*c)
        s.ust('G_CRT',*R(-.32,.08),yaw=yaw+s.rs.uniform(-12,12)); s.ust('G_Klasorler',*R(.45,.08),yaw=yaw); 
        if s.rs.random()<.6: s.ust('G_Telefon',*R(.12,-.05),yaw=yaw+15)
        if san: dx,dy=R(.1,-.85); r=s.O[oda]; s._yer(oda,'sandalye',s.mesh(s.sandalye),yaw+s.rs.uniform(120,230),.36,t[0]+dx,t[1]+dy,Z[s.K[oda]],False)
    def hucre(s,oda,yb,xs,bos):
        r=s.O[oda]; bar='/Game/Dungeon/Meshes/Props/SM_Bars'; z=Z[s.K[oda]]
        def ray(x0,y0,x1,y1):
            L=math.hypot(x1-x0,y1-y0); a=s._yer(oda,'Parmaklik',s.mesh(bar),0 if abs(y1-y0)<.01 else 90,(L/2.33,1.2,1.165),(x0+x1)/2,(y0+y1)/2,z,False,True)
        X=[r[0]+KL2]+xs+[r[2]-KL2]
        for x in xs: ray(x,yb,x,r[3]-KL2)
        for i in range(len(X)-1):
            a,b=X[i],X[i+1]; ray(a,yb,b-1.1,yb); 
            if i in bos: ray(b-1.95,yb-.04,b-1.0,yb-.04)                           # kayar kapi acik
            else: ray(b-1.1,yb,b,yb)
            s._yer(oda,'Yatak',s.mesh('/Game/Dungeon/Meshes/Props/SM_Dungeon_bed'),0,1.15,a+.5,r[3]-1.1,z+35 if False else z,False,True)
    def dekor(s):
        F='/Game/Fishermans_Cabin/'; R=u.AssetRegistryHelpers.get_asset_registry(); tum={str(x.asset_name):str(x.package_name) for q in ('/Game/Fab','/Game/Fishermans_Cabin') for x in R.get_assets(u.ARFilter(package_paths=[q],recursive_paths=True,class_paths=[u.TopLevelAssetPath('/Script/Engine','StaticMesh')]))}
        s.sandalye=tum['office_chair']; klo=tum['toilet']; ts=tum['old_wooden_chair']; kapi=tum['Door_Demir']; kar=tum['SM_Cardboard_Boxes_03']; fic=tum['SM_Barrel_01']; raf=tum['SM_Shelf_Tall_01']; bank='/Game/Dungeon/Meshes/Props/SM_Dungeon_bench'
        D,O,T=s.dv,s.ort,s.ust
        D('Giriş','K',.5,kapi,(.48,.4,.4)); D('Giriş','K',.16,bank); D('Giriş','K',.84,bank); D('Giriş','B',.2,'G_Pano',z=130); D('Giriş','K',.3,'G_Poster',z=140); D('Giriş','K',.7,'G_PosterKucuk',z=145); D('Giriş','G',.12,'G_Dolap')
        for q in (.2,.75): D('Bekleme','K',q,bank)
        O('Bekleme',.5,.8,bank)
        D('Bekleme','B',.5,'G_Pano',z=125); D('Bekleme','B',.25,'G_Poster',z=135); O('Bekleme',.55,.5,ts,35,2.4)
        s.masa('Müracaat',.3,.3,90); D('Müracaat','K',.75,'G_Dolap'); D('Müracaat','K',.55,'G_Dolap'); D('Müracaat','D',.6,'G_Raf'); D('Müracaat','D',.3,'G_Pano',z=130)
        for fx,fy,yw in ((.2,.3,0),(.5,.3,0),(.8,.3,0),(.35,.62,180),(.65,.62,180)): s.masa('Memur odası',fx,fy,yw)
        for q in (.1,.17,.24,.31): D('Memur odası','K',q,'G_Dolap')
        D('Memur odası','K',.6,'G_Pano',z=130); D('Memur odası','B',.3,'G_Raf'); D('Memur odası','D',.85,'G_KutuBuyuk')
        D('Çay ocağı','K',.3,'/Game/MutfakKit/K_AltKapi90' if EL.does_asset_exist('/Game/MutfakKit/K_AltKapi90') else 'G_MasaDemir'); O('Çay ocağı',.55,.5,'G_MasaDemir'); O('Çay ocağı',.55,.38,ts,0,2.4); O('Çay ocağı',.55,.62,ts,180,2.4); D('Çay ocağı','D',.3,'G_Dolap'); D('Çay ocağı','D',.75,'G_Raf')
        D('Kamera odası','D',.5,'G_Konsol200',yaw=0); T('G_LCD',0,-.55,-90); T('G_LCD',0,.1,-90); T('G_CRT',0,.65,-90); D('Kamera odası','D',.5,'G_EkranDuvar',z=150); O('Kamera odası',.62,.5,s.sandalye,60,.36); D('Kamera odası','B',.5,'G_Raf'); D('Kamera odası','B',.75,'G_PCKule')
        O('Sorgu odası',.45,.5,'G_MasaDemir',90,(1.3,1.3,1)); T('G_Kaset',0,.2); O('Sorgu odası',.2,.5,ts,90,2.4); O('Sorgu odası',.7,.45,ts,-70,2.4); D('Sorgu odası','G',.5,'G_Dolap')
        D('Gözlem','B',.4,'G_MasaDemir'); T('G_Kaset',0,.3); T('G_Klasorler',0,-.3,90); O('Gözlem',.6,.42,'G_Tabure'); D('Gözlem','K',.7,'G_Raf')
        for q in (.14,.36,.58): D('Kanıt deposu','K',q,'G_KafesDolap'); 
        D('Kanıt deposu','B',.55,'G_KafesDolap'); D('Kanıt deposu','B',.8,'G_KutuBuyuk'); T('G_Kutu'); O('Kanıt deposu',.45,.5,'G_MasaDemir'); T('G_Kutu',.2); T('G_Kaset',-.3); D('Kanıt deposu','G',.88,'G_Raf')
        for q in (.3,.6): D('Tuvalet','B',q,klo,.17)
        D('Tuvalet','K',.75,'/Game/MutfakKit/K_AltEvye90' if EL.does_asset_exist('/Game/MutfakKit/K_AltEvye90') else 'G_MasaDemir')
        D('Temizlik','B',.3,raf); D('Temizlik','B',.6,'G_Raf'); O('Temizlik',.75,.85,fic); D('Temizlik','G',.3,'G_Vantilator')
        s.hucre('Nezarethane',22.3,[9.35,12.65],[1]); O('Nezarethane',.8,.2,'G_MasaDemir',0); T('G_Telefon',.2); D('Nezarethane','K',.12,'G_Dolap'); O('Nezarethane',.88,.33,ts,150,2.4)
        for q in (.1,.2,.3,.4,.5,.6,.7,.8,.9): D('Soyunma','G',q,'G_Dolap')
        for q in (.15,.25,.35): D('Soyunma','B',q,'G_Dolap')
        O('Soyunma',.45,.5,bank,0,1.1); O('Soyunma',.45,.68,bank,0,1.1)
        for q in (.1,.24,.38,.52,.66,.8): D('Silah odası','G',q,'G_KafesDolap')
        D('Silah odası','D',.45,'G_KafesDolap'); D('Silah odası','D',.65,'G_KafesDolap'); O('Silah odası',.5,.5,'G_MasaDemir',0,(1.6,1.3,1)); T('G_Kutu',.3); T('G_Kutu',-.4,.05,20)
        for q in (.15,.35): D('Garaj','D',q,raf)
        for x,y in ((.75,.85),(.6,.88),(.8,.72)): O('Garaj',x,y,fic,s.rs.uniform(0,90))
        D('Garaj','G',.2,'G_KutuBuyuk'); T('G_Kutu',0,0,12); D('Garaj','D',.55,kapi,(1.1,.4,.44))
        for x,y in ((.15,.2),(.3,.2),(.15,.38)): O('Kazan dairesi',x,y,fic,s.rs.uniform(0,90),1.2)
        s.kazan(); D('Kazan dairesi','K',.55,raf); D('Kazan dairesi','K',.72,'G_Raf')
        s.jen(); D('Jeneratör','K',.2,'G_Dolap'); D('Jeneratör','K',.75,'G_KafesDolap')
        for fx in (.3,.7):
            for fy in (.42,.58): O('Giriş',fx,fy,bank,0,1.15)
        for fx in (.30,.70):
            r=s.O['Giriş']; x=r[0]+(r[2]-r[0])*fx; y=r[1]+(r[3]-r[1])*.5; s.kutu('Sutun_%d'%(fx*100),x-.2,y-.2,Z['Zemin kat'],x+.2,y+.2,Z['Zemin kat']+YUK,s.M['duvar'],'Yapi')
        for q in (.12,.26,.4,.6,.75,.9): D('Depo','K',q,raf if s.rs.random()<.5 else 'G_Raf')
        for x,y in ((.28,.5),(.42,.6),(.66,.45),(.8,.55)): O('Depo',x,y,'G_KutuBuyuk',s.rs.uniform(0,90)); T(kar,0,0,s.rs.uniform(0,90))
        s.hucre('Eski hücreler',16.9,[9.35,12.65],[0,2]); D('Eski hücreler','B',.2,ts,2.4)
        for sat in (.32,.68,.84):
            for q in (.16,.3,.44,.72,.86): O('Arşiv',q,sat,'G_Raf',0 if q<.6 else 180)
        D('Arşiv','G',.3,'G_KutuBuyuk'); D('Arşiv','G',.7,'G_KutuBuyuk'); O('Arşiv',.12,.1,'G_KutuBuyuk',10)
        O('Kapatılan dosya',.5,.45,'G_MasaDemir',0,(1.4,1.3,1)); T('G_Klasorler',.3); T('G_Kaset',-.2); O('Kapatılan dosya',.5,.58,ts,0,2.4); 
        for q in (.2,.42,.64,.84): D('Kapatılan dosya','K' if q<.5 else 'D',q,'G_Pano',z=115)
        for q in (.15,.3,.5,.7,.85): D('Kapatılan dosya','G',q,'G_Poster' if q!=.5 else 'G_PosterKucuk',z=s.rs.uniform(110,160))
        for a,n in (('K Kuzey',4),('K Güney',4)):
            for i in range(n): D(a,'G' if a=='K Kuzey' and i%2 else 'K',(.06,.93,.44,.97)[i] if a=='K Kuzey' else (.52,.04,.7,.96)[i],('G_Poster','G_YasakLevha','G_PosterKucuk','G_Poster')[i],z=145)
        D('K Kuzey','D',.7,bank) if False else None
        for a in ('K Kuzey','K Güney','K Bodrum'):                                 # tavan borulari
            r=s.O[a]; z=Z[s.K[a]]+YUK
            for dy,d in ((.28,.05),(.42,.03)):
                b=S.spawn_actor_from_object(u.load_asset('/Engine/BasicShapes/Cylinder'),s.p((r[0]+r[2])/2,r[1]+dy,z-14),u.Rotator(90,0,0)); b.set_actor_scale3d(u.Vector(d*2,d*2,r[2]-r[0]-.3)); b.static_mesh_component.set_material(0,s.M['metal']); s.kayit(b,'Boru_'+a,'Yapi')
    def kazan(s):
        z=Z['Bodrum']; cy=u.load_asset('/Engine/BasicShapes/Cylinder')
        for x,y,d,h in ((8.6,8.6,1.5,2.0),(10.6,8.9,1.1,1.8)):
            a=S.spawn_actor_from_object(cy,s.p(x,y,z+h*50)); a.set_actor_scale3d(u.Vector(d,d,h)); a.static_mesh_component.set_material(0,s.M['metal']); s.kayit(a,'Kazan','Esya/Kazan dairesi'); s.koy.append(('Kazan dairesi','Kazan',x-d/2,y-d/2,x+d/2,y+d/2,z,z+h*100,False))
            b=S.spawn_actor_from_object(cy,s.p(x,y,z+(h*100+YUK)/2)); b.set_actor_scale3d(u.Vector(.2,.2,(YUK-h*100)/100)); b.static_mesh_component.set_material(0,s.M['metal']); s.kayit(b,'Kazan_boru','Esya/Kazan dairesi')
    def jen(s):
        z=Z['Bodrum']; s.kutu('Jen_govde',16.6,5.2,z+12,19.2,6.4,z+125,s.M['metal'],'Esya/Jeneratör'); s.kutu('Jen_kaide',16.4,5.0,z,19.4,6.6,z+12,s.M['beton'],'Esya/Jeneratör'); s.kutu('Jen_pano',19.3,5.5,z+12,19.7,6.1,z+160,s.M['metal'],'Esya/Jeneratör'); s.koy.append(('Jeneratör','Jen',16.4,5.0,19.7,6.6,z,z+160,False))
    def isik(s):
        fl=s.mesh('G_FlorLamba'); say=0
        def lamba(oda,x,y,yaw,g,renk,golge=False,sonuk=False):
            z=Z[s.K[oda]]+YUK; a=S.spawn_actor_from_object(fl,u.Vector(0,0,0),u.Rotator(0,0,yaw)); o,e=a.get_actor_bounds(False); c=s.p(x,y,0); a.set_actor_location(u.Vector(c.x-o.x,c.y-o.y,z-(o.z+e.z)),False,False); s.kayit(a,'Lamba_'+oda,'Isik')
            if sonuk: return
            l=S.spawn_actor_from_class(u.PointLight,s.p(x,y,z-28)); q=l.point_light_component; q.set_mobility(u.ComponentMobility.MOVABLE); q.set_editor_property('intensity_units',u.LightUnits.CANDELAS); q.set_intensity(g); q.set_attenuation_radius(850); q.set_light_color(u.LinearColor(*renk,1)); q.set_cast_shadows(golge); q.set_editor_property('source_length',100.0); q.set_editor_property('source_radius',5.0); q.set_editor_property('max_draw_distance',3500.0); q.set_editor_property('max_distance_fade_range',500.0); s.kayit(l,'Isik_'+oda,'Isik')
        soguk=(.80,1.0,.90); sari=(1.0,.70,.38); kir=(1.0,.12,.06)
        for oda,L in {'K Kuzey':((.12,1,0),(.38,1,1),(.64,0,0),(.9,1,1)),'K Güney':((.1,1,1),(.36,0,0),(.62,1,0),(.9,1,1)),'K Bodrum':((.12,1,1),(.5,0,0),(.86,1,1))}.items():
            r=s.O[oda]
            for f,ac,gg in L: lamba(oda,r[0]+(r[2]-r[0])*f,(r[1]+r[3])/2,0,s.g*(.8 if oda!='K Bodrum' else .55),soguk,bool(gg),not ac)
        for oda in s.O:
            if oda.startswith('K ') : continue
            r=s.O[oda]; c=(r[0]+r[2])/2,(r[1]+r[3])/2; bod=s.K[oda]=='Bodrum'
            sn=oda in ('Temizlik','Depo','Gözlem','Merdiven A alt'); rk=sari if oda in ('Çay ocağı','Sorgu odası','Kapatılan dosya','Kazan dairesi') else kir if oda in ('Silah odası','Jeneratör') else soguk
            if oda in ('Merdiven A','Merdiven B'): c=(r[2]-.8 if r[0]<1 else r[0]+.8,c[1])
            if oda=='Merdiven B alt': c=(r[0]+.75,c[1])
            if oda.endswith(' alt'): 
                if not sn: lamba(oda,c[0],c[1],90,s.g*.5,soguk) 
                continue
            lamba(oda,c[0],c[1],0,s.g*(.55 if bod else .7),rk,oda in ('Giriş','Memur odası','Nezarethane','Eski hücreler','Garaj'),sn)
    g=650.0
    def denetle(s):
        for i,(oda,ad,x0,y0,x1,y1,z0,z1,serb) in enumerate(s.koy):
            r=s.O[oda]
            if x0<r[0]+.03 or y0<r[1]+.03 or x1>r[2]-.03 or y1>r[3]-.03: s.uyari.append('odadan tasiyor %s'%ad)
            zt=Z[s.K[oda]]
            if z1>zt+YUK: s.uyari.append('tavani asiyor %s'%ad)
            if z0-zt<150:
                for kz,a0,b0,a1,b1,k in s.kn:
                    if kz==zt and min(x1,a1)-max(x0,a0)>.02 and min(y1,b1)-max(y0,b0)>.02: s.uyari.append('kapi onu kapali %s <- %s'%(k,ad))
            for q in s.koy[i+1:]:
                if q[0]==oda and not serb and not q[8] and min(x1,q[4])-max(x0,q[2])>.03 and min(y1,q[5])-max(y0,q[3])>.03 and min(z1,q[7])-max(z0,q[6])>3: s.uyari.append('ic ice %s / %s'%(ad,q[1]))
    def sil(s):
        n=0
        for a in S.get_all_level_actors():
            if a.get_actor_label().startswith('KK_'): S.destroy_actor(a); n+=1
        print('silindi',n)
