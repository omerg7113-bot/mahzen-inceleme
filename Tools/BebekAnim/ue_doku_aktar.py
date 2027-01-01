import os
import unreal as u
D = r"C:\Users\KULLANICI\Documents\Unreal Projects\anaoyun\SourceAssets\BebekAnim"
K = '/Game/Fab/Cursed_Doll__\u546a\u3044\u306e\u4eba\u5f62_/cursed_doll/Textures/'
for n in (0, 2):
    t = u.EditorAssetLibrary.load_asset(K + 'cursed_doll_texture_%d' % n)
    print('DOKU', n, t, t.blueprint_get_size_x() if t else None, t.blueprint_get_size_y() if t else None)
    g = u.AssetExportTask(); g.object = t; g.filename = os.path.join(D, 'doku_%d.png' % n); g.automated = True; g.replace_identical = True; g.prompt = False
    print('EXP', n, u.Exporter.run_asset_export_task(g))
