"""Cakmak alevi (/Game/Karakter/M_CakmakAlevi): isiksiz, toplamali, dokusuz damla. Editor KAPALIYKEN commandlet ile."""
import traceback, unreal as u
KOD='''float h = UV.x; float x = (UV.y - 0.5) * 2.0 + sin(T * 9.0 + h * 5.0) * 0.07 * h;
float w = 0.62 * sqrt(saturate(h * 2.4)) * pow(saturate(1.0 - h), 0.75);
float a = saturate(1.0 - abs(x) / max(w, 0.001)); a = a * a * (3.0 - 2.0 * a) * smoothstep(0.0, 0.08, h);
float3 c = lerp(float3(1.0, 0.36, 0.06), float3(1.0, 0.82, 0.48), a);
c = lerp(float3(0.12, 0.28, 1.0), c, smoothstep(0.05, 0.28, h));
return c * a;'''
try:
    M=u.MaterialEditingLibrary; Y='/Game/Karakter/M_CakmakAlevi'
    m=u.load_asset(Y) if u.EditorAssetLibrary.does_asset_exist(Y) else u.AssetToolsHelpers.get_asset_tools().create_asset('M_CakmakAlevi','/Game/Karakter',u.Material,u.MaterialFactoryNew())
    M.delete_all_material_expressions(m)
    m.set_editor_property('blend_mode',u.BlendMode.BLEND_ADDITIVE); m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT); m.set_editor_property('two_sided',True)
    c=M.create_material_expression(m,u.MaterialExpressionCustom,-400,0); c.set_editor_property('code',KOD); c.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
    L=[]
    for ad in ('UV','T'):
        i=u.CustomInput(); i.set_editor_property('input_name',ad); L.append(i)
    c.set_editor_property('inputs',L)
    M.connect_material_expressions(M.create_material_expression(m,u.MaterialExpressionTextureCoordinate,-700,0),'',c,'UV')
    M.connect_material_expressions(M.create_material_expression(m,u.MaterialExpressionTime,-700,150),'',c,'T')
    g=M.create_material_expression(m,u.MaterialExpressionScalarParameter,-400,250); g.set_editor_property('parameter_name','Strength'); g.set_editor_property('default_value',200.0)
    k=M.create_material_expression(m,u.MaterialExpressionMultiply,-150,0); M.connect_material_expressions(c,'',k,'A'); M.connect_material_expressions(g,'',k,'B')
    M.connect_material_property(k,'',u.MaterialProperty.MP_EMISSIVE_COLOR); M.recompile_material(m); print('KAYIT',u.EditorAssetLibrary.save_asset(Y))
except Exception: traceback.print_exc()
