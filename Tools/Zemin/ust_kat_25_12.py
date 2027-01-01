"""2. kat koridorlari: ceviz lambri + solmus duvar kagidi + eski tahta zemin (25.12). 1. kat, bodrum ve tapinaklar tas kalir.
M_Mahzen_Duvar ve M_Mahzen_Zemin grafiklerinin sonuna kat ayrimi ekler; haritaya dokunmaz. KAYDET=True: iki dosyayi kaydeder. GERI=True: eklentiyi baglantidan cikarir.
Tam geri alma: Saved/Yedek_25_12_ustkat icindeki iki dosya -> Content/Mahzen/Materyal (editor kapaliyken)."""
import unreal as u, traceback
_k = u.SystemLibrary.get_project_directory(); exec(open(_k + 'Tools/Kutuphane/malzeme.py', encoding='utf-8').read().split('def odalar_kur')[0])
KAY, GER = globals().get('KAYDET', False), globals().get('GERI', False); RP = []; ISARET = '// UST_KAT_25_12'
AYIR = r"""
bool tap=P.x>770&&P.x<1596&&P.y>3465&&P.y<4086; if(P.z<620||tap){ Nrm=N0; Rgh=R0; return C0; }
"""
# DTIP 2 (varsayilan) = iki katta moloz kale tasi, mahzen; 1. kat duvari: 1 = sivasi dokulmus, alti tugla harap duvar, 0 = eski tas
DTIP = globals().get('DTIP', 2)
HARAP = r"""
if(P.z<620.0){ if(abs(N.z)>0.6){ Nrm=N0; Rgh=R0; return C0*0.6; }
bool xe=abs(N.y)>abs(N.x); float h=xe?P.x:P.y; float3 H=xe?float3(1,0,0):float3(0,1,0); float yy=P.z-350.0; float2 hz=float2(h+(xe?0.0:517.0),P.z);
float2 uv=float2(hz.x,-hz.y)/160.0; float3 a=Texture2DSample(Sc,ScSampler,uv).rgb; float2 n=Texture2DSample(Sn,SnSampler,uv).rg*2-1; float r=Texture2DSample(Sr,SrSampler,uv).r; float l=dot(a,float3(0.299,0.587,0.114));
float boya=smoothstep(0.24,0.42,l)*(1-smoothstep(0.02,0.10,a.r-a.b));
a=lerp(l.xxx,a,0.62); a=lerp(a*0.36,pow(max(l,0.001),1.5).xxx*float3(0.175,0.176,0.146),boya);
a*=lerp(0.60,1.15,G.fbm(hz/float2(70,90),4));
float ck=Texture2DSample(Kc,KcSampler,float2(hz.x,-hz.y)/310.0+0.37).g; float cat=(1-smoothstep(0.012,0.045,ck))*smoothstep(0.42,0.55,G.fbm(hz/140.0+5,3)); 
float kuf=smoothstep(0.50,0.72,G.fbm(hz/float2(38,46)+11,5)); a*=lerp(float3(1,1,1),float3(0.20,0.22,0.17),kuf*0.85);
float ak=smoothstep(0.52,0.74,G.fbm(float2(hz.x/5.5,hz.y/170.0),4))*smoothstep(40,230,yy+60*G.fbm(hz.xx/30.0,2)); a*=lerp(float3(1,1,1),float3(0.26,0.21,0.15),ak*0.85);
float sv=38+75*G.fbm(float2(hz.x/55.0,3.0),4); float nem=1-smoothstep(sv-9,sv+7,yy); float cizgi=exp(-pow((yy-sv)/4.0,2)); a*=lerp(float3(1,1,1),float3(0.34,0.32,0.25),nem); a+=float3(0.020,0.019,0.015)*cizgi*G.fbm(hz/6.0,3);
a*=lerp(0.35,1,smoothstep(0,16,yy))*lerp(0.45,1,smoothstep(0,40,270-yy)); a*=1-0.92*cat;
Rgh=clamp(lerp(0.62+0.34*r,0.96,kuf*0.5)-0.34*nem*G.fbm(hz/20.0,3)-0.22*ak,0.34,0.97); Nrm=normalize(N+(H*n.x+float3(0,0,1)*n.y)*1.35); return a; }
"""
MAHZEN = r"""
{ if(abs(N.z)>0.6){ Nrm=N0; Rgh=R0; return C0*0.6; }
bool xe=abs(N.y)>abs(N.x); float h=xe?P.x:P.y; float3 H=xe?float3(1,0,0):float3(0,1,0); bool ust=P.z>620.0; float yy=P.z-(ust?643.0:350.0); float2 hz=float2(h+(xe?0.0:517.0)+(ust?1130.0:0.0),P.z);
float2 uv=float2(hz.x,-hz.y)/330.0; float2 gx=ddx(uv), gy=ddy(uv);
// gercek derinlik: bakis isinini tasin yukseklik haritasinda yurut (en cok DER cm)
float3 V=Parameters.CameraVector; float uz=Parameters.ScreenPosition.w; float vn=max(abs(dot(V,N)),0.34); float sol=1-smoothstep(650.0,1100.0,uz); float DER=5.0*sol;
#define YUK(q) saturate((Texture2DSampleGrad(Ko,KoSampler,q,gx,gy).b-0.38)/0.50)
float2 kay=0;
if(sol>0.001){ int ad=(int)(lerp(30.0,14.0,vn)*lerp(1.0,1.5,1-smoothstep(80.0,250.0,uz))); float2 top=-float2(dot(V,H),-V.z)/vn*DER/330.0; float ds=1.0/ad, d=0, oD=0, oF=0; 
  LOOP for(int k=0;k<=ad;k++){ float f=1.0-YUK(uv+top*d); if(d>=f){ float lo=oD, hi=d; LOOP for(int b=0;b<5;b++){ float o2=0.5*(lo+hi); if(o2>=1.0-YUK(uv+top*o2)) hi=o2; else lo=o2; } d=hi; break; } oD=d; oF=f; d+=ds; } kay=top*min(d,1.0); }
uv+=kay; hz+=float2(kay.x,-kay.y)*330.0; yy-=kay.y*330.0;
float2 sx=gx*0.60, sy=gy*0.60; float3 a=Texture2DSampleGrad(Kt,KtSampler,uv,sx,sy).rgb; float2 n=Texture2DSampleGrad(Kn,KnSampler,uv,sx,sy).rg*2-1; float3 o=Texture2DSampleGrad(Ko,KoSampler,uv,sx,sy).rgb;
// 25.12 net: bulanik ornekten farki geri ekle (keskinlestirme); yukseklik farki = tasin kenari / arasi
float2 bx=float2(max(length(gx),0.0035),0), by=float2(0,max(length(gy),0.0035)); float3 ab=Texture2DSampleGrad(Kt,KtSampler,uv,bx,by).rgb; a=clamp(a+(a-ab)*0.70,ab*0.30,ab*2.2);
float yb=Texture2DSampleGrad(Ko,KoSampler,uv,bx*5.0,by*5.0).b; float cuk=o.b-yb; float l=dot(a,float3(0.299,0.587,0.114));
// yakin plan: tasin puturu
float yak=1-smoothstep(130.0,420.0,uz); float2 m1=Texture2DSampleGrad(Bn,BnSampler,uv*7.3,gx*7.3,gy*7.3).rg*2-1, m2=Texture2DSampleGrad(Bn,BnSampler,uv.yx*17.0+0.3,gx.yx*17.0,gy.yx*17.0).rg*2-1; float put=G.fbm(hz/1.1,4); float ince=G.fbm(hz/0.28,3); float oyuk=smoothstep(0.60,0.72,G.fbm(hz/0.55+19,3)); float3 tn=Texture2DSampleGrad(Bc,BcSampler,uv*9.1,gx*9.1,gy*9.1).rgb; float tl=dot(tn,float3(0.299,0.587,0.114));
float yk=o.b; float derz=1-smoothstep(0.50,0.62,yk); float sari=smoothstep(0.30,0.55,l);
a=lerp(l.xxx,a,0.72); a=a/(1.0+2.2*l)*0.190*float3(0.97,1.0,1.03); a*=lerp(float3(1.0,1.0,1.0),float3(0.34,0.31,0.27),sari); a*=lerp(float3(1.0,1.0,1.0),float3(0.13,0.12,0.11),derz); a*=lerp(0.22,1.12,saturate(o.r*1.75)); a*=clamp(1.0+cuk*3.2,0.32,1.45);
float cok=1-smoothstep(70.0,260.0,uz); a*=lerp(1.0,0.45+1.10*put,yak*0.85); a*=lerp(1.0,clamp(tl/0.17,0.45,1.7),yak*0.6); a*=lerp(1.0,(0.55+0.90*ince)*(1-0.60*oyuk),cok); a*=lerp(1.0,0.74,cok);
float ton=G.fbm(hz/float2(31,17)+77,2); a*=lerp(float3(0.86,0.93,1.02),float3(1.10,1.00,0.88),smoothstep(0.35,0.65,ton));
a*=lerp(0.50,1.28,G.fbm(hz/float2(110,80),4));
float nemY=45+95*G.fbm(float2(hz.x/70.0,3.0),4); float nem=1-smoothstep(nemY-30,nemY+22,yy);
float ak=smoothstep(0.54,0.72,G.fbm(float2(hz.x/9.0,hz.y/210.0),4))*smoothstep(0.35,0.6,G.fbm(hz/150.0+9,3)); float isl=saturate(nem*0.8+ak);
a*=lerp(float3(1,1,1),float3(0.42,0.43,0.40),isl);
float yos=smoothstep(0.50,0.66,G.fbm(hz/float2(34,28)+11,6)+0.16*nem-0.12+0.13*derz+0.10*(put-0.5)); a=lerp(a,float3(0.0062,0.0066,0.0044)*lerp(0.5,1.7,put),yos*0.60);
float tuz=smoothstep(0.62,0.74,G.fbm(hz/float2(26,40)+71,5))*exp(-pow((yy-nemY)/26.0,2)); a=lerp(a,float3(0.040,0.039,0.035),tuz*0.30*lerp(0.5,1.4,put));
float is_=smoothstep(170,262,yy+45*G.fbm(hz/50.0+41,3)); a*=lerp(1,0.40,is_); a*=lerp(0.30,1,smoothstep(0,20,yy));
float film=isl*(1-yos)*smoothstep(0.35,0.62,G.fbm(hz/float2(7,26)+5,4));
Rgh=clamp(0.66+0.42*o.g+0.10*(put-0.5)*yak-0.30*isl*(1-yos)-0.28*film+0.10*derz,0.20,0.98);
float2 nn=n*1.75*lerp(1.0,0.75,film)+(m1*0.75+m2*0.65)*yak*(1-0.6*film)*(1-0.5*derz); Nrm=normalize(N+(H*nn.x+float3(0,0,1)*nn.y)); return a; }
"""
DUVAR = AYIR.replace('P.z<620||tap', 'P.z<330||tap') + MAHZEN if DTIP == 2 else (AYIR.replace('P.z<620||tap', 'P.z<330||tap') + HARAP if DTIP else AYIR) + r"""
struct PRO { float d(float h,float y){ float u0=frac(h/64.0)*64.0; float dx=min(u0,64.0-u0)-5.0; return min(dx,min(y-19.0,81.0-y)); }
  float f(float h,float y){ float k=d(h,y); return -1.2*smoothstep(0,1.6,k)+0.9*smoothstep(5.5,8.0,k)+1.5*(smoothstep(86.3,87.6,y)-smoothstep(92.6,94.0,y))+0.7*(1-smoothstep(13.5,15,y)); } } pr;
{ float yy=P.z-643.0; bool xe=abs(N.y)>abs(N.x); float h=xe?P.x:P.y; float3 H=xe?float3(1,0,0):float3(0,1,0);
if(yy<94.0||yy>206.0||abs(N.z)>0.6){
  float dd=pr.d(h,yy); float u0=frac(h/64.0)*64.0; bool dik=yy<94.0&&(dd>0||min(u0,64.0-u0)<5.0)&&yy>15&&yy<86; float boy=dik?yy:h, en=dik?h:yy; float3 B=dik?float3(0,0,1):H, E=dik?H:float3(0,0,1);
  float k=G.h(float2(floor((h+(dik?32.0:0.0))/64.0)+3,dik?(dd>0?7:11):floor(yy/18.0)+20)); float2 uv=float2(boy/105.0+k*3.7,en/66.0+k*1.9);
  float3 a=Texture2DSample(Wc,WcSampler,uv).rgb; float2 n=Texture2DSample(Wn,WnSampler,uv).rg*2-1; float r=Texture2DSample(Wr,WrSampler,uv).r;
  a=lerp(dot(a,float3(0.299,0.587,0.114)).xxx,a,0.72)*0.30*lerp(0.80,1.14,k)*lerp(0.8,1.12,G.fbm(float2(h,yy)/float2(45,60),4));
  float e=0.35; float gx=0,gz=0; if(yy<96){ gx=(pr.f(h+e,yy)-pr.f(h-e,yy))/(2*e); gz=(pr.f(h,yy+e)-pr.f(h,yy-e))/(2*e);
    a*=lerp(0.42,1,smoothstep(0.0,0.5,abs(dd-0.25)))*lerp(0.7,1,smoothstep(0,1.0,abs(dd-5.6)))*lerp(0.4,1,smoothstep(0,0.7,abs(yy-86.2)))*lerp(0.35,1,smoothstep(0,0.6,abs(yy-94.0))); }
  float asin=saturate((G.fbm(float2(h,yy)/float2(4,9),5)-0.60)*5); a=lerp(a,a*1.45+0.004,asin*0.4);
  float kir=saturate((G.fbm(float2(h,yy)/15,4)-0.38)*2.4)*saturate(1.2-yy/30); a*=lerp(1,0.38,kir);
  Rgh=clamp(lerp(0.46+0.34*r,0.92,saturate(kir*0.6+asin*0.3)),0.38,0.95); Nrm=normalize(N+B*n.x*0.55+E*n.y*0.55-(H*gx+float3(0,0,1)*gz)*0.85); return a; } }
""" + KAGIT.replace("lerp(Zemin,Desen,des)","lerp(Zemin*float3(0.92,0.80,0.74),Desen*float3(0.80,0.76,0.74),des)")
# 1. kat zemini (25.12): ZTIP 2 = asinmis siyah-kemik mermer, 1 = ust kattaki tahta, 0 = eski tas
ZTIP = globals().get('ZTIP', 4)   # 4 = koyu iri kesme tas (mahzen);   # 3 = catlak, su basmis kaba beton
AYIR_Z = AYIR.replace('P.z<620||tap', {0: 'P.z<620||tap'}.get(ZTIP, 'P.z<330||tap'))
MERMER = r"""
if(N.z<0.6){ Nrm=N0; Rgh=R0; return C0; }
if(P.z<620.0){
float en=46.0; float2 c=floor(P.xy/en), f=frac(P.xy/en)*en; float b=frac((c.x+c.y)*0.5)*2.0; float k=G.h(c+3.0), k2=G.h(c+17.3), px=max(fwidth(P.x),fwidth(P.y));
float2 uv=f/en-0.5; if(k>0.5) uv=uv.yx; if(k2>0.5) uv=-uv; uv=uv*0.42+float2(k*7.1,k2*3.7);
float3 m=Texture2DSample(Mc,McSampler,uv).rgb; float2 n=Texture2DSample(Mn,MnSampler,uv).rg*2-1; float l=dot(m,float3(0.299,0.587,0.114));
float3 kemik=float3(0.172,0.153,0.122)*lerp(0.55,1.12,saturate(l*1.25)), siyah=float3(0.030,0.029,0.030)+float3(0.075,0.070,0.062)*pow(saturate(l),4.0);
float3 a=lerp(siyah,kemik,saturate(b))*lerp(0.80,1.10,k);
float2 e2=min(f,en-f); float dk=min(e2.x,e2.y), kose=length(e2);
float gn=G.n(P.xy/3.1), w=0.22+0.16*gn; float gap=1-smoothstep(w,w+0.16+px*0.7,dk);
float kir2=(1-smoothstep(1.2+3.2*gn,1.6+3.4*gn+px,kose))*step(0.62,k2); gap=max(gap,kir2);
float cz=G.fbm(P.xy/31.0+c*5.3,5); float cat=step(0.70,k)*(1-smoothstep(0.002,0.007+px*0.012,abs(cz-0.5))); float cok=step(0.955,G.h(c+41.0));
float asin=saturate((G.fbm(P.xy/float2(58,58)+9,5)-0.42)*2.4); a=lerp(a,lerp(dot(a,float3(0.333,0.333,0.333)).xxx,a,0.6)*0.86+0.012,asin*0.6);
float kir=saturate((G.fbm(P.xy/47.0+7,5)-0.40)*2.6); float ke=saturate(1-dk/7.0)*saturate(G.fbm(P.xy/13.0,4)*1.7-0.35); a*=lerp(float3(1,1,1),float3(0.40,0.33,0.26),saturate(kir*0.85+ke*0.9));
float lek=smoothstep(0.62,0.70,G.fbm(P.xy/24.0+33,5)); a*=lerp(float3(1,1,1),float3(0.60,0.47,0.36),lek*0.6);
float su=smoothstep(0.585,0.625,G.fbm(P.xy/105.0+21,5)); a*=lerp(1,0.66,su);
a*=lerp(1,0.55,cok); a*=1-0.90*gap; a*=1-0.85*cat;
Rgh=clamp(lerp(0.34,0.60,asin)+0.22*kir+0.12*ke+0.4*gap+0.25*cat,0.26,0.94); Rgh=lerp(Rgh,0.10+0.25*gap,su*0.9);
float2 eg=float2(f.x<en*0.5?-1:1,f.y<en*0.5?-1:1)*float2(1-smoothstep(w,w+0.7,e2.x),1-smoothstep(w,w+0.7,e2.y));
Nrm=normalize(float3(0,0,1)+(float3(n*0.18,0)+float3(eg*0.45,0)+float3((k-0.5)*0.030,(k2-0.5)*0.030,0))*lerp(1,0.12,su)); return a; }
"""
BETON = r"""
if(N.z<0.6){ Nrm=N0; Rgh=R0; return C0; }
if(P.z<620.0){
float2 uv=P.xy/230.0; float3 a=Texture2DSample(Bc,BcSampler,uv).rgb; float2 n=Texture2DSample(Bn,BnSampler,uv).rg*2-1; float2 n2=Texture2DSample(Bn,BnSampler,P.yx/71.0+0.3).rg*2-1; float l=dot(a,float3(0.299,0.587,0.114)); float px=max(fwidth(P.x),fwidth(P.y));
a=lerp(l.xxx,a,0.6)*0.74*lerp(0.50,1.35,G.fbm(P.xy/85.0+3,5));
float c1=Texture2DSample(Kc,KcSampler,P.xy/330.0+0.13).g, c2=Texture2DSample(Kc,KcSampler,float2(P.y,-P.x)/205.0+0.61).g;
float cat=max((1-smoothstep(0.012,0.050,c1)),(1-smoothstep(0.010,0.040,c2))*smoothstep(0.47,0.58,G.fbm(P.xy/160.0+31,3)));
float2 e=abs(frac((P.xy+float2(40,90))/300.0)-0.5)*300.0; float dk=min(150.0-e.x,150.0-e.y)+1.6*(G.fbm(P.xy/9.0,4)-0.5); float derz=1-smoothstep(0.35,0.8+px*0.8,dk);
float kop=smoothstep(0.63,0.66,G.fbm(P.xy/29.0+51,5)); a=lerp(a,a*float3(0.58,0.55,0.52),kop);
float2 pc=floor(P.xy/2.7); float ph=G.h(pc); float2 pf=frac(P.xy/2.7)-0.5-(float2(G.h(pc+7),G.h(pc+13))-0.5)*0.5; float tas=step(0.90,ph)*(1-smoothstep(0.16,0.26,length(pf)))*smoothstep(0.50,0.62,G.fbm(P.xy/48.0+61,4)); a=lerp(a,float3(0.10,0.095,0.085)*lerp(0.5,1.2,G.h(pc+3)),tas);
float kir=smoothstep(0.44,0.70,G.fbm(P.xy/62.0+7,5)); a*=lerp(float3(1,1,1),float3(0.28,0.25,0.20),kir*0.85);
float kan=smoothstep(0.66,0.71,G.fbm(P.xy/52.0+90,5)); a=lerp(a,float3(0.026,0.007,0.005),kan*0.70);
float toz=smoothstep(0.52,0.75,G.fbm(P.xy/19.0+17,4))*(1-kir); a=lerp(a,float3(0.115,0.108,0.092),toz*0.18);
float su=smoothstep(0.555,0.600,G.fbm(P.xy/120.0+21,5)-0.05*tas); float isl=smoothstep(0.49,0.58,G.fbm(P.xy/120.0+21,5)); a*=lerp(1,0.45,isl); 
float cukur=max(cat,derz); a*=1-0.90*cukur;
Rgh=clamp(0.80+0.15*kir-0.42*isl-0.15*kan,0.36,0.96); Rgh=lerp(Rgh,0.07,su*(1-0.5*tas));
float3 b=float3((n*1.1+n2*0.55)+(tas>0?pf*-2.2*tas:float2(0,0)),0); b.xy*=lerp(1,0.05,su); Nrm=normalize(float3(0,0,1)+b); return a; }
"""
LEVHA = r"""
if(N.z<0.6){ Nrm=N0; Rgh=R0; return C0; }
if(P.z<620.0){
struct LV { float h(float2 p){ return frac(sin(dot(p,float2(12.9898,78.233)))*43758.5453); }
 float b(float2 p, out float2 id, out float2 yer){ float R=66.0; float r=floor(p.y/R); float fy=p.y-r*R; float en=lerp(150.0,200.0,h(float2(r,3.0))); float x=p.x/en+h(float2(r,7.0))*5.0; float c=floor(x); float fx=(x-c)*en; float s=lerp(0.34,0.66,h(float2(c,r+11.0)))*en; float x0,w;
  if(fx<s){ x0=fx; w=s; id=float2(c*2.0,r); } else { x0=fx-s; w=en-s; id=float2(c*2.0+1.0,r); }
  yer=float2(x0/w,fy/R)-0.5; float2 q=float2(min(x0,w-x0),min(fy,R-fy)); float k=h(id+31.0); float r0=lerp(3.0,11.0,k*k); return min(min(q.x,q.y),r0-length(max(r0-q,0.0))); } } lv;
float uz=Parameters.ScreenPosition.w; float2 gx=ddx(P.xy), gy=ddy(P.xy); float2 id,yer;
#define TD(q,o) Texture2DSampleGrad(Bd,BdSampler,(q)/o,(gx+float2(1.1,0))/o,(gy+float2(0,1.1))/o).r
#define YK(q,s) { float dk_=lv.b((q),id,yer); float t_=saturate((TD((q)+id*37.0,110.0)-DLO)/(DHI-DLO)); float e_=smoothstep(0.7,4.2,dk_+(t_-0.5)*2.2); float2 eg_=float2(lv.h(id+5.0),lv.h(id+9.0))-0.5; s=saturate(e_*(0.64+0.18*lv.h(id+2.0)+dot(eg_,yer)*0.16-0.12*smoothstep(0.25,0.0,length(yer))+0.014*(t_-0.5))+0.02); }
float3 V=Parameters.CameraVector; float vn=max(abs(V.z),0.30); float sol=1-smoothstep(600.0,1000.0,uz); float DER=5.5; float2 top=-V.xy/vn*DER*sol; float2 q=P.xy; float yk;
if(sol>0.001){ int ad=(int)lerp(26.0,12.0,vn); float ds=1.0/ad,d=0,oD=0; LOOP for(int i=0;i<=ad;i++){ YK(q+top*d,yk) if(d>=1.0-yk){ float lo=oD,hi=d; LOOP for(int j=0;j<4;j++){ float o2=0.5*(lo+hi); YK(q+top*o2,yk) if(o2>=1.0-yk) hi=o2; else lo=o2; } d=hi; break; } oD=d; d+=ds; } q+=top*min(d,1.0); }
float ep=clamp(uz*0.0025,0.9,2.8); float yx,yy2; YK(q+float2(ep,0),yx) YK(q+float2(0,ep),yy2) YK(q,yk) float2 egim=float2(yk-yx,yk-yy2)*DER/ep;
float dk=lv.b(q,id,yer); float k=lv.h(id+3.0), k2=lv.h(id+17.0); float2 u1=q/170.0+id*0.217, dx1=gx/170.0, dy1=gy/170.0; if(k2>0.5) u1=u1.yx;
float3 a=Texture2DSampleGrad(Bc,BcSampler,u1,dx1,dy1).rgb; float2 n=Texture2DSampleGrad(Bn,BnSampler,u1,dx1,dy1).rg*2-1; float2 n2=Texture2DSampleGrad(Bn,BnSampler,q/43.0,gx/43.0,gy/43.0).rg*2-1; float l=dot(a,float3(0.299,0.587,0.114));
float yak=1-smoothstep(150.0,480.0,uz); float put=G.fbm(q/1.3,4); float damar=G.fbm(float2(dot(q,float2(0.8,0.6))/3.0,dot(q,float2(-0.6,0.8))/26.0)+id*3.1,4);
a=lerp(l.xxx,a,0.35)*0.36*lerp(0.55,1.25,k)*lerp(float3(0.90,0.98,1.06),float3(1.08,0.99,0.88),k2); a*=lerp(0.55,1.45,damar); a*=lerp(1.0,0.62+0.76*put,yak*0.8); a*=lerp(0.60,1.25,G.fbm(q/95.0+3,4));
float ck=Texture2DSampleGrad(Kc,KcSampler,q/260.0+id*0.31,gx/260.0,gy/260.0).g; float cat=(1-smoothstep(0.012,0.050,ck))*step(0.55,k);
float asin=smoothstep(0.62,0.84,yk)*smoothstep(0.42,0.66,G.fbm(q/70.0+13,4)); a*=1+0.45*asin;
float derz=1-smoothstep(0.12,0.46,yk); a=lerp(a,float3(0.0075,0.0068,0.0055)*lerp(0.5,1.8,put),derz); a*=1-0.85*cat;
float yos=derz*smoothstep(0.46,0.62,G.fbm(q/60.0+71,4)); a=lerp(a,float3(0.010,0.012,0.006)*lerp(0.5,1.8,put),yos*0.8);
float kir=smoothstep(0.46,0.70,G.fbm(q/58.0+7,5)); a*=lerp(float3(1,1,1),float3(0.42,0.38,0.32),kir*0.75);
float kan=smoothstep(0.67,0.71,G.fbm(q/50.0+90,5)); a=lerp(a,float3(0.014,0.0030,0.0022),kan*0.75);
float bol=G.fbm(P.xy/150.0+21,4); float sev=lerp(0.05,0.80,smoothstep(0.42,0.66,bol)); float su=smoothstep(0.0,0.05,sev-yk); float isl=smoothstep(0.38,0.58,bol)*0.8; isl=max(isl,smoothstep(-0.14,0.02,sev-yk)); a*=lerp(1.0,0.50,isl); a*=lerp(1.0,0.60,su);
Rgh=clamp(0.80+0.16*(put-0.5)*yak+0.10*derz+0.08*kir-0.14*asin-0.40*isl-0.12*kan,0.28,0.97); Rgh=lerp(Rgh,0.06,su);
float2 nw=k2>0.5?float2(-n.y,n.x):float2(n.x,-n.y); float2 nn=egim*0.95+(nw*0.36+float2(n2.x,-n2.y)*0.16*yak); Nrm=normalize(float3(nn*lerp(1.0,0.03,su),1.0)); return a; }
""".replace('DLO', '0.286').replace('DHI', '0.420')
ZEMIN = AYIR_Z + {2: MERMER, 3: BETON, 4: LEVHA}.get(ZTIP, '') + r"""
if(N.z<0.6){ Nrm=N0; Rgh=R0; return C0; }
float en=17.0; float s=floor(P.x/en); float hs=G.h(float2(s,5)); float ex=frac(P.x/en)*en; float by=P.y/290.0+hs*7.0; float t=floor(by); float ey=frac(by)*290.0;
float k=G.h(float2(s+40,t+9)), k2=G.h(float2(s+81,t+31)); float2 uv=float2(P.y/105.0+k*5.3,P.x/60.0+k2*3.1);
float3 a=Texture2DSample(Wc,WcSampler,uv).rgb; float2 n=Texture2DSample(Wn,WnSampler,uv).rg*2-1; float r=Texture2DSample(Wr,WrSampler,uv).r; float l=dot(a,float3(0.299,0.587,0.114));
a=lerp(l.xxx,a,0.55)*0.50*lerp(0.68,1.18,k)*lerp(float3(1,1,1),float3(0.92,0.98,1.02),k2);
float asin=saturate((G.fbm(P.xy/float2(16,38),5)-0.44)*2.6); a=lerp(a,lerp(l.xxx,a,0.3)*1.25+0.012,asin*0.42);
float cat=smoothstep(0.80,0.90,G.fbm(float2(P.x/0.6+k*90,P.y/34.0),3)); a*=1-0.65*cat;
float dx=min(ex,en-ex), dy=min(ey,290.0-ey); float w=0.16+0.22*k2+0.12*G.n(float2(P.y/9.0,s)); float px=max(fwidth(P.x),fwidth(P.y)); float gap=1-smoothstep(w,w+0.14+px*0.7,dx); gap=max(gap,1-smoothstep(0.12,0.3+px*0.7,dy));
float2 cv=float2(min(abs(ex-3.2),abs(ex-(en-3.2))),abs(dy-3.0)); float civ=1-smoothstep(0.30,0.42+px*0.5,length(cv)); 
float pas=exp(-dot(cv,cv)/2.5)*0.5; a=lerp(a,a*float3(0.42,0.34,0.30),pas); a=lerp(a,float3(0.030,0.024,0.020),civ);
float kir=saturate((G.fbm(P.xy/42.0+7,5)-0.45)*3.0); a*=lerp(1,0.62,kir); float su=smoothstep(0.60,0.66,G.fbm(P.xy/75.0+21,5)); a*=lerp(float3(1,1,1),float3(0.66,0.61,0.57),su);
float toz=saturate((G.fbm(P.xy/11.0+3,4)-0.45)*2)*saturate(1-dx/2.2); a=lerp(a,float3(0.050,0.045,0.038),toz*0.5);
a*=1-0.93*gap; float egim=(ex<en*0.5?-1:1)*(1-smoothstep(w,w+0.9,dx)); float kub=(ex/en-0.5)*0.10*(k-0.3);
Rgh=clamp(lerp(0.50+0.34*r,0.90,saturate(kir*0.4+gap+toz*0.5))-0.20*su*(1-gap),0.30,0.95);
Nrm=normalize(float3(0,0,1)+float3(0,1,0)*n.x*0.6+float3(1,0,0)*n.y*0.6+float3(egim*0.55+kub,(G.h(float2(s,t))-0.5)*0.02,0)); return a;
"""
def ekle(yol, kod, dokular, skaler=(), vektor=()):
    m = u.load_asset(yol); giris = [(a, MEL.get_material_property_input_node(m, p), MEL.get_material_property_input_node_output_name(m, p), p) for a, p in (('C0', MP.MP_BASE_COLOR), ('N0', MP.MP_NORMAL), ('R0', MP.MP_ROUGHNESS))]
    if m.get_editor_property('tangent_space_normal'): RP.append(m.get_name() + ' TEGET NORMAL, durdu'); return
    n = giris[0][1]
    if isinstance(n, u.MaterialExpressionCustom) and ISARET in n.get_editor_property('code'):      # onceki eklenti: girislerini koru, yalniz kodu yenile
        eski = n
        if GER:
            g = MEL.get_inputs_for_material_expression(m, eski); ads = ['C0', 'Nrm', 'Rgh']
            for a, x, p in zip(('', 'Nrm', 'Rgh'), g[:3], (MP.MP_BASE_COLOR, MP.MP_NORMAL, MP.MP_ROUGHNESS)): MEL.connect_material_property(x, CIK[yol][a], p)
            for x in list(g[3:]) + [eski]: MEL.delete_material_expression(m, x)
        else: eski.set_editor_property('code', ISARET + '\n' + GUR + kod)
        MEL.recompile_material(m); RP.append('%s guncellendi komut=%d' % (m.get_name(), MEL.get_statistics(m).num_pixel_shader_instructions)); return m
    def e(s, **o):
        x = MEL.create_material_expression(m, getattr(u, 'MaterialExpression' + s), 900, 600)
        for a, v in o.items(): x.set_editor_property(a, v)
        return x
    S = u.MaterialSamplerType; g = [(a, x, o) for a, x, o, _ in giris] + [('P', e('WorldPosition'), ''), ('N', e('VertexNormalWS'), '')]
    for a, y in dokular:
        t = u.load_asset(y); c = str(t.get_editor_property('compression_settings'))
        g.append((a, e('TextureObject', texture=t, sampler_type=S.SAMPLERTYPE_NORMAL if 'NORMALMAP' in c else S.SAMPLERTYPE_COLOR if t.get_editor_property('srgb') else S.SAMPLERTYPE_MASKS if 'MASKS' in c else S.SAMPLERTYPE_LINEAR_GRAYSCALE if 'GRAYSCALE' in c else S.SAMPLERTYPE_LINEAR_COLOR), ''))
    for a, v in skaler: g.append((a, e('ScalarParameter', parameter_name='Ust_' + a, default_value=v), ''))
    for a, v in vektor: g.append((a, e('VectorParameter', parameter_name='Ust_' + a, default_value=u.LinearColor(*v, 1)), ''))
    c = e('Custom', output_type=F3); gi = []
    for a, _, _ in g: i = u.CustomInput(); i.set_editor_property('input_name', a); gi.append(i)
    c.set_editor_property('inputs', gi); co = []
    for a, t in (('Nrm', F3), ('Rgh', F1)): o = u.CustomOutput(); o.set_editor_property('output_name', a); o.set_editor_property('output_type', t); co.append(o)
    c.set_editor_property('additional_outputs', co); c.set_editor_property('code', ISARET + '\n' + GUR + kod)
    ok = [MEL.connect_material_expressions(x, o, c, a) for a, x, o in g] + [MEL.connect_material_property(c, a, p) for a, p in (('', MP.MP_BASE_COLOR), ('Nrm', MP.MP_NORMAL), ('Rgh', MP.MP_ROUGHNESS))]
    MEL.recompile_material(m); RP.append('%s baglanti=%s giris=%s komut=%d' % (m.get_name(), all(ok), [(a, x.get_name() if x else None, o) for a, x, o, _ in giris], MEL.get_statistics(m).num_pixel_shader_instructions)); return m
