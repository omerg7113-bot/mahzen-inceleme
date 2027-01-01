"""Birinci sahis elleri icin mat ten malzemesi (/Game/Karakter/M_ElTen). Editor KAPALIYKEN: UnrealEditor-Cmd ... -run=pythonscript -script=<bu dosya>"""
import traceback, unreal as u
try:
    M=u.MaterialEditingLibrary; Y='/Game/Karakter/M_ElTen'
    if True:
        m=u.load_asset(Y) if u.EditorAssetLibrary.does_asset_exist(Y) else u.AssetToolsHelpers.get_asset_tools().create_asset('M_ElTen','/Game/Karakter',u.Material,u.MaterialFactoryNew())
        M.delete_all_material_expressions(m)
        d=M.create_material_expression(m,u.MaterialExpressionTextureSample,-500,0); d.set_editor_property('texture',u.load_asset('/Game/Karakter/Remy_Body_Diffuse'))
        n=M.create_material_expression(m,u.MaterialExpressionTextureSample,-500,300); n.set_editor_property('texture',u.load_asset('/Game/Karakter/Remy_Body_Normal')); n.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        M.connect_material_property(d,'RGB',u.MaterialProperty.MP_BASE_COLOR); M.connect_material_property(n,'RGB',u.MaterialProperty.MP_NORMAL)
        for v,p,y in ((0.85,u.MaterialProperty.MP_ROUGHNESS,500),(0.08,u.MaterialProperty.MP_SPECULAR,600)):
            c=M.create_material_expression(m,u.MaterialExpressionConstant,-300,y); c.set_editor_property('r',v); M.connect_material_property(c,'',p)
        M.set_material_usage(m,u.MaterialUsage.MATUSAGE_SKELETAL_MESH); M.recompile_material(m); print('KAYIT',u.EditorAssetLibrary.save_asset(Y))
except Exception: traceback.print_exc()
