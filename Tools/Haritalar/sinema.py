# Yuzey + isik kalitesi (29.12). kimlik'ten SONRA exec edilir: M_KK_Yuzey'i zenginlestirir, bodrumlara evin mahzen tasini verir, lambalari sinematik kurar.
_mz=open(KOK+'Tools/Zemin/yuzey_24_12.py',encoding='utf-8').read(); GUR=_mz.split('GURULTU = """')[1].split('"""')[0]
_uk=open(KOK+'Tools/Zemin/ust_kat_25_12.py',encoding='utf-8').read()
_rs=lambda ad: _uk.split('\n'+ad+' = r"""')[1].split('"""')[0]
BT='/Game/Duvar/Tas/CrackedConcrete02/T_CrackedConcrete02_'; CW='/Game/Mahzen/DuvarTex/CastleWallSlates/T_Mahzen_Duvar_CastleWallSlates_'; KTX='/Game/assetler/Duvar/Catlak/T_DuvarCatlak_diff'
YUZEY=r'''
float3 n=abs(N); float3 q=P/Boyut; float2 uv; float3 T,B; float2 hz; bool zem=N.z>0.5, tav=N.z<-0.5;
if(n.z>n.x&&n.z>n.y){uv=q.xy;T=float3(1,0,0);B=float3(0,1,0);hz=P.xy;} else if(n.x>n.y){uv=float2(q.y,-q.z);T=float3(0,1,0);B=float3(0,0,-1);hz=float2(P.y+517.0,P.z);} else {uv=float2(q.x,-q.z);T=float3(1,0,0);B=float3(0,0,-1);hz=float2(P.x,P.z);}
float2 dx=ddx(uv)*0.75,dy=ddy(uv)*0.75; float uz=Parameters.ScreenPosition.w; float px=max(length(ddx(hz)),length(ddy(hz)));
float3 c=Renk.SampleGrad(RenkSampler,uv,dx,dy).rgb; float2 nn=Normal.SampleGrad(NormalSampler,uv,dx,dy).rg*2-1; nn.y=-nn.y; float r=Roz.SampleGrad(RozSampler,uv,dx,dy).r;
float2 uk=uv*0.137+0.31; float k2=Roz.SampleGrad(RozSampler,uk.yx*1.7,dx*.23,dy*.23).r;
float lum=dot(c,float3(.3,.59,.11)); float h=fmod(P.z-Taban+2920.0,292.0); float duvar=step(n.z,.5);
float sr=Serit+0.35*(G.n(hz/3.0)-0.5)*Leke; float alt=duvar*step(h,sr)*step(1,Serit); float cizgi=duvar*step(abs(h-sr),2.2)*step(1,Serit); float sup=duvar*step(h,9)*step(1,Serit);
float3 tint=lerp(Ust,Alt,alt); float3 a=lerp(c*tint*1.7,tint*(.45+1.1*lum),Boya); a=lerp(a,float3(.018,.018,.016),max(cizgi*.8,sup*.85)); float3 Ek=0;
if(Leke<=0.001){ float kir=saturate(Kir*(smoothstep(.35,.75,k2)*.55+duvar*exp(-h/28.0)*.75+duvar*smoothstep(225,285,h)*.35*k2)); a*=lerp(1,float3(.34,.30,.24),kir); Rough=saturate(r*RozC+kir*.18); Nor=normalize(N+(T*nn.x+B*nn.y)*Derin); return a; }
// --- yaslanmis mimari yuzey ---
float yak=1-smoothstep(150.0,480.0,uz); float put=yak>0.01?G.fbm(hz/1.2,3):0.5; float2 m1=Bn.SampleGrad(BnSampler,hz/38.0,ddx(hz)/38.0,ddy(hz)/38.0).rg*2-1;
a*=lerp(1.0,lerp(0.58,1.24,G.fbm(hz/float2(115,90)+3,4)),Leke); a*=lerp(1.0,0.70+0.60*put,yak*0.55*Leke);
if(zem){
  float bol=G.fbm(P.xy/150.0+21,4); float su=smoothstep(0.0,0.020,bol-(0.70-0.17*Islak)+0.10*(0.45-lum)+0.010*(put-0.5)); float isl=smoothstep(-0.10,0.02,bol-(0.70-0.17*Islak)); su*=step(0.01,Islak); isl*=step(0.01,Islak);
  float kd=(Kx1>Kx0)?max(0,min(min(P.x-Kx0,Kx1-P.x),min(P.y-Ky0,Ky1-P.y))):1000.0; float kg=G.fbm(P.xy/26.0+7,5); float kk=saturate(exp(-kd/(14.0+46.0*kg))*1.25); float ince=smoothstep(0.42,0.72,G.fbm(P.xy/5.5+33,5))*smoothstep(0.42,0.66,G.fbm(P.xy/85.0+7,5));
  float kr=saturate(kk+0.45*ince); a*=lerp(float3(1,1,1),float3(0.27,0.23,0.17),kk*0.92*Leke); a*=lerp(float3(1,1,1),float3(0.56,0.51,0.43),ince*0.60*Leke);
  float iz=smoothstep(0.62,0.74,G.fbm(float2(P.x*0.83+P.y*0.55,P.y*0.83-P.x*0.55)/float2(0.9,46.0),3))*yak; a*=1-0.10*iz*Leke;
  float asin=smoothstep(0.46,0.70,G.fbm(P.xy/80.0+51,4))*(1-kr); a*=1+0.22*asin*Leke;
  float toz=smoothstep(0.50,0.72,G.fbm(P.xy/22.0+17,4))*(1-isl); a=lerp(a,float3(0.105,0.098,0.084),toz*0.14*Leke);
  float kan=smoothstep(0.655,0.690,G.fbm(P.xy/58.0+90,5))*Kan; a=lerp(a,float3(0.022,0.0042,0.0032)*(0.6+0.8*put),kan*0.90);
  a*=lerp(1.0,0.62,isl); a*=lerp(1.0,0.72,su);
  Rough=clamp(r*RozC+0.24*kr+0.10*toz+0.12*(put-0.5)-0.10*asin-0.34*isl-0.20*kan,0.20,0.97); Rough=lerp(Rough,0.13,su);
  Nor=normalize(N+(T*nn.x+B*nn.y)*Derin*(1-0.96*su)+(T*m1.x+B*m1.y)*0.22*yak*(1-0.96*su)); return a;
}
if(tav){
  float w=G.fbm(P.xy/95.0+41,5); float ic=smoothstep(0.545,0.57,w); float hal=exp(-pow((w-0.553)/0.010,2)); a*=lerp(float3(1,1,1),float3(0.60,0.47,0.31),ic*0.75*Leke); a*=1-0.45*hal*Leke;
  float is_=smoothstep(0.45,0.72,G.fbm(P.xy/70.0+9,4)); a*=1-0.30*is_*Leke; float td=(Kx1>Kx0)?max(0,min(min(P.x-Kx0,Kx1-P.x),min(P.y-Ky0,Ky1-P.y))):1000.0; a*=1-0.60*exp(-td/(12.0+60.0*G.fbm(P.xy/30.0+3,4)))*Leke; float ck=Kc.SampleGrad(KcSampler,P.xy/300.0,ddx(P.xy)/300.0,ddy(P.xy)/300.0).g; float cat=(1-smoothstep(0.012,0.045,ck))*smoothstep(0.44,0.56,w); a*=1-0.85*cat*Leke;
  Rough=clamp(r*RozC+0.1,0.45,0.97); Nor=normalize(N+(T*nn.x+B*nn.y)*Derin+(T*m1.x+B*m1.y)*0.25*yak); return a;
}
float nemY=34.0+80.0*G.fbm(float2(hz.x/70.0,3.0),4); float nem=(1-smoothstep(nemY-26,nemY+16,h))*Leke;
float ak=smoothstep(0.55,0.73,G.fbm(float2(hz.x/7.5,hz.y/200.0),4))*smoothstep(0.36,0.60,G.fbm(hz/150.0+9,3))*smoothstep(20.0,190.0,h+60.0*G.fbm(hz.xx/30.0,2))*Leke;
float ck=Kc.SampleGrad(KcSampler,hz/310.0+0.37,ddx(hz)/310.0,ddy(hz)/310.0).g; float cat=(1-smoothstep(0.012,0.045,ck))*smoothstep(0.46,0.58,G.fbm(hz/140.0+5,3))*Leke;
a*=lerp(float3(1,1,1),float3(0.46,0.41,0.31),nem*(0.45+0.45*smoothstep(0.35,0.65,G.fbm(hz/8.0+19,4)))); a*=lerp(float3(1,1,1),float3(0.34,0.26,0.17),ak*0.85);
float tuz=exp(-pow((h-nemY-4.0)/7.0,2))*smoothstep(0.45,0.65,G.fbm(hz/9.0+71,4)); a+=float3(0.050,0.048,0.040)*tuz*Leke*0.6;
float sur=smoothstep(0.66,0.78,G.fbm(float2(hz.x/42.0,hz.y/0.8)+13,3))*exp(-pow((h-88.0)/24.0,2)); a*=1-0.35*sur*Leke;
float2 kab=0; float ro=clamp(r*RozC+0.12*(put-0.5)+0.10*k2-0.22*ak-0.18*nem,0.24,0.97); float nz=1.0;
if(Soyuk>0.01){
  #define SOY(p) (G.fbm((p)/float2(46,58)+Taban*0.013,5)+0.055*G.fbm((p)/5.5+31,3)-0.0275)
  float esik=lerp(0.80,0.555,Soyuk)-0.055*nem-0.040*ak-0.05*smoothstep(235.0,285.0,h); float d=SOY(hz)-esik; float ye=0.0035+px*0.0022; float m=smoothstep(0.0,ye,d);
  if(d>-0.05){ float3 u1=Bc.SampleGrad(BcSampler,hz/170.0,ddx(hz)/170.0,ddy(hz)/170.0).rgb; float2 un=Bn.SampleGrad(BnSampler,hz/170.0,ddx(hz)/170.0,ddy(hz)/170.0).rg*2-1; float ul=dot(u1,float3(.3,.59,.11));
    float3 siva=lerp(ul.xxx,u1,0.45)*float3(1.02,0.92,0.78)*1.75*lerp(0.55,1.15,G.fbm(hz/19.0+61,4))*lerp(1.0,0.55,saturate(nem+ak)); float ast=1-smoothstep(0.012,0.020,d+0.010*(G.n(hz/1.7)-0.5)); siva=lerp(siva,siva*1.15+0.030,ast*0.55);
    siva*=lerp(0.40,1.0,smoothstep(0.0,0.012,d)); if(Tugla>0.5&&d>0){
      float3 V=normalize(Parameters.CameraVector); float vn=max(dot(V,N),0.22); float2 vt=float2(dot(V,T),V.z)/vn; float dr=3.2; float2 hb=hz-vt*dr; float kenar=0;
      if(uz<700.0){ [loop] for(int i=1;i<=6;i++){ float2 ht=hz-vt*dr*i/6.0; if(SOY(ht)-esik<0){ kenar=1; hb=ht; break; } } }
      float2 bq=hb/float2(23.0,7.6); bq.x+=0.5*step(0.5,frac(bq.y*0.5)); bq+=0.05*(float2(G.n(hb/4.0),G.n(hb/4.0+9))-0.5); float2 bi=floor(bq), bf=frac(bq); float2 be=min(bf,1-bf)*float2(23.0,7.6); float hr=smoothstep(0.35,1.0,min(be.x,be.y)+0.5*(G.n(hb/0.9)-0.5));
      float rn=frac(sin(dot(bi,float2(12.9898,78.233)))*43758.5); float doku=0.55+0.9*G.fbm(hb/3.0+bi*3.1,4); float3 tg=lerp(float3(0.088,0.038,0.024),float3(0.046,0.027,0.021),rn)*doku; tg=lerp(tg,float3(0.030,0.028,0.026),step(0.90,rn)*0.8); float3 hc=float3(0.115,0.105,0.088)*(0.4+0.8*G.fbm(hb/1.6,3));
      float2 bg=(bf-0.5)*2; float2 by=float2(sign(bg.x)*smoothstep(0.90,1.0,abs(bg.x)),sign(bg.y)*smoothstep(0.72,1.0,abs(bg.y)));
      siva=lerp(hc*0.6,tg,hr)*lerp(1.0,0.45,saturate(nem+ak)); siva=lerp(siva,float3(0.105,0.095,0.075)*(0.5+0.7*put),kenar); float dg=SOY(hz+float2(0,5.5))-esik; siva*=lerp(1.0,0.30,(1-smoothstep(0.0,0.035,dg))*(1-kenar)); siva*=lerp(0.35,1.0,smoothstep(0.0,0.02,d)+kenar);
      un=lerp(un*0.8+by*float2(0.9,-0.9),un*0.4,kenar); }
    if(Briket>0.5) siva=ul*float3(0.97,1.0,0.98)*0.60*(0.45+0.65*G.fbm(hz/7.0+61,4))*lerp(1.0,0.5,saturate(nem+ak));
    a*=1+(Briket>0.5?0.10:0.30)*exp(-pow(d/0.006,2))*(1-m); a=lerp(a,siva,m); ro=lerp(ro,0.92,m); nn=lerp(nn,un*0.9,m);
    if(uz<950.0){ float ep=0.45+px*0.6; float d1=SOY(hz+float2(ep,0))-esik, d2=SOY(hz+float2(0,ep))-esik;
  #define BSM(v) smoothstep(-0.004,ye+0.006,v)
      kab=float2(BSM(d)-BSM(d1),BSM(d)-BSM(d2))*(0.55/ep)*-1.0; } }
}
if(Briket>0.5){ kab*=0.35;
  float2 bo=float2(BrX,BrY); float2 bq=float2(hz.x/bo.x,h/bo.y); bq.x+=Ofs*step(0.5,frac(bq.y*0.5)); float2 bi=floor(bq),bf=frac(bq); float2 bk=min(bf,1-bf)*bo+0.22*lerp(0.15,1.0,step(Sir,0.01))*(G.n(hz/2.3)-0.5); float yum=max(px,0.05); float gor=saturate(1.3-px/1.6);
  float ge=lerp(0.22,0.12,Sir),ku=lerp(0.55,0.28,Sir)+yum; float ici=step(h,BrH); float2 oy=1-smoothstep(ge,ge+ku,bk); oy*=ici; float derz=max(oy.x,oy.y)*gor; float rn=frac(sin(dot(bi,float2(12.9898,78.233)))*43758.5);
  a*=lerp(1.0,lerp(0.86,1.12,rn),ici)*lerp(1.0,0.66,derz); float2 eg=smoothstep(ge-0.3,ge+0.1,bk)*(1-smoothstep(ge+ku*0.7,ge+ku*1.5,bk))*gor; kab-=float2(sign(bf.x-0.5)*eg.x*(1-oy.y),sign(bf.y-0.5)*eg.y)*0.55*ici;
  if(Sir>0.01){ float kay=step(1.0-Eksik*smoothstep(0.35,0.70,G.fbm(bi/5.0+11,3))*2.2,frac(rn*7.31+0.17))*ici; float catk=step(0.90,frac(rn*3.77))*ici*(1-smoothstep(0.0,0.05+px*0.03,abs(G.n(hz/9.0+rn*50)-0.5)));
    float3 hrc=float3(0.075,0.070,0.060)*(0.45+0.8*G.fbm(hz/2.2+31,4)); a=lerp(a,hrc,kay*(1-derz)); a*=1-0.7*catk; ro=lerp(ro,lerp(clamp(0.16+0.30*k2+0.25*nem,0.12,0.6),0.95,kay),ici*Sir); kab+=kay*eg*1.2; m1*=lerp(1.0,0.15,ici*(1-kay)); nn*=lerp(1.0,0.10,ici); }
  if(uz<520.0&&Sir<0.01){ float gz=G.n(hz/0.55+7)*0.65+G.n(hz/0.23+3)*0.35; float dl=smoothstep(0.70,0.80,gz)*(1-smoothstep(260.0,520.0,uz)); a*=1-0.45*dl; ro=lerp(ro,0.9,dl); }
  ro=lerp(ro,0.92,derz*0.7); }
float kb=G.fbm(hz/float2(30,36)+11,5)+0.13*nem+0.15*smoothstep(205.0,285.0,h)-0.12; float kuf=smoothstep(0.50,0.74,kb)*smoothstep(0.40,0.62,G.fbm(hz/2.6+5,3)+0.55*smoothstep(0.62,0.80,kb))*Leke; a=lerp(a,float3(0.012,0.013,0.009)*lerp(0.5,1.7,put),kuf*0.62); ro=lerp(ro,0.94,kuf*0.6);
a*=lerp(1.0,0.45,smoothstep(262.0,281.0,h)*Leke); a*=lerp(1.0-0.55*Leke,1.0,smoothstep(0.0,13.0,h)); a*=1-0.88*cat;
Rough=ro; Nor=normalize(N+(T*nn.x+B*nn.y)*Derin+(T*m1.x+B*m1.y)*0.24*yak*nz-(T*kab.x+float3(0,0,1)*kab.y)*0.9); return a;
'''
def _grafik(m,kod,dok,skaler=(),vektor=(),para=True,spec=None):
    ML.delete_all_material_expressions(m); m.set_editor_property('tangent_space_normal',False)
    E=lambda c,x,y: ML.create_material_expression(m,c,x,y); cu=E(u.MaterialExpressionCustom,-300,0); g=[('P',E(u.MaterialExpressionWorldPosition,-900,-500)),('N',E(u.MaterialExpressionVertexNormalWS,-900,-400))]; T_=u.MaterialSamplerType
    for i,(ad,y,par) in enumerate(dok):
        t=u.load_asset(y); cs=str(t.get_editor_property('compression_settings')); e=E(u.MaterialExpressionTextureObjectParameter if par else u.MaterialExpressionTextureObject,-900,-300+i*150)
        if par: e.set_editor_property('parameter_name',ad)
        e.set_editor_property('texture',t); e.set_editor_property('sampler_type',T_.SAMPLERTYPE_NORMAL if 'NORMALMAP' in cs else T_.SAMPLERTYPE_COLOR if t.get_editor_property('srgb') else T_.SAMPLERTYPE_MASKS if 'MASKS' in cs else T_.SAMPLERTYPE_LINEAR_GRAYSCALE if 'GRAYSCALE' in cs else T_.SAMPLERTYPE_LINEAR_COLOR); g.append((ad,e))
    for i,(ad,v) in enumerate(skaler): e=E(u.MaterialExpressionScalarParameter,-1200,i*80); e.set_editor_property('parameter_name',ad); e.set_editor_property('default_value',v); g.append((ad,e)); ad[0]=='K' and ad[1] in 'xy' and (e.set_editor_property('use_custom_primitive_data',True),e.set_editor_property('primitive_data_index',('Kx0','Ky0','Kx1','Ky1').index(ad)))
    for i,(ad,v) in enumerate(vektor): e=E(u.MaterialExpressionVectorParameter,-1200,1200+i*160); e.set_editor_property('parameter_name',ad); e.set_editor_property('default_value',u.LinearColor(*v,1)); g.append((ad,e))
    I=[]
    for ad,_ in g: i=u.CustomInput(); i.set_editor_property('input_name',ad); I.append(i)
    cu.set_editor_property('inputs',I); cu.set_editor_property('code',GUR+kod); cu.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3); o=[]
    for ad,t in (('Rough',u.CustomMaterialOutputType.CMOT_FLOAT1),('Nor',u.CustomMaterialOutputType.CMOT_FLOAT3)): w=u.CustomOutput(); w.set_editor_property('output_name',ad); w.set_editor_property('output_type',t); o.append(w)
    cu.set_editor_property('additional_outputs',o); ok=all([ML.connect_material_expressions(e,'',cu,ad) for ad,e in g]+[ML.connect_material_property(cu,c,p) for c,p in (('',u.MaterialProperty.MP_BASE_COLOR),('Rough',u.MaterialProperty.MP_ROUGHNESS),('Nor',u.MaterialProperty.MP_NORMAL))])
    if spec is not None: e=E(u.MaterialExpressionConstant,-300,500); e.set_editor_property('r',spec); ML.connect_material_property(e,'',u.MaterialProperty.MP_SPECULAR)
    ML.recompile_material(m); EL.save_loaded_asset(m); print('MALZEME',m.get_name(),'baglanti',ok,'komut',ML.get_statistics(m).num_pixel_shader_instructions)
