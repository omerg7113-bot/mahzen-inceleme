"""Fab cursed_doll statik mesh'ini FBX'e aktarir + materyal yuvalarini listeler. UnrealEditor-Cmd ile calistir (editor KAPALI)."""
import os, json
import unreal as u

CIKIS = r"C:\Users\KULLANICI\Documents\Unreal Projects\anaoyun\SourceAssets\BebekAnim"
os.makedirs(CIKIS, exist_ok=True)
YOL = '/Game/Fab/Cursed_Doll__\u546a\u3044\u306e\u4eba\u5f62_/cursed_doll/StaticMeshes/cursed_doll'
sm = u.EditorAssetLibrary.load_asset(YOL)
print('MESH', sm)
bb = sm.get_bounding_box()
print('SINIR', bb.min, bb.max)
yuvalar = []
for i, m in enumerate(sm.static_materials):
    mi = m.material_interface
    yuvalar.append(dict(i=i, ad=str(m.material_slot_name), mat=mi.get_path_name() if mi else None))
print('YUVALAR', json.dumps(yuvalar))
json.dump(yuvalar, open(os.path.join(CIKIS, 'cursed_doll_yuvalar.json'), 'w'))
g = u.AssetExportTask()
g.object = sm; g.filename = os.path.join(CIKIS, 'cursed_doll.fbx'); g.automated = True; g.replace_identical = True; g.prompt = False
print('EXPORT', u.Exporter.run_asset_export_task(g), g.filename)
