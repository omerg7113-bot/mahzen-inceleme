# PIE: haritalari sirayla acip fenerin gercek siddetini ve hunisini yazar, birkac kare ceker
import unreal as u, traceback
def fener_harita(M,klasor):
    st=dict(i=-1,t=0.,n=9); kok=u.Paths.convert_relative_path_to_full(u.Paths.project_dir())+'Saved/Karakol/'+klasor+'/'
    def f(dt):
        try:
            g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); X=lambda c:u.SystemLibrary.execute_console_command(g,c); st['t']+=dt
            if st['n']>=9:
                st['i']+=1
                if st['i']>=len(M): X('mahzen.FenerPilSonsuz 0'); X('mahzen.DusmanKapali 0'); u.unregister_slate_post_tick_callback(globals()['_fh']); print('FENERHARITA BITTI'); return
                X('open /Game/FirstPerson/Maps/'+M[st['i']]); st.update(t=0.,n=0); return
            if not g or g.get_name()!=M[st['i']]: st['t']=0.; return
            if st['n']==0:
                if st['t']<11: return
                for c in ('mahzen.HaritaTuru 0','mahzen.DusmanKapali 1','mahzen.FenerPilSonsuz 1','mahzen.PilAyarla 1'): X(c)
                u.GameplayStatics.set_global_time_dilation(g,1.); P=u.GameplayStatics.get_player_pawn(g,0); nav=[l for a in u.GameplayStatics.get_all_actors_of_class(g,u.SpotLight) if a.actor_has_tag('LanetEsik') for l in [a.get_actor_location()]]
                for l in nav:
                    q=u.NavigationSystemV1.project_point_to_navigation(g,l-u.Vector(0,0,150),None,None,u.Vector(60,60,160))
                    if q and q.x and u.SystemLibrary.line_trace_single(g,q+u.Vector(0,0,150),q+u.Vector(0,0,480),u.TraceTypeQuery.TRACE_TYPE_QUERY1,False,[],u.DrawDebugTrace.NONE,True): P.set_actor_location(u.Vector(q.x,q.y,q.z+95),False,True); break
                st.update(n=1,t=0.); return
            if st['t']>(3. if st['n']==1 else .2):
                if st['n']==1: F=u.GameplayStatics.get_player_pawn(g,0).get_component_by_class(u.SpotLightComponent); print('FENERHARITA',M[st['i']],round(F.intensity),'koni',F.inner_cone_angle,F.outer_cone_angle)
                X('shot filename="%s%d_%s_%d.png"'%(kok,st['i'],M[st['i']],st['n'])); st['n']+=1; st['t']=0.
        except Exception: u.unregister_slate_post_tick_callback(globals()['_fh']); print('FENERHARITA BITTI hata',traceback.format_exc()[-400:])
    globals()['_fh']=u.register_slate_post_tick_callback(f)
