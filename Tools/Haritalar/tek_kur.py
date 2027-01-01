# tek_kur(['Karakol']) : editor cizimini durdurup kurar (GPU zaman asimi onlemi 30.12)
import unreal as u, traceback
def tek_kur(L):
    if u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(): print('SIRA HATA oyun acik'); return
    def c(dt):
        u.unregister_slate_post_tick_callback(globals()['_tk'])
        try:
            u.get_editor_subsystem(u.LevelEditorSubsystem).editor_set_viewport_realtime(False)
            exec(open(u.SystemLibrary.get_project_directory()+'Tools/Haritalar/harita_yap.py',encoding='utf-8').read(),globals()); sirayla(L,True,False)
        except Exception: print('SIRA HATA',traceback.format_exc()[-1500:])
    globals()['_tk']=u.register_slate_post_tick_callback(c)
