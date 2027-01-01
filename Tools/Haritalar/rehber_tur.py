# Dort haritada rehberi sirayla dener + oyun penceresinden kare alir. Oyun Karakol'da acikken exec et; REHBERTUR BITTI bekle.
import unreal as u, time
def rehber_tur(siralar=(('Karakol',4),('Mezbaha',14),('YatiliOkul',14),('Otel',14))):
    E=u.get_editor_subsystem(u.UnrealEditorSubsystem); d=dict(t=time.time()+1,i=0,a=0,n=0,h=None)
    def f(dt):
        try:
            if time.time()<d['t']: return
            g=E.get_game_world(); p=g and u.GameplayStatics.get_player_pawn(g,0)
            if d['i']>=len(siralar): print('REHBERTUR BITTI'); u.unregister_slate_post_tick_callback(d['h']); return
            ad,cok=siralar[d['i']]
            if not p or not g.get_name().endswith(ad) or u.GameplayStatics.get_time_seconds(g)<5: d['t']=time.time()+.3; return
            k=lambda s:u.SystemLibrary.execute_console_command(g,s)
            if d['n']==0 and d['a']==0: print('REHBERTUR',ad); k('mahzen.RehberKare')
            if d['a']==0: k('mahzen.RehberAtla'); d['t']=time.time()+.45
            elif d['a']==1: d['n']==2 and k('mahzen.RehberKare'); k('mahzen.tus Etkilesim'); d['t']=time.time()+.2
            else: k('mahzen.tus NotKapi'); d['t']=time.time()+.45; d['n']+=1
            d['a']=(d['a']+1)%3
            if d['n']>=cok:
                d['i']+=1; d['n']=0; d['a']=0
                if d['i']<len(siralar): k('open '+siralar[d['i']][0])
        except Exception as e: print('REHBERTUR HATA',e); u.unregister_slate_post_tick_callback(d['h'])
    d['h']=u.register_slate_post_tick_callback(f)
