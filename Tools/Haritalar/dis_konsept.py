# Dis gorunum konsepti (31.12). dis.py exec edildikten SONRA exec edilir; dis(ad) her haritaya ayri cephe, cati, pencere, cit, cevre ve ufuk kurar.
_Q=ML; _EL=EL;   # harita_yap.py'nin ertelemeli surumleri (kayit/guncelleme GPU'yu kilitliyordu)
_AT=u.AssetToolsHelpers.get_asset_tools(); _km={}
SEK='/Game/StarterContent/Shapes/'; DM='/Game/Mahzen/DisMekan/'; TT='/Game/Fishermans_Cabin/Textures/Tiling_Textures/'; TAS='/Game/Duvar/Tas/'
def _k_mat(ad,kod,sk,vk=(),tx=(),isik=False,cift=False):
    """Custom dugumlu malzeme: cikis taban rengi (isik=True ise yalniz isima), Rough, Nor, Is"""
    y=KL+'/'+ad
    if _EL.does_asset_exist(y): return u.load_asset(y)
    m=_AT.create_asset(ad,KL,u.Material,u.MaterialFactoryNew()); m.set_editor_property('two_sided',cift)
    if isik: m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    else: m.set_editor_property('tangent_space_normal',False)
    c=_Q.create_material_expression(m,u.MaterialExpressionCustom,-300,0); G=[]; B=[]
    def ek(n,e): i=u.CustomInput(); i.set_editor_property('input_name',n); G.append(i); B.append((n,e))
    ek('P',_Q.create_material_expression(m,u.MaterialExpressionWorldPosition,-900,0)); ek('N',_Q.create_material_expression(m,u.MaterialExpressionVertexNormalWS,-900,100)); ek('K',_Q.create_material_expression(m,u.MaterialExpressionObjectPositionWS,-900,200))
    for n,t in tx:
        e=_Q.create_material_expression(m,u.MaterialExpressionTextureObjectParameter,-900,300+len(B)*90); a=u.load_asset(t); e.set_editor_property('parameter_name',n); e.set_editor_property('texture',a)
        e.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_NORMAL if 'NORMALMAP' in str(a.get_editor_property('compression_settings')) else u.MaterialSamplerType.SAMPLERTYPE_COLOR); ek(n,e)
    for n,v in sk: e=_Q.create_material_expression(m,u.MaterialExpressionScalarParameter,-900,300+len(B)*90); e.set_editor_property('parameter_name',n); e.set_editor_property('default_value',v); ek(n,e)
    for n,v in vk: e=_Q.create_material_expression(m,u.MaterialExpressionVectorParameter,-900,300+len(B)*90); e.set_editor_property('parameter_name',n); e.set_editor_property('default_value',u.LinearColor(*v,1)); ek(n,e)
    c.set_editor_property('inputs',G); c.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3); c.set_editor_property('code',kod)
    if not isik:
        o=[]
        for n,t in (('Rough',u.CustomMaterialOutputType.CMOT_FLOAT1),('Nor',u.CustomMaterialOutputType.CMOT_FLOAT3),('Is',u.CustomMaterialOutputType.CMOT_FLOAT3)): q=u.CustomOutput(); q.set_editor_property('output_name',n); q.set_editor_property('output_type',t); o.append(q)
        c.set_editor_property('additional_outputs',o)
    for n,e in B:
        if not _Q.connect_material_expressions(e,'',c,n): print('KONSEPT baglanmadi',ad,n)
    MP=u.MaterialProperty
    if isik: _Q.connect_material_property(c,'',MP.MP_EMISSIVE_COLOR)
    else:
        for n,p in (('',MP.MP_BASE_COLOR),('Rough',MP.MP_ROUGHNESS),('Nor',MP.MP_NORMAL),('Is',MP.MP_EMISSIVE_COLOR)): _Q.connect_material_property(c,n,p)
    _Q.recompile_material(m); _EL.save_asset(y); return m
