"""Kutuphane (1. kat) malzemeleri: M_Ceviz, M_EskiKagit, M_TavanEski, M_KitapKapak, M_KitapDuz. Klasor: /Game/Mahzen/Kutuphane. Dunya olcekli, UV istemez."""
import unreal as u, traceback, json
MEL = u.MaterialEditingLibrary; MP = u.MaterialProperty; AT = u.AssetToolsHelpers.get_asset_tools(); EAL = u.EditorAssetLibrary
K = '/Game/Mahzen/Kutuphane'; F1 = u.CustomMaterialOutputType.CMOT_FLOAT1; F3 = u.CustomMaterialOutputType.CMOT_FLOAT3; RAPM = []
_s = open(u.SystemLibrary.get_project_directory() + 'Tools/Zemin/yuzey_24_12.py', encoding='utf-8').read()
GUR = _s.split('GURULTU = """')[1].split('"""')[0]
def kur(ad, dokular, skaler, kod, ornek=False, vektor=()):
    y = K + '/' + ad
    m = u.load_asset(y) if EAL.does_asset_exist(y) else AT.create_asset(ad, K, u.Material, u.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m); m.set_editor_property('tangent_space_normal', False)
    def e(s, **o):
        x = MEL.create_material_expression(m, getattr(u, 'MaterialExpression' + s), -900, 0)
        for a, v in o.items(): x.set_editor_property(a, v)
        return x
    g = [('P', e('WorldPosition')), ('N', e('VertexNormalWS'))]
    S = u.MaterialSamplerType
    for a, yol in dokular:
        t = u.load_asset(yol); c = str(t.get_editor_property('compression_settings'))
        tip = S.SAMPLERTYPE_NORMAL if 'NORMALMAP' in c else S.SAMPLERTYPE_COLOR if t.get_editor_property('srgb') else S.SAMPLERTYPE_MASKS if 'MASKS' in c else S.SAMPLERTYPE_LINEAR_GRAYSCALE if 'GRAYSCALE' in c else S.SAMPLERTYPE_LINEAR_COLOR
        g.append((a, e('TextureObject', texture=t, sampler_type=tip)))
    for a, v in skaler: g.append((a, e('ScalarParameter', parameter_name=a, default_value=v)))
    for a, v in vektor: g.append((a, e('VectorParameter', parameter_name=a, default_value=u.LinearColor(*v, 1))))
    if ornek: g.append(('Rast', e('PerInstanceRandom')))
    c = e('Custom', output_type=F3); gi = []
    for a, _ in g: i = u.CustomInput(); i.set_editor_property('input_name', a); gi.append(i)
    c.set_editor_property('inputs', gi); co = []
    for a, t in (('Nrm', F3), ('Rgh', F1)): o = u.CustomOutput(); o.set_editor_property('output_name', a); o.set_editor_property('output_type', t); co.append(o)
    c.set_editor_property('additional_outputs', co); c.set_editor_property('code', GUR + kod)
    ok = [MEL.connect_material_expressions(x, '', c, a) for a, x in g] + [MEL.connect_material_property(c, a, p) for a, p in (('', MP.MP_BASE_COLOR), ('Nrm', MP.MP_NORMAL), ('Rgh', MP.MP_ROUGHNESS))]
    if ornek: MEL.set_material_usage(m, u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    MEL.recompile_material(m); st = MEL.get_statistics(m); EAL.save_loaded_asset(m, False)
    RAPM.append('%s baglanti=%s komut=%d' % (ad, all(ok), st.num_pixel_shader_instructions)); return m
def orn(ad, ana, skaler=(), vektor=()):
    y = K + '/' + ad
    m = u.load_asset(y) if EAL.does_asset_exist(y) else AT.create_asset(ad, K, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(m, ana)
    for a, v in skaler: MEL.set_material_instance_scalar_parameter_value(m, a, v)
    for a, v in vektor: MEL.set_material_instance_vector_parameter_value(m, a, u.LinearColor(*v, 1))
    MEL.update_material_instance(m); EAL.save_loaded_asset(m, False); return m
W = '/Game/AmbientCG/Wood066/T_Wood066_'; D = '/Game/assetler/Duvar/Textures/decrepit_wallpaper_'; PL = '/Game/AmbientCG/PaintedPlaster015/T_PaintedPlaster015_'; ME = '/Game/AmbientCG/Marble012/T_Marble012_'
CEVIZ = r"""
float Z0=P.z>620?643.0:351.0; float3 an=abs(N); bool ust=an.z>0.6; bool xe=an.y>an.x; float h=xe?P.x:P.y; float3 H=xe?float3(1,0,0):float3(0,1,0);
float boy,en; float3 B,E;
if(ust){ bool bx=Yon>0.5; boy=bx?P.x:P.y; en=bx?P.y:P.x; B=bx?float3(1,0,0):float3(0,1,0); E=bx?float3(0,1,0):float3(1,0,0); }
else if(Dikey>0.5){ boy=P.z; en=h; B=float3(0,0,1); E=H; } else { boy=h; en=P.z; B=H; E=float3(0,0,1); }
float k=G.h(floor(float2(en/11.0,boy/210.0)+0.37));
float2 uv=float2(boy/105.0+k*3.7,en/70.0+k*0.6);
float3 a=Texture2DSample(Tc,TcSampler,uv).rgb; float2 n=Texture2DSample(Tn,TnSampler,uv).rg*2-1; float r=Texture2DSample(Tr,TrSampler,uv).r;
float l=dot(a,float3(0.299,0.587,0.114)); a=lerp(l.xxx,a,0.72)*Koyu*lerp(0.86,1.12,G.n(float2(en/30,boy/90)));
float asin=saturate((G.fbm(float2(h,P.z)/7.0,4)-0.60)*5); a=lerp(a,a*1.55+0.006,asin*0.55);
float hz=P.z-Z0; if(BoyaMik>0.01){ float bk=G.fbm(float2(h,P.z)/float2(4.5,10)+11,5)*0.62+G.fbm(float2(h,P.z)/60+3,3)*0.38+0.09*saturate((22-hz)/22); float so=smoothstep(0.615,0.63,bk); float yip=saturate((G.fbm(float2(h,P.z)/float2(26,40)+31,5)-0.42)*2.6); float3 bo=Boya*0.62*lerp(1.05,0.55,yip)*lerp(0.80,1.06,l*3); a=lerp(bo,a*0.75,so); r=lerp(0.35,r,so); } float kir=saturate((G.fbm(float2(h,P.z)/15,4)-0.40)*2.4)*saturate(1.2-hz/28); a*=lerp(1,0.4,kir);
float toz=ust&&N.z>0?saturate(0.35+0.6*G.fbm(P.xy/16,3)):0; a=lerp(a,float3(0.085,0.078,0.066),toz*0.55);
Rgh=clamp(lerp(0.42+0.35*r,0.9,saturate(kir*0.6+toz+asin*0.3)),0.38,0.95);
Nrm=normalize(N+B*n.x*0.55+E*n.y*0.55); return a;
"""
KAGIT = r"""
float Z0=P.z>620?643.0:351.0; bool xe=abs(N.y)>abs(N.x); float h=xe?P.x:P.y; float v=P.z; float yy=v-Z0; float3 H=xe?float3(1,0,0):float3(0,1,0);
float2 uv=float2(h/170.0,-v/170.0);
float3 d=Texture2DSample(Tc,TcSampler,uv).rgb; float2 n=Texture2DSample(Tn,TnSampler,uv).rg*2-1; float eski=saturate(dot(d,float3(0.3,0.59,0.11))/0.22);
float2 c=float2(h/21.0,v/30.0); float sat=floor(c.y); c.x+=0.5*frac(sat*0.5)*2; float2 f=frac(c)-0.5; float2 p=float2(abs(f.x),f.y);
float px=max(fwidth(h/21.0),fwidth(v/30.0))+0.006;
float2 q=p*float2(1.25,1.0); float r=length(q), a=atan2(q.y,q.x);
float yap=0.30+0.075*cos(a*6)+0.03*cos(a*14+1.2);
float des=1-smoothstep(-px,px,r-yap);
des*=1-(1-smoothstep(-px,px,abs(r-0.19-0.03*cos(a*6))-0.018));
des*=smoothstep(-px,px,abs(r-0.10-0.025*cos(a*5))-0.013);
float dal=1-smoothstep(-px,px,abs(p.x-0.5+0.17*(0.5+0.5*cos(f.y*6.2832)))-0.016); float2 b=p-float2(0.36,0.40); dal=max(dal,1-smoothstep(-px,px,length(b*float2(1,1.7))-0.055));
des=max(des,dal);
if(Tip>1.5){ float2 c2=float2(h,v)/27.0; float2 id=floor(c2); float2 g=(frac(c2)-0.5)*27.0; float hs=G.h(id+3); g+=float2(G.h(id+9)-0.5,G.h(id+17)-0.5)*8; float rr=length(g); float an=atan2(g.y,g.x)+hs*6.28; float w1=max(fwidth(h),fwidth(v))*0.8+0.12;
  if(hs<0.62){ float R=lerp(2.2,4.6,frac(hs*7.3)); des=1-smoothstep(-w1,w1,rr-R*(0.62+0.38*cos(an*5))); } else if(hs<0.80){ des=(1-smoothstep(-w1,w1,rr-5.4))*smoothstep(-w1,w1,length(g-float2(2.7,1.2))-4.6); } else des=1-smoothstep(-w1,w1,rr-0.7); }
else if(Tip>0.5){ float t=abs(frac(h/19.0)-0.5)*19.0; float w1=fwidth(h)*0.8+0.12; float bant=1-smoothstep(-w1,w1,t-4.6); float ince=(1-smoothstep(-w1,w1,abs(t-6.2)-0.35)); float2 g=float2((frac(h/19.0)-0.5)*19.0,(frac(v/23.0+floor(h/19.0)*0.5)-0.5)*23.0); float rr=length(g); float an=atan2(g.y,g.x); float cic=1-smoothstep(-w1,w1,rr-(2.0+0.8*cos(an*5))); float yap2=1-smoothstep(-w1,w1,length((g-float2(0.6*sin(g.y),-5.0))*float2(1.6,0.55))-1.4); des=saturate(bant*0.38+ince*0.6+max(cic,yap2)*0.75); }
float sol=G.fbm(float2(h,v)/34,4); des*=lerp(0.35,1.0,saturate((sol-0.3)*2.6));
float3 col=lerp(Zemin,Desen,des)*lerp(0.55,1.2,eski)*lerp(0.75,1.15,G.fbm(float2(h,v)/70,3));
float ek=frac(h/53.0)*53.0; ek=min(ek,53.0-ek); col*=lerp(0.45,1,smoothstep(0.1,0.5,ek));
float su=saturate((G.fbm(float2(h/16,v/85),4)-0.47)*4)*saturate((yy-129)/110); col=lerp(col,col*float3(0.62,0.50,0.36),su);
// 25.12 yirtik: kagit 53 cm'lik serit; ek yerinden acilir ya da tavandan serit halinde soyulur, ucu sarkar (arka yuzu gorunur)
struct YR { float h(float2 p){ return frac(sin(dot(p,float2(12.9898,78.233)))*43758.5453); }
  // x: yirtik (cm, + ic), y: sarkan parca (+ ic), z: kivrimdan asagi mesafe, w: sarkan boy
  float4 ek(float x,float yy,float2 id,float ola,float o){ if(h(id)>ola) return float4(-99,-99,0,1); float yan=h(id+1.7), xs=yan>0.5?x:53.0-x; float W=lerp(9.0,25.0,h(id+3.1))*o, B=lerp(26.0,70.0,h(id+5.3))*o, yb=lerp(118.0,190.0,h(id+7.9)); float egik=(h(id+9.1)-0.35)*0.5; float y=yy-yb-xs*egik;
    float t=saturate(y/B); float d=min((W*pow(1.0-t,0.75)-xs)*0.85,y); d=min(d,(B-y)*0.5);
    float F=B*lerp(0.35,0.62,h(id+11.3)); float k=-y; float tf=saturate(k/F); float df=min((W*pow(1.0-tf,0.6)-xs+0.6)*0.85,min(k+0.4,(F-k)*0.6)); return float4(d,df,k,F); }
  float ust(float x,float yy,float2 id,float ola,float tav){ if(h(id)>ola) return -99; float B=lerp(30.0,95.0,h(id+2.3)); float t=(tav-yy)/B; float cx=lerp(10.0,43.0,h(id+4.1))+(h(id+6.7)-0.5)*20.0*t*t; float w=lerp(6.0,17.0,h(id+8.9))*pow(saturate(1.0-t),0.55); return min(w-abs(x-cx),(1.0-t)*B*0.5); } } yk;
float en=53.0, ser=floor(h/en), x=h-ser*en; float2 kim=float2(ser*1.31+(xe?0.0:57.0)+(P.z>620?211.0:0.0),floor((xe?P.y:P.x)/37.0+0.137)*2.17+dot(N,float3(3.0,5.0,0))); float tav=P.z>620?232.0:242.0;
float bol=saturate((0.70-Yirtik)/0.055); float2 hv=float2(h,v);
float e1=(G.fbm(hv/float2(7.0,10.0)+5,4)-0.5)*7.5, e2=(G.fbm(hv/float2(0.9,1.5)+7,4)-0.5)*1.5; float ep=e1+e2;
float2 xy=float2(x+(G.n(float2(v/19.0,3))-0.5)*3.0,yy);
float4 T0=yk.ek(xy.x,xy.y,kim,0.54*bol,1.0), T1=yk.ek(xy.x,xy.y,kim+31.7,0.58*bol,0.42); float U0=yk.ust(xy.x,xy.y,kim+63.1,0.40*bol,tav);
float dy=max(max(T0.x+ep,T1.x+ep*0.55),U0+ep); float df0=T0.y+ep*0.35, df1=T1.y+ep*0.25; float df=max(df0,df1); bool b0=df0>=df1; float kf=b0?T0.z:T1.z, Ff=b0?T0.w:T1.w;
float pw=max(fwidth(h),fwidth(v))*0.7+0.05;
float yirt=smoothstep(-pw,pw,dy); float bw=0.15+2.6*pow(saturate(G.fbm(hv/float2(3.2,4.6)+41,3)),2.0); float kenar=smoothstep(-bw-pw,-bw+pw,dy+(G.n(hv/0.5)-0.5)*0.35)*(1-yirt);
float sark=smoothstep(-pw,pw,df);
float2 uv2=float2(h/140.0,v/140.0); float3 s=Texture2DSample(Pc,PcSampler,uv2).rgb; float2 sn=Texture2DSample(Pn,PnSampler,uv2).rg*2-1;
s=dot(s,float3(0.3,0.59,0.11))*float3(0.30,0.265,0.215)*lerp(0.55,1.1,G.fbm(hv/9,4));
// sivada kalan ince kagit astari ve tutkal izleri
float lif=G.fbm(hv/float2(0.35,2.2),3); float astar=smoothstep(0.50,0.54,G.fbm(hv/float2(6.0,13.0)+83,5)+0.05*(lif-0.5)); float3 as_=float3(0.150,0.128,0.092)*lerp(0.65,1.15,lif)*lerp(0.7,1.1,G.fbm(hv/17+9,3));
s=lerp(s,as_,astar*0.75); s*=lerp(1.0,0.72,smoothstep(0.55,0.7,G.fbm(hv/float2(9,40)+23,4)));
float golge=smoothstep(0.0,1.5,dy); s*=lerp(0.35,1.0,golge);
float3 lifli=float3(0.255,0.225,0.170)*lerp(0.70,1.12,lif)*lerp(0.8,1.05,eski);
col*=lerp(1.0,0.80,smoothstep(-7.0,-bw,dy)*(1-yirt)); col=lerp(col,lifli,kenar*0.92); col=lerp(col,s,yirt);
// sarkan parca: once duvara dusen golge, sonra kagidin soluk arka yuzu
float4 G0=yk.ek(xy.x-1.8,xy.y+2.6,kim,0.54*bol,1.0), G1=yk.ek(xy.x-0.9,xy.y+1.2,kim+31.7,0.58*bol,0.42); float gd=max(smoothstep(-2.6,1.4,G0.y+e1*0.35),smoothstep(-1.3,0.7,G1.y+e1*0.25)); col*=lerp(1.0,0.24,gd*(1-sark));
float tk=saturate(kf/max(Ff,1.0)); float kiv=1-smoothstep(0.0,b0?4.5:2.0,kf); float dalga=sin(x*0.42+ser*2.0+kf*0.05)*0.5+0.5;
float3 arka=float3(0.205,0.175,0.125)*lerp(0.82,1.08,lif)*lerp(0.70,1.10,G.fbm(hv/12+51,4))*lerp(1.0,0.62,tk)*lerp(0.80,1.10,dalga)*lerp(1.0,1.22,kiv); arka*=lerp(0.55,1.0,smoothstep(0.0,0.7,df)); col=lerp(col,arka,sark);
Rgh=lerp(lerp(0.80,0.62,des*0.6),0.93,saturate(yirt+kenar+sark+su*0.3));
float2 nn=lerp(n*0.5,sn*0.8,yirt); nn=lerp(nn,float2(cos(x*0.42+ser*2.0+kf*0.05)*0.22,kiv*0.85-0.30*tk)+n*0.15,sark);
Nrm=normalize(N+H*nn.x+float3(0,0,1)*nn.y); return col;
"""
TAVAN = r"""
float2 uv=P.xy/190.0; float3 s=Texture2DSample(Pc,PcSampler,uv).rgb; float2 n=Texture2DSample(Pn,PnSampler,uv).rg*2-1;
float3 c=dot(s,float3(0.3,0.59,0.11))*float3(0.30,0.265,0.21);
float2 w=P.xy+18*float2(G.fbm(P.xy/22,3),G.fbm(P.yx/22+7,3)); float cat=abs(G.fbm(w/75,4)-0.5); float cz=(1-smoothstep(0.0015,0.006,cat))*saturate((G.fbm(P.xy/120,2)-0.42)*6);
float su=G.fbm(P.xy/80+3.7,4); float hal=smoothstep(0.50,0.58,su); float hlk=smoothstep(0.50,0.515,su)*(1-smoothstep(0.515,0.56,su));
c=lerp(c,c*float3(0.66,0.53,0.38),hal*0.8); c=lerp(c,c*float3(0.42,0.30,0.18),hlk*0.75); c*=lerp(1,0.22,cz); c*=lerp(0.7,1.1,G.fbm(P.xy/40,4));
Rgh=0.92; Nrm=normalize(N+float3(n.x,n.y,0)*0.7); return c;
"""
TAS = r"""
float3 an=abs(N); bool ust=an.z>0.6; bool xe=an.y>an.x; float2 q=ust?P.xy:float2(xe?P.x:P.y,-P.z); float3 A=ust?float3(1,0,0):(xe?float3(1,0,0):float3(0,1,0)), B=ust?float3(0,1,0):float3(0,0,-1);
float2 uv=q/85.0; float3 a=Texture2DSample(Tc,TcSampler,uv).rgb; float2 n=Texture2DSample(Tn,TnSampler,uv).rg*2-1;
float l=dot(a,float3(0.3,0.59,0.11)); a=lerp(l.xxx,a,0.6)*Koyu*float3(1.0,0.95,0.86);
float Z0=P.z>620?643.0:351.0; float2 o=float2((P.y-OrtaY)/60.0,(P.z-Z0-74)/38.0); float is_=saturate(1.15-length(o)+0.5*(G.fbm(q/9,4)-0.5))*saturate((P.z-Z0-1)/10); a*=lerp(1,0.10,is_);
float kir=G.fbm(q/11,4); a*=lerp(0.6,1.1,kir); Rgh=lerp(0.48,0.92,saturate(is_+kir*0.5)); Nrm=normalize(N+A*n.x*0.5+B*n.y*0.5); return a;
"""
KAPAK = r"""
float3 pal[8]={float3(0.090,0.022,0.016),float3(0.030,0.045,0.028),float3(0.022,0.028,0.045),float3(0.085,0.048,0.022),float3(0.045,0.026,0.016),float3(0.120,0.085,0.045),float3(0.030,0.026,0.024),float3(0.065,0.018,0.026)};
int i=(int)(frac(Rast*13.7)*7.99); float3 a=pal[i]*lerp(0.7,1.45,frac(Rast*91.3));
float g=G.fbm(float2(P.x+P.y,P.z)*1.4+Rast*50,3); a*=lerp(0.65,1.3,g); float as=saturate((G.fbm(float2(P.x-P.y,P.z)*0.5+Rast*90,3)-0.58)*5); a=lerp(a,a*1.8+0.02,as*0.6);
Rgh=lerp(0.55,0.85,g); Nrm=N; return a;
"""
DUZ = r"""
float g=G.fbm(float2(P.x+P.y,P.z*3)*2.0,3); Rgh=Puruz; Nrm=N; return Renk*lerp(0.6,1.25,g);
"""
FAYANS = r"""
float Z0=P.z>620?643.0:351.0; bool xe=abs(N.y)>abs(N.x); float h=xe?P.x:P.y; float yy=P.z-Z0; float3 H=xe?float3(1,0,0):float3(0,1,0);
if(abs(N.z)>0.6){ h=P.x; yy=P.y; H=float3(1,0,0); }
float2 b=float2(En,Boy); float2 t=float2(h,yy)/b; float sr=floor(t.y); t.x+=Kayik*0.5*frac(sr*0.5)*2; float2 id=floor(t); float2 f=(frac(t)-0.5)*b; float k=G.h(id+5); float k2=G.h(id+31);
float2 q=abs(f)-b*0.5+0.22; float ic=max(q.x,q.y); float w=max(fwidth(h),fwidth(yy)); float derz=smoothstep(-0.12-w*0.3,0.12+w*0.3,ic); float pah=smoothstep(-0.9,-0.1,ic);
float3 c=Renk*0.72*lerp(0.80,1.10,k)*lerp(0.85,1.08,G.fbm(float2(h,yy)/9+k*30,3));
float cat=0; if(k2>0.80){ float cc=abs(G.fbm(float2(h,yy)/11+k*70,3)-0.5); cat=1-smoothstep(0.002,0.012+w*0.01,cc); }
float dus=step(0.992,k2+0.03*G.n(id/3.0)); c=lerp(c,float3(0.035,0.028,0.02),cat*0.85*(1-dus));
float3 har=float3(0.105,0.092,0.072)*lerp(0.5,1.2,G.fbm(float2(h,yy)/3,4)); float dz=lerp(0.02,0.055,G.n(float2(h,yy)/20)); c=lerp(c,float3(1,0.9,0.72)*dz,derz); c=lerp(c,har,dus);
float kir=saturate((G.fbm(float2(h,yy)/27,5)-0.42)*3)*saturate(0.45+(70-yy)/70); float ak=saturate((G.fbm(float2(h/5,yy/95),4)-0.56)*5); c=lerp(c,c*float3(0.42,0.33,0.20),saturate(kir+ak*0.7)*0.85);
Rgh=lerp(lerp(0.16,0.5,saturate(kir+0.4*G.fbm(float2(h,yy)/6,3))),0.92,saturate(max(derz,dus)));
float2 eg=(float2(k,k2)-0.5)*0.035+sign(f)*pah*(1-derz)*0.22*float2(q.x>q.y,q.y>=q.x); Nrm=normalize(N+H*eg.x+(abs(N.z)>0.6?float3(0,1,0):float3(0,0,1))*eg.y); return c;
"""
KURUM = r"""
float Z0=P.z>620?643.0:351.0; bool xe=abs(N.y)>abs(N.x); float h=xe?P.x:P.y; float yy=P.z-Z0; float3 H=xe?float3(1,0,0):float3(0,1,0);
float2 uv=float2(h,-P.z)/160.0; float3 s=Texture2DSample(Pc,PcSampler,uv).rgb; float2 n=Texture2DSample(Pn,PnSampler,uv).rg*2-1; float l=dot(s,float3(0.3,0.59,0.11));
float cz=Bolum+0.5*(G.n(float2(h/14,2))-0.5); float alt=1-smoothstep(-0.15,0.15,yy-cz); float serit=1-smoothstep(0.9,1.15,abs(yy-cz-2.2)); float3 c=lerp(Ust,Alt,alt); c=lerp(c,Alt*0.25,serit); c*=lerp(0.72,1.12,G.fbm(float2(h,yy)/45,4))*lerp(0.8,1.1,l);
float so=G.fbm(float2(h,yy)/float2(24,30)+7,5)+0.10*saturate((22-yy)/22)+0.06*saturate((yy-205)/30); float ac=smoothstep(0.655,0.665,so); float ke=smoothstep(0.640,0.655,so)*(1-ac);
c=lerp(c,c*1.7+0.02,ke*0.7); c=lerp(c,l*float3(0.26,0.23,0.185)*lerp(0.5,1.1,G.fbm(float2(h,yy)/7,4)),ac);
float ak=saturate((G.fbm(float2(h/6,yy/120),4)-0.54)*4.5)*saturate((yy-20)/60); float kir=saturate((G.fbm(float2(h,yy)/18,4)-0.38)*2.4)*saturate((45-yy)/45); c=lerp(c,c*float3(0.45,0.36,0.24),saturate(ak*0.8+kir)); 
Rgh=lerp(lerp(0.72,0.38,alt),0.93,saturate(ac+kir*0.6)); Nrm=normalize(N+H*n.x*lerp(0.3,0.8,ac)+float3(0,0,1)*n.y*lerp(0.3,0.8,ac)); return c;
"""
def odalar_kur():
    c, k = u.load_asset(K+'/M_Ceviz'), u.load_asset(K+'/M_EskiKagit'); pl = [('Pc', PL+'Color'), ('Pn', PL+'NormalGL')]
    f = kur('M_Fayans', [], [('En', 15.0), ('Boy', 15.0), ('Kayik', 0.0)], FAYANS, vektor=[('Renk', (0.34, 0.33, 0.27))])
    b = kur('M_KurumBoya', pl, [('Bolum', 120.0)], KURUM, vektor=[('Alt', (0.055, 0.085, 0.065)), ('Ust', (0.21, 0.20, 0.155))])
    KG = {'Salon1': (0, (0.105, 0.022, 0.020), (0.19, 0.115, 0.055), 0.665), 'Salon2': (0, (0.075, 0.062, 0.034), (0.16, 0.13, 0.075), 0.645), 'Kutup2': (0, (0.035, 0.036, 0.062), (0.12, 0.105, 0.075), 0.65),
          'Yatak1': (1, (0.23, 0.165, 0.145), (0.15, 0.070, 0.062), 0.66), 'Yatak2': (1, (0.115, 0.145, 0.165), (0.055, 0.080, 0.110), 0.65), 'Cocuk1': (2, (0.075, 0.105, 0.140), (0.26, 0.215, 0.105), 0.665), 'Cocuk2': (2, (0.225, 0.150, 0.150), (0.115, 0.050, 0.070), 0.645),
          'Ofis1': (1, (0.040, 0.048, 0.070), (0.115, 0.095, 0.058), 0.67), 'Ofis2': (0, (0.085, 0.060, 0.036), (0.045, 0.030, 0.018), 0.655)}
    for ad, (t, z, ds, y) in KG.items(): orn('MI_Kagit_'+ad, k, [('Tip', t), ('Yirtik', y)], [('Zemin', z), ('Desen', ds)])
    for ad, r in (('Krem', (0.30, 0.275, 0.21)), ('Mavi', (0.115, 0.155, 0.175)), ('Gri', (0.17, 0.175, 0.165))):
        for y, dk in (('Dikey', 1.0), ('Yatay', 0.0)): orn('MI_Boyali_%s_%s' % (ad, y), c, [('Dikey', dk), ('BoyaMik', 1.0)], [('Boya', r)])
    orn('MI_Ceviz_Koyu', c, [('Dikey', 1.0), ('Koyu', 0.17)]); orn('MI_HamTahta_Dikey', c, [('Dikey', 1.0), ('Koyu', 0.27)]); orn('MI_HamTahta_Yatay', c, [('Dikey', 0.0), ('Koyu', 0.24)])
    orn('MI_Fayans_Mutfak1', f, [('En', 20.0), ('Boy', 10.0), ('Kayik', 1.0)], [('Renk', (0.33, 0.315, 0.25))]); orn('MI_Fayans_Mutfak2', f, [('En', 20.0), ('Boy', 10.0), ('Kayik', 1.0)], [('Renk', (0.10, 0.17, 0.125))])
    orn('MI_Fayans_Lavabo1', f, [], [('Renk', (0.26, 0.30, 0.285))]); orn('MI_Fayans_Lavabo2', f, [], [('Renk', (0.31, 0.235, 0.215))]); orn('MI_Fayans_Bordur', f, [('En', 15.0), ('Boy', 7.5)], [('Renk', (0.028, 0.034, 0.032))])
    orn('MI_Boya_Guv1', b); orn('MI_Boya_Guv2', b, [], [('Alt', (0.050, 0.068, 0.090)), ('Ust', (0.185, 0.19, 0.175))])
    orn('MI_Boya_Islak', b, [('Bolum', -50.0)], [('Ust', (0.20, 0.185, 0.14)), ('Alt', (0.05, 0.05, 0.04))]); orn('MI_Boya_Yesil', b, [('Bolum', -50.0)], [('Ust', (0.145, 0.165, 0.125)), ('Alt', (0.05, 0.05, 0.04))])
    y = K+'/M_EskiEsya'      # esyanin kendi dokusu + ton + kir
    m = u.load_asset(y) if EAL.does_asset_exist(y) else AT.create_asset('M_EskiEsya', K, u.Material, u.MaterialFactoryNew()); MEL.delete_all_material_expressions(m)
    e = lambda s, **o: (lambda x: ([x.set_editor_property(a, v) for a, v in o.items()], x)[1])(MEL.create_material_expression(m, getattr(u, 'MaterialExpression'+s), -900, 0))
    g = [('T', e('TextureSampleParameter2D', parameter_name='Doku', texture=u.load_asset(PL+'Color')), 'RGB'), ('P', e('WorldPosition'), ''), ('N', e('VertexNormalWS'), ''), ('Ton', e('VectorParameter', parameter_name='Ton', default_value=u.LinearColor(0.5, 0.45, 0.36, 1)), ''), ('Kir', e('ScalarParameter', parameter_name='Kir', default_value=0.7), ''), ('Doy', e('ScalarParameter', parameter_name='Doy', default_value=0.7), ''), ('Puruz', e('ScalarParameter', parameter_name='Puruz', default_value=0.6), '')]
    q = e('Custom', output_type=F3); gi = []
    for a, _, _ in g: i = u.CustomInput(); i.set_editor_property('input_name', a); gi.append(i)
    q.set_editor_property('inputs', gi); o = u.CustomOutput(); o.set_editor_property('output_name', 'Rgh'); o.set_editor_property('output_type', F1); q.set_editor_property('additional_outputs', [o])
    q.set_editor_property('code', GUR + """
float3 an=abs(N); float2 q=an.z>0.6?P.xy:float2(an.y>an.x?P.x:P.y,P.z); float l=dot(T,float3(0.3,0.59,0.11)); float3 c=lerp(l.xxx,T,Doy)*Ton;
float a=saturate((G.fbm(q/14,5)-0.42)*3.2); float ak=an.z>0.6?0:saturate((G.fbm(float2(q.x/3.5,q.y/45),4)-0.55)*5); float yy=P.z-(P.z>620?643:351); float dip=saturate((28-yy)/28)*G.fbm(q/7,3); float k=saturate(a*0.75+ak*0.6+dip)*Kir;
c=lerp(c,c*float3(0.36,0.28,0.18)+0.004,k); Rgh=lerp(Puruz,0.92,k); return c;""")
    ok = [MEL.connect_material_expressions(x, ck, q, a) for a, x, ck in g] + [MEL.connect_material_property(q, '', MP.MP_BASE_COLOR), MEL.connect_material_property(q, 'Rgh', MP.MP_ROUGHNESS)]
    MEL.recompile_material(m); EAL.save_loaded_asset(m, False); RAPM.append('esya %s' % all(ok))
    y = K+'/M_Alev'
    m = u.load_asset(y) if EAL.does_asset_exist(y) else AT.create_asset('M_Alev', K, u.Material, u.MaterialFactoryNew()); MEL.delete_all_material_expressions(m); m.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
    w = e('WorldPosition'); t = e('Time'); q = e('Custom', output_type=F3); gi = []
    for a in ('P', 'T'): i = u.CustomInput(); i.set_editor_property('input_name', a); gi.append(i)
    q.set_editor_property('inputs', gi); q.set_editor_property('code', 'float s=P.x*0.31+P.y*0.17; float f=0.82+0.10*sin(T*7+s*9)+0.08*sin(T*17.3+s*5); return float3(1.0,0.52,0.15)*70.0*f;')
    ok = [MEL.connect_material_expressions(w, '', q, 'P'), MEL.connect_material_expressions(t, '', q, 'T'), MEL.connect_material_property(q, '', MP.MP_EMISSIVE_COLOR)]; MEL.recompile_material(m); EAL.save_loaded_asset(m, False); RAPM.append('alev %s' % all(ok))
    st = u.load_asset(K+'/M_SomineTas')
    for ad, y in (('Salon', 2515.0),): orn('MI_SomineTas_'+ad, st, [('Koyu', 0.05), ('OrtaY', y)]); orn('MI_SomineIs_'+ad, st, [('Koyu', 0.006), ('OrtaY', y)])
def hepsi_kur():
    dd = [('Tc', W+'Color'), ('Tn', W+'NormalGL'), ('Tr', W+'Roughness')]; pl = [('Pc', PL+'Color'), ('Pn', PL+'NormalGL')]
    c = kur('M_Ceviz', dd, [('Dikey', 1.0), ('Yon', 1.0), ('Koyu', 0.36), ('BoyaMik', 0.0)], CEVIZ, vektor=[('Boya', (0.3, 0.3, 0.26))])
    orn('MI_Ceviz_Dikey', c, [('Dikey', 1.0)]); orn('MI_Ceviz_Yatay', c, [('Dikey', 0.0)]); orn('MI_Ceviz_Kiris', c, [('Dikey', 0.0), ('Yon', 0.0), ('Koyu', 0.27)])
    kur('M_EskiKagit', [('Tc', D+'diff_2k'), ('Tn', D+'nor_gl_2k')] + pl, [('Yirtik', 0.66), ('Tip', 0.0)], KAGIT, vektor=[('Zemin', (0.050, 0.070, 0.052)), ('Desen', (0.150, 0.135, 0.078))])
    kur('M_TavanEski', pl, [], TAVAN)
    kur('M_SomineTas', [('Tc', ME+'Color'), ('Tn', ME+'NormalGL')], [('Koyu', 0.32), ('OrtaY', 2982.0)], TAS)
    kur('M_KitapKapak', [], [], KAPAK, True)
    d = kur('M_KitapDuz', [], [('Puruz', 0.9)], DUZ, True, [('Renk', (0.23, 0.18, 0.11))]); orn('MI_KitapSayfa', d); orn('MI_KitapYaldiz', d, [('Puruz', 0.42)], [('Renk', (0.21, 0.13, 0.04))])
    orn('MI_Komur', c, [('Dikey', 0.0), ('Koyu', 0.05)])
    ek_kur()
def ek_kur():
    t = u.load_asset(K+'/M_SomineTas'); orn('MI_SomineTas', t, [('Koyu', 0.085)]); orn('MI_SomineIs', t, [('Koyu', 0.02)])
    y = K+'/M_KutCam'
    if not EAL.does_asset_exist(y):      # eski cam: saydam, hafif sari, parlak
        m = AT.create_asset('M_KutCam', K, u.Material, u.MaterialFactoryNew()); m.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('translucency_lighting_mode', u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
        e = lambda s, **o: [x for x in [MEL.create_material_expression(m, getattr(u, 'MaterialExpression'+s), -500, 0)] if [x.set_editor_property(a, v) for a, v in o.items()]][0]
        ok = [MEL.connect_material_property(e('Constant3Vector', constant=u.LinearColor(0.10, 0.09, 0.06, 1)), '', MP.MP_BASE_COLOR), MEL.connect_material_property(e('Constant', r=0.12), '', MP.MP_ROUGHNESS), MEL.connect_material_property(e('Constant', r=0.13), '', MP.MP_OPACITY)]
        MEL.recompile_material(m); EAL.save_loaded_asset(m, False); RAPM.append('cam %s' % all(ok))
    y = K+'/M_SomineKor'
    m = u.load_asset(y) if EAL.does_asset_exist(y) else AT.create_asset('M_SomineKor', K, u.Material, u.MaterialFactoryNew()); MEL.delete_all_material_expressions(m)
    w = MEL.create_material_expression(m, u.MaterialExpressionWorldPosition, -900, 0); t = MEL.create_material_expression(m, u.MaterialExpressionTime, -900, 150); g = MEL.create_material_expression(m, u.MaterialExpressionScalarParameter, -900, 300); g.set_editor_property('parameter_name', 'Guc'); g.set_editor_property('default_value', 2.0)
    c = MEL.create_material_expression(m, u.MaterialExpressionCustom, -500, 0); c.set_editor_property('output_type', F3); l = []
    for a in ('P', 'T', 'Guc'): i = u.CustomInput(); i.set_editor_property('input_name', a); l.append(i)
    c.set_editor_property('inputs', l)
    c.set_editor_property('code', GUR + """
float2 q=float2(P.y+P.z*0.6,P.x-P.z*0.8); float n=G.fbm(q*0.55,4); float cat=1-smoothstep(0.0,0.07,abs(n-0.5)); float ic=saturate((G.fbm(q*0.13+4,3)-0.36)*3.2);
float nefes=0.72+0.28*sin(T*0.9+G.n(q*0.09)*9)+0.08*sin(T*3.7+q.x*0.2); float a=saturate(cat*0.9+0.22)*ic*nefes*saturate((21-P.z+(P.z>620?643:351))/7+0.25);
return float3(1.0,0.16+0.16*a,0.02+0.05*a*a)*a*a*Guc;""")
    s = MEL.create_material_expression(m, u.MaterialExpressionConstant3Vector, -500, -200); s.set_editor_property('constant', u.LinearColor(0.012, 0.011, 0.010, 1)); r = MEL.create_material_expression(m, u.MaterialExpressionConstant, -500, 250); r.set_editor_property('r', 0.95)
    ok = [MEL.connect_material_expressions(w, '', c, 'P'), MEL.connect_material_expressions(t, '', c, 'T'), MEL.connect_material_expressions(g, '', c, 'Guc'), MEL.connect_material_property(c, '', MP.MP_EMISSIVE_COLOR), MEL.connect_material_property(s, '', MP.MP_BASE_COLOR), MEL.connect_material_property(r, '', MP.MP_ROUGHNESS)]
    MEL.recompile_material(m); EAL.save_loaded_asset(m, False); RAPM.append('kor %s' % all(ok))
