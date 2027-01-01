# PIE: ayni noktada elemeli / elemesiz kare ceker (Saved/Karakol/ab7/<ad>_<n>_{a,b,c}|{d,e,f}.png). isik_ab(n_nokta)
import unreal as u, os, traceback
def isik_ab(V):
    kok=u.Paths.convert_relative_path_to_full(u.Paths.project_dir())+'Saved/Karakol/ab7/'; os.makedirs(kok,exist_ok=True); s=_fo; st=dict(i=0,f=0,t=0.)
    X=u.SystemLibrary.execute_console_command; g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); X(g,'mahzen.GorunurIsik 1')
    def f(dt):
        try:
            st['t']+=dt
            if st['i']>=len(V): X(g,'mahzen.GorunurIsik 1'); u.unregister_slate_post_tick_callback(globals()['_ab']); print('ISIKAB BITTI',s.ad); return
            o,p,h=s.L[V[st['i']]]
            if st['f']==0: s.P.set_actor_location(p,False,True); st.update(f=1,t=0.)
            s.C.set_control_rotation(u.MathLibrary.find_look_at_rotation(p+u.Vector(0,0,62),h))
            # sira: elemeli 3 kare (a,b,c), elemesiz 3 kare (d,e,f); yanip sonen lambalar icin ara 0,55 sn
            n=st['f']-1
            if n==9 and not st.get('k'): X(g,'mahzen.GorunurIsik 0'); st.update(k=1,t=0.)
            if 0<=n<18 and st['t']>(2.6 if n==0 else 1. if n==9 else .19):
                X(g,'shot filename="%s%s_%02d_%s.png"'%(kok,s.ad,V[st['i']],'abcdefghiABCDEFGHI'[n]+'_'+str(n))); st.update(f=st['f']+1,t=0.)
                if n==17: st.update(f=99,k=0)
            if st['f']==99 and st['t']>.4: X(g,'mahzen.GorunurIsik 1'); st.update(f=0,t=0.,i=st['i']+1)
        except Exception: u.unregister_slate_post_tick_callback(globals()['_ab']); print('ISIKAB BITTI hata',traceback.format_exc()[-500:])
    globals()['_ab']=u.register_slate_post_tick_callback(f)