def _k_ornek(ad,ana,tx={},**k):
    if ad in _km: return _km[ad]
    y=KL+'/'+ad; mi=u.load_asset(y) if _EL.does_asset_exist(y) else _AT.create_asset(ad,KL,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    _Q.set_material_instance_parent(mi,ana)
    for n,t in tx.items():
        a=u.load_asset(t)
        _Q.set_material_instance_texture_parameter_value(mi,n,a) if a else 0
        if not a or u.MaterialEditingLibrary.get_material_instance_texture_parameter_value(mi,n)!=a: print('KONSEPT doku yok',ad,t)
    for n,v in k.items(): _Q.set_material_instance_vector_parameter_value(mi,n,u.LinearColor(*v,1)) if isinstance(v,tuple) else _Q.set_material_instance_scalar_parameter_value(mi,n,v)
    _Q.update_material_instance(mi); _EL.save_asset(y); _km[ad]=mi; return mi
_DOKU='''float3 n=normalize(N),a=abs(n); float2 q; float3 T,B;
if(a.x>a.y&&a.x>a.z){q=P.yz;T=float3(0,1,0);B=float3(0,0,1);} else if(a.y>a.z*.62){q=P.xz;T=float3(1,0,0);B=float3(0,0,1);} else {q=P.xy;T=float3(1,0,0);B=float3(0,1,0);}
q.y=-q.y; q/=Boyut; if(Don>.5){q=q.yx; float3 t=T;T=B;B=t;}
float3 c=Texture2DSample(Renk,RenkSampler,q).rgb; float2 s=Texture2DSample(Normal,NormalSampler,q).xy*2-1; s.y*=Yon;
float l=dot(c,float3(.3,.59,.11)); c=lerp(c,l.xxx,Solgun)*Ton;
float w=sin(P.x*.011+sin(P.z*.017)*2)*sin(P.y*.013+sin(P.z*.009+P.x*.004)*2)*.5+.5; float ak=sin((P.x+P.y)*.09+sin(P.z*.01)*1.5)*sin((P.x+P.y)*.031)*.5+.5;
c*=lerp(1,.35+.65*w*(.55+.45*ak),Kir); c=lerp(c,float3(.075,.034,.016)*(.5+l*2),Pas*smoothstep(.45,.8,w*ak*1.6+l*.2));
float3 nn=normalize(n+(T*s.x-B*s.y)*Derin); Rough=saturate(RozC+(.5-l)*.25);
if(Kar>0){float k=saturate((n.z-.22)*5)*saturate(Kar*1.5-.5+(w-.4)*.5); c=lerp(c,float3(.34,.38,.45),k); nn=normalize(lerp(nn,n+float3(sin(P.y*.05+w*4),sin(P.x*.06),0)*.06,k)); Rough=lerp(Rough,.85,k);}
Nor=nn; Is=0; return c;'''
def K_DOKU(): return _k_mat('M_KK_DisDoku',_DOKU,(('Boyut',300.),('Don',0.),('RozC',.85),('Derin',1.),('Kir',.6),('Pas',0.),('Kar',0.),('Solgun',.2),('Yon',1.)),(('Ton',(1.,1.,1.)),),(('Renk',TAS+'BrickWall005/T_BrickWall005_diff'),('Normal',TAS+'BrickWall005/T_BrickWall005_nor_gl')))
def _doku(ad,r,n,**k): return _k_ornek('MI_KK_K_'+ad,K_DOKU(),{'Renk':r,'Normal':n},**k)
def K_TUGLA(): return _doku('Tugla',TAS+'BrickWall005/T_BrickWall005_diff',TAS+'BrickWall005/T_BrickWall005_nor_gl',Boyut=135.,Ton=(.60,.37,.29),Kir=.55,Solgun=.38,Derin=1.1)
def K_TUGLAK(): return _doku('TuglaKoyu',TAS+'BrickWall08/T_BrickWall08_diff',TAS+'BrickWall08/T_BrickWall08_nor_gl',Boyut=170.,Ton=(.50,.40,.33),Kir=.7,Solgun=.3,Derin=1.2)
def K_SAC(): return _doku('Sac',TT+'Currgated_Roof/T_Corrugated_Metal_Roof_D',TT+'Currgated_Roof/T_Corrugated_Metal_Roof_N',Boyut=240.,Ton=(.50,.52,.46),Kir=.85,Pas=1.,RozC=.6,Derin=1.3,Solgun=.5)
def K_SACP(): return _doku('SacPas',TT+'Currgated_Roof/T_Corrugated_Metal_Roof_D',TT+'Currgated_Roof/T_Corrugated_Metal_Roof_N',Boyut=240.,Ton=(.42,.25,.16),Kir=.8,Pas=1.,RozC=.75,Derin=1.3,Solgun=.2)
def K_ARDUVAZ(): return _doku('Arduvaz',DM+'Doku/T_roof_slates_02_diff_1k',DM+'Doku/T_roof_slates_02_nor_dx_1k',Boyut=260.,Ton=(.42,.42,.46),Yon=-1.,Kir=.6)
def K_KARCATI(): return _doku('KarCati',DM+'Doku/T_roof_slates_02_diff_1k',DM+'Doku/T_roof_slates_02_nor_dx_1k',Boyut=260.,Ton=(.30,.27,.27),Yon=-1.,Kir=.5,Kar=1.)
def K_TAS(kar=0.): return _doku('Tas'+('Kar' if kar else ''),DM+'Doku/T_old_stone_wall_diff_1k',DM+'Doku/T_old_stone_wall_nor_dx_1k',Boyut=300.,Ton=(.50,.46,.42),Yon=-1.,Kir=.7,Kar=kar,Derin=1.3)
def K_KERESTE(): return _doku('Kereste',DM+'Doku/T_weathered_brown_planks_diff_1k',DM+'Doku/T_weathered_brown_planks_nor_dx_1k',Boyut=170.,Ton=(.26,.17,.12),Yon=-1.,Kir=.6)
def _boya(ad,r,**k): return _dm.setdefault('b'+ad,ornek('MI_KK_K_'+ad,'PaintedPlaster015',Ust=r,Alt=r,**{**dict(Serit=0.,Boya=.8,Boyut=240.,Kir=.9,RozC=.8,Derin=.6),**k}))
def _isil(ad,r,g): return _k_ornek('MI_KK_K_Isil'+ad,u.load_asset(DM+'Materyal/M_DM_Duz'),Ton=tuple(x*.2 for x in r),Isima=tuple(x*g for x in r))
# --- ufuk: her haritanin kendi silueti ---
_UFUK='''#define H1(n) frac(sin((n)*12.9898+4.1)*43758.5453)
float3 d=normalize(P-K); float el=asin(clamp(d.z,-1,1)); float2 c=normalize(d.xy+1e-5); float az=atan2(d.y,d.x)/6.2831853+.5;
float h=saturate(d.z*1.3+.05); float3 o=lerp(Ufuk,Tepe,pow(h,.55)); float2 q=d.xy/(d.z+.22)*2.1; float n=0,g=.5;
for(int i=0;i<4;i++){n+=g*(sin(q.x*1.7+sin(q.y*1.3+i*2.1)*1.4)*sin(q.y*1.9+sin(q.x*1.1-i)*1.2)*.5+.5); q=q*2.03+3.7; g*=.5;}
float bu=smoothstep(.35,.75,n); o*=.45+bu; int t=(int)(Tur+.5);
float r=0,m=.5; float2 z=c*3; for(int j=0;j<6;j++){r+=m*(1-abs(sin(z.x*1.31+j*1.7)*cos(z.y*1.73-j))); z=float2(z.x*1.9+z.y*.6,z.y*1.9-z.x*.6)+1.3; m*=.52;}
if(t==1){ // sehir
 for(int k=0;k<2;k++){float N1=k==0?96:58; float id=floor(az*N1)+k*131; float bh=(k==0?.13:.07)+.17*H1(id)*H1(id+7); if(el<bh){float3 b=k==0?float3(.085,.075,.08):float3(.028,.027,.032);
  float2 w=float2(frac(az*N1)*6,el*(k==0?85:58)); float2 f=frac(w); float l=H1(floor(w.x)+floor(w.y)*17+id*3.7); if(f.x>.28&&f.x<.72&&f.y>.3&&f.y<.75) b=l>.93?float3(1.0,.62,.28)*(.35+.5*H1(l*91)):b*.45; o=b;}}}
else if(t==2){ // issiz sanayi: alcak tepeler, bacalar, direkler
 float bh=.055+.05*r; for(int k=0;k<6;k++){float a0=H1(k*3+1); float da=abs(az-a0); da=min(da,1-da); float hh=.17+.13*H1(k+20); float ge=.0028+.0016*(1-el/hh); if(da<ge&&el<hh) {o=float3(.035,.034,.026); if(frac(el*26)<.18) o*=1.8; if(el>hh-.008) o=float3(1.4,.10,.04);} float2 du=float2((az-a0)*18-(el-hh)*1.4,(el-hh)*5); if(el>hh) o+=float3(.10,.10,.07)*smoothstep(.55,0,abs(du.x+sin(el*30+k)*.09))*exp(-du.y*1.6)*.6;}
 if(el<bh) o=float3(.030,.030,.021);}
else if(t==3){ // sik orman
 for(int k=0;k<3;k++){float N1=k==0?170:k==1?120:76; float s=az*N1+k*.37; float id=floor(s); float x=abs(frac(s)-.5)*2; float bh=(k==0?.21:k==1?.155:.10)+.10*H1(id+k*57); float dis=.86+.14*sin(el*(170+k*40)+id); if(el<bh*(1-x*.62*dis)) o=k==0?float3(.050,.062,.075):k==1?float3(.027,.034,.042):float3(.012,.015,.018);}}
else if(t==4){ // karli daglar
 for(int k=0;k<2;k++){float2 v=c*(k==0?2.3:3.7)+k*5; float s=0,m2=.5; for(int j=0;j<7;j++){s+=m2*(1-abs(sin(v.x*1.27+j*2.3+sin(v.y))*cos(v.y*1.61-j*1.1))); v=float2(v.x*1.8+v.y*.7,v.y*1.8-v.x*.7)+2.1; m2*=.5;}
  float bh=(k==0?.13:.02)+(k==0?.30:.20)*s*s; if(el<bh){float y=saturate(el/bh); float2 g2=c*(k==0?7:10)+float2(el*11,-el*8)+k*3; float e2=0,m3=.5; for(int j2=0;j2<6;j2++){e2+=m3*(1-abs(sin(g2.x*1.37+sin(g2.y*.8+j2*1.9)*1.6)*cos(g2.y*1.21-j2*.7+sin(g2.x*.6)*1.3))); g2=float2(g2.x*1.7+g2.y*.9,g2.y*1.7-g2.x*.9)+1.7; m3*=.55;} float kaya=smoothstep(.50,.78,e2-(y-.5)*.35); o=lerp(float3(.46,.58,.80),float3(.09,.12,.18),kaya)*(k==0?.42+.35*y:.25+.35*y);}}}
if(t>=3&&t<5&&el>.3){float2 s=float2(az*420,el*130); float2 id=floor(s); float p=H1(id.x*1.7+id.y*61.3); float2 f=frac(s)-.5; if(p>.985) o+=smoothstep(.22,0,length(f))*(1-bu)*1.6;}
float ay=dot(d,normalize(AyYon)); if(el>.12&&AyG>0) o+=float3(.85,.95,1.1)*(smoothstep(.9990,.9993,ay)*AyG*(.35+.65*(1-bu))+pow(saturate(ay),160)*.35);
return o*Guc;'''
UFUK={'Karakol':dict(Tur=1.,Ufuk=(.95,.62,.40),Tepe=(.06,.08,.15),AyG=0.),'Mezbaha':dict(Guc=80.,Tur=2.,Ufuk=(.66,.72,.42),Tepe=(.06,.085,.08),AyG=0.),'YatiliOkul':dict(Guc=95.,Tur=3.,Ufuk=(.42,.62,.92),Tepe=(.035,.06,.13),AyG=2.2,AyYon=(.35,-.80,.62)),'Otel':dict(Guc=170.,Tur=4.,Ufuk=(.62,.82,1.15),Tepe=(.045,.075,.17),AyG=2.4,AyYon=(-.55,-.72,.80))}
def K_GOK(ad):
    a=_k_mat('M_KK_Ufuk2' if ad=='Otel' else 'M_KK_Ufuk',_UFUK,(('Tur',1.),('Guc',55.),('AyG',0.)),(('Ufuk',(.55,.8,1.15)),('Tepe',(.05,.09,.18)),('AyYon',(0,-1.,1.))),isik=True,cift=True); return _k_ornek('MI_KK_Ufuk_'+ad,a,**UFUK[ad])
_SEHIR='''float3 n=normalize(N); float2 w=float2(abs(n.x)>.5?P.y:P.x,P.z-K.z)/float2(230,310); float2 f=frac(w),i=floor(w); float r=frac(sin(dot(i,float2(12.99,78.23))+K.x*.01)*43758.5); float p=step(.24,f.x)*step(f.x,.76)*step(.28,f.y)*step(f.y,.80)*step(abs(n.z),.5);
float l=frac(sin(dot(P.xyz,float3(.013,.017,.011)))*9.7); float cz=step(.47,f.x)*step(f.x,.53); float3 c=Ton*(.7+.3*l); c=lerp(c,float3(.006,.008,.012),p*(1-cz)); Is=p*(1-cz)*step(Yanik,r)*float3(1.,.60,.27)*Guc*(.3+.7*frac(r*77)); Rough=lerp(.9,.25,p); Nor=n; return c;'''
def K_SEHIR(): return _k_ornek('MI_KK_K_Sehir',_K_SEHIR0(),Yanik=.84,Guc=120.,Ton=(.13,.12,.115))
def _K_SEHIR0(): return _k_mat('M_KK_Sehir',_SEHIR,(('Yanik',.92),('Guc',14.)),(('Ton',(.10,.095,.09)),))
# --- geometri yardimcilari ---
def _boy(ad,sekil,x0,y0,z0,x1,y1,z1,m,yaw=0,carp=False,golge=False):
    """sekli verilen kutuya sigdirir (yaw 90'in kati)"""
    M=u.load_asset(sekil); b=M.get_bounding_box(); dx,dy,dz=b.max.x-b.min.x,b.max.y-b.min.y,b.max.z-b.min.z; X,Y=(y1-y0,x1-x0) if yaw%180 else (x1-x0,y1-y0)
    a=_DS.spawn_actor_from_object(M,u.Vector(0,0,0),u.Rotator(0,0,yaw)); a.set_actor_scale3d(u.Vector(X*100/dx,Y*100/dy,(z1-z0)/dz)); o,e=a.get_actor_bounds(False); a.set_actor_location(u.Vector((x0+x1)*50-o.x,(y0+y1)*50-o.y,z0-(o.z-e.z)),False,False); c=a.static_mesh_component
    for i in range(c.get_num_materials()): c.set_material(i,m)
    if not carp: c.set_collision_profile_name('NoCollision')
    c.set_cast_shadow(golge); return _d_et(a,ad)
def _kt(ad,x0,y0,z0,x1,y1,z1,m,carp=False,golge=False): return _d_kutu(ad,x0,y0,z0,x1,y1,z1,m,carp,golge)
def _on(ad,x0,z0,x1,z1,dep,m,ust=0.): return _kt(ad,x0,-.15-ust-dep,z0,x1,-.15-ust,z1,m)            # on cepheye yapisik levha
def _yazi(t,x,y,z,boy,renk,yaw=-90,mat=None):
    a=_DS.spawn_actor_from_class(u.TextRenderActor,u.Vector(x*100,y*100,z),u.Rotator(0,0,yaw)); c=a.text_render; c.set_font(u.load_asset(KL+'/F_KK_Tabela')); c.set_text(t); c.set_world_size(boy); c.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER); c.set_vertical_alignment(u.VerticalTextAligment.EVRTA_TEXT_CENTER); c.set_text_render_color(u.Color(r=renk[0],g=renk[1],b=renk[2],a=255)); return _d_et(a,'Tabela')
