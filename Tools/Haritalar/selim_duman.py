# Sigara dumani malzemesi: kameraya donuk yumusak leke, isiktan etkilenir. Editorde calisir.
import unreal as u
H = '/Game/Mahzen/Selim'; ME = u.MaterialEditingLibrary; P = u.MaterialProperty; EL = u.EditorAssetLibrary; y = H + '/M_Selim_Duman'
m = EL.load_asset(y) if EL.does_asset_exist(y) else u.AssetToolsHelpers.get_asset_tools().create_asset('M_Selim_Duman', H, u.Material, u.MaterialFactoryNew())
ME.delete_all_material_expressions(m); m.set_editor_property('blend_mode', u.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('two_sided', True); m.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
Y = lambda c, a, b: ME.create_material_expression(m, c, a, b)
c = Y(u.MaterialExpressionConstant3Vector, -400, -200); c.set_editor_property('constant', u.LinearColor(.34, .35, .37, 1)); a = Y(u.MaterialExpressionScalarParameter, -400, -50); a.set_editor_property('parameter_name', 'Aydin'); a.set_editor_property('default_value', 20); e = Y(u.MaterialExpressionMultiply, -200, -150); ME.connect_material_expressions(c, '', e, 'A'); ME.connect_material_expressions(a, '', e, 'B'); ME.connect_material_property(e, '', P.MP_EMISSIVE_COLOR)
uv = Y(u.MaterialExpressionTextureCoordinate, -900, 100); k = Y(u.MaterialExpressionScalarParameter, -900, 250); k.set_editor_property('parameter_name', 'Koyu'); k.set_editor_property('default_value', .2)
x = Y(u.MaterialExpressionCustom, -500, 100); x.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT1)
x.set_editor_property('code', 'float2 p=UV-.5; float r=length(p)*2; float n=.5+.22*sin(p.x*13+sin(p.y*9)*1.7)+.22*sin(p.y*17+sin(p.x*11)*1.9+1.3); float a=saturate(1-r); return K*a*a*(3-2*a)*lerp(1,n,.65);')
L = []
for ad in ('UV', 'K'): i = u.CustomInput(); i.set_editor_property('input_name', ad); L.append(i)
x.set_editor_property('inputs', L); ME.connect_material_expressions(uv, '', x, 'UV'); ME.connect_material_expressions(k, '', x, 'K'); ME.connect_material_property(x, '', P.MP_OPACITY)
ME.recompile_material(m); print('SELIMD', EL.save_loaded_asset(m, False))