Y = '/Game/Mahzen/Materyal/'; CIK = {}; MR = '/Game/AmbientCG/Marble012/T_Marble012_'; CW = '/Game/Mahzen/DuvarTex/CastleWallSlates/T_Mahzen_Duvar_CastleWallSlates_'; SV = '/Game/AmbientCG/PaintedPlaster016/T_PaintedPlaster016_'; BT = '/Game/Duvar/Tas/CrackedConcrete02/T_CrackedConcrete02_'; KT = '/Game/assetler/Duvar/Catlak/T_DuvarCatlak_diff'
for _y in ('M_Mahzen_Duvar', 'M_Mahzen_Zemin'): CIK[Y + _y] = {'': '', 'Nrm': 'Nrm', 'Rgh': ''}
try:
    wd = [('Wc', W+'Color'), ('Wn', W+'NormalGL'), ('Wr', W+'Roughness')]
    a = ekle(Y+'M_Mahzen_Duvar', DUVAR, [('Kt', CW+'BC'), ('Kn', CW+'N'), ('Ko', CW+'ORH'), ('Bn', BT+'nor_gl'), ('Bc', BT+'diff')] if DTIP == 2 else [('Tc', D+'diff_2k'), ('Tn', D+'nor_gl_2k'), ('Pc', PL+'Color'), ('Pn', PL+'NormalGL')] + wd + [('Sc', SV+'Color'), ('Sn', SV+'NormalGL'), ('Sr', SV+'Roughness'), ('Kc', KT), ('Kt', CW+'BC'), ('Kn', CW+'N'), ('Ko', CW+'ORH')], [('Yirtik', 0.58), ('Tip', 0.0)], [('Zemin', (0.042, 0.048, 0.041)), ('Desen', (0.092, 0.082, 0.056))])
    b = ekle(Y+'M_Mahzen_Zemin', ZEMIN, wd + ([('Bd', BT+'disp')] if ZTIP == 4 else [('Mc', MR+'Color'), ('Mn', MR+'NormalGL')]) + [('Bc', BT+'diff'), ('Bn', BT+'nor_gl'), ('Kc', KT)])
    # 25.12: moloz tasta yansima (specular) kisik; bodrum ve tapinaklar 0.5 (varsayilan) kalir
    sn = MEL.get_material_property_input_node(a, MP.MP_SPECULAR); benim = isinstance(sn, u.MaterialExpressionCustom) and ISARET in sn.get_editor_property('code')
    if GER or DTIP != 2:
        if benim: MEL.delete_material_expression(a, sn); MEL.recompile_material(a)
    elif sn is None or benim:
        if not benim:
            sn = MEL.create_material_expression(a, u.MaterialExpressionCustom, 900, 1100); wp = MEL.create_material_expression(a, u.MaterialExpressionWorldPosition, 700, 1100)
            i = u.CustomInput(); i.set_editor_property('input_name', 'P'); sn.set_editor_property('inputs', [i]); sn.set_editor_property('output_type', F1)
            MEL.connect_material_expressions(wp, '', sn, 'P'); MEL.connect_material_property(sn, '', MP.MP_SPECULAR)
        sn.set_editor_property('code', ISARET + '\nbool tap=P.x>770&&P.x<1596&&P.y>3465&&P.y<4086; return (P.z<330||tap)?0.5:0.16;'); MEL.recompile_material(a); RP.append('yansima kisildi')
    else: RP.append('SPECULAR DOLU, dokunulmadi: ' + sn.get_name())
    sp = u.load_asset(Y+'M_Supurgelik'); n = MEL.get_material_property_input_node(sp, MP.MP_BASE_COLOR); ko = n.get_editor_property('code'); n1, n2 = '0.75)*0.42*lerp', '0.72)*0.23*lerp'
    if GER: ko = ko.replace(n2, n1)
    else: ko = ko.replace(n1, n2)
    n.set_editor_property('code', ko); MEL.recompile_material(sp); RP.append('supurgelik koyu=%s' % (n2 in ko))
    if KAY: RP.append('KAYIT %s' % [EAL.save_loaded_asset(x, False) for x in (a, b, sp)])
except Exception: RP.append(traceback.format_exc())
open(_k + 'Saved/Doku/rapor.txt', 'w', encoding='utf-8').write('\n'.join(RP)); print('\n'.join(RP))