def _leke(m,x,y,z,rot,boy,en,der=30.):
    a=_DS.spawn_actor_from_class(u.DecalActor,u.Vector(x*100,y*100,z),rot); a.decal.set_decal_material(u.load_asset(m)); a.decal.set_editor_property('decal_size',u.Vector(der,en*50,boy*50)); return _d_et(a,'Leke')
def _bant(D,ad,z0,z1,dep,m):
    """butun gorunen cephe boyunca yatay bant (kapilarda acik)"""
    for ek,c,a,b,yon in D['CEP']:
        t0,t1=sorted((c-yon*.15,c-yon*(.15+dep))); P=[(a-dep-.15,b+dep+.15)]
        for ke,kc,km in D['K']:
            if ke==ek and abs(kc-c)<.05 and a<km<b and z0<D['z']+215: P=[(a-dep-.15,km-.62),(km+.62,b+dep+.15)]
        for p,q in P: _kt(ad,*((p,t0,z0,q,t1,z1) if ek=='y' else (t0,p,z0,t1,q,z1)),m)
def _besik(ad,x0,x1,y0,y1,z0,h,m,alin,eksen='x'):
    """besik cati; eksen mahya yonu"""
    if eksen=='x': ym=(y0+y1)/2; _boy(ad,SEK+'Shape_Wedge_B',x0,y0,z0,x1,ym,z0+h,m,-90); _boy(ad,SEK+'Shape_Wedge_B',x0,ym,z0,x1,y1,z0+h,m,90); _kt(ad+'Sacak',x0,y0-.06,z0-14,x1,y0+.06,z0+6,alin)
    else: xm=(x0+x1)/2; _boy(ad,SEK+'Shape_Wedge_B',x0,y0,z0,xm,y1,z0+h,m,180); _boy(ad,SEK+'Shape_Wedge_B',xm,y0,z0,x1,y1,z0+h,m,0)
def _cubuk(ad,x0,y0,z0,x1,y1,z1,k,m):
    """iki nokta arasinda ince cubuk (cm kalinlik)"""
    A=u.Vector(x0*100,y0*100,z0); B=u.Vector(x1*100,y1*100,z1); a=_DS.spawn_actor_from_object(u.load_asset('/Engine/BasicShapes/Cube'),(A+B)*.5,u.MathLibrary.find_look_at_rotation(A,B)); a.set_actor_scale3d(u.Vector((B-A).length()/100,k/100,k/100)); c=a.static_mesh_component; c.set_material(0,m); c.set_collision_profile_name('NoCollision'); c.set_cast_shadow(False); return _d_et(a,ad)
def _tel(x0,y0,z0,x1,y1,z1,sark=70,n=5):
    q=lambda t:(x0+(x1-x0)*t,y0+(y1-y0)*t,z0+(z1-z0)*t-sark*4*t*(1-t))
    for i in range(n): _cubuk('Tel',*q(i/n),*q((i+1)/n),2.2,_boya('Siyah',(.006,.006,.007)))
def _edirek(x,y,z,yaw=0.):
    m=K_KERESTE(); _d_sil('EDirek',x,y,z-20,z+880,.26,m); s,c=math.sin(math.radians(yaw)),math.cos(math.radians(yaw))
    for h in (800,740): _cubuk('EKol',x-c*1.1,y-s*1.1,z+h,x+c*1.1,y+s*1.1,z+h,12,m)
def _tel_hatti(L,z,yaw):
    for x,y in L: _edirek(x,y,z,yaw)
    s,c=math.sin(math.radians(yaw)),math.cos(math.radians(yaw))
    for (a,b),(e,f) in zip(L,L[1:]):
        for o in (-1.,1.): _tel(a+c*o,b+s*o,z+808,e+c*o,f+s*o,z+808)
def _agac_mat(ad,**k):
    if 'ag'+ad in _dm: return _dm['ag'+ad]
    y=KL+'/MI_KK_Yaprak_'+ad; mi=u.load_asset(y) if _EL.does_asset_exist(y) else _AT.create_asset('MI_KK_Yaprak_'+ad,KL,u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew()); _Q.set_material_instance_parent(mi,u.load_asset('/Game/Fishermans_Cabin/Materials/Material_Instances/Foliage/MI_Tree_Leaves'))
    for n,v in k.items():
        n=n.replace('__','] ').replace('_',' ').replace('Vertex R]','Vertex [R]'); _Q.set_material_instance_vector_parameter_value(mi,n,u.LinearColor(*v,1)) if isinstance(v,tuple) else _Q.set_material_instance_scalar_parameter_value(mi,n,v)
    _Q.update_material_instance(mi); _EL.save_asset(y); _dm['ag'+ad]=mi; return mi
def _orman(D,R,n1,n2,mat,yakin=4.,b=(.8,1.25)):
    gx0,gy0,gx1,gy1=D['SIN']; z=D['z']
    for i in range(n1+n2):
        if i<n1: x,y=gx0-6+(gx1-gx0+12)*(i+R.uniform(-.4,.4))/max(1,n1-1),gy0-R.uniform(yakin,13)
        else: x,y=gx0-R.uniform(yakin,12),gy0+(gy1-gy0+8)*(i-n1+R.uniform(-.4,.4))/max(1,n2-1)
        ol=R.uniform(*b); a=_d_koy(FC+R.choice(D_AGAC),x,y,z,R.uniform(0,360),ol,'Agac',False,9000.); _agac_otur(a,z-R.uniform(5,25)); c=a.static_mesh_component; c.set_cast_shadow(False)
        for s in range(c.get_num_materials()):
            if 'Leaves' in c.get_material(s).get_name(): c.set_material(s,mat)
