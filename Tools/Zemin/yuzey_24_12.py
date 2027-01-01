"""24.12 yuzey yenilemesi: tas zemin (yukseklige gore su), tas duvar (net kabartma), oda zeminleri, kir/su/kan decal'lari.
EDITOR KAPALIYKEN: UnrealEditor-Cmd MyProject2.uproject -run=pythonscript -script=<bu dosya> -AllowCommandletRendering
Geri alma: Saved/Yedek_24_12_zemin icindeki .uasset dosyalarini Content altina kopyala."""
import unreal as u, traceback
MEL = u.MaterialEditingLibrary
MP = u.MaterialProperty
GURULTU = """struct FG {
  float h(float2 p) { uint2 v = uint2(int2(p) + 32768); uint k = (v.x * 1597334673u) ^ (v.y * 3812015801u); k = (k ^ (k >> 16)) * 2246822519u; k ^= k >> 13; return (k & 0x00FFFFFFu) / 16777215.0; }
  float n(float2 p) { float2 i = floor(p), f = p - i; f = f*f*(3-2*f); return lerp(lerp(h(i), h(i+float2(1,0)), f.x), lerp(h(i+float2(0,1)), h(i+float2(1,1)), f.x), f.y); }
  float fbm(float2 p, int o) { float s = 0, a = 0.5, t = 0; for (int k = 0; k < o; k++) { s += a*n(p); t += a; p = float2(0.8*p.x - 0.6*p.y, 0.6*p.x + 0.8*p.y)*2.07 + 17.3; a *= 0.5; } return s/t; }
} G;
"""
EKSEN = """float3 an=abs(N); float2 uv; float3 T; float3 vd;
if(an.z>=an.x && an.z>=an.y){ uv=WP.xy; T=float3(1,0,0); vd=float3(0,1,0);}
else if(an.x>=an.y){ uv=float2(WP.y,-WP.z); T=float3(0,1,0); vd=float3(0,0,-1);}
else { uv=float2(WP.x,-WP.z); T=float3(1,0,0); vd=float3(0,0,-1);}
float3 Nn=N;
float dist=distance(WP,CamPos);
float3 Vv=(CamPos-WP)/max(dist,1);
float hz=WP.z-(WP.z<480?ZK0:ZK1);
"""


def malzeme(yol): return u.load_asset(yol)


def kaydet(a):
    a.modify(True)
    if not u.EditorLoadingAndSavingUtils.save_packages([a.get_outermost()], False): print('HATA kayit', a.get_name())


def custom(m, ad): return u.find_object(None, '%s.%s:%s' % (m.get_outermost().get_name(), m.get_name(), ad))