def _mat(ad):
    y=KL+'/'+ad; return u.load_asset(y) if EL.does_asset_exist(y) else u.AssetToolsHelpers.get_asset_tools().create_asset(ad,KL,u.Material,u.MaterialFactoryNew())
def yuzeyler_kur():
    PL_='/Game/AmbientCG/PaintedPlaster017/T_PaintedPlaster017_'
    _grafik(malzeme(),YUZEY,[('Renk',PL_+'Color',True),('Normal',PL_+'NormalGL',True),('Roz',PL_+'Roughness',True),('Bc',BT+'diff',False),('Bn',BT+'nor_gl',False),('Kc',KTX,False)],(('Boyut',220.),('Serit',122.),('Taban',356.),('Boya',1.),('Kir',.8),('RozC',.9),('Derin',.7),('Leke',0.),('Soyuk',0.),('Tugla',0.),('Briket',0.),('BrX',40.),('BrY',20.),('Ofs',.5),('BrH',400.),('Sir',0.),('Eksik',0.),('Islak',0.),('Kan',0.),('Kx0',0.),('Ky0',0.),('Kx1',0.),('Ky1',0.)),(('Ust',(.42,.40,.31)),('Alt',(.055,.10,.075))))
    m=_rs('MAHZEN').strip(); m=m.replace('Nrm=N0; Rgh=R0; return C0*0.6;','Nor=N; Rough=0.9; return float3(0.02,0.02,0.018);').replace('float yy=P.z-(ust?643.0:350.0);','float yy=fmod(P.z-Taban+2920.0,292.0);').replace('bool ust=P.z>620.0;','bool ust=false;').replace('Rgh','Rough').replace('Nrm','Nor').replace('*0.190*','*0.62*')
    _grafik(_mat('M_KK_Tas'),m,[('Kt',CW+'BC',False),('Kn',CW+'N',False),('Ko',CW+'ORH',False),('Bn',BT+'nor_gl',False),('Bc',BT+'diff',False)],(('Taban',356.),),spec=.2)
    m=_uk.split('\nLEVHA = r"""')[1].split('""".replace')[0].replace('DLO','0.286').replace('DHI','0.420').strip().replace('if(N.z<0.6){ Nrm=N0; Rgh=R0; return C0; }','if(N.z<0.6){ Nor=N; Rough=0.9; return float3(0.02,0.02,0.018); }').replace('if(P.z<620.0){','{',1).replace('Rgh','Rough').replace('Nrm','Nor')
    _grafik(_mat('M_KK_Levha_Zemin'),m,[('Bd',BT+'disp',False),('Bc',BT+'diff',False),('Bn',BT+'nor_gl',False),('Kc',KTX,False)])