# --- pencere: her binanin kendi tipi ---
PEN={'Karakol':dict(ara=3.6,en=.62,z=((105,125),),don=0),'Mezbaha':dict(ara=4.2,en=1.25,z=((262,70),),don=0),'YatiliOkul':dict(ara=2.75,en=.60,z=((88,188),(392,178)),don=0),'Otel':dict(ara=3.3,en=.55,z=((96,140),(376,172)),don=0)}
ATLA={'Karakol':[(10.6,16.4)],'Mezbaha':[(1.6,10.6),(12.6,16.8)],'YatiliOkul':[(9.6,14.4)],'Otel':[(17.6,22.4)]}
def D_PENCERE(ad,D,ek,c,a,b,yon,M,R):
    p=PEN[ad]; z=D['z']; n=max(0,int((b-a)//p['ara'])); w=p['en']; yan_mat={'Karakol':D_AH,'Mezbaha':D_PAS,'YatiliOkul':lambda:_boya('Kirec',(.30,.28,.25)),'Otel':K_KERESTE}[ad]()
    def k(nm,u0,u1,v0,v1,d0,d1,m): s0,s1=sorted((c-yon*(.15+d0),c-yon*(.15+d1))); return _kt(nm,*((u0,s0,v0,u1,s1,v1) if ek=='y' else (s0,u0,v0,s1,u1,v1)),m)
    for kz,(dz,h) in enumerate(p['z']):
        if z+dz+h>D['ust']-20: continue
        for i in range(n):
            t=a+(b-a)*(i+.5)/n; q=z+dz
            if kz==0 and any(ke==ek and abs(kc-c)<.05 and abs(km-t)<1.5 for ke,kc,km in D['K']): continue
            if ek=='y' and abs(c)<.05 and any(x0<t<x1 for x0,x1 in ATLA[ad]) and (kz==0 or ad!='Otel'): continue
            yanik=R.random()<{'Karakol':.18,'Mezbaha':.10,'YatiliOkul':.07,'Otel':.30}[ad]; cam=_isil(*{'Karakol':('Flor',(.55,.80,1.),7.),'Mezbaha':('Sodyum',(.80,.78,.28),6.),'YatiliOkul':('Soluk',(.45,.62,.80),4.),'Otel':('Sicak',(1.,.52,.18),9.)}[ad]) if yanik else D_CAM()
            k('CepCam',t-w+.05,t+w-.05,q,q+h,0,.015,cam)
            for u0,u1,v0,v1 in ((-w,w,-6,0),(-w,w,h,h+7),(-w,-w+.06,0,h),(w-.06,w,0,h)): k('CepCerc',t+u0,t+u1,q+v0,q+v1,0,.06,yan_mat)
            if ad=='Karakol':
                for j in range(6): x=t-w+.1+j*(2*w-.2)/5; k('Parmaklik',x-.011,x+.011,q-3,q+h+3,.09,.115,D_AH())
                for v in (q+20,q+h-20): k('Parmaklik',t-w,t+w,v-2,v+2,.085,.12,D_AH())
                k('Denizlik',t-w-.08,t+w+.08,q-13,q-6,0,.14,M['duv'])
            elif ad=='Mezbaha':
                for j in range(1,4): x=t-w+j*2*w/4; k('CepCerc',x-.02,x+.02,q,q+h,.01,.05,D_PAS())
                if R.random()<.35: k('Yama',t-w*.5,t+w*.7,q-8,q+h+6,.06,.085,K_SACP())
            elif ad=='YatiliOkul':
                kr=yan_mat; k('CepCerc',t-.022,t+.022,q,q+h,.01,.05,kr); [k('CepCerc',t-w,t+w,q+h*f-2,q+h*f+2,.01,.05,kr) for f in (.33,.68)]
                k('Lento',t-w-.14,t+w+.14,q+h+7,q+h+30,0,.09,M['tas']); k('Denizlik',t-w-.12,t+w+.12,q-18,q-6,0,.15,M['tas']); k('Kilit',t-.10,t+.10,q+h+5,q+h+38,0,.13,M['tas'])
                if not yanik and R.random()<.22: [k('Tahta',t-w-.1,t+w+.1,q+v+R.uniform(-8,8),q+v+18,.07,.10,K_KERESTE()) for v in (22,72,124)]
            else:
                k('CepCerc',t-.03,t+.03,q,q+h,.01,.05,yan_mat); k('CepCerc',t-w,t+w,q+h*.62-3,q+h*.62+3,.01,.05,yan_mat); [k('Kepenk',t+s*(w+.02) if s>0 else t-w-.36,t+w+.36 if s>0 else t-w-.02,q-2,q+h+4,0,.05,_boya('Kepenk',(.055,.018,.016))) for s in (-1,1)]
                k('Denizlik',t-w-.1,t+w+.1,q-14,q-6,0,.16,yan_mat); k('KarSerit',t-w-.09,t+w+.09,q-6,q+1,.05,.15,M['zem'])
# --- cit ---
_cit0=D_CIT
def D_CIT(ad,ek,c,a,b,yon,z,M,R):
    k=lambda n,p0,p1,q0,q1,w,m,**o: _d_kutu(n,*((p0,c-w,q0,p1,c+w,q1) if ek=='y' else (c-w,p0,q0,c+w,p1,q1)),m,**o)
    def engel(q0): e=k('CitEngel',a,b,q0,z+420,.05,None); e.static_mesh_component.set_visibility(False); e.static_mesh_component.set_cast_shadow(False); e.set_actor_hidden_in_game(True)
    if ad=='Karakol':                                                                 # tel orgu + ice egik kol + dikenli tel
        _cit0(ad,ek,c,a,b,yon,z,M,R); n=max(1,round((b-a)/1.86)); P=lambda t,d,h:(t,c-yon*d,h) if ek=='y' else (c-yon*d,t,h); g=D_AH()
        for i in range(0,n+1,2): t=a+(b-a)*i/n; _cubuk('DikenKol',*P(t,0,z+232),*P(t,.42,z+276),4,g)
        for d,h in ((.14,247),(.28,262),(.42,276)): _cubuk('Diken',*P(a,d,z+h),*P(b,d,z+h),1.6,g)
    elif ad=='Mezbaha':                                                               # yamali oluklu sac
        t=a
        while t<b-.05:
            w=min(b-t,R.uniform(1.7,2.6)); h=R.uniform(205,245); k('CitSac',t,t+w-.02,z-10,z+h,.02,R.choice((K_SAC(),K_SACP(),K_SACP())),golge=False); k('CitDirek',t-.05,t+.05,z-14,z+255,.07,D_PAS(),carp=False,golge=False); t+=w
        for h in (60,180): k('CitKusak',a,b,z+h-4,z+h+4,.05,D_PAS(),carp=False,golge=False)
        engel(z)
    elif ad=='YatiliOkul':                                                            # tugla duvar + tas baslik + mizrak demir
        k('Duvar',a,b,z-14,z+165,.17,K_TUGLAK()); k('DuvarUst',a-.05,b+.05,z+165,z+176,.23,M['tas']); n=max(1,round((b-a)/3.4))
        for i in range(n+1): t=a+(b-a)*i/n; k('Ayak',t-.27,t+.27,z-14,z+215,.27,K_TUGLAK()); k('AyakTas',t-.32,t+.32,z+215,z+229,.32,M['tas'])
        for h in (184,232): k('DemirYatay',a,b,z+h-2,z+h+2,.015,D_AH(),carp=False,golge=False)
        for i in range(int((b-a)/.42)): t=a+(i+.5)*.42; k('Demir',t-.012,t+.012,z+176,z+252,.012,D_AH(),carp=False,golge=False)
        engel(z+165)
    else:                                                                             # kar kapli moloz tas
        k('Duvar',a,b,z-14,z+190,.20,K_TAS()); k('DuvarKar',a-.05,b+.05,z+190,z+208,.27,M['zem'],golge=False); n=max(1,round((b-a)/4.2))
        for i in range(n+1): t=a+(b-a)*i/n; k('Ayak',t-.30,t+.30,z-14,z+222,.30,K_TAS()); k('AyakKar',t-.35,t+.35,z+222,z+242,.35,M['zem'],golge=False)
        engel(z+190)
# --- malzemeler ---
_malz0=_d_malz
def _d_malz(ad):
    M=_malz0(ad); o=lambda n,t,ust,**k: ornek('MI_KK_Dis_'+n,t,Ust=ust,Alt=k.pop('Alt',ust),**{**dict(Serit=0.,Boya=.55,Kir=1.2,Derin=1.2,RozC=.9),**k}); M['tas']=_boya('KabaTas',(.24,.225,.195),Kir=1.2,Boyut=200.)
    if ad=='Karakol': M['cep']=o('CepKarakol','PaintedPlaster015',(.27,.28,.27),Alt=(.018,.040,.095),Serit=128.,Taban=648.,Boyut=300.,Kir=1.5,Boya=.8)
    elif ad=='Mezbaha': M['cep']=K_SAC(); M['zem']=o('Camur','Concrete036',(.105,.062,.032),Boyut=260.,RozC=.55,Derin=2.6,Kir=.7,Boya=.75)
    elif ad=='YatiliOkul': M['cep']=K_TUGLA(); M['zem']=o('Toprak','Concrete036',(.072,.060,.038),Boyut=300.,RozC=.85,Derin=2.2)
    else: M['cep']=o('CepOtel','PaintedPlaster015',(.33,.27,.19),Boyut=320.,Kir=1.1,Boya=.75)
    return M
# --- KARAKOL ---
def _polis(x,y,z,yaw):
    a=_d_koy(DM+'Mesh/DM_Minibus',x,y,z,yaw,1.,'Minibus'); c=a.static_mesh_component; L=[str(s.material_slot_name) for s in c.static_mesh.static_materials]; c.set_material(L.index('MD_Van'),_boya('PolisLac',(.012,.026,.075),RozC=.35,Kir=.7)); f,r,p=a.get_actor_forward_vector(),a.get_actor_right_vector(),a.get_actor_location()
    def par(n,dx,dy,h0,h1,lx,ly,m): b=_d_kutu(n,-lx/2,-ly/2,0,lx/2,ly/2,h1-h0,m,False,False); q=p+f*dx+r*dy; b.set_actor_location_and_rotation(u.Vector(q.x,q.y,z+(h0+h1)/2),a.get_actor_rotation(),False,False)
    ma=_isil('Mavi',(.05,.22,1.),30.); kr=_isil('Kirmizi',(1.,.03,.02),18.); bz=_boya('Beyaz',(.42,.42,.40),RozC=.4,Kir=.8)
    par('TepeAyak',40,0,229,235,.24,1.3,D_AH()); par('TepeMavi',40,-38,235,249,.22,.62,ma); par('TepeKir',40,38,235,249,.22,.62,kr)
    for s in (-1,1): par('Serit',0,s*103.4,88,104,3.6,.008,bz)
    q=p+r*(-60)+f*40; _d_isik('p','PolisMavi',q.x/100,q.y/100,z+270,9000.,(.06,.24,1.),900.,hacim=2.2)
def _s_karakol(z,M,R):
    D=DIS['Karakol']; H=D['ust']; m=13.5; g=D_AH(); by=_boya('Beyaz',(.42,.42,.40),RozC=.4,Kir=.8); kz=_boya('Kirmizi',(.24,.014,.010),RozC=.5); sr=_boya('Sari',(.42,.24,.02),Kir=1.4)
    _d_kapi(m,-11,z); _polis(2.4,-6.4,z,24.); _d_araba(20.8,-4.8,z,90.); _d_direk(-3.5,-9.2,z,0.); _d_direk(9.,-9.6,z,0.,60000.); _d_direk(-4.8,14.,z,90.,70000.)
    # cephe: beton kolonlar, yukseltilmis giris blogu, ışikli tabela
    _bant(D,'Supurgelik',z-2,z+26,.05,M['duv']); _bant(D,'Kat',z+292,z+312,.07,M['duv']); _on('GirisBlok',10.4,z+300,16.6,H+150,.30,M['cep']); _kt('GirisArka',10.4,-.15,H,16.6,3.,H+150,M['cep']); _on('BlokBaslik',10.2,H+150,16.8,H+166,.42,M['duv'])
    for x in (10.4,16.6): _on('Kolon',x-.22,z,x+.22,H+150,.38,M['duv'])
    _on('TabelaKutu',10.95,z+332,16.05,z+428,.14,_boya('TabelaMavi',(.010,.035,.16),RozC=.95,Kir=.5),.30); _yazi('KARAKOL',m,-.62,z+380,82.,(225,235,255)); _on('TabelaLed',10.95,z+322,16.05,z+328,.17,_isil('Flor',(.55,.80,1.),7.),.30); _d_isik('p','TabelaIsik',m,-1.7,z+385,5200.,(.35,.58,1.),520.)
    _kt('Sundurma',m-2.4,-2.5,z+246,m+2.4,-.15,z+266,M['duv']); _kt('SundurmaSerit',m-2.42,-2.53,z+250,m+2.42,-2.49,z+262,_boya('TabelaMavi',(.010,.035,.16),RozC=.95,Kir=.5))
    for x in (m-2.1,m+2.1): _d_sil('SundurmaKolon',x,-2.25,z,z+246,.26,M['duv']); _d_sil('MaviFener',x,-2.25,z+176,z+204,.30,_isil('Mavi',(.05,.22,1.),30.)); _d_sil('FenerUst',x,-2.25,z+204,z+209,.36,g); _d_isik('p','FenerIsik',x,-2.7,z+190,1800.,(.10,.32,1.),420.)
    for x in (4.2,22.6): _on('KameraKol',x-.03,z+330,x+.03,z+336,.5,g); _d_koy(PH+'security_camera_02/security_camera_02/StaticMeshes/security_camera_02',x,-.62,z+316,180.,1.4,'Kamera',False)
    for x,t in ((6.1,'exterior_aircon_unit'),(18.6,'exterior_aircon_unit_rusted'),(24.6,'exterior_aircon_unit')): _d_koy(PH+'exterior_aircon_unit/exterior_aircon_unit/StaticMeshes/'+t,x,-.36,z+318 if x!=18.6 else z+316,180.,1.,'Klima',False)
    _d_koy(PH+'utility_box_02/utility_box_02/StaticMeshes/utility_box_02',9.6,-.42,z,180.,1.,'Pano')
    # cati: telsiz kulesi, uydu, siren
    ax,ay=6.,4.
    for i in range(3): s=i*2.094; _cubuk('Kule',ax+.55*math.cos(s),ay+.55*math.sin(s),H,ax+.08*math.cos(s),ay+.08*math.sin(s),H+1050,7,g)
    for j in range(9):
        r=.55-.052*j; h=H+20+j*112
        for i in range(3): s,t=i*2.094,(i+1)*2.094; _cubuk('KuleCapraz',ax+r*math.cos(s),ay+r*math.sin(s),h,ax+(r-.05)*math.cos(t),ay+(r-.05)*math.sin(t),h+112,3.2,g)
    _d_sil('KuleLamba',ax,ay,H+1050,H+1072,.22,_isil('Kirmizi',(1.,.03,.02),18.)); _cubuk('Cubuk',21.,2.,H,21.,2.,H+420,4,g); [_cubuk('CubukKol',20.4,2.,H+h,21.6,2.,H+h,2.5,g) for h in (300,340,380)]
    _d_sil('KirmiziTepe',8.6,-.45,z+300,z+318,.20,_isil('Kirmizi',(1.,.03,.02),18.)); _d_isik('p','TepeLamba',8.6,-.75,z+305,9000.,(1.,.05,.03),800.,hacim=2.)
    # giris kontrolu: kulube, kalkik bariyer, beton bloklar, park cizgileri
    kx,ky=17.4,-8.9; _kt('Kulube',kx-1.,ky-1.,z,kx+1.,ky+1.,z+105,M['cep'],True,True); _kt('KulubeCam',kx-.95,ky-.95,z+105,kx+.95,ky+.95,z+205,D_CAM(),True); _kt('KulubeCati',kx-1.25,ky-1.25,z+205,kx+1.25,ky+1.25,z+222,_boya('TabelaMavi',(.010,.035,.16),RozC=.95,Kir=.5),True); [_kt('KulubeDikme',kx+a*.97-.05,ky+b*.97-.05,z+105,kx+a*.97+.05,ky+b*.97+.05,z+205,by) for a in (-1,1) for b in (-1,1)]
    _kt('BariyerGovde',15.75,-9.8,z,16.15,-9.4,z+108,sr,True)
    for i in range(10): t0,t1=i/10,(i+1)/10; _cubuk('BariyerKol',15.95-3.0*t0,-9.6,z+100+330*t0,15.95-3.0*t1,-9.6,z+100+330*t1,10,kz if i%2 else by)
    for x,y in ((10.6,-8.7),(8.0,-8.3),(23.6,-8.9)): _kt('BetonAlt',x-.95,y-.30,z,x+.95,y+.30,z+30,M['duv'],True); _kt('BetonUst',x-.95,y-.13,z+30,x+.95,y+.13,z+86,M['duv'],True); _kt('BetonSerit',x-.95,y+.13,z+55,x+.95,y+.138,z+72,sr)
    for i in range(6): _kt('ParkCizgi',17.6+i*1.45-.05,-6.6,z-.6,17.6+i*1.45+.05,-2.6,z+.25,by)
    for i in range(7): _kt('YayaCizgi',11.9+i*.52,-10.4,z-.6,12.15+i*.52,-9.9,z+.25,by)
    for x,y in ((24.6,-1.6),(25.2,-2.2)): _d_koy(PE+'Barrel_01/Barrel_01_1k/StaticMeshes/Barrel_01_1k',x,y,z,R.uniform(0,360))
    _d_ot(R,z,[(-5.8,1,-5.3,20),(-5.6,-10.8,8,-10.4)],12,(.4,.7))
def _c_karakol(D,z,M,R):                                                              # arkada cadde, apartmanlar, elektrik hatti
    s=K_SEHIR(); kd=M['duv']; _kt('Kaldirim',-30,-14.,z-14,50,-11.6,z+2,kd); _kt('Yol',-30,-22,z-8,50,-14,z-2,M['zem']); [_kt('YolCizgi',x,-18.06,z-3,x+1.6,-17.94,z-1.4,_boya('Beyaz',(.42,.42,.40),RozC=.4,Kir=.8)) for x in range(-20,40,4)]
    x=-27.
    while x<46: w=R.uniform(7,11.5); h=R.choice((3,4,4,5,6,7))*310; y=-25-R.uniform(0,2.5); _kt('Apartman',x,y-8,z-10,x+w-.25,y,z+h,s); _kt('ApartmanUst',x-.1,y-8.1,z+h,x+w-.15,y+.12,z+h+45,kd); x+=w
    y=-8.
    while y<34: w=R.uniform(8,12); h=R.choice((4,5,6))*310; _kt('Apartman',-27,y,z-10,-17-R.uniform(0,2),y+w-.4,z+h,s); y+=w
    for x in (0.,27.): _d_direk(x,-13.2,z,180.,60000.)
    _tel_hatti([(-14,-12.8),(6,-12.8),(24.5,-12.8),(44,-12.8)],z,90.)
# --- MEZBAHA ---
def _s_mezbaha(z,M,R):
    D=DIS['Mezbaha']; H=D['ust']; p=D_PAS(); g=D_AH(); m=14.7; tk=K_TUGLAK(); sp=K_SACP(); sr=_boya('Sari',(.42,.24,.02),Kir=1.4)
    _d_kapi(m,-11,z); _d_direk(3.,-9.4,z,0.,52000.,(.88,.95,.36)); _d_direk(-8.2,15.,z,90.,52000.,(.88,.95,.36)); _d_direk(-3.5,35.8,z,0.,45000.,(.88,.95,.36))
    _bant(D,'TuglaAlt',z-6,z+142,.09,tk); _bant(D,'TuglaUst',z+142,z+152,.13,M['duv']); _bant(D,'Oluk',H-26,H-6,.16,p)
    for x in (.4,11.2,17.4,23.6): _on('Dikme',x-.11,z,x+.11,H,.17,p)
    x=0.                                                                              # testere disi cati
    while x<23.9: _boy('TestereCati',SEK+'Shape_Wedge_B',x,-.35,H,x+4.8,7.5,H+215,sp,0); _kt('TestereCam',x-.03,.2,H+60,x+.0,7.,H+180,_isil('Sodyum',(.80,.78,.28),6.) if x in (9.6,) else D_CAM()); x+=4.8
    for i,(q0,q1,c) in enumerate(((-60,900,2.5),(900,1560,2.15))): _d_sil('Baca',5.,9.5,H+q0,H+q1,c,tk)      # tugla baca
    for q in (840,1180,1500,1545): _d_sil('BacaHalka',5.,9.5,H+q,H+q+26,2.75 if q<900 else 2.4,p)
    _d_sil('BacaLamba',5.,8.3,H+1470,H+1490,.24,_isil('Kirmizi',(1.,.03,.02),18.))
    _d_isik('s','BacaIsik',5.,2.5,H+230,420000.,(.70,.85,.55),2000.,u.Rotator(0,62,90),False,34.,12.,.2,9000.)
    # hayvan indirme rampasi: iki kepenk, beton set, kan
    _kt('Set',1.6,-1.7,z-5,10.4,-.15,z+92,M['duv'],True,True); _kt('SetKenar',1.6,-1.74,z+80,10.4,-1.69,z+92,sr); [_kt('SetTampon',x-.16,-1.86,z+30,x+.16,-1.69,z+78,_boya('Siyah',(.006,.006,.007)),True) for x in (2.1,5.3,6.7,9.9)]
    for x,t in ((3.7,'rollershutter_door'),(8.3,'rollershutter_door')): _d_koy(PH+'rollershutter_door/rollershutter_door/StaticMeshes/'+t,x,-.42,z+92,180.,(2.55,.7,1.0),'Kepenk',False); _on('KepenkUst',x-1.6,z+334,x+1.6,z+352,.55,sp); _d_isik('s','KepenkIsik',x,-1.1,z+330,14000.,(.88,.95,.36),520.,u.Rotator(0,-90,0),False,66.,18.,1.4)
    _yazi('1',3.7,-.72,z+343,26.,(230,200,60)); _yazi('2',8.3,-.72,z+343,26.,(230,200,60))
    K='/Game/assetler/Kan/MI_Kan_'
    for t,x,y,h,b,e,w in (('Birikinti_1',3.9,-.9,92,1.7,1.3,20),('Surukleme_2',8.2,-.9,92,2.2,1.1,90),('Birikinti_3',8.6,-3.,0,1.9,1.6,70),('Surukleme_4',7.,-4.4,0,3.2,1.2,35),('Surukleme_1',11.4,-3.4,0,3.4,1.2,70)): _leke(K+t,x,y,z+h,u.Rotator(0,-90,w),b,e)
    for t,x in (('Akinti_2',2.9),('Akinti_4',7.4),('Akinti_1',9.5)): _leke(K+t,x,-1.72,z+52,u.Rotator(0,0,90),.85,.8,18.)
    # kanca rayi
    _kt('Ray',10.6,-1.05,z+262,13.4,-.93,z+274,g); [(_cubuk('KancaZincir',x,-.99,z+262,x,-.99,z+214,1.8,g),_cubuk('Kanca',x,-.99,z+214,x+.09,-.99,z+198,2.6,p),_cubuk('Kanca',x+.09,-.99,z+198,x+.14,-.99,z+212,2.6,p)) for x in (10.9,11.5,12.1,12.7)]
    _yazi('ET KOMBİNASI',17.9,-.42,z+398,74.,(150,34,22)); _yazi('KANTAR GİRİŞİ',m,-.42,z+262,24.,(190,176,120)); _d_isik('p','TabelaIsik',17.9,-1.8,z+405,2600.,(.95,.88,.45),560.)
    # borular, havalandirma, tanklar
    B=PH+'modular_airduct_rectangular_01/modular_airduct_rectangular_01/StaticMeshes/modular_airduct_rectangular_01_'
    _kt('Kanal',21.7,-.75,z+176,22.35,-.15,H+30,K_SAC()); _kt('KanalYatay',21.7,-.75,z+176,23.6,-.15,z+232,K_SAC()); _d_koy(B+'vent_01',23.6,-.45,z+184,90.,1.,'Izgara',False)
    for q in (0,.24): _cubuk('Boru',17.9,-.30-q*.2,z+170+q*60,24.,-.30-q*.2,z+170+q*60,9,p)
    for x in (20.6,21.6): _d_sil('Tank',x,-.95,z,z+165,.85,K_SAC())
    for x,y in ((22.4,-8.9),(19.6,-9.2)):
        _d_sil('Silo',x,y,z+130,z+640,2.2,K_SAC()); _boy('SiloKoni','/Engine/BasicShapes/Cone',x-1.15,y-1.15,z+640,x+1.15,y+1.15,z+740,sp); [_d_sil('SiloHalka',x,y,z+q,z+q+5,2.27,p) for q in (150,300,450,600)]; [_cubuk('SiloAyak',x+a*.8,y+b*.8,z-5,x+a*.8,y+b*.8,z+140,11,p) for a in (-1,1) for b in (-1,1)]; e=_kt('SiloEngel',x-.95,y-.95,z,x+.95,y+.95,z+200,None,True); e.set_actor_hidden_in_game(True); e.static_mesh_component.set_visibility(False)
    for i in range(3):                                                                # agil bolmeleri (gecis yani acik)
        y=2.5+i*5.2
        for q in (45,85,125): _d_kutu('AgilTahta',-8.7,y-.04,z+q-7,-4.6,y+.04,z+q+7,K_KERESTE())
        for x in (-8.6,-6.6,-4.7): _d_kutu('AgilDirek',x-.07,y-.07,z-5,x+.07,y+.07,z+140,K_KERESTE())
        if i<2: [_d_kutu('AgilOn',-4.72,y+.1,z+q-7,-4.64,y+3.2,z+q+7,K_KERESTE()) for q in (45,85,125)]
    _d_kutu('Yalak',-8.5,5.,z,-7.6,6.8,z+48,M['duv']); _d_ot(R,z,[(-8.8,.5,-8,19),(-8.8,-10.8,16,-10.3)],14,(.4,.8)); _d_isik('p','KanKirmizi',-4.2,25.,z+260,7000.,(1.,.10,.05),800.,hacim=2.2)
def _c_mezbaha(D,z,M,R):                                                              # bos tarla: kuru agaclar, enerji hatti, terk edilmis hangar
    _tel_hatti([(-26,-17),(-4,-19),(18,-21),(40,-23)],z,85.); _tel_hatti([(-15,-10),(-17,10),(-19,30)],z,0.)
    for x,y,b in ((-13,-15,7.),(2,-16,8.5),(11,-23,6.5),(27,-15,9.),(-14,3,7.5),(-15,22,8.),(33,-21,8.)):
        a=_d_koy(PH+'dry_branches_medium_01/dry_branches_medium_01/StaticMeshes/dry_branches_medium_01_'+R.choice('abc'),x,y,z-40,0,b,'KuruAgac',False,9000.); a.set_actor_rotation(u.Rotator(0,R.uniform(74,96),R.uniform(0,360)),False); o,e=a.get_actor_bounds(False); a.add_actor_world_offset(u.Vector(0,0,z-30-(o.z-e.z)),False,False); a.static_mesh_component.set_cast_shadow(False)
    _kt('Hangar',-4,-34,z-10,12,-26,z+380,K_SAC()); _besik('HangarCati',-4.4,12.4,-34.4,-25.6,z+380,190,K_SACP(),D_PAS()); _kt('Hangar2',20,-37,z-10,38,-29,z+520,K_SACP()); _besik('HangarCati',19.6,38.4,-37.4,-28.6,z+520,210,K_SAC(),D_PAS())
# --- YATILI OKUL ---
def _s_okul(z,M,R):
    D=DIS['YatiliOkul']; H=D['ust']; t=M['tas']; g=D_AH(); m=12.; p=D_PAS(); kr=_boya('Kirec',(.30,.28,.25)); ar=K_ARDUVAZ(); tg=M['cep']
    _d_kapi(m,-12,z); _d_direk(4.,-10.4,z,0.,60000.); _d_direk(-6.8,8.,z,90.,55000.)
    _bant(D,'TasAlt',z-6,z+58,.08,t); _bant(D,'TasKat',z+318,z+344,.10,t); _bant(D,'TasUst',H-34,H+4,.16,t)
    for x in (.12,8.6,15.4,25.8):
        for i in range(int((H-z)/46)): w=.34 if i%2 else .24; _on('KoseTas',x-w,z+i*46+3,x+w,z+i*46+42,.10,t)
    _besik('Cati',-.5,26.5,-.55,8.4,H+4,330,ar,t)
    # giris alinligi + saat kulesi (03:07'de durmus)
    _besik('Alinlik',8.2,15.8,-.75,4.,H+4,300,ar,t,'y'); _kt('AlinlikYuz',8.4,-.62,H-30,15.6,-.15,H+6,t)
    KZ=H+190; _kt('Kule',m-1.9,-.50,H-20,m+1.9,3.3,KZ+420,tg); [_kt('KuleKose',m+s*1.9-.16,-.62,H-20,m+s*1.9+.16,-.38,KZ+420,t) for s in (-1,1)]; _kt('KuleKat',m-2.1,-.72,KZ+60,m+2.1,3.5,KZ+80,t); _kt('KuleBas',m-2.2,-.80,KZ+420,m+2.2,3.6,KZ+446,t); _boy('KuleKulah',SEK+'Shape_QuadPyramid',m-2.35,-.95,KZ+446,m+2.35,3.75,KZ+960,ar); _cubuk('Alem',m,1.4,KZ+950,m,1.4,KZ+1080,5,g); _cubuk('AlemKol',m-.35,1.4,KZ+1030,m+.35,1.4,KZ+1030,4,g)
    def disk(ad,x,y,h,r,d,mt): a=_DS.spawn_actor_from_object(u.load_asset('/Engine/BasicShapes/Cylinder'),u.Vector(x*100,y*100,h),u.Rotator(90,0,0)); a.set_actor_scale3d(u.Vector(r*2,r*2,d)); c=a.static_mesh_component; c.set_material(0,mt); c.set_collision_profile_name('NoCollision'); c.set_cast_shadow(False); return _d_et(a,ad)
    SY=KZ+255; disk('SaatCerceve',m,-.52,SY,1.42,.14,t); disk('SaatYuz',m,-.60,SY,1.24,.06,_isil('Saat',(.85,.80,.55),5.)); sy=_boya('Siyah',(.006,.006,.007))
    for i in range(12): a=i*math.pi/6; r0=.92 if i%3 else .82; _cubuk('SaatCizgi',m+math.sin(a)*r0,-.645,SY+math.cos(a)*r0*100,m+math.sin(a)*1.10,-.645,SY+math.cos(a)*110,6 if i%3 else 10,sy)
    for a,r,k in ((math.radians(93.5),.62,10),(math.radians(42),.98,7)): _cubuk('SaatKol',m,-.66,SY,m-math.sin(a)*r,-.66,SY+math.cos(a)*r*100,k,sy)
    _d_isik('p','SaatIsik',m,-2.2,SY,3000.,(.95,.85,.55),620.)
    # tas portal
    for x in (m-1.25,m+1.25): _d_sil('PortalKolon',x,-.95,z+22,z+262,.34,t); _kt('PortalKaide',x-.27,-1.22,z-3,x+.27,-.68,z+22,t,True); _kt('PortalBaslik',x-.27,-1.22,z+262,x+.27,-.68,z+278,t)
    _kt('PortalUst',m-1.7,-1.3,z+278,m+1.7,-.15,z+306,t); _besik('PortalAlin',m-1.85,m+1.85,-1.4,-.2,z+306,95,t,t,'y')
    OKUL_TABELA(z,m)
    _on('ZilKutu',m+1.95,z+262,m+2.35,z+302,.16,_boya('Kirmizi',(.24,.014,.010),RozC=.5)); disk('ZilCan',m+2.15,-.36,z+284,.15,.10,g); _d_koy(PH+'Megaphone_01/Megaphone_01/StaticMeshes/Megaphone_01',m-2.2,-.5,z+300,180.,1.5,'Hoparlor',False)
    # oyun alani: salincak, kaydirak, tahterevalli, pota, seksek
    X,Y=-4.4,-6.
    for x in (X-1.7,X+1.7):
        for s in (-1,1): a=_d_kutu('SalAyak',x-.035,Y-.035,z,x+.035,Y+.035,z+236,p); a.set_actor_rotation(u.Rotator(s*14,0,0),False); a.add_actor_world_offset(u.Vector(0,s*28,-4),False,False)
    _d_kutu('SalUst',X-1.8,Y-.04,z+226,X+1.8,Y+.04,z+234,p)
    for x in (X-.8,X+.8):
        for s in (-.22,.22): _d_kutu('SalZincir',x+s-.008,Y-.008,z+52,x+s+.008,Y+.008,z+228,g,False)
        _d_kutu('SalOturak',x-.27,Y-.12,z+48,x+.27,Y+.12,z+52,g)
    kx,ky=1.2,-9.2; [_cubuk('KayAyak',kx+a,ky+b,z,kx+a,ky+b,z+235,6,p) for a in (-.35,.35) for b in (-.35,.35)]; _kt('KayTabla',kx-.4,ky-.4,z+148,kx+.4,ky+.4,z+154,p); [_cubuk('KayBasamak',kx-.35,ky-.42,z+q,kx+.35,ky-.42,z+q,4,p) for q in (30,62,94,126)]; [_cubuk('KayYol',kx+s,ky+.4,z+150,kx+s,ky+2.7,z+22,9 if abs(s)>.2 else 4,_boya('Kirmizi',(.24,.014,.010),RozC=.5) if abs(s)>.2 else K_SAC()) for s in (-.3,-.2,-.16,-.12,-.08,-.04,0,.04,.08,.12,.16,.2,.3)]
    e=_kt('KayEngel',kx-.45,ky-.5,z,kx+.45,ky+2.7,z+150,None,True); e.set_actor_hidden_in_game(True); e.static_mesh_component.set_visibility(False)
    _kt('TahterAyak',18.3,-9.1,z,18.6,-8.8,z+42,g,True); _cubuk('Tahterevalli',16.9,-8.95,z+14,20.,-8.95,z+76,14,_boya('Sari',(.42,.24,.02),Kir=1.4))
    px,py=23.6,-6.; _d_sil('PotaDirek',px,py,z-5,z+300,.13,p); _cubuk('PotaKol',px,py,z+295,px-.9,py,z+310,8,p); _kt('PotaTahta',px-.98,py-.85,z+268,px-.92,py+.85,z+372,_boya('Beyaz',(.42,.42,.40),RozC=.4,Kir=.8)); [_cubuk('PotaCember',px-1.25+.24*math.cos(i*.785),py+.24*math.sin(i*.785),z+290,px-1.25+.24*math.cos((i+1)*.785),py+.24*math.sin((i+1)*.785),z+290,2.4,_boya('Kirmizi',(.24,.014,.010),RozC=.5)) for i in range(8)]
    tb=_boya('Beyaz',(.42,.42,.40),RozC=.4,Kir=.8); sx,sy_=7.4,-5.8                      # tebesir seksek
    for i,q in enumerate((0,1,2,2,3,4,4,5)):
        c=sx+(0 if i in (0,1,4,7) else -.27 if i in (2,5) else .27); y0=sy_+q*.52
        for a,b,c1,d in ((c-.25,y0,c+.25,y0+.03),(c-.25,y0+.47,c+.25,y0+.5),(c-.25,y0,c-.22,y0+.5),(c+.22,y0,c+.25,y0+.5)): _kt('Seksek',a,b,z-.6,c1,d,z+.2,tb)
    _d_sil('Bayrak',18.,-6.2,z,z+820,.09,g); _d_kutu('BayrakTaban',17.4,-6.8,z-5,18.6,-5.6,z+26,t); _d_kutu('BustKaide',6.4,-1.9,z-3,7.2,-1.1,z+118,t); _d_koy('/Game/PolyHaven/Tapinak/marble_bust_01/marble_bust_01_2k/StaticMeshes/marble_bust_01_2k',6.8,-1.5,z+118,0.,1.1,'Bust',False)
    for x,y,w in ((22.,-2.8,0),(-2.4,-10.2,0)): _d_koy(PE+'painted_wooden_bench/painted_wooden_bench_1k/StaticMeshes/painted_wooden_bench_1k',x,y,z,w)
    _agac_otur(_d_koy(FC+'Tree/SM_Fir_Tree_03',-5.6,3.4,z,40,.8,'Agac',False),z-6,_agac_mat('Koyu',Color_Multiply=(.50,.62,.55),Saturation=.45,Vertex_R__Color=(.55,.70,.62))); _d_kutu('AgacGovde',-5.8,3.2,z,-5.4,3.6,z+250,None).set_actor_hidden_in_game(True)
    _d_ot(R,z,[(-7.8,-11.5,25,-10.9),(-7.7,1,-6.5,11),(16,-1.6,25,-.5)],52); _d_dal(R,z,-7,-11,25,-1,12)
def _c_okul(D,z,M,R):
    _orman(D,R,30,18,_agac_mat('Koyu',Color_Multiply=(.50,.62,.55),Saturation=.45,Vertex_R__Color=(.55,.70,.62)),3.2,(.9,1.45))
# --- OTEL ---
def _s_otel(z,M,R):
    D=DIS['Otel']; H=D['ust']; g=D_AH(); kr=K_KERESTE(); kc=K_KARCATI(); tk=K_TAS(); m=20.; kar=M['zem']; al=_boya('Altin',(.30,.19,.05),RozC=.35,Kir=.8); kz=_boya('Tente',(.16,.010,.012),RozC=.9)
    _d_kapi(m,-13,z); _d_direk(13.,-10.,z,0.,60000.,(1.,.62,.30)); _d_direk(27.,-10.,z,0.,60000.,(1.,.62,.30)); _d_direk(-5.8,12.,z,90.,55000.,(1.,.62,.30))
    # dag oteli: zemin kat tas, ust kat ahsap karkas
    _bant(D,'TasKat',z-6,z+92,.10,tk); _bant(D,'KirisKat',z+318,z+346,.13,kr); _bant(D,'KirisUst',H-26,H+2,.15,kr)
    for ek,c,a,b,yon in D['CEP']:
        n=max(1,int((b-a)//3.3)); s0,s1=sorted((c-yon*.15,c-yon*.23)); P=lambda t,h:(t,c-yon*.20,h) if ek=='y' else (c-yon*.20,t,h)
        for i in range(n+1): t=a+(b-a)*i/n; _kt('Dikme',*((t-.10,s0,z+346,t+.10,s1,H-26) if ek=='y' else (s0,t-.10,z+346,s1,t+.10,H-26)),kr)
        for i in range(n):
            t0,t1=a+(b-a)*i/n,a+(b-a)*(i+1)/n; _cubuk('Payanda',*P(t0+.1,z+350),*P(t0+.50,H-30),11,kr); _cubuk('Payanda',*P(t1-.1,z+350),*P(t1-.50,H-30),11,kr)
    # karli dik catilar + iki on kalkan + kose kulesi
    _besik('Cati',5.3,33.,-.95,9.4,H+2,560,kc,kr)
    for x0,x1,h in ((7.4,13.4,520),(26.6,32.6,520),(16.4,23.6,640)):
        _besik('Kalkan',x0-.5,x1+.5,-1.2,4.5,H+2,h,kc,kr,'y'); xm=(x0+x1)/2; w=(x1-x0)/2+.5
        for s in (-1,1): _cubuk('KalkanKiris',xm+s*w,-1.25,H+2,xm,-1.25,H+h+2,20,kr); _cubuk('KalkanKar',xm+s*w,-1.12,H+18,xm,-1.12,H+h+20,17,kar)
        _kt('KalkanYuz',xm-1.5,-1.26,H+30,xm+1.5,-1.19,H+215,M['cep']); [_kt('KalkanDikme',xm+q-.08,-1.31,H+10,xm+q+.08,-1.24,H+215,kr) for q in (-1.5,1.5)]; _kt('KalkanKirisY',xm-w*.62,-1.32,H+210,xm+w*.62,-1.22,H+228,kr)
        _kt('CatiCam',xm-.55,-1.30,H+62,xm+.55,-1.27,H+182,_isil('Sicak',(1.,.52,.18),9.) if x0==16.4 else D_CAM()); [_kt('CatiCerc',xm+a,-1.33,H+b,xm+c,-1.26,H+d,kr) for a,b,c,d in ((-.6,55,.6,62),(-.6,182,.6,190),(-.6,55,-.53,190),(.53,55,.6,190),(-.03,62,.03,182))]
    for x in (10.4,29.6): _kt('CatiBaca',x-.45,5.6,H+200,x+.45,6.6,H+760,tk); _kt('BacaKar',x-.52,5.53,H+760,x+.52,6.67,H+778,kar)
    # balkonlar
    for x in (8.6,12.2,27.8,31.0):
        _kt('Balkon',x-1.05,-1.35,z+352,x+1.05,-.15,z+366,kr); _kt('BalkonKar',x-1.05,-1.35,z+366,x+1.05,-1.02,z+374,kar); _kt('BalkonUst',x-1.08,-1.38,z+452,x+1.08,-1.28,z+462,kr); _kt('BalkonUstKar',x-1.07,-1.37,z+462,x+1.07,-1.29,z+469,kar)
        for i in range(8): q=x-1.0+i*2./7; _kt('BalkonCubuk',q-.025,-1.355,z+366,q+.025,-1.305,z+452,kr)
        for s in (-1,1): _kt('BalkonYan',x+s*1.03-.04,-1.33,z+452,x+s*1.03+.04,-.15,z+462,kr); _cubuk('BalkonDestek',x+s*.85,-.2,z+290,x+s*.85,-1.1,z+352,11,kr)
    # giris: kirmizi tente, altin direkler, hali, fenerler
    _boy('Tente',SEK+'Shape_Wedge_B',m-1.9,-3.4,z+252,m+1.9,-.15,z+318,kz,-90); _kt('TenteEtek',m-1.9,-3.44,z+226,m+1.9,-3.38,z+256,kz); [_kt('TenteEtekY',m+s*1.9-.03,-3.4,z+226,m+s*1.9+.03,-.15,z+256,kz) for s in (-1,1)]; _yazi('HOŞ GELDİNİZ',m,-3.47,z+241,17.,(210,160,70))
    for x in (m-1.75,m+1.75): _d_sil('TenteDirek',x,-3.2,z,z+250,.09,al); _d_sil('DirekTop',x,-3.2,z,z+10,.26,al)
    _kt('KirmiziHali',m-.85,-6.4,z-.6,m+.85,-.1,z+1.2,kz); [_kt('HaliKenar',m+s*.80-.04,-6.4,z-.6,m+s*.80+.04,-.1,z+1.5,al) for s in (-1,1)]
    for x in (m-1.45,m+1.45): _on('Aplik',x-.12,z+172,x+.12,z+212,.20,_isil('Sicak',(1.,.52,.18),9.)); _d_isik('p','AplikIsik',x,-.75,z+190,1500.,(1.,.55,.22),430.)
    for i,x in enumerate((17.4,22.6)): _d_kutu('Saksi',x-.4,-1.6,z,x+.4,-.8,z+55,tk); _d_koy(FC+'Bush/SM_Bush_0%d'%(3+i),x,-1.2,z+48,i*70,.7,'Saksida',False)
    # dikey neon + cati harfleri
    nk=_isil('Kirmizi',(1.,.03,.02),18.); _kt('NeonKutu',24.35,-1.45,z+330,24.65,-.35,H+120,g); [_kt('NeonCita',24.33,a,z+326,24.67,a+.04,H+124,nk) for a in (-1.47,-.36)]
    for i,h in enumerate('OTEL'): zz=H+62-i*88; [_yazi(h,24.5+s*.18,-.90,zz,80.,(255,50,30),180 if s<0 else 0) for s in (-1,1)]
    _d_isik('p','NeonIsik',23.6,-1.6,z+470,9000.,(1.,.07,.04),900.,hacim=2.); _yazi('BÜYÜK DAĞ OTELİ',m,-.40,z+350+52,46.,(255,190,90)); _d_isik('p','TabelaIsik',m,-1.9,z+405,1800.,(1.,.58,.25),520.)
    for i in range(34): x=R.uniform(6.2,31.8); h=R.uniform(18,62); a=_boy('Buz','/Engine/BasicShapes/Cone',x-.035,-1.0,0,x+.035,-.93,h,D_CAM()); a.set_actor_rotation(u.Rotator(180,0,0),False); a.set_actor_location(u.Vector(x*100,-93,H-10-h/2),False,False)
    # donmus havuz + at heykeli, kar yiginlari
    a=_DS.spawn_actor_from_object(u.load_asset(PH+'horse_statue_01/horse_statue_01/SkeletalMeshes/horse_statue_01'),u.Vector(600,-700,z+70),u.Rotator(0,0,30)); o,e=a.get_actor_bounds(False); a.set_actor_scale3d(u.Vector(*(90./max(e.z,1),)*3)); _d_et(a,'Heykel'); _d_kutu('HeykelTaban',5.4,-7.6,z-5,6.6,-6.4,z+70,tk)
    _d_sil('Havuz',6.,-7.,z-10,z+34,5.6,tk); _d_sil('HavuzBuz',6.,-7.,z-8,z+36,5.0,D_CAM())
    for i in range(20): r=R.choice(((-6.7,-12.9,31,-12.6),(-6.9,0,-6.6,22),(7,-.6,16,-.3),(24,-.6,31.5,-.3))); b=R.uniform(1.4,3.4); a=_DS.spawn_actor_from_object(u.load_asset('/Engine/BasicShapes/Sphere'),u.Vector(R.uniform(r[0],r[2])*100,R.uniform(r[1],r[3])*100,z-8)); a.set_actor_scale3d(u.Vector(b,b*.5,R.uniform(.35,.6))) if r[2]-r[0]>1 else a.set_actor_scale3d(u.Vector(b*.5,b,.45)); a.static_mesh_component.set_material(0,kar); a.static_mesh_component.set_collision_profile_name('NoCollision'); a.static_mesh_component.set_cast_shadow(False); _d_et(a,'KarYigini')
def _c_otel(D,z,M,R):
    _orman(D,R,20,11,_agac_mat('Karli',Color_Multiply=(5.5,6.2,7.),Saturation=.06,Vertex_R__Color=(.92,.97,1.)),4.5,(.8,1.25))
D_SUS={'Karakol':_s_karakol,'Mezbaha':_s_mezbaha,'YatiliOkul':_s_okul,'Otel':_s_otel}
D_CEVRE={'Karakol':_c_karakol,'Mezbaha':_c_mezbaha,'YatiliOkul':_c_okul,'Otel':_c_otel}
D_AYR={'Karakol':(.46,.58,.95),'Mezbaha':(.66,.82,.62),'YatiliOkul':(.36,.54,1.),'Otel':(.55,.72,1.)}

def K_HAZIR(ad):
    """malzemeleri binadan once, birer birer uret"""
    L=[lambda:K_GOK(ad),K_DOKU]+{'Karakol':[K_SEHIR,K_KERESTE],'Mezbaha':[K_SAC,K_SACP,K_TUGLAK,K_KERESTE],'YatiliOkul':[K_TUGLA,K_TUGLAK,K_ARDUVAZ,K_KERESTE],'Otel':[K_TAS,K_KARCATI,K_KERESTE]}[ad]
    for f in L: f(); print('KONSEPT malzeme'); yield; yield

def OKUL_TABELA(z,m):
    _on('TabelaTas',m-2.45,z+452,m+2.45,z+528,.10,_boya('Levha',(.030,.042,.036),RozC=.95)); _on('TabelaCerc',m-2.55,z+444,m+2.55,z+452,.14,_boya('Altin',(.30,.19,.05),RozC=.35,Kir=.8)); _on('TabelaCerc',m-2.55,z+528,m+2.55,z+536,.14,_boya('Altin',(.30,.19,.05),RozC=.35,Kir=.8))
    _yazi('YATILI OKUL',m,-.27,z+498,56.,(232,218,176)); _yazi('KURULUŞ 1931',m,-.27,z+465,17.,(200,182,130)); _d_isik('p','TabelaIsik',m,-1.9,z+505,1500.,(1.,.78,.46),480.)

def _agac_otur(a,z,mat=None):
    """modelin zemini kendi merkezi (z=0); kokler onun altinda"""
    L=a.get_actor_location(); a.set_actor_location(u.Vector(L.x,L.y,z),False,False)
    if mat:
        c=a.static_mesh_component
        for i in range(c.get_num_materials()):
            if 'Leaves' in c.get_material(i).get_name(): c.set_material(i,mat)