def zemin():
    m = malzeme('/Game/Mahzen/Materyal/M_Mahzen_Zemin'); c = custom(m, 'MaterialExpressionCustom_0')
    cik = list(c.get_editor_property('additional_outputs'))
    if len(cik) == 1:
        o = u.CustomOutput(); o.set_editor_property('output_name', 'Spc'); o.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT1)
        c.set_editor_property('additional_outputs', cik + [o])
        if not MEL.connect_material_property(c, 'Spc', MP.MP_SPECULAR): print('HATA Spc')
    eski = c.get_editor_property('code')
    if '// YUZEY_24_12' in eski: bolge, kul = eski.split('//@B1')[1], eski.split('//@B2')[1]
    else:
        bolge = '\n' + eski[eski.index('float zn=ZoneOda;'):eski.index('float isl=Islaklik+zn;')]
        kul = '\n' + eski[eski.index('float orta=0;'):eski.index('a*=1+KullanimIzi')]
    c.set_editor_property('code', '// YUZEY_24_12\n' + GURULTU + EKSEN + r"""
float2 uv0=uv/Tile; float2 gx=ddx(uv0), gy=ddy(uv0);
float yukari=saturate((Nn.z-0.7)*5);
bool plaka=Tip<1.5;
float id=0.5, id2=0.5, groove=0;
if(plaka){
  float row=floor(uv.y/PlakaBoyu); float hr=G.h(float2(row,7)); float xs=uv.x/PlakaBoyu+hr;
  id=G.h(float2(floor(xs),row)); id2=G.h(float2(row,floor(xs)+31));
  float2 lc=float2(frac(xs),frac(uv.y/PlakaBoyu)); float2 ed=min(lc,1-lc)*PlakaBoyu;
  groove=saturate(1-(min(ed.x,ed.y)-DerzGen*0.5)*1.5); uv0+=float2(id,id2)*7.3;
}
// --- derinlik (parallax occlusion): taslar gercekten yukselir, derzler icerde kalir
float derin=2.4*saturate((800-dist)/400);
if(!plaka && derin>0.05){
  float cv=max(dot(Vv,Nn),0.32);
  float2 yolu=-float2(dot(Vv,T),dot(Vv,vd))/cv*derin/Tile;
  int adim=(int)lerp(22,9,saturate(cv)); float s=1.0/adim; float onceF=1-Texture2DSampleGrad(TR,TRSampler,uv0,gx,gy).b; float t=0;
  [loop] for(int i=1;i<=adim;i++){
    float tt=i*s; float f=1-Texture2DSampleGrad(TR,TRSampler,uv0+yolu*tt,gx,gy).b-tt;
    if(f<=0){ t=(tt-s)+s*onceF/max(onceF-f,0.0001); break; }
    onceF=f; t=tt;
  }
  uv0+=yolu*t;
}
float4 orh=Texture2DSampleGrad(TR,TRSampler,uv0,gx,gy);
float h=OrhModu>0.5?orh.b:Texture2DSampleGrad(TH,THSampler,uv0,gx,gy).r;
float ao=OrhModu>0.5?orh.r:1; float r=OrhModu>0.5?orh.g:orh.r;
if(!plaka) groove=saturate((SoilEsik-h)*6);
float3 a=Texture2DSampleGrad(TC,TCSampler,uv0,gx,gy).rgb*Parlaklik*Ton.rgb;
float lum=dot(a,float3(0.299,0.587,0.114)); a=lerp(lum.xxx,a,DoygunlukOlcegi)*lerp(float3(1,1,1),float3(0.93,0.99,1.06),SogukKayma);
float3 tn; tn.xy=Texture2DSampleGrad(TN,TNSampler,uv0,gx,gy).rg*2-1; tn.y=-tn.y; tn.xy*=NormalGuc;
// --- yakin ayrinti: ayni tasin ince olcegi, yalniz yakinda
float yakin=saturate((420-dist)/260);
if(yakin>0){
  float2 ud=uv0*5.3+0.37; float2 dn=Texture2DSampleGrad(TN,TNSampler,ud,gx*5.3,gy*5.3).rg*2-1; float dh=Texture2DSampleGrad(TR,TRSampler,ud,gx*5.3,gy*5.3).b;
  tn.xy+=float2(dn.x,-dn.y)*0.30*yakin; a*=lerp(1,0.80+0.40*dh,yakin*0.7);
}
// --- genis ton farki + aralara oturmus kir (leke degil: tasin cukurlarini izler)
float2 q=uv; float genis=G.fbm(q/430+3.1,3), ince=G.fbm(q/26+9.7,4);
a*=lerp(0.80,1.20,saturate((genis-0.5)*1.8+0.5))*(1+(id-0.5)*0.2);
//@B2""" + kul + r"""//@B2
float dip=saturate(kenar*1.2-(1-ince)*0.55)*DuvarDibiKir;
float kir=saturate((ince*0.6+genis*0.4-0.47)*3.2)*0.45+dip;
float cukur=saturate((SoilEsik+0.16-h)*3.2);
kir=saturate(kir*lerp(0.35,1,cukur));
a=lerp(a,a*float3(0.42,0.38,0.33),kir); r=lerp(r,0.92,kir*0.6);
a*=1+KullanimIzi*orta*0.10; r*=1-KullanimIzi*orta*0.10;
a=lerp(a,float3(0.05,0.042,0.032)*Parlaklik*1.6,groove*DerzKoyu*0.75); r=lerp(r,0.93,groove*0.8);
// --- su: seviye alani tasin yuksekligiyle kesisir; once derzler dolar, tas tepeleri disarida kalir
//@B1""" + bolge + r"""//@B1
float isl=Islaklik+zn;
float f=G.fbm(q/235+float2(41.3,17.9)+(WP.z>480?63.0:0.0),5);
float esik=0.715-isl*0.26;
float nem=saturate((f-esik+0.085+(ince-0.5)*0.10)*11)*yukari;
float seviye=saturate((f-esik)*7.5)*0.92*Birikinti*yukari;
float su=saturate((seviye-h)*16)*step(0.01,seviye);
float sud=saturate((seviye-h)*2.6);
a*=lerp(1,0.56,nem); r=lerp(r,r*0.52,nem);
a=lerp(a,a*lerp(0.72,0.30,sud)+float3(0.0030,0.0032,0.0026)*sud,su);
r=lerp(r,PudPurus,su); r=clamp(r,0.03,1);
tn.xy*=lerp(1,0.55,groove)*(1-0.25*nem);
float2 dalga=float2(G.n(q/11)-0.5,G.n(q/11+19)-0.5)*0.018;
tn.xy=lerp(tn.xy,dalga,su*0.985);
float tl=length(tn.xy); tn.xy*=tl>0.92?0.92/tl:1; tn.z=sqrt(saturate(1-dot(tn.xy,tn.xy)));
ao=lerp(1,ao,AoGuc)*lerp(0.62,1,saturate(h*1.7)); ao=lerp(ao,1,su);
a=clamp(a,0.004,0.45);
Spc=lerp(0.5,0.17,su);   // su: aydinlik tavani boya gibi beyaz yansitmasin
Nrm=float4(T*tn.x+vd*tn.y+Nn*tn.z,saturate(ao));
return float4(a,r);
"""); return m