# mimari malzemelerin yaslanma degerleri: Leke, Soyuk (boya dokulmesi), Islak (su birikintisi), Kan, Derin
YAS={'MI_KK_MezKaro':dict(Leke=1.,Soyuk=.30,Tugla=0.,Briket=1.,BrX=15.,BrY=15.,Ofs=0.,BrH=211.,Sir=1.,Eksik=.16,Derin=.25),'MI_KK_OkulKaroDuvar':dict(Leke=.9,Soyuk=.47,Tugla=0.,Briket=1.,BrX=20.,BrY=10.,Ofs=.5,BrH=131.,Sir=1.,Eksik=.12,Derin=.25),'MI_KK_DuvarBriket':dict(Leke=.85,Soyuk=.40,Tugla=0.,Briket=1.,Derin=.16),'MI_KK_Metal':dict(Leke=.9,Kir=1.3,Derin=.8),'MI_KK_MezMetal':dict(Leke=1.,Kan=.9,Kir=1.5,Derin=.8),'MI_KK_Levha':dict(Leke=.6,Soyuk=.0,Derin=.4),'MI_KK_Duvar':dict(Leke=.9,Soyuk=.58,Tugla=1.,Derin=.38),'MI_KK_Tavan':dict(Leke=1.,Derin=.45),'MI_KK_Zemin':dict(Leke=.85,Islak=.45,Derin=.7),'MI_KK_Fayans':dict(Leke=.7,Islak=.35,Derin=.8),'MI_KK_ZeminBeton':dict(Leke=1.,Islak=.75,Derin=.9),
 'MI_KK_MezFayans':dict(Leke=1.,Soyuk=.22,Derin=.9),'MI_KK_MezZemin':dict(Leke=1.,Islak=.95,Kan=1.,Derin=.9),'MI_KK_OkulDuvar':dict(Leke=.85,Soyuk=.46,Derin=.38),'MI_KK_OkulKaro':dict(Leke=.85,Islak=.35,Derin=.7),'MI_KK_OkulParke':dict(Leke=.9,Islak=.0,Derin=.8),'MI_KK_OkulFayans':dict(Leke=.8,Islak=.4,Derin=.8),
 'MI_KK_OtelHali':dict(Leke=.9,Derin=.9),'MI_KK_OtelParke':dict(Leke=.85,Derin=.8),'MI_KK_OtelKaro':dict(Leke=.8,Islak=.3,Derin=.7),'MI_KK_OtelFayans':dict(Leke=.8,Soyuk=.15,Islak=.35,Derin=.8),
 'MI_KK_Bez':dict(Leke=.8),'MI_KK_Havlu':dict(Leke=.7),'MI_KK_Kumas':dict(Leke=.8),'MI_KK_Kabin':dict(Leke=.9),'MI_KK_Pirinc':dict(Leke=.6),'MI_KK_DuvarBodrum':dict(Leke=.9)}
