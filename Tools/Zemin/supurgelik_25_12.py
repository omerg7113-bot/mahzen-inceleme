"""Supurgelik + tavan silmesi: kutu UV'si uzadigi icin dokuyu dunya olceginde, damari uzun eksen boyunca kaplayan malzeme.
56 SM_KrokiSilme mesh'inin 0. yuvasina atar (harita dosyasina dokunmaz). Eskisi: MI_Wooden_Beam."""
import unreal as u, traceback
exec(open(u.SystemLibrary.get_project_directory() + 'Tools/Zemin/yuzey_24_12.py', encoding='utf-8').read().split("if __name__ == '__main__':")[0])
YOL = '/Game/Mahzen/Materyal/M_Supurgelik'
try:
    m = u.load_asset(YOL) if u.EditorAssetLibrary.does_asset_exist(YOL) else u.AssetToolsHelpers.get_asset_tools().create_asset('M_Supurgelik', '/Game/Mahzen/Materyal', u.Material, u.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m); m.set_editor_property('tangent_space_normal', False)
    def y(s, **o):
        e = MEL.create_material_expression(m, getattr(u, 'MaterialExpression' + s), -900, 0)
        for a, v in o.items(): e.set_editor_property(a, v)
        return e
    K = '/Game/AmbientCG/Wood066/T_Wood066_'
    g = [('P', y('WorldPosition')), ('N', y('VertexNormalWS')), ('Tc', y('TextureObject', texture=u.load_asset(K + 'Color'))),
         ('Tn', y('TextureObject', texture=u.load_asset(K + 'NormalGL'), sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL)),
         ('Tr', y('TextureObject', texture=u.load_asset(K + 'Roughness'), sampler_type=u.load_asset(K + 'Roughness').get_editor_property('compression_settings') == u.TextureCompressionSettings.TC_MASKS and u.MaterialSamplerType.SAMPLERTYPE_MASKS or u.MaterialSamplerType.SAMPLERTYPE_LINEAR_GRAYSCALE)),
         ('Yon', y('ScalarParameter', parameter_name='Yon', default_value=0.0))]
    c = y('Custom', output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
    gi = []
    for ad, _ in g: i = u.CustomInput(); i.set_editor_property('input_name', ad); gi.append(i)
    c.set_editor_property('inputs', gi)
    co = []
    for ad, t in (('Nrm', u.CustomMaterialOutputType.CMOT_FLOAT3), ('Rgh', u.CustomMaterialOutputType.CMOT_FLOAT1)):
        o = u.CustomOutput(); o.set_editor_property('output_name', ad); o.set_editor_property('output_type', t); co.append(o)
    c.set_editor_property('additional_outputs', co)
    c.set_editor_property('code', GURULTU + r"""
float3 an=abs(N); bool ust=an.z>0.6; bool xe=Yon>0.5; if(!ust) xe=an.y>an.x;
float boy=xe?P.x:P.y; float en=ust?(xe?P.y:P.x):-P.z;
float3 B=xe?float3(1,0,0):float3(0,1,0); float3 E=ust?(xe?float3(0,1,0):float3(1,0,0)):float3(0,0,-1);
float parca=floor(boy/240.0); float k=G.h(float2(parca,xe?3:9));   // 240 cm'lik tahtalar
float ek=1-smoothstep(0.15,0.45,min(frac(boy/240.0),1-frac(boy/240.0))*240.0);
float2 uv=float2(boy/95.0+k*3.1,en/62.0+k*5.3); if(ust) uv=P.xy/900.0;   // 2 cm'lik ust kenar: damar yonu bilinmiyor, duz ton
float3 a=Texture2DSample(Tc,TcSampler,uv).rgb; float2 n=Texture2DSample(Tn,TnSampler,uv).rg*2-1; float r=Texture2DSample(Tr,TrSampler,uv).r;
float l=dot(a,float3(0.299,0.587,0.114)); a=lerp(l.xxx,a,0.75)*0.42*lerp(0.8,1.15,k);
float hz=P.z-(P.z<600?351.0:643.0);
float kir=saturate((G.fbm(float2(boy,P.z)/13,4)-0.42)*2.6)*saturate(1.15-hz/16); a*=lerp(1,0.42,kir); r=lerp(r,0.9,kir*0.6);
a*=1-0.75*ek; Rgh=clamp(r,0.35,0.95);
Nrm=normalize(N+B*n.x*0.9-E*n.y*0.9);
return a;
""")
    for ad, e in g:
        if not MEL.connect_material_expressions(e, '', c, ad): print('HATA', ad)
    for ck, p in (('', MP.MP_BASE_COLOR), ('Nrm', MP.MP_NORMAL), ('Rgh', MP.MP_ROUGHNESS)):
        if not MEL.connect_material_property(c, ck, p): print('HATA cikis', ck)
    MEL.recompile_material(m); s = MEL.get_statistics(m); kaydet(m); print('TAMAM', m.get_name(), s.num_pixel_shader_instructions, s.num_samplers)
    n = 0
    for a in u.EditorAssetLibrary.list_assets('/Game/Mahzen/DuvarKroki'):
        if 'KrokiSilme' in a: x = u.load_asset(a); x.set_material(0, m); kaydet(x); n += 1
    print('ATANDI', n)
except Exception: traceback.print_exc()