def duvar():
    m = malzeme('/Game/Mahzen/Materyal/M_Mahzen_Duvar'); c = custom(m, 'MaterialExpressionCustom_0')
    c.set_editor_property('code', '// YUZEY_24_12\n' + GURULTU + EKSEN + r"""
float2 uv0=uv/Tile; float2 gx=ddx(uv0), gy=ddy(uv0);
float wallk=saturate((0.85-an.z)*3.3);
#define YUK(p) saturate((Texture2DSampleGrad(TH,THSampler,p,gx*2.2,gy*2.2).r-0.41)/0.186)
// --- derinlik: butun yukseklik alani, kesilmeden (eski esikli surum tas kenarlarini tirtikliyordu)
float derin=2.8*saturate((950-dist)/450);
if(derin>0.05){
  float cv=max(abs(dot(Vv,Nn)),0.28);
  float2 yolu=-float2(dot(Vv,T),dot(Vv,vd))/cv*derin/Tile;
  int adim=(int)lerp(24,10,saturate(cv)); float s=1.0/adim; float onceF=1-YUK(uv0); float t=0;
  [loop] for(int i=1;i<=adim;i++){
    float tt=i*s; float f=1-YUK(uv0+yolu*tt)-tt;
    if(f<=0){ t=(tt-s)+s*onceF/max(onceF-f,0.0001); break; }
    onceF=f; t=tt;
  }
  uv0+=yolu*t;
}
float h=YUK(uv0);
float4 orh=Texture2DSampleGrad(TR,TRSampler,uv0,gx,gy);
float mortar=saturate((DerzEsik+DerzW-h)*DerzK*0.5);
float3 a=Texture2DSampleGrad(TC,TCSampler,uv0,gx,gy).rgb*Parlaklik*Ton.rgb;
float lum=dot(a,float3(0.299,0.587,0.114)); a=lerp(lum.xxx,a,DoygunlukOlcegi)*lerp(float3(1,1,1),float3(0.93,0.99,1.06),SogukKayma);
float3 tn; tn.xy=Texture2DSampleGrad(TN,TNSampler,uv0,gx,gy).rg*2-1; tn.y=-tn.y; tn.xy*=NormalGuc;
float yakin=saturate((420-dist)/260);
if(yakin>0){
  float2 ud=uv0*4.7+0.21; float2 dn=Texture2DSampleGrad(TN,TNSampler,ud,gx*4.7,gy*4.7).rg*2-1;
  tn.xy+=float2(dn.x,-dn.y)*0.28*yakin; a*=lerp(1,0.78+0.44*Texture2DSampleGrad(TR,TRSampler,ud,gx*4.7,gy*4.7).r,yakin*0.5);
}
float2 q=uv; float genis=G.fbm(q/390+5.3,3), ince=G.fbm(q/24+2.9,4);
a*=lerp(0.78,1.22,saturate((genis-0.5)*1.8+0.5));
a*=float3(1+MakroTon*(genis-0.5),1,1-MakroTon*(genis-0.5));
a*=1-0.5*saturate((hz-215)*0.0143+(ince-0.5)*0.5)*Is*wallk;
a*=1-DerzKoyu*mortar;
a*=lerp(0.80,1,saturate(h*2.2+0.25));
float r=OrhModu>0.5?orh.g:orh.r; r=lerp(clamp(r,0.66,0.92),0.94,mortar*0.7); r+=(ince-0.5)*0.12+0.10*saturate((dist-350)/700);
tn.xy*=lerp(1,0.6,saturate((dist-350)/900));
// --- nem: tabandan yukselen duzensiz hat + yukaridan sizan ince akintilar
float hat=55+75*G.fbm(float2(q.x/120,3.7),4)+(ince-0.5)*46;
float nem=saturate((hat-hz)/26)*wallk*saturate(Islaklik*2.4);
float serit=G.fbm(float2(q.x/15+G.n(float2(q.x/40,hz/70))*0.7,hz/520+7.7),4);
float bolge=saturate((G.fbm(float2(q.x/210,11.3),3)-0.54)*8);
float izi=saturate((serit-0.53)*9)*bolge*wallk*SuIzi*saturate(hz/45+0.3);
a*=lerp(1,0.60,nem)*lerp(1,0.58,izi);
r=lerp(r,r*0.72,nem*0.8); r=lerp(r,min(r,0.30),izi*0.75);
// tuz hatti (kuruyan nemin ust kenari) ve kuytuda yosun
float tuz=saturate(1-abs(hz-hat-6)/9)*saturate((ince-0.50)*6)*Tuz*wallk*step(0.05,Islaklik);
a=lerp(a,float3(0.20,0.19,0.165),tuz*0.32);
float yosun=saturate((G.fbm(q/70+31.7,4)-0.50)*7)*saturate(1-hz/95)*wallk*Yosun*lerp(0.45,1,mortar);
a=lerp(a,float3(0.030,0.040,0.016)*lerp(0.7,1.4,ince),yosun*0.6); r=lerp(r,0.9,yosun*0.5);
a=clamp(a,0.006,0.45);
r=clamp(r,min(RoughMin,0.24),1);
tn.xy*=lerp(1,0.8,izi);
float tl=length(tn.xy); tn.xy*=tl>0.9?0.9/tl:1; tn.z=sqrt(saturate(1-dot(tn.xy,tn.xy)));
float ao=lerp(1,orh.r,OrhModu*AoGuc)*lerp(0.55,1,saturate(h*2.0+0.1));
Nrm=float4(T*tn.x+vd*tn.y+Nn*tn.z,saturate(ao));
return float4(a,r);
"""); return m


