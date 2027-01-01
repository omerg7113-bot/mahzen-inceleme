# PIE icinde: ayni noktalarda secenekleri sirayla dener. fps_dene([(ad, uygula(g), geri(g))], odalar)
import unreal as u, traceback
def _isiklar(g): return [(a,l) for a in u.GameplayStatics.get_all_actors_of_class(g,u.Actor) if a.actor_has_tag('LanetEsik') for l in a.get_components_by_class(u.LightComponent)]
def fps_dene(L,odalar=None):
    st=dict(i=0,k=0,t=0.,n=0,y=0,a=0,R=[])
    s=_fo; V=[p for p in s.L if odalar is None or p[0] in odalar]
    def f(dt):
        try:
            g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
            if not g or st['i']>=len(L): u.unregister_slate_post_tick_callback(globals()['_fd']); print('FPSDENE BITTI'); return
            ad,uy,ge=L[st['i']]; st['t']+=dt
            if not st['a']: uy(g); st.update(a=1,t=-.6,k=0,y=0,R=[]); return
            if st['k']>=len(V):
                ms=sum(t for t,_ in st['R'])/sum(n for _,n in st['R'])*1000; print('FPSDENE %-26s %.2f ms  %.1f fps'%(ad,ms,1000/ms)); ge(g); st.update(i=st['i']+1,a=0); return
            o,p,h=V[st['k']]
            if not st['y']: s.P.set_actor_location(p,False,True); st.update(y=1,t=min(st['t'],0.),n=0,s=0.)
            s.C.set_control_rotation(u.MathLibrary.find_look_at_rotation(p+u.Vector(0,0,62),h))
            if st['t']>.6: st['n']+=1; st['s']+=dt
            if st['t']>1.1: st['R'].append((st['s'],st['n'])); st.update(k=st['k']+1,y=0,t=0.)
        except Exception: u.unregister_slate_post_tick_callback(globals()['_fd']); print('FPSDENE BITTI hata',traceback.format_exc()[-600:])
    globals()['_fd']=u.register_slate_post_tick_callback(f)
def kv(ad,c,yeni,eski):
    X=u.SystemLibrary.execute_console_command
    return (ad,lambda g:X(g,'%s %s'%(c,yeni)),lambda g:X(g,'%s %s'%(c,eski)))
def grup(ad,sec,gor=True):
    def ayar(v):
        def f(g):
            for a,l in _isiklar(g):
                if sec(a,l): l.set_visibility(v) if gor else l.set_cast_shadows(v)
        return f
    return (ad,ayar(False),ayar(True))
