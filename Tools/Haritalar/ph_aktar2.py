# AYRI ISLEMDE calisir (-run=pythonscript). Saved/Karakol/ph/<ad>/<ad>.gltf -> /Game/PolyHaven/Harita/<ad>
import unreal as u, os, json, traceback
K=os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()),'Karakol','ph'); AT=u.AssetToolsHelpers.get_asset_tools(); EL=u.EditorAssetLibrary
for a in [r[0] for r in json.load(open(K+'/sonuc2.json')) if r[1]=='tamam']:
    h='/Game/PolyHaven/Harita/'+a
    try:
        if EL.does_directory_exist(h) and EL.list_assets(h): print('PHA',a,'zaten var'); continue
        t=u.AssetImportTask(); t.filename=os.path.join(K,a,a+'.gltf'); t.destination_path=h; t.automated=True; t.replace_existing=False; t.save=False
        AT.import_asset_tasks([t]); L=EL.list_assets(h); ok=EL.save_directory(h,False,True); print('PHA',a,'varlik',len(L),'kayit',ok)
    except Exception: print('PHA',a,'HATA',traceback.format_exc()[-300:])
print('PHA BITTI')

