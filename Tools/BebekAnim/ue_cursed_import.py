"""cursed_rig.fbx -> /Game/BebekAnim/Cursed/SKM_CursedDoll (yeni iskelet) + Fab materyalleri. UnrealEditor-Cmd ile calistir."""
import json, os, traceback
import unreal as u

D = r"C:\Users\KULLANICI\Documents\Unreal Projects\anaoyun\SourceAssets\BebekAnim"
DEST = '/Game/BebekAnim/Cursed'
NAME = 'SKM_CursedDoll'
try:
    for x in (NAME, NAME + '_Skeleton', NAME + '_PhysicsAsset'):
        if u.EditorAssetLibrary.does_asset_exist(DEST + '/' + x): print('SIL', x, u.EditorAssetLibrary.delete_asset(DEST + '/' + x))
    opt = u.FbxImportUI()
    opt.set_editor_property('import_mesh', True)
    opt.set_editor_property('import_as_skeletal', True)
    opt.set_editor_property('import_animations', False)
    opt.set_editor_property('import_materials', False)
    opt.set_editor_property('import_textures', False)
    opt.set_editor_property('create_physics_asset', False)
    t = u.AssetImportTask()
    t.set_editor_property('filename', os.path.join(D, 'cursed_rig.fbx'))
    t.set_editor_property('destination_path', DEST)
    t.set_editor_property('destination_name', NAME)
    t.set_editor_property('automated', True)
    t.set_editor_property('replace_existing', True)
    t.set_editor_property('replace_existing_settings', True)
    t.set_editor_property('save', True)
    t.set_editor_property('options', opt)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
    paths = [str(x) for x in t.get_editor_property('imported_object_paths')]
    print('IMPORTED', paths)
    sm = u.EditorAssetLibrary.load_asset(DEST + '/' + NAME)
    yuva = {y['ad']: y['mat'] for y in json.load(open(os.path.join(D, 'cursed_doll_yuvalar.json'), encoding='utf-8'))}
    mats = list(sm.get_editor_property('materials'))
    for m in mats:
        ad = str(m.material_slot_name).split('.')[0]
        yol = yuva.get(ad)
        mi = u.EditorAssetLibrary.load_asset(yol) if yol else None
        print('YUVA', ad, '->', yol, mi is not None)
        if mi: m.set_editor_property('material_interface', mi)
    sm.set_editor_property('materials', mats)
    sm.modify(True)
    print('KAYIT', u.EditorAssetLibrary.save_loaded_asset(sm, False))
    print('SINIR', sm.get_bounds())
    sk = sm.get_editor_property('skeleton')
    print('SKELETON', sk.get_path_name() if sk else None)
except Exception:
    traceback.print_exc()
print('IMPORT_BITTI')
