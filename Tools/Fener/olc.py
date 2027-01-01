"""PIE acikken fener olcumu (editor icinden exec). ETIKET='once'; ADIM=[(ad,(x,y,z),(hx,hy,hz),kare_mi)]. Sonuc: Saved/Fener/<ETIKET>.json, kareler Saved/Fener/<ETIKET>_<ad>.png"""
import unreal as u, json, time, os, builtins
_E=u.get_editor_subsystem(u.UnrealEditorSubsystem); _K=u.Paths.convert_relative_path_to_full(u.SystemLibrary.get_project_directory())+'Saved/Fener/'; os.makedirs(_K,exist_ok=True)
class _O: pass
o=_O(); o.i=0; o.t=time.time(); o.faz=0; o.R=[]; o.A=list(ADIM); o.e=ETIKET; o.BEK=globals().get('BEKLE',1.6)
def _tik(dt):
    try:
        g=_E.get_game_world()
        if g is None or o.i>=len(o.A):
            json.dump(o.R,open(_K+o.e+'.json','w',encoding='utf-8'),ensure_ascii=False); u.unregister_slate_post_tick_callback(o.h); u.log('FENEROLC bitti %s %d'%(o.e,len(o.R))); return
        P=u.GameplayStatics.get_player_pawn(g,0); ad,yer,hed,kare=o.A[o.i]; S=u.SystemLibrary; F=[c for c in P.get_components_by_class(u.SpotLightComponent) if c.get_name()=='QuantumSpotLight'][0]
        if o.faz==0:
            if o.i==0: S.execute_console_command(g,'mahzen.FenerPilSonsuz 1'); S.execute_console_command(g,'mahzen.PilAyarla 1'); P.set_actor_hidden_in_game(False)
            if not F.is_visible(): F.set_visibility(True,False)
            if yer: P.set_actor_location(u.Vector(*yer),False,True)
            C=u.GameplayStatics.get_player_controller(g,0)
            if C.get_view_target()!=P: C.reset_ignore_input_flags(); C.set_view_target_with_blend(P,0.0)
            b=u.Vector(yer[0],yer[1],yer[2]+41) if yer else P.get_component_by_class(u.CameraComponent).get_world_location()
            C.set_control_rotation(u.MathLibrary.find_look_at_rotation(b,u.Vector(*hed))); o.faz=1; o.t=time.time(); return
        if o.faz==1 and time.time()-o.t>(o.BEK if kare else globals().get('ARA',0.12)):
            k=P.get_component_by_class(u.CameraComponent); kl=k.get_world_location(); ff=k.get_forward_vector(); l=F.get_world_location()
            h=S.line_trace_single(g,kl,kl+ff*6000,u.TraceTypeQuery.TRACE_TYPE_QUERY1,False,[P],u.DrawDebugTrace.NONE,True); d=(h.to_tuple()[3] if h else None)
            h2=S.line_trace_single(g,kl,l,u.TraceTypeQuery.TRACE_TYPE_QUERY1,False,[P],u.DrawDebugTrace.NONE,True)
            o.R.append({'ad':ad,'kamera_duvar':d and round(d,1),'yaniyor':F.is_visible() and not P.get_editor_property('hidden'),'siddet':round(F.intensity),'isik_duvarda':h2 is not None,'isik_ofset':round((l-kl).length(),1),'yaw':round(k.get_world_rotation().yaw,1)})
            if kare: S.execute_console_command(g,'HighResShot 960x540 filename="%s%s_%s.png"'%(_K,o.e,ad)); o.faz=2; o.t=time.time(); return
            o.faz=0; o.i+=1; return
        if o.faz==2 and time.time()-o.t>0.8: o.faz=0; o.i+=1
    except Exception as ex:
        import traceback; u.log_error('FENEROLC hata '+traceback.format_exc()); u.unregister_slate_post_tick_callback(o.h)
o.h=u.register_slate_post_tick_callback(_tik); builtins._fenerolc=o; print('basladi',len(o.A))
