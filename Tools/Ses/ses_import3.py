"""UnrealEditor-Cmd.exe MyProject2.uproject -run=pythonscript -script="<bu dosya>" -unattended -nop4 -nosplash -nullrhi  (editor KAPALIYKEN)"""
import glob,os,sys,traceback,unreal as u
sys.path.insert(0,os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()),'Tools/Ses'))
try:
    SES={}
    L=[]
    for y in sorted(glob.glob(os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()),'SourceAssets/SesKutuphanesi/kapi_31_12/_hazir/*.wav'))):
        t=u.AssetImportTask(); t.filename=y; t.destination_path='/Game/Audio/Harita'; t.destination_name=os.path.splitext(os.path.basename(y))[0]; t.automated=True; t.replace_existing=True; t.save=False; L.append(t)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(L)
    ayak=u.load_asset('/Game/ResidentHorrorV1/Audio/Attenuation/SA_Door'); uz=u.load_asset('/Game/Audio/Att_Ugultu'); efekt=u.load_asset('/Game/Mahzen/Audio/SC_Efekt'); n=0
    for t in L:
        s=u.load_asset('/Game/Audio/Harita/'+t.destination_name)
        if not s: print('SES_YOK',t.destination_name); continue
        ad=t.destination_name; s.set_editor_property('attenuation_settings',ayak if ad.startswith('Ka_') else None); s.set_editor_property('sound_class_object',u.load_asset('/Game/Mahzen/Audio/'+('SC_Scare' if ad.startswith('JS_') else 'SC_Muzik' if ad.startswith('Fo_') else 'SC_Efekt')))
        s.set_editor_property('looping',ad.startswith('Fo_')); n+=u.EditorAssetLibrary.save_asset('/Game/Audio/Harita/'+ad,False)
    print('SES_IMPORT_SONUC',n,'/',len(L))
except Exception: traceback.print_exc()