_ornek0=ornek
def ornek(ad,tex,**k): k.update(YAS.get(ad,{})); return _ornek0(ad,tex,**k)
# --- isik ---
class Sinema:
    TASODA=(); SOGUK=(.62,.80,1.)
    def dekor(s):
        t=u.load_asset(KL+'/M_KK_Tas'); s.M['bodrum']=t; super().dekor()
    def _spot(s,l,oda,x,y,z,g,renk,dis,ic,menzil,golge,rot=None,hacim=1.2):
        a=S.spawn_actor_from_class(u.SpotLight,u.Vector(x,y,z),rot or u.Rotator(0,-90,0)); q=a.spot_light_component; q.set_mobility(u.ComponentMobility.MOVABLE); q.set_editor_property('intensity_units',u.LightUnits.CANDELAS); q.set_intensity(g); q.set_attenuation_radius(menzil); q.set_light_color(u.LinearColor(*renk,1)); q.set_outer_cone_angle(dis); q.set_inner_cone_angle(ic); q.set_cast_shadows(golge)
        for n,v in (('source_radius',9.),('soft_source_radius',14.),('max_draw_distance',3500.),('max_distance_fade_range',500.),('volumetric_scattering_intensity',hacim),('specular_scale',.22)): q.set_editor_property(n,v)
        s.kayit(a,l+oda,'Isik'); return a
    ANAG=30.; DOLG=3.4
    def isik(s):
        super().isik(); L=[a for a in s.akt if isinstance(a,u.PointLight)]
        for a in L:
            q=a.point_light_component; ad=a.get_actor_label(); p=a.get_actor_location(); g=q.intensity; c=q.get_light_color(); rk=(c.r,c.g,c.b)
            if '_Isik_' in ad:
                oda=ad.split('_Isik_')[1]; kor=oda.startswith('K '); s._spot('Spot_',oda,p.x,p.y,p.z,g*s.ANAG,rk,68. if kor else 74.,18. if kor else 26.,900.,True)
                q.set_intensity(g*s.DOLG); q.set_cast_shadows(False); q.set_light_color(u.LinearColor(*[.55*rk[i]+.45*s.SOGUK[i] for i in range(3)],1)); q.set_editor_property('volumetric_scattering_intensity',.25); q.set_editor_property('source_radius',30.); q.set_editor_property('source_length',0.); q.set_editor_property('specular_scale',.15)
        # sahnedeki gercek isik kaynaklari: masa lambasi, samdan, ekran
        for a in list(s.akt):
            if not isinstance(a,u.StaticMeshActor) or not a.static_mesh_component.static_mesh: continue
            n=a.static_mesh_component.static_mesh.get_name().lower(); o,e=a.get_actor_bounds(False); oda=str(a.get_folder_path()).split('/')[-1]
            if 'desk_lamp' in n and e.z>12: s._pr(oda,o.x,o.y,o.z+e.z*.45,240.,(1.,.62,.30),380.)
            elif 'candleholder' in n: s._pr(oda,o.x,o.y,o.z+e.z+7,120.,(1.,.50,.18),330.)
            elif 'lantern' in n and e.z>8: s._pr(oda,o.x,o.y,o.z,150.,(1.,.55,.22),340.)
            elif n in ('g_crt','g_lcd'): r=a.get_actor_forward_vector(); s._pr(oda,o.x,o.y,o.z+e.z+6,55.,(.45,.85,.80),260.)
            elif n=='g_ekranduvar': s._pr(oda,o.x,o.y,o.z,210.,(.42,.80,.85),520.)
        for a in L:
            if '_Nokta_' in a.get_actor_label(): a.point_light_component.set_intensity(a.point_light_component.intensity*4)
        for a in s.akt:
            if isinstance(a,u.Light): a.set_editor_property('tags',['ElektrikDisi']+(['LanetEsik'] if '_Pratik_' in a.get_actor_label() or '_Nokta_' in a.get_actor_label() else []))
        print('ISIK',sum(isinstance(a,u.SpotLight) for a in s.akt),'ana',sum('_Pratik_' in a.get_actor_label() for a in s.akt),'kucuk')
    def _pr(s,oda,x,y,z,g,rk,m):
        for b in s.akt:
            if '_Pratik_' in b.get_actor_label() and (b.get_actor_location()-u.Vector(x,y,z)).length()<70: return
        l=S.spawn_actor_from_class(u.PointLight,u.Vector(x,y,z)); q=l.point_light_component; q.set_mobility(u.ComponentMobility.MOVABLE); q.set_editor_property('intensity_units',u.LightUnits.CANDELAS); q.set_intensity(g*6); q.set_attenuation_radius(m); q.set_light_color(u.LinearColor(*rk,1)); q.set_cast_shadows(False); q.set_editor_property('source_radius',4.); q.set_editor_property('max_draw_distance',2200.); q.set_editor_property('volumetric_scattering_intensity',1.); s.kayit(l,'Pratik_'+oda,'Isik')
    def kur(s):
        super().kur(); s._duz(); t=u.load_asset(KL+'/M_KK_Tas'); z=u.load_asset(KL+'/M_KK_Levha_Zemin'); bd=[k for k in s.katlar if k in s.BODRUM or k=='Bodrum']
        for a in s.akt:
            ad=a.get_actor_label()
            if any(ad.startswith('KK_Duvar_'+k[:2]) for k in bd): a.static_mesh_component.set_material(0,t)
            elif ad.startswith('KK_Zemin_') and ad[9:] in s.K and s.K[ad[9:]] in bd: a.static_mesh_component.set_material(0,z)
    def _ekran(s):
        """kit ekranlarinin UV'si metre cinsinden, goruntu siyah kalir: her cam parcasinin onune 0-1 UV'li duzlem"""
        n=0; B=u.MathLibrary
        for a in list(s.akt):
            if not isinstance(a,u.StaticMeshActor) or not a.static_mesh_component.static_mesh: continue
            c=a.static_mesh_component; me=c.static_mesh
            if me.get_name() not in ('G_EkranDuvar','G_LCD','G_CRT'): continue
            sec=1 if me.get_name()=='G_LCD' else 2; v=u.ProceduralMeshLibrary.get_section_from_static_mesh(me,0,sec)[0]; T=a.get_actor_transform()
            duvar=len(v)>96; zo=(max(k.z for k in v)+min(k.z for k in v))/2
            for i in range(0,len(v),96):
                q=[k for k in v if round(k.x/50)==i//96%5-2 and (k.z>zo)==(i//96>4)] if duvar else v; X=[k.x for k in q]; Y=[k.y for k in q]; Q=[k.z for k in q]; w,h=max(X)-min(X),max(Q)-min(Q)
                m=c.get_material(sec) if len(v)==96 else u.load_asset(KL+'/MI_KK_Dongu_0%d'%((1,2,3,4,6,7,9)[(i//96)%7]))
                o=B.transform_location(T,u.Vector((max(X)+min(X))/2,max(Y)+.4,(max(Q)+min(Q))/2)); r=B.make_rot_from_zx(B.transform_direction(T,u.Vector(0,1,0)),B.transform_direction(T,u.Vector(1,0,0)))
                e=S.spawn_actor_from_object(u.load_asset('/Engine/BasicShapes/Plane'),o,r); e.set_actor_scale3d(u.Vector(w*.97/100,h*.97/100,1)); k=e.static_mesh_component; k.set_material(0,m); k.set_collision_profile_name('NoCollision'); k.set_cast_shadow(False); s.kayit(e,'EkranYuzu','Esya/Ekran'); n+=1
        print('EKRAN',n)
    def _duz(s):
        """duz renkli kit malzemelerini eskitilmis yuzeyle degistirir"""
        o=lambda ad,tex,r,**k: _ornek0('MI_KK_G_'+ad,tex,Ust=r,Alt=r,Serit=0.,**{**dict(Boyut=90.,Kir=.7,Boya=1.,Leke=.75,Derin=.5,RozC=1.),**k})
        D={'MI_G_Kagit':[o('Kagit','Plaster001',(.30,.255,.165)),o('Kagit2','Plaster001',(.24,.21,.15))],'MI_G_Kirmizi':[o('Kirmizi','Plaster001',(.13,.020,.016)),o('Lacivert','Plaster001',(.020,.030,.055)),o('Haki','Plaster001',(.050,.052,.028)),o('Siyah','Plaster001',(.018,.017,.016))],'MI_G_Ahsap':[o('Ahsap','WoodFloor051',(.078,.050,.031),Boya=0.,Boyut=130.,Leke=1.,Kir=1.3)],'MI_G_Karton':[o('Karton','Plaster001',(.17,.115,.062))],'MI_G_Koyu':[o('Koyu','Metal032',(.050,.052,.050),RozC=.85)]}; n=0
        for a in s.akt:
            if not isinstance(a,u.StaticMeshActor) or not a.static_mesh_component.static_mesh or '_Lamba_' in a.get_actor_label(): continue
            c=a.static_mesh_component
            for i,m in enumerate(c.get_materials()):
                if m and m.get_name() in D: c.set_material(i,s.rs.choice(D[m.get_name()])); n+=1
        def kopya(yol,ad,sk=(),vk=()):
            y=KL+'/'+ad; m=u.load_asset(y) if EL.does_asset_exist(y) else EL.duplicate_asset(yol,y)
            for q,v in sk: ML.set_material_instance_scalar_parameter_value(m,q,v)
            for q,v in vk: ML.set_material_instance_vector_parameter_value(m,q,u.LinearColor(*v,1))
            ML.update_material_instance(m); EL.save_loaded_asset(m); return m
        kol=None
        for a in s.akt:
            if not isinstance(a,u.StaticMeshActor) or not a.static_mesh_component.static_mesh: continue
            c=a.static_mesh_component; n=c.static_mesh.get_name()
            for i,m in enumerate(c.get_materials()):
                if m and m.get_name().startswith('MI_G_Dongu'): c.set_material(i,kopya(m.get_path_name().split('.')[0],'MI_KK_'+m.get_name()[5:],(('Isik',450.),('Gain',3.2))))
                elif n=='office_chair' and m and isinstance(m,u.MaterialInstance): kol=kol or kopya(m.get_path_name().split('.')[0],'MI_KK_OfisKoltuk',(),(('BaseColorFactor',(.035,.032,.028)),)); c.set_material(i,kol)
        dk=o('DemirKapi','Metal032',(.060,.066,.062),Leke=1.,Kir=1.4)
        for a in s.akt:
            if isinstance(a,u.StaticMeshActor) and a.static_mesh_component.static_mesh:
                c=a.static_mesh_component
                for i,m in enumerate(c.get_materials()):
                    if m is None: c.set_material(i,dk)
        s._ekran()
        F=u.load_asset(KL+'/F_KK_Tabela')
        for a in s.akt:
            if isinstance(a,u.TextRenderActor): a.text_render.set_font(F)
        print('DUZ',n,'yazi tipi',F is not None)
class Karakol3(Sinema,Karakol2): pass
class Mezbaha3(Sinema,Mezbaha2):
    ANAG=22.; DOLG=2.6
    def malz(s): super().malz(); s.M['metal']=ornek('MI_KK_MezMetal','Metal032',Ust=(.075,.080,.075),Alt=(.075,.080,.075),Serit=0.,Boyut=90.,Kir=1.5)
class Okul3(Sinema,Okul2): ANAG=27.; DOLG=3.
class Otel3(Sinema,Otel2):
    ANAG=15.; DOLG=1.7
    def malz(s):
        super().malz(); y=KL+'/MI_KK_OtelDesen2'; m=u.load_asset(y) if EL.does_asset_exist(y) else EL.duplicate_asset(KL+'/MI_KK_OtelDesen',y)
        for q,v in (('Zemin',(.150,.026,.022)),('Desen',(.300,.175,.080))): ML.set_material_instance_vector_parameter_value(m,q,u.LinearColor(*v,1))
        ML.set_material_instance_scalar_parameter_value(m,'Yirtik',.40); ML.update_material_instance(m); EL.save_loaded_asset(m); s.M['duvar']=m
        s.M['zemin']=ornek('MI_KK_OtelHali','Carpet016',Ust=(.070,.011,.009),Alt=(.070,.011,.009),Serit=0.,Boyut=120.,Kir=1.1,Boya=.8)