def oda():
    m = malzeme('/Game/AmbientCG/M_ACG_WorldZk2'); c = custom(m, 'MaterialExpressionCustom_0')
    c.set_editor_property('code', '// YUZEY_24_12\n' + GURULTU + r"""
float2 uv=P.xy/Boyut; float2 gx=ddx(uv), gy=ddy(uv);
float3 Vw=CamP-P; float dist=max(length(Vw),1); Vw/=dist;
float derin=max(Derin,0.0)*saturate((900-dist)/400)*saturate(Vw.z*4);
if(derin>0.03){
  float2 yolu=-Vw.xy/max(Vw.z,0.2)*derin/Boyut; float s=1.0/14; float onceF=1-Texture2DSampleGrad(Th,ThSampler,uv,gx,gy).r; float t=0;
  [loop] for(int i=1;i<=14;i++){ float tt=i*s; float f=1-Texture2DSampleGrad(Th,ThSampler,uv+yolu*tt,gx,gy).r-tt;
    if(f<=0){ t=(tt-s)+s*onceF/max(onceF-f,0.0001); break; } onceF=f; t=tt; }
  uv+=yolu*t;
}
float3 col=Texture2DSampleGrad(Tc,TcSampler,uv,gx,gy).rgb;
float2 nxy=Texture2DSampleGrad(Tn,TnSampler,uv,gx,gy).xy*2-1;
float r=Texture2DSampleGrad(Tr,TrSampler,uv,gx,gy).r;
float ao=Texture2DSampleGrad(Ta,TaSampler,uv,gx,gy).r;
float hh=Texture2DSampleGrad(Th,ThSampler,uv,gx,gy).r;
float yakin=saturate((420-dist)/260);
if(yakin>0){ float2 ud=uv*4.3+0.31; nxy+=(Texture2DSampleGrad(Tn,TnSampler,ud,gx*4.3,gy*4.3).xy*2-1)*0.22*yakin; }
float2 q=P.xy+(P.z>480?float2(913,377):float2(0,0));
float genis=G.fbm(q/380+7.7,3), orta=G.fbm(q/85+2.3,4), ince=G.fbm(q/13+5.9,4);
col*=lerp(0.80,1.16,saturate((genis-0.5)*1.8+0.5));
// ayak kiri: genis bulut degil, ince taneli ve cukurlara oturan
float kir=saturate((orta*0.55+ince*0.45-0.47)*3.4)*0.55;
kir=saturate(kir*lerp(1.35,0.65,saturate(hh*1.4))+saturate((0.75-ao)*1.6)*0.5);
col=lerp(col,col*float3(0.46,0.42,0.36),kir);
r=lerp(max(r,0.44),0.88,kir*0.55);
// nemli film: yalniz puruz ve hafif koyuluk, yumusak ama dokulu kenar
float nem=saturate((G.fbm(q/190+23.1,5)-0.585+(ince-0.5)*0.08)*12);
col*=lerp(1,0.66,nem); r=lerp(r,r*0.55,nem);
Nrm=normalize(float3(nxy*(1-0.35*nem),sqrt(saturate(1-dot(nxy,nxy))+0.02)));
Rgh=clamp(r,0.14,0.95);
AOo=lerp(1,ao,0.9);
col*=Parl*float3(0.88,0.90,0.82)*0.72;
float pl=max(col.r,max(col.g,col.b)); return col*(pl>0.20?(0.20+(pl-0.20)*0.45)/pl:1);   // acik doku fenerde beyaza patlamasin
"""); return m


