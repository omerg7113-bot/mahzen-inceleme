# Test rehberini kendi kendine oynatir: hedefe atla, tusa bas, siradaki adimi bekle. Oyun acikken exec et.
import unreal as u, time
def rehber_dene(azami=60):
    E=u.get_editor_subsystem(u.UnrealEditorSubsystem); d=dict(t=time.time(),a=0,n=0,h=None)
    def f(dt):
        try:
            if time.time()<d['t']: return
            g=E.get_game_world(); p=g and u.GameplayStatics.get_player_pawn(g,0)
            if not p or d['n']>=azami or p.get_editor_property('hidden'):
                print('REHBER BITTI tur',d['n'],'arabada',bool(p and p.get_editor_property('hidden'))); u.unregister_slate_post_tick_callback(d['h']); return
            k=lambda s:u.SystemLibrary.execute_console_command(g,s)
            if d['a']==0: k('mahzen.RehberAtla'); d['t']=time.time()+.5
            elif d['a']==1: k('mahzen.tus Etkilesim'); d['t']=time.time()+.25
            else: k('mahzen.tus NotKapi'); d['t']=time.time()+.65; d['n']+=1
            d['a']=(d['a']+1)%3
        except Exception as e: print('REHBER HATA',e); u.unregister_slate_post_tick_callback(d['h'])
    d['h']=u.register_slate_post_tick_callback(f)
