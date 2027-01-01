"""UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script="<bu dosya>" -unattended -nop4 -nosplash -nullrhi  (editor KAPALIYKEN)"""
import glob,os,sys,traceback,unreal as u
sys.path.insert(0,os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()),'Tools/Ses'))
try:
    from liste import SES
    L=[]
    for y in sorted(glob.glob(os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()),'SourceAssets/SesKutuphanesi/harita_30_12/_hazir/*.wav'))):
        t=u.AssetImportTask(); t.filename=y; t.destination_path='/Game/Audio/Harita'; t.destination_name=os.path.splitext(os.path.basename(y))[0]; t.automated=True; t.replace_existing=True; t.save=False; L.append(t)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(L)
    ayak=u.load_asset('/Game/Audio/Att_AyakSesi'); uz=u.load_asset('/Game/Audio/Att_Ugultu'); efekt=u.load_asset('/Game/Mahzen/Audio/SC_Efekt'); n=0
    for t in L:
        s=u.load_asset('/Game/Audio/Harita/'+t.destination_name)
        if not s: print('SES_YOK',t.destination_name); continue
        ad=t.destination_name; s.set_editor_property('attenuation_settings',ayak if 'Adim' in ad else uz); s.set_editor_property('sound_class_object',efekt)
        s.set_editor_property('looping',SES.get(ad,('',0,0,'V'))[3]=='D' or ad=='Ort_Kovalama'); n+=u.EditorAssetLibrary.save_asset('/Game/Audio/Harita/'+ad,False)
    print('SES_IMPORT_SONUC',n,'/',len(L))
except Exception: traceback.print_exc()