def su_decal():
    """Decal artik 'su' degil, zemine sinmis nem: rengi koyultur, purusu dusurur; asil su zemin malzemesinde."""
    m = malzeme('/Game/assetler/Kan/M_Su_Decal'); c = custom(m, 'MaterialExpressionCustom_0'); c1 = custom(m, 'MaterialExpressionCustom_1'); c2 = custom(m, 'MaterialExpressionCustom_2')
    c.set_editor_property('code', '// YUZEY_24_12\n' + GURULTU + r"""
float2 d=(UV-0.5)*2; float s=S*13.37;
float kaba=G.fbm(UV*3.1+s,5), ince=G.fbm(UV*27+s,4);
float e=length(d*float2(1,1.15))+(kaba-0.5)*1.25+(ince-0.5)*0.16;
float m=saturate((0.74-e)*5.5);
m*=0.55+0.45*saturate((ince-0.38)*4);
m*=saturate((1-max(abs(d.x),abs(d.y)))*9);
return float4(m*0.50,m,0,0);
""")
    c1.set_editor_property('code', 'return float3(0.012,0.012,0.011);'); c2.set_editor_property('code', 'return 0.16;'); return m


def kan_decal():
    m = malzeme('/Game/assetler/Kan/M_Kan_Decal'); c = custom(m, 'MaterialExpressionCustom_0'); k = c.get_editor_property('code')
    if '// YUZEY_24_12' not in k:
        b = k.index('  float str = b.n('); e = k.index('} else if (tip == 2)')
        k = '// YUZEY_24_12\n' + k[:b] + r"""  float egri = uv.y + (b.n(float2(uv.x * 2.2, s)) - 0.5) * 0.10;
  float kalin = b.n(float2(uv.x * 1.3 + s, egri * 26.0)), tel = b.n(float2(uv.x * 2.6 + s, egri * 95.0)), kil = b.n(float2(uv.x * 7.0, egri * 260.0 + s));
  float str = kalin * 0.45 + tel * 0.35 + kil * 0.20;
  float fade = smoothstep(1.0, 0.12, along + (b.fbm(uv * float2(3.0, 14.0) + s) - 0.5) * 0.35) * smoothstep(0.0, 0.08, along);
  float kuru = b.fbm(uv * float2(38.0, 60.0) + s);
  float dens = smoothstep(0.0, 0.42, str - (0.80 - fade * 0.62)) * band * lerp(0.55 + 0.45 * smoothstep(0.35, 0.6, kuru), 1.0, fade * 0.5);
  float blob = smoothstep(0.24, 0.08, length((uv - float2(0.12, 0.5)) * float2(1.0, 0.75)) + (b.fbm(uv * 11.0 + s) - 0.5) * 0.22);
  mask = max(dens * 0.85, blob * 0.92); thick = max(blob * 0.9, dens * dens * 0.7);
""" + k[e:]
        c.set_editor_property('code', k)
    return m


