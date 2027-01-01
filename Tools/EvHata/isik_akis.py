# PIE menudeyken calistir: yeni oyunu baslatir, kizi hemen uzakta sabitler, elektrigi verir, iki kipte yuruyus olcer (~75 sn).
# DIKKAT: yeni oyun OyunDurumu.sav'i siler; once Saved/SaveGames yedeklenmeli.
import unreal as u, json
UES=u.get_editor_subsystem(u.UnrealEditorSubsystem); GS=u.GameplayStatics; YOL=u.SystemLibrary.get_project_directory()
g=UES.get_game_world()
ws=[w for w in u.WidgetLibrary.get_all_widgets_of_class(g,u.UserWidget,False) if w.get_class().get_name().startswith('W_AnaMenu')]
print('menu',len(ws)); ws[0].yeni_oyun()
S=dict(t=0.0,evre=0,ser=[],k=0,T=0.0); AD=['normal','yumusak']
def kom(c): u.SystemLibrary.execute_console_command(UES.get_game_world(),c)
def tik(dt):
    try:
        S['T']+=dt
        if S['T']<1.0: return
        G=UES.get_game_world()
        if not G: u.unregister_slate_post_tick_callback(S['h']); return
        PC=GS.get_player_controller(G,0); P=PC.get_controlled_pawn() if PC else None
        K=[a for a in GS.get_all_actors_of_class(G,u.MyCharacter) if a!=P]
        if not P or not K: return
        S['t']+=dt; t=S['t']
        P.set_actor_location(u.Vector(1640,1900,445),False,True)
        yur=S['evre']==1 and 3<t<12.5
        K[0].set_actor_location(u.Vector(1640,3600-(t-3)*110,440) if yur else u.Vector(250,3900,440),False,True)
        if S['evre']==0:
            if t>6 and not S.get('b'): S['b']=1; kom('mahzen.gorev.bayrak depo.tamam'); kom('mahzen.isik.titreme.mod 3')
            if t>18:
                S['A']=[(a.get_actor_label(),a.get_component_by_class(u.LightComponent)) for a in GS.get_all_actors_of_class(G,u.PointLight)]
                S['p']=[[round(v) for v in (c.get_world_location().x,c.get_world_location().y,c.get_world_location().z)] for _,c in S['A']]; S['evre']=1; S['t']=0
            return
        S['ser'].append((round(t,3),[round(c.get_editor_property('intensity'),3) for _,c in S['A']]))
        if yur and int(t)==9 and not S.get('d%d'%S['k']): S['d%d'%S['k']]=1; kom('mahzen.isik.durum')
        if t>21:
            json.dump(dict(ad=[x[0] for x in S['A']],p=S['p'],ser=S['ser']),open(YOL+'Saved/isik_son_%s.json'%AD[S['k']],'w')); u.log('ISIKSON bitti '+AD[S['k']])
            S['k']+=1; S['t']=0; S['ser']=[]; kom('mahzen.FlasAzalt %d'%(1 if S['k']==1 else 0))
            if S['k']>1: u.unregister_slate_post_tick_callback(S['h'])
    except Exception as e: u.log_error('ISIKSON '+repr(e)); u.unregister_slate_post_tick_callback(S['h'])
S['h']=u.register_slate_post_tick_callback(tik)
