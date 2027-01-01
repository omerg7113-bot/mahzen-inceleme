import traceback, re, unreal as u
MEL=u.MaterialEditingLibrary
BODY = r"""
float t=floor(Tur+0.01);
float v=(frac(Tur)>0.25)?(1-UV.y):UV.y;
float uu=UV.x;
float s2=frac(seed*0.173+0.31);
float3 col=float3(0.01,0.01,0.01); float op=0; float rough=0.5; float3 nm=float3(0,0,1);
if(t<0.5){
  float lim=0.45+s2*0.4;
  float edge=lim+(n1-0.5)*0.21+(n2-0.5)*0.08;
  float wet=saturate((edge-v)*40);
  float salt=saturate((v-edge)*40)*saturate(1-(v-edge)/0.09)*saturate(0.3+n3*1.1);
  float yy=v*18.67; float xx=uu*14.3+floor(yy)*0.5;
  float fy=min(frac(yy),1-frac(yy)); float fx=min(frac(xx),1-frac(xx));
  float mortar=1-saturate(min(fy*10,fx*7));
  float ef=saturate(min(uu,1-uu)*10+(n3-0.5)*0.8);
  float ow=wet*(0.28+0.18*mortar)*ef;
  float os=salt*0.8*ef;
  op=saturate(ow+os);
  float sf=os/(ow+os+0.0001);
  col=lerp(float3(0.008,0.01,0.008),float3(0.30,0.29,0.26),sf);
  rough=lerp(lerp(0.2,0.1,mortar),0.95,sf);
  nm=normalize(float3((n3-0.5)*0.5*salt,(n2-0.5)*0.3*salt,1));
}
else if(t<1.5){
  float d=1-v; float len=0.3+s2*0.6;
  float xc=0.5+(n1-0.5)*0.25; float w=0.06+n2*0.1;
  float seg=saturate((n3-0.3)*8);
  float st=saturate(1-abs(uu-xc)/w)*saturate((len-d)*12)*lerp(1,seg,0.6)*saturate(d*30);
  float drop=saturate(1-length(float2(uu-xc,(d-len)*0.6))/0.1);
  op=saturate(st*0.55+drop*0.5); col=float3(0.012,0.013,0.012); rough=0.1;
}
else if(t<2.5){
  float d=1-v; float len=0.5+s2*0.4; float wd=0.12+d*0.35;
  float m=saturate((wd-abs(uu-0.5-(n1-0.5)*0.2)+(n2-0.5)*0.15)*7)*saturate((len-d)*5)*saturate(d*12);
  op=m*0.45; col=float3(0.012,0.012,0.011); rough=0.2;
}
else if(t<3.5){
  float2 g=UV*40; float2 cell=floor(g); float2 f=frac(g)-0.5;
  float h1=frac(sin(dot(cell,float2(12.9898,78.233))+seed)*43758.5453);
  float h2=frac(h1*91.7); float h3=frac(h1*37.3);
  float2 jit=(float2(h2,h3)-0.5)*0.5;
  float dd=length(f-jit); float rad=0.12+0.14*h2;
  float drop=step(0.7,h1)*saturate((rad-dd)*20);
  op=drop*0.7*kenar; col=float3(0.05,0.055,0.055); rough=0.03;
  nm=normalize(float3(-(f-jit)/max(rad,0.01)*drop*0.6,1));
}
else if(t<4.5){
  float d=1-v; float len=0.4+s2*0.5; float xc=0.5+(n1-0.5)*0.3; float w=0.1+n2*0.12;
  float st=saturate(1-abs(uu-xc)/w)*saturate((len-d)*8)*saturate(0.4+n3)*saturate(d*10);
  op=saturate(st*0.75); col=float3(0.11,0.055,0.028); rough=0.9;
}
else if(t<5.5){
  float m=saturate((n1*0.6+n2*0.3+n3*0.2-0.45)*4)*saturate((1-length(p))*3);
  op=m*0.8*kenar; col=lerp(float3(0.02,0.03,0.012),float3(0.012,0.018,0.01),n3); rough=0.7;
}
else{
  float2 g=UV*6; float2 cell=floor(g); float2 f=frac(g)-0.5;
  float h1=frac(sin(dot(cell,float2(12.9898,78.233))+seed)*43758.5453);
  float2 jit=(float2(frac(h1*91.7),frac(h1*37.3))-0.5)*0.4;
  float dd=length(f-jit); float rad=0.18+0.18*frac(h1*53.1);
  float has=step(0.45,h1);
  float body=has*saturate((rad-dd)*14);
  float hole=has*step(0.7,frac(h1*13.7))*saturate((rad*0.45-dd)*18);
  float ring=has*saturate(1-abs(dd-rad)*30)*0.5;
  col=lerp(float3(0.13,0.125,0.11),float3(0.12,0.05,0.035),hole);
  col=lerp(col,float3(0.01,0.01,0.01),ring*0.6);
  op=saturate(body*0.55+hole*0.5+ring*0.5)*kenar; rough=0.85;
  nm=normalize(float3(-(f-jit)/max(rad,0.01)*body*0.8,1));
}
Opa=saturate(op*Sert);
Rgh=rough;
Nrm=nm;
Spc=(t>2.5&&t<3.5)?0.7:0.5;
return col;
"""
def kur(ek):
    p='/Game/Mahzen/Materyal/M_Mahzen_Nem'
    if u.EditorAssetLibrary.does_asset_exist(p): u.EditorAssetLibrary.delete_asset(p)
    d=u.EditorAssetLibrary.duplicate_asset('/Game/Mahzen/Materials/M_Duvar_Leke',p)
    c=u.load_object(None,p+'.M_Mahzen_Nem:MaterialExpressionCustom_0')
    code=c.get_editor_property('code')
    pre=code[:code.index('float fbm')]
    body=BODY
    if not ek:
        body=body.replace('Nrm=nm;\n','').replace('Spc=(t>2.5&&t<3.5)?0.7:0.5;\n','')
    c.set_editor_property('code',pre+body)
    if ek:
        outs=list(c.get_editor_property('additional_outputs'))
        for nme,ty in (('Nrm',u.CustomMaterialOutputType.CMOT_FLOAT3),('Spc',u.CustomMaterialOutputType.CMOT_FLOAT1)):
            co=u.CustomOutput(); co.set_editor_property('output_name',nme); co.set_editor_property('output_type',ty); outs.append(co)
        c.set_editor_property('additional_outputs',outs)
        MEL.connect_material_property(c,'Nrm',u.MaterialProperty.MP_NORMAL)
        MEL.connect_material_property(c,'Spc',u.MaterialProperty.MP_SPECULAR)
    MEL.recompile_material(d); u.EditorAssetLibrary.save_loaded_asset(d)
    return d
try:
    d=kur(True)
    print('nem master',MEL.get_statistics(d).num_pixel_shader_instructions)
except Exception:
    traceback.print_exc()