def kir_decal():
    m = malzeme('/Game/assetler/Kir/M_Kir_Decal'); MEL.delete_all_material_expressions(m)
    def y(sinif, x, z, **o):
        e = MEL.create_material_expression(m, getattr(u, 'MaterialExpression' + sinif), x, z)
        for a, v in o.items(): e.set_editor_property(a, v)
        return e
    t = y('TextureSampleParameter2D', -900, 0, parameter_name='Maske', texture=u.load_asset('/Game/assetler/Kir/T_kir_leke'))
    renk = y('VectorParameter', -900, 300, parameter_name='Renk', default_value=u.LinearColor(0.025, 0.018, 0.012, 1)); op = y('ScalarParameter', -900, 500, parameter_name='Opaklik', default_value=0.8)
    guc = y('ScalarParameter', -900, 600, parameter_name='Guc', default_value=0.42); wp = y('WorldPosition', -900, 700)
    c = y('Custom', -400, 0, output_type=u.CustomMaterialOutputType.CMOT_FLOAT1)
    girdi = []
    for ad in ('M', 'O', 'K', 'WP'):
        g = u.CustomInput(); g.set_editor_property('input_name', ad); girdi.append(g)
    c.set_editor_property('inputs', girdi)
    c.set_editor_property('code', '// YUZEY_24_12\n' + GURULTU + r"""
// maske yalniz 'nerede' der; gorunen desen dunya olceginde ince tanelerden olusur, kenar bulanik bulut kalmaz
float2 p=float2(WP.x+WP.z*0.71,WP.y+WP.z*0.83);
float orta=G.fbm(p/21,5), ince=G.fbm(p/3.4+7.1,3);
float yogun=saturate(M*1.25);
float d=saturate((yogun*0.85+(orta-0.5)*1.5+(ince-0.5)*0.55-0.34)*2.1)*saturate(yogun*3);
return d*O*K*(0.6+0.4*yogun);
""")
    for e, ck, ad in ((t, 'R', 'M'), (op, '', 'O'), (guc, '', 'K'), (wp, '', 'WP')):
        if not MEL.connect_material_expressions(e, ck, c, ad): print('HATA baglanti', ad)
    r = y('Constant', -400, 400, r=0.85)
    MEL.connect_material_property(renk, '', MP.MP_BASE_COLOR); MEL.connect_material_property(r, '', MP.MP_ROUGHNESS); MEL.connect_material_property(c, '', MP.MP_OPACITY)
    return m


def degerler():
    for x, v in (('WoodFloor051', 0.45), ('WoodFloor043', 0.55), ('WoodFloor040', 0.55), ('Tiles133A', 0.15), ('Concrete036', 0.55)):
        i = u.load_asset('/Game/AmbientCG/%s/MI_W_%s_Zk' % (x, x)); MEL.set_material_instance_scalar_parameter_value(i, 'Parlaklik', v); MEL.update_material_instance(i); kaydet(i)
    for ad, d in (('Duvar_Tas_A', dict(NormalGuc=1.15, SuIzi=0.9, Parlaklik=0.42)), ('Duvar_Tas_B', dict(NormalGuc=1.15, SuIzi=0.9, Parlaklik=0.42))):
        i = u.load_asset('/Game/Mahzen/Materyal/MI_Mahzen_' + ad)
        for k, v in d.items(): MEL.set_material_instance_scalar_parameter_value(i, k, v)
        MEL.update_material_instance(i); kaydet(i)


if __name__ == '__main__':
    import os
    sec = os.environ.get('YUZEY', 'zemin duvar oda su_decal kan_decal kir_decal').split()
    for f in [globals()[x] for x in sec]:
        try:
            m = f(); MEL.recompile_material(m); s = MEL.get_statistics(m); kaydet(m)
            print('TAMAM', m.get_name(), s.num_pixel_shader_instructions, s.num_samplers)
        except Exception: traceback.print_exc()
    degerler()
    for x in ('/Game/AmbientCG/Wood066/MI_Wood066',):
        i = u.load_asset(x); print('SUP', i, i.get_editor_property('parent').get_path_name() if isinstance(i, u.MaterialInstance) else '')
    sm = [a for a in u.EditorAssetLibrary.list_assets('/Game/Mahzen/DuvarKroki') if 'ilme' in a]
    print('SILME', len(sm), sm[:1], [str(u.load_asset(a).get_material(0).get_name()) for a in sm[:3]])
