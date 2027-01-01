"""UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script="<bu dosya>" -unattended -nop4 -nosplash  (editor KAPALIYKEN)"""
import glob, os, traceback, unreal as u
try:
    L=[]
    for y in sorted(glob.glob(os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()),'SourceAssets/SesKutuphanesi/eylem/*.wav'))):
        t=u.AssetImportTask(); t.filename=y; t.destination_path='/Game/Audio/Eylem'; t.destination_name=os.path.splitext(os.path.basename(y))[0]; t.automated=True; t.replace_existing=True; t.save=True; L.append(t)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(L)
    for t in L: print('IMPORT_SONUC',list(t.imported_object_paths))
except Exception: traceback.print_exc()
