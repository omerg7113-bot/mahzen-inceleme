import traceback, unreal as u
MEL=u.MaterialEditingLibrary
D='/Game/Mahzen/Materyal/'
DT='/Game/Duvar/Tas/'
AC='/Game/AmbientCG/'
def set_(mi,sc=None,vc=None,tx=None):
    for k,v in (sc or {}).items(): MEL.set_material_instance_scalar_parameter_value(mi,k,v)
    for k,v in (vc or {}).items(): MEL.set_material_instance_vector_parameter_value(mi,k,u.LinearColor(*v))
    for k,p in (tx or {}).items():
        MEL.set_material_instance_texture_parameter_value(mi,k,u.load_asset(p))
def mi(name,parent,sc,vc,tx):
    path=D+name
    if u.EditorAssetLibrary.does_asset_exist(path): u.EditorAssetLibrary.delete_asset(path)
    m=u.AssetToolsHelpers.get_asset_tools().create_asset(name,D.rstrip('/'),u.MaterialInstanceConstant,u.MaterialInstanceConstantFactoryNew())
    m.set_editor_property('parent',u.load_asset(D+parent))
    set_(m,sc,vc,tx)
    u.EditorAssetLibrary.save_loaded_asset(m)
    return m
def S(folder,pre,tag):  # DT altindaki duvar seti
    return {'TC':DT+'%s/T_%s_diff'%(folder,pre),'TN':DT+'%s/T_%s_nor_gl'%(folder,pre),'TR':DT+'%s/T_%s_rough'%(folder,pre),'TH':DT+'%s/T_%s_disp'%(folder,pre)}
try:
    OL=(0.97,0.96,0.90,1.0)
    b8=S('BrickWall08','BrickWall08',''); st=S('StoneBrick001','StoneBrick001',''); b5=S('BrickWall005','BrickWall005',''); cr=S('CrackedConcrete02','CrackedConcrete02','')
    mi('MI_Mahzen_Duvar_Tas_A','M_Mahzen_Duvar',dict(Tile=200,Parlaklik=1.25,Islaklik=0.40,Tuz=0.5,Yosun=0.45,DerzEsik=0.44,DerzW=0.03,DerzK=16.7),dict(Ton=OL),st)
    mi('MI_Mahzen_Duvar_Tas_B','M_Mahzen_Duvar',dict(Tile=260,Parlaklik=1.10,Islaklik=0.60,Tuz=0.7,Yosun=0.30,DerzEsik=0.44,DerzW=0.03,DerzK=16.7),dict(Ton=(0.95,0.96,0.88,1)),st)
    mi('MI_Mahzen_Duvar_Tugla_A','M_Mahzen_Duvar',dict(Tile=300,Parlaklik=0.55,Islaklik=0.45,Tuz=0.4,Yosun=0.35,DerzEsik=0.72,DerzW=0.02,DerzK=25),dict(Ton=OL),b8)
    mi('MI_Mahzen_Duvar_Tugla_B','M_Mahzen_Duvar',dict(Tile=400,Parlaklik=0.38,Islaklik=0.30,Tuz=0.3,Yosun=0.25,DerzEsik=0.31,DerzW=0.06,DerzK=8.3),dict(Ton=(0.80,0.93,0.80,1)),b5)
    mi('MI_Mahzen_Duvar_SivaTugla','M_Mahzen_Duvar',dict(Tile=220,Parlaklik=0.73,Islaklik=0.50,Tuz=0.6,Yosun=0.40,DerzEsik=-1.0,DerzW=0.02,DerzK=25,Is=0.8),dict(Ton=OL),cr)
    # zemin
    c36={'TC':AC+'Concrete036/T_Concrete036_Color','TN':AC+'Concrete036/T_Concrete036_NormalGL','TR':AC+'Concrete036/T_Concrete036_Roughness','TH':AC+'Concrete036/T_Concrete036_Displacement'}
    t140={'TC':AC+'Tiles140/T_Tiles140_Color','TN':AC+'Tiles140/T_Tiles140_NormalGL','TR':AC+'Tiles140/T_Tiles140_Roughness','TH':AC+'Tiles140/T_Tiles140_Displacement'}
    gr=dict(cr); gr['TC']='/Game/Dungeon/Textures/Gound_Stone/T_Gound_Stone_BC'
    mi('MI_Mahzen_Zemin_TasPlaka_A','M_Mahzen_Zemin',dict(Tile=220,Parlaklik=0.23,PlakaBoyu=70,DerzGen=2.5,Islaklik=0.40),dict(Ton=OL),c36)
    mi('MI_Mahzen_Zemin_TasPlaka_B','M_Mahzen_Zemin',dict(Tile=200,Parlaklik=0.73,PlakaBoyu=55,DerzGen=2.0,Islaklik=0.55),dict(Ton=(0.96,0.95,0.88,1)),cr)
    mi('MI_Mahzen_Zemin_Kaldirim','M_Mahzen_Zemin',dict(Tile=240,Parlaklik=0.95,PlakaBoyu=80,DerzGen=1.5,Islaklik=0.35),dict(Ton=OL),t140)
    mi('MI_Mahzen_Zemin_Cakil','M_Mahzen_Zemin',dict(Tile=160,Parlaklik=1.85,Tip=2.0,SoilEsik=0.33,Islaklik=0.45,PlakaBoyu=200),dict(Ton=OL),gr)
    # tavan
    p3={'TC':AC+'Plaster003/T_Plaster003_Color','TN':AC+'Plaster003/T_Plaster003_NormalGL','TR':AC+'Plaster003/T_Plaster003_Roughness'}
    tb={'TC':b8['TC'],'TN':b8['TN'],'TR':b8['TR']}
    mi('MI_Mahzen_Tavan_Siva','M_Mahzen_Tavan',dict(Tile=300,Parlaklik=0.09,Islaklik=0.5,Is=0.5),dict(Ton=OL),p3)
    mi('MI_Mahzen_Tavan_Tugla','M_Mahzen_Tavan',dict(Tile=300,Parlaklik=0.45,Islaklik=0.4,Is=0.8),dict(Ton=OL),tb)
    if u.EditorAssetLibrary.does_asset_exist(D+'M_Mahzen_Duvar_Test'): u.EditorAssetLibrary.delete_asset(D+'M_Mahzen_Duvar_Test')
    print('MI tamam', [str(a.asset_name) for a in u.AssetRegistryHelpers.get_asset_registry().get_assets_by_path('/Game/Mahzen/Materyal')])
except Exception:
    traceback.print_exc()
