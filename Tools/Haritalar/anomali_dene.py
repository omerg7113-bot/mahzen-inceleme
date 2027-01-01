# PIE: ic mekanda anomaliyi fenersiz dener; kare ceker, lambalarin olaydan sonra geri donusunu olcer. anomali_dene(klasor, yer|None)
import unreal as u, traceback
def anomali_dene(klasor,yer=None):
    g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); X=lambda c:u.SystemLibrary.execute_console_command(g,c)
    kok=u.Paths.convert_relative_path_to_full(u.Paths.project_dir())+'Saved/Karakol/'+klasor+'/'
    P=u.GameplayStatics.get_player_pawn(g,0); C=u.GameplayStatics.get_player_controller(g,0); u.GameplayStatics.set_global_time_dilation(g,1.0)
    en=(0,None,None); lamba=[a for a in u.GameplayStatics.get_all_actors_of_class(g,u.Actor) if a.actor_has_tag('LanetEsik') and a.actor_has_tag('ElektrikDisi')]
    L=[l for a in lamba for l in a.get_components_by_class(u.LightComponent)]
    iz=lambda a,b:u.SystemLibrary.line_trace_single(g,a,b,u.TraceTypeQuery.TRACE_TYPE_QUERY1,False,[],u.DrawDebugTrace.NONE,True)
    for a in lamba:
        if yer and (a.get_actor_location()-yer).length()>400: continue
        q=u.NavigationSystemV1.project_point_to_navigation(g,a.get_actor_location()-u.Vector(0,0,150),None,None,u.Vector(60,60,160))
        if not q or q.x==0: continue
        z=u.Vector(q.x,q.y,q.z+150)
        if not iz(z,z+u.Vector(0,0,330)): continue
        for d in (u.Vector(1,0,0),u.Vector(-1,0,0),u.Vector(0,1,0),u.Vector(0,-1,0)):
            h=iz(z,z+d*3000); m=(h.to_tuple()[3] if h else 3000)
            if m>en[0]: en=(m,u.Vector(q.x,q.y,q.z+95),d)
    print('ANOMALI yer',round(en[0]),en[1]); rot=u.MathLibrary.find_look_at_rotation(u.Vector(0,0,0),en[2]); st=dict(t=0.,i=0); F=P.get_components_by_class(u.LightComponent)
    S=[(.1,'!mahzen.Anomali 0'),(.2,'!mahzen.KorkuKaranlik 0'),(4.5,'0_a'),(4.7,'0_b'),(4.9,'0_c'),(5.,'?1'),(5.1,'!mahzen.KorkuKaranlik 0.7'),(7.5,'1_a'),(7.7,'1_b'),(7.9,'1_c'),(8.,'!mahzen.AnomaliTest 1')]+[(8.1+i*.2,'2_%03d'%i) for i in range(50)]+[(18.5,'!mahzen.KorkuKaranlik 0'),(24.,'?2'),(24.2,'!mahzen.KorkuKaranlik 0.7'),(24.3,'!mahzen.Anomali 1')]
    def f(dt):
        try:
            st['t']+=dt; C.set_control_rotation(rot)
            if (P.get_actor_location()-en[1]).length()>60: P.set_actor_location(en[1],False,True)
            for l in F: l.set_visibility(False)
            if st['i']<len(S) and st['t']>=S[st['i']][0]:
                k=S[st['i']][1]; st['i']+=1
                if k[0]=='!': X(k[1:])
                elif k=='?1': st['o']=[(l.intensity,l.get_light_color()) for l in L]
                elif k=='?2':
                    b=[(l.get_owner().get_actor_label(),round(o[0]),round(l.intensity)) for l,o in zip(L,st['o']) if abs(l.intensity-o[0])>max(1,.02*o[0]) or abs(l.get_light_color().g-o[1].g)>.01]
                    print('ANOMALI geri donmeyen',len(b),'/',len(L),b[:8])
                else: X('shot filename="%s%s.png"'%(kok,k))
            if st['i']>=len(S):
                for l in F: l.set_visibility(True)
                u.unregister_slate_post_tick_callback(globals()['_an']); print('ANOMALI BITTI',klasor)
        except Exception: u.unregister_slate_post_tick_callback(globals()['_an']); print('ANOMALI BITTI',klasor,'hata',traceback.format_exc()[-400:])
    globals()['_an']=u.register_slate_post_tick_callback(f)
