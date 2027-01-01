import traceback, unreal as u
try:
    ml = u.MaterialEditingLibrary
    at = u.AssetToolsHelpers.get_asset_tools()
    def yap(ad):
        yol = '/Game/Lanet/' + ad
        if u.EditorAssetLibrary.does_asset_exist(yol):
            u.EditorAssetLibrary.delete_asset(yol)
        return at.create_asset(ad, '/Game/Lanet', u.Material, u.MaterialFactoryNew())
    def sabit(m, x, y, deger):
        e = ml.create_material_expression(m, u.MaterialExpressionConstant3Vector, x, y)
        e.constant = u.LinearColor(deger[0], deger[1], deger[2], 1.0)
        return e
    def skaler(m, x, y, d):
        e = ml.create_material_expression(m, u.MaterialExpressionConstant, x, y)
        e.r = d
        return e
    # Kararmis pirinc: koyu, metalik, pürüzlü
    p = yap('M_Buhurdan_Pirinc')
    ml.connect_material_property(sabit(p, -400, 0, (0.11, 0.075, 0.035)), '', u.MaterialProperty.MP_BASE_COLOR)
    ml.connect_material_property(skaler(p, -400, 200, 0.85), '', u.MaterialProperty.MP_METALLIC)
    ml.connect_material_property(skaler(p, -400, 300, 0.55), '', u.MaterialProperty.MP_ROUGHNESS)
    ml.recompile_material(p)
    u.EditorAssetLibrary.save_loaded_asset(p)
    # Kor: kizgin turuncu emissive
    k = yap('M_Buhurdan_Kor')
    ml.connect_material_property(sabit(k, -400, 0, (0.02, 0.01, 0.005)), '', u.MaterialProperty.MP_BASE_COLOR)
    ml.connect_material_property(sabit(k, -400, 200, (9.0, 2.2, 0.35)), '', u.MaterialProperty.MP_EMISSIVE_COLOR)
    ml.recompile_material(k)
    u.EditorAssetLibrary.save_loaded_asset(k)
    # mesh slotlari
    sm = u.EditorAssetLibrary.load_asset('/Game/Lanet/SM_Buhurdan')
    sl = sm.static_materials
    print('SLOTLAR', [str(s.material_slot_name) for s in sl])
    yeni = []
    for s in sl:
        ad = str(s.material_slot_name).lower()
        m = k if 'kor' in ad else p
        yeni.append(u.StaticMaterial(material_interface=m, material_slot_name=s.material_slot_name))
    sm.set_editor_property('static_materials', yeni)
    u.EditorAssetLibrary.save_loaded_asset(sm)
    print('MATERYAL_TAMAM')
except Exception:
    traceback.print_exc()
