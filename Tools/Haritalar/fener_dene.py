# PIE (Karakol): ayni noktalarda fener seviyelerini karsilastirir. fener_dene(klasor, [(etiket,carpan,disKoni,icKoni)])
import unreal as u, traceback
def fener_dene(klasor,D,N=((1278,2551,751,0),(301,-675,961,0),(1870,2405,751,90))):
    g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); X=lambda c:u.SystemLibrary.execute_console_command(g,c)
    kok=u.Paths.convert_relative_path_to_full(u.Paths.project_dir())+'Saved/Karakol/'+klasor+'/'; P=u.GameplayStatics.get_player_pawn(g,0); C=u.GameplayStatics.get_player_controller(g,0); u.GameplayStatics.set_global_time_dilation(g,1.)
    F=P.get_component_by_class(u.SpotLightComponent); print('FENER ana',F.get_name(),F.intensity,F.inner_cone_angle,F.outer_cone_angle,F.is_visible())
    for c in ('mahzen.HaritaTuru 0','mahzen.DusmanKapali 1','mahzen.Anomali 0','mahzen.FenerPilSonsuz 1','mahzen.PilAyarla 1'): X(c)
    W=[(n,d,k) for n in range(len(N)) for d in range(len(D)) for k in range(5)]; st=dict(i=0,t=0.)
    def f(dt):
        try:
            st['t']+=dt
            if st['i']>=len(W):
                for c in ('mahzen.FenerHaritaCarpan 0.25','mahzen.DusmanKapali 0','mahzen.Anomali 1','mahzen.FenerPilSonsuz 0'): X(c)
                u.unregister_slate_post_tick_callback(globals()['_fd']); print('FENERDENE BITTI',klasor); return
            n,d,k=W[st['i']]; p=N[n]; y=u.Vector(*p[:3]); e,c,dis,ic=D[d]
            if (P.get_actor_location()-y).length()>60: P.set_actor_location(y,False,True)
            C.set_control_rotation(u.Rotator(0,0,p[3]))
            if k==0 and st['t']<.1: X('mahzen.FenerHaritaCarpan %s'%c); (F.set_outer_cone_angle(dis),F.set_inner_cone_angle(ic)) if dis else None
            if st['t']>(1.8 if k==0 else .17):
                X('shot filename="%s%d_%d%s_%d.png"'%(kok,n,d,e,k)); st['t']=0.; st['i']+=1
                if k==4: print('FENER',n,e,round(F.intensity))
        except Exception: u.unregister_slate_post_tick_callback(globals()['_fd']); print('FENERDENE BITTI hata',traceback.format_exc()[-400:])
    globals()['_fd']=u.register_slate_post_tick_callback(f)
