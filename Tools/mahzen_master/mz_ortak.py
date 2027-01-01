# Mahzen master malzeme insa yardimcilari (editor icinde calisir)
import unreal as u

MEL = u.MaterialEditingLibrary

# ---------------------------------------------------------------- HLSL parcalari
# Girdiler: WP, N, CamPos, TC, TN, TR, TA, TH, TNo, (TP) + skalerler
ORTAK = r"""
float3 an=abs(N);
float2 uv; float3 T; float3 vd;
if(an.z>=an.x && an.z>=an.y){ uv=WP.xy; T=float3(1,0,0); vd=float3(0,1,0);}
else if(an.x>=an.y){ uv=float2(WP.y,-WP.z); T=float3(0,1,0); vd=float3(0,0,-1);}
else { uv=float2(WP.x,-WP.z); T=float3(1,0,0); vd=float3(0,0,-1);}
float3 Nn=N;
uv/=Tile;
float dist=distance(WP,CamPos);
float fade=saturate((800-dist)*0.00222);
float2 pm=float2(WP.x+WP.y*0.73,WP.z+WP.x*0.21);
float4 M1=Texture2DSample(TNo,TNoSampler,pm/25600);
float4 M2=Texture2DSample(TNo,TNoSampler,pm/3200);
float4 M3=Texture2DSample(TNo,TNoSampler,pm/192);
float wallk=saturate((0.85-an.z)*3.3);
float hz=WP.z-(WP.z<480?ZK0:ZK1);
"""


def make_custom(mat, code, inputs, x, y, out_type=None):
    c = MEL.create_material_expression(mat, u.MaterialExpressionCustom, x, y)
    c.set_editor_property('code', code)
    c.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT4)
    lst = []
    for n in inputs:
        ci = u.CustomInput()
        ci.set_editor_property('input_name', n)
        lst.append(ci)
    c.set_editor_property('inputs', lst)
    return c


def scal(mat, name, val, x, y):
    e = MEL.create_material_expression(mat, u.MaterialExpressionScalarParameter, x, y)
    e.set_editor_property('parameter_name', name)
    e.set_editor_property('default_value', val)
    return e


def vec(mat, name, rgba, x, y):
    e = MEL.create_material_expression(mat, u.MaterialExpressionVectorParameter, x, y)
    e.set_editor_property('parameter_name', name)
    e.set_editor_property('default_value', u.LinearColor(*rgba))
    return e


def texp(mat, name, path, sampler, x, y):
    e = MEL.create_material_expression(mat, u.MaterialExpressionTextureObjectParameter, x, y)
    e.set_editor_property('parameter_name', name)
    t = u.load_asset(path)
    if t:
        e.set_editor_property('texture', t)
    e.set_editor_property('sampler_type', sampler)
    return e


def build(mat_path, code, scalars, vectors, texs):
    """tek Custom dugum: ana cikis = (albedo.rgb, roughness), ek cikis Nrm = (dunya normali, AO)"""
    if u.EditorAssetLibrary.does_asset_exist(mat_path):
        u.EditorAssetLibrary.delete_asset(mat_path)
    pkg, name = mat_path.rsplit('/', 1)
    m = u.AssetToolsHelpers.get_asset_tools().create_asset(name, pkg, u.Material, u.MaterialFactoryNew())
    nodes = {}
    y = 0
    for k, v in scalars.items():
        nodes[k] = scal(m, k, v, -900, y); y += 90
    for k, v in vectors.items():
        nodes[k] = vec(m, k, v, -900, y); y += 90
    for k, (p, s) in texs.items():
        nodes[k] = texp(m, k, p, s, -900, y); y += 120
    nodes['WP'] = MEL.create_material_expression(m, u.MaterialExpressionWorldPosition, -900, y); y += 90
    nodes['N'] = MEL.create_material_expression(m, u.MaterialExpressionVertexNormalWS, -900, y); y += 90
    nodes['CamPos'] = MEL.create_material_expression(m, u.MaterialExpressionCameraPositionWS, -900, y); y += 90
    tno = MEL.create_material_expression(m, u.MaterialExpressionTextureObject, -900, y)
    tno.set_editor_property('texture', u.load_asset('/Engine/EngineMaterials/Good64x64TilingNoiseHighFreq'))
    nodes['TNo'] = tno
    c = make_custom(m, code, list(nodes.keys()), 0, 0)
    co = u.CustomOutput()
    co.set_editor_property('output_name', 'Nrm')
    co.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT4)
    c.set_editor_property('additional_outputs', [co])
    for k, e in nodes.items():
        MEL.connect_material_expressions(e, '', c, k)
    ra = MEL.create_material_expression(m, u.MaterialExpressionComponentMask, 400, 0)
    ra.set_editor_property('a', True); ra.set_editor_property('r', False); ra.set_editor_property('g', False); ra.set_editor_property('b', False)
    MEL.connect_material_expressions(c, '', ra, '')
    aoa = MEL.create_material_expression(m, u.MaterialExpressionComponentMask, 400, 600)
    aoa.set_editor_property('a', True); aoa.set_editor_property('r', False); aoa.set_editor_property('g', False); aoa.set_editor_property('b', False)
    MEL.connect_material_expressions(c, 'Nrm', aoa, '')
    MEL.connect_material_property(c, '', u.MaterialProperty.MP_BASE_COLOR)
    MEL.connect_material_property(ra, '', u.MaterialProperty.MP_ROUGHNESS)
    MEL.connect_material_property(c, 'Nrm', u.MaterialProperty.MP_NORMAL)
    MEL.connect_material_property(aoa, '', u.MaterialProperty.MP_AMBIENT_OCCLUSION)
    m.set_editor_property('tangent_space_normal', False)
    MEL.recompile_material(m)
    u.EditorAssetLibrary.save_loaded_asset(m)
    return m


def istatistik(m):
    try:
        s = MEL.get_statistics(m)
        return dict(ps=s.num_pixel_shader_instructions, vs=s.num_vertex_shader_instructions,
                    samp=s.num_samplers, tex=s.num_pixel_texture_samples)
    except Exception as e:
        return 'istatistik yok: %s' % e
