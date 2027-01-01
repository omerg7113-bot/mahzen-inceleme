# kirmizi alarm + yumusak kip olcumu, 40 sn. FLAS degeri disaridan.
import unreal as u, json
G=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); GS=u.GameplayStatics
P=GS.get_player_controller(G,0).get_controlled_pawn()
K=[a for a in GS.get_all_actors_of_class(G,u.MyCharacter) if a!=P]
A=[(a.get_actor_label(),a.get_component_by_class(u.LightComponent)) for a in GS.get_all_actors_of_class(G,u.Light)]
A=[(n,c,c.get_world_location()) for n,c in A if c]
S=dict(t=0.0,ser=[],k=0); ADLAR=['normal','yumusak']
def yaz():
    json.dump(dict(ad=[x[0] for x in A],p=[[round(x[2].x),round(x[2].y),round(x[2].z)] for x in A],ser=S['ser']),open(u.SystemLibrary.get_project_directory()+'Saved/isik_son_%s.json'%ADLAR[S['k']],'w')); u.log('ISIKSON bitti '+ADLAR[S['k']])
def tik(dt):
    try:
        S['t']+=dt; t=S['t']
        P.set_actor_location(u.Vector(1640,1900,445),False,True)
        y=15000 if (t<3 or t>19) else 3600-(t-3)*110
        K[0].set_actor_location(u.Vector(1640,y,440),False,True)
        S['ser'].append((round(t,3),[round(c.get_editor_property('intensity'),3) for _,c,_ in A]))
        if t>27:
            yaz(); S['k']+=1; S['t']=0; S['ser']=[]
            u.SystemLibrary.execute_console_command(G,'mahzen.FlasAzalt %d'%(1 if S['k']==1 else 0))
            if S['k']>1: u.unregister_slate_post_tick_callback(S['h'])
    except Exception as e: u.log_error('ISIKSON '+repr(e)); u.unregister_slate_post_tick_callback(S['h'])
S['h']=u.register_slate_post_tick_callback(tik); print(len(A),len(K))
