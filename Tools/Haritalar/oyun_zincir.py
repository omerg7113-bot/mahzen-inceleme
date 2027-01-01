# PIE icinde: haritalari sirayla acar; F tusu, kapi boslugu, kapilar ve merdivenler. zincir(['Karakol',...]) -> ZINCIR bitti
import unreal as u, traceback
def zincir(L):
    k=u.SystemLibrary.get_project_directory()+'Tools/Haritalar/'
    for d in ('oyun_bosluk.py','oyun_hepsi.py','oyun_tus.py'): exec(open(k+d,encoding='utf-8').read(),globals())
    _ts.hedef=len(L); st=dict(i=0,f=0,t=0.)
    def f(dt):
        try:
            g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); st['t']+=dt
            if not g: raise Exception('oyun kapandi')
            if st['i']>=len(L): u.unregister_slate_post_tick_callback(globals()['_zn']); print('ZINCIR bitti'); return
            ad=L[st['i']]
            if st['f']==0: globals().pop('_mr',None); u.SystemLibrary.execute_console_command(g,'open '+ad); st.update(f=1,t=0.)
            elif st['f']==1 and st['t']>4 and g.get_name()==ad and ad in _ts.gor: u.SystemLibrary.execute_console_command(g,'mahzen.HaritaTuru 0'); bosluk(); hepsi(SINIF(ad)); st.update(f=2,t=0.)
            elif st['f']==2 and st['t']>2 and _kp.g.get_name()==ad and _kp.i>=len(_kp.D):
                m=globals().get('_mr')
                if ad=='Mezbaha' or (m and m.g.get_name()==ad and m.i>=len(m.W)): st.update(i=st['i']+1,f=0,t=0.)
        except Exception: u.unregister_slate_post_tick_callback(globals()['_zn']); print('ZINCIR bitti hata',traceback.format_exc()[-600:])
    globals()['_zn']=u.register_slate_post_tick_callback(f)
