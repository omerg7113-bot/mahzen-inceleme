# PIE icinde: gruplari sirayla gizleyip kare hizi olcer. hiz([(x,y,z,yaw)]|None)
import unreal as u
def hiz(yer=None,sn=2.5):
    g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); GA=u.GameplayStatics.get_all_actors_of_class; H=GA(g,u.Actor); et=lambda a:a.get_actor_label()
    G=[('hepsi',[]),('canli',[a for a in H if et(a).endswith('_Canli')]),('efekt',[a for a in H if isinstance(a,u.Emitter)]),('fare',[a for a in H if '_Fare_' in et(a)]),('gok',[a for a in H if '_Gok_' in et(a) and isinstance(a,u.Light)]),('ay',[a for a in H if '_Ay_' in et(a) and isinstance(a,u.Light)]),('ortu',None),('ana isik',[a for a in H if '_Spot_' in et(a)]),('tekrar',[])]
    st={'i':0,'t':0.,'n':0,'g':None}; ov=[(c,c.get_editor_property('overlay_material')) for a in H for c in a.get_components_by_class(u.StaticMeshComponent) if c.get_editor_property('overlay_material')]
    def ayar(L,gor):
        if L is None: [c.set_overlay_material(m if gor else None) for c,m in ov]
        else:
            for a in L:
                for c in a.get_components_by_class(u.SceneComponent): c.set_visibility(gor,False)
    def f(dt):
        if st['i']>=len(G): u.unregister_slate_post_tick_callback(globals()['_hz']); print('HIZ bitti'); return
        ad,L=G[st['i']]
        if st['g']!=ad: st.update(g=ad,t=0.,n=0); ayar(L,False)
        st['t']+=dt
        if st['t']>1.: st['n']+=1
        if st['t']>1.+sn: print('HIZ',ad,len(L) if L is not None else len(ov),round(st['n']/(st['t']-1.),1)); ayar(L,True); st['i']+=1
    globals()['_hz']=u.register_slate_post_tick_callback(f)
