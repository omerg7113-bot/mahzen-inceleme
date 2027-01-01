import traceback, re, unreal as u
MEL=u.MaterialEditingLibrary
BODY = r"""
float2 pc=UV-0.5;
float r=length(pc)*2;
float blob=saturate((1-r+(n1-0.5)*0.9)*3.5);
float3 col=float3(0.1,0.1,0.1); float op=0; float rough=0.85;
if(Tur<0.5){
  float hole=saturate((blob-0.35)*6);
  float by=UV.y*9; float row=floor(by); float bx=UV.x*5+row*0.5;
  float fy=min(frac(by),1-frac(by)); float fx=min(frac(bx),1-frac(bx));
  float mortar=1-saturate(min(fy*12,fx*8));
  float3 bc=lerp(float3(0.12,0.05,0.035)*(0.7+n2*0.6),float3(0.10,0.095,0.085),mortar);
  col=lerp(float3(0.14,0.135,0.12),bc,hole);
  op=blob; rough=0.85;
}
else if(Tur<1.5){
  float s=saturate((n2-0.42)*4)*saturate(blob*1.5);
  col=lerp(float3(0.30,0.29,0.25),float3(0.18,0.17,0.15),n3);
  op=s*0.85; rough=0.95;
}
else if(Tur<2.5){
  float bxm=saturate((0.44-abs(pc.x)+(n1-0.5)*0.12)*30);
  float bym=saturate((0.32-abs(pc.y)+(n2-0.5)*0.10)*30);
  col=float3(0.115,0.11,0.095)*(0.8+n3*0.4);
  op=bxm*bym; rough=0.9;
}
else if(Tur<3.5){
  float m=saturate(blob*(0.4+n2*1.2)*1.4-0.15)*saturate(n3*1.5+0.2);
  col=lerp(float3(0.03,0.05,0.018),float3(0.06,0.085,0.03),n1);
  op=m*0.85; rough=0.5;
}
else if(Tur<4.5){
  float st=0;
  for(int i=0;i<4;i++){
    float x=0.17+0.22*i+(frac(seed*(i+3.1))-0.5)*0.03;
    st=max(st,(1-saturate(abs(UV.x-x)*70))*step(0.15,UV.y)*step(UV.y,0.85));
  }
  float dg=(1-saturate(abs((UV.y-0.5)-(UV.x-0.5)*1.1)*40))*step(0.05,UV.x)*step(UV.x,0.95);
  st=max(st,dg*0.9)*(0.5+n3*0.7);
  col=float3(0.2,0.19,0.17); op=st*0.8; rough=0.9;
}
else{
  float x0=0.5+(n1-0.5)*0.45+sin(UV.y*9+seed*0.1)*0.06;
  float d=abs(UV.x-x0);
  float crack=saturate(1-d*50)*saturate(1-abs(pc.y)*1.9);
  float br=saturate(1-abs(UV.x-(x0+(UV.y-0.5)*0.9+0.08*(n3-0.5)))*70)*step(0.5,UV.y)*saturate(1-(UV.y-0.5)*3);
  crack=max(crack,br);
  col=float3(0.008,0.007,0.006); op=crack*0.95; rough=0.95;
}
Opa=saturate(op*Sert*kenar);
Rgh=rough;
return col;
"""
try:
    p='/Game/Mahzen/Materyal/M_Mahzen_Decal'
    for n in ['M_Mahzen_Decal','M_Mahzen_DecalN','M_Mahzen_DecalP','M_Mahzen_DecalQ','M_Mahzen_DecalR']:
        q='/Game/Mahzen/Materyal/'+n
        if u.EditorAssetLibrary.does_asset_exist(q): u.EditorAssetLibrary.delete_asset(q)
    d=u.EditorAssetLibrary.duplicate_asset('/Game/Mahzen/Materials/M_Duvar_Leke',p)
    c=u.load_object(None,p+'.M_Mahzen_Decal:MaterialExpressionCustom_0')
    code=c.get_editor_property('code')
    pre=code[:code.index('float fbm')]
    print('pre',len(pre),'vars',re.findall(r'float\d? (\w+) =',pre)[:12])
    c.set_editor_property('code',pre+BODY)
    MEL.recompile_material(d)
    u.EditorAssetLibrary.save_loaded_asset(d)
    print('decal dup',MEL.get_statistics(d).num_pixel_shader_instructions)
except Exception:
    traceback.print_exc()
