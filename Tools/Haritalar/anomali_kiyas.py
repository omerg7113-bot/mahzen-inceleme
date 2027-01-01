# PIE: her haritayi acar, lambalarin ilk degerini alir, anomaliyi tetikler, kizin etkisi kapaliyken geri donusu olcer.
import unreal as u, traceback
def anomali_kiyas(M):
    X=lambda c:u.SystemLibrary.execute_console_command(u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(),c)
    kok=u.Paths.convert_relative_path_to_full(u.Paths.project_dir())+'Saved/Karakol/anomali7/'; st=dict(m=-1,t=99.,k=99,o=None)
    def lam(g): return [(a,l) for a in u.GameplayStatics.get_all_actors_of_class(g,u.Actor) if a.actor_has_tag('LanetEsik') and a.actor_has_tag('ElektrikDisi') for l in a.get_components_by_class(u.LightComponent)]
    def f(dt):
        try:
            g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); st['t']+=dt
            if st['k']==99:
                st['m']+=1
                if st['m']>=len(M):
                    for c in ('mahzen.isik.titreme.siddet 1','mahzen.KorkuKaranlik 0.7','mahzen.Anomali 1'): X(c)
                    u.unregister_slate_post_tick_callback(globals()['_ak']); print('KIYASSIRA BITTI'); return
                for c in ('mahzen.isik.titreme.siddet 0','mahzen.KorkuKaranlik 0.7','mahzen.Anomali 0'): X(c)
                X('open /Game/FirstPerson/Maps/'+M[st['m']]); st.update(t=0.,k=0,o=None); return
            ad=M[st['m']]
            if not g or not g.get_name().endswith(ad): return
            T=u.GameplayStatics.get_time_seconds(g)
            if st['k']==0:
                if T>3: return
                L=lam(g)
                if not L: return
                st.update(o=[(l,a.get_actor_label(),l.intensity,l.get_light_color().g) for a,l in L],k=1,t=0.); return
            if st['k']==1 and st['t']>1.5: X('mahzen.HaritaTuru 0'); u.GameplayStatics.set_global_time_dilation(g,1.); st.update(k=2,t=0.); return
            if st['k']==2 and st['t']>12:
                P=u.GameplayStatics.get_player_pawn(g,0)
                for l,n,i,c in st['o']:
                    if 'Spot' not in n: continue
                    q=u.NavigationSystemV1.project_point_to_navigation(g,l.get_world_location()-u.Vector(0,0,150),None,None,u.Vector(60,60,160))
                    if q and q.x: P.set_actor_location(u.Vector(q.x,q.y,q.z+95),False,True); break
                st.update(k=3,t=0.); return
            if st['k']==3 and st['t']>3: X('mahzen.KorkuKaranlik 0'); X('mahzen.AnomaliTest 1'); st.update(k=4,t=0.); return
            if st['k']==4 and st['t']>3.2:
                print('KIYAS',ad,'olay sirasinda sonuk',sum(1 for l,n,i,c in st['o'] if i>0 and l.intensity<.05*i),'/',len(st['o'])); st.update(k=5); return
            if st['k']==5 and st['t']>17:
                b=[(n,round(i),round(l.intensity)) for l,n,i,c in st['o'] if abs(l.intensity-i)>max(1,.02*i) or abs(l.get_light_color().g-c)>.01]
                print('KIYAS',ad,'geri donmeyen',len(b),'/',len(st['o']),b[:8]); st['k']=99
        except Exception: u.unregister_slate_post_tick_callback(globals()['_ak']); print('KIYASSIRA BITTI hata',traceback.format_exc()[-500:])
    globals()['_ak']=u.register_slate_post_tick_callback(f)
