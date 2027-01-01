# Selim'in malzemelerini fener altinda patlamayacak sekilde kurar. Editorde calisir (ice aktarma yapmaz).
import unreal as u
H = '/Game/Mahzen/Selim'; ME = u.MaterialEditingLibrary; P = u.MaterialProperty
def kur(g, carpan, tavan):
    m = u.load_asset('%s/M_Selim_%s' % (H, g)); ME.delete_all_material_expressions(m); Y = lambda c, x, y: ME.create_material_expression(m, c, x, y)
    def doku(e, s, y): t = Y(u.MaterialExpressionTextureSample, -1100, y); t.set_editor_property('texture', u.load_asset('%s/T_Selim_%s_%s' % (H, g, e))); t.set_editor_property('sampler_type', s); return t
    def sayi(ad, v, y): p = Y(u.MaterialExpressionScalarParameter, -900, y); p.set_editor_property('parameter_name', ad); p.set_editor_property('default_value', v); return p
    # Tavani asan renk tonu bozulmadan kisilir (el ve yaka beyaza kacmasin)
    d = doku('D', u.MaterialSamplerType.SAMPLERTYPE_COLOR, -300); k = Y(u.MaterialExpressionCustom, -500, -300); k.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT3)
    k.set_editor_property('code', 'float3 X=C*K; return X*min(1.0, T/max(0.001, max(X.r,max(X.g,X.b))));'); L = []
    for ad in 'CKT': i = u.CustomInput(); i.set_editor_property('input_name', ad); L.append(i)
    k.set_editor_property('inputs', L); ME.connect_material_expressions(d, 'RGB', k, 'C'); ME.connect_material_expressions(sayi('Renk', carpan, -150), '', k, 'K'); ME.connect_material_expressions(sayi('Tavan', tavan, -60), '', k, 'T'); ME.connect_material_property(k, '', P.MP_BASE_COLOR)
    n = doku('N', u.MaterialSamplerType.SAMPLERTYPE_NORMAL, 500); ME.connect_material_property(n, 'RGB', P.MP_NORMAL)
    r = doku('R', u.MaterialSamplerType.SAMPLERTYPE_MASKS, 200); l = Y(u.MaterialExpressionLinearInterpolate, -450, 150); l.set_editor_property('const_a', .55); l.set_editor_property('const_b', .95); ME.connect_material_expressions(r, 'R', l, 'Alpha'); ME.connect_material_property(l, '', P.MP_ROUGHNESS)
    s = Y(u.MaterialExpressionConstant, -450, 320); s.set_editor_property('r', .22); ME.connect_material_property(s, '', P.MP_SPECULAR)
    ME.recompile_material(m); print('SELIMM', g, u.EditorAssetLibrary.save_loaded_asset(m, False))
kur('Yuz', .24, .17); kur('Govde', .9, .13)
