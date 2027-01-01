"""PIE acikken: 2. kat (3) + 1. kat (1) fener kareleri ve kare suresi. ETIKET. Saved/Doku/<ETIKET>_<n>.png; gunluk USTOYUN"""
import unreal as u, time, json
E_=u.get_editor_subsystem(u.UnrealEditorSubsystem); K_=u.Paths.convert_relative_path_to_full(u.SystemLibrary.get_project_directory())+'Saved/Doku/'+ETIKET
class _S: pass
s=_S(); s.i=0; s.f=0; s.t=0; s.d=[]; s.R=[]; s.kare=globals().get('KARE',True); s.L=[((1780,2300,740.2),(1780,3300,700)),((1700,2700,740.2),(1880,2850,735)),((1500,2050,740.2),(1340,2050,645)),((1780,2300,448.1),(1780,3300,420))]
def tik(dt):
    try:
        g=E_.get_game_world()
        if g is None or s.i>=len(s.L): u.unregister_slate_post_tick_callback(s.h); u.log('USTOYUN bitti '+json.dumps(s.R)); return
        P=u.GameplayStatics.get_player_pawn(g,0); C=u.GameplayStatics.get_player_controller(g,0); X=lambda c:u.SystemLibrary.execute_console_command(g,c); F=[c for c in P.get_components_by_class(u.SpotLightComponent) if c.get_name()=='QuantumSpotLight'][0]; y,h=s.L[s.i]
        if s.f==0:
            if s.i==0: X('mahzen.FenerPilSonsuz 1'); X('mahzen.PilAyarla 1'); X('t.MaxFPS 0')
            P.set_actor_hidden_in_game(False); F.set_visibility(True,False)
            if C.get_view_target()!=P: C.reset_ignore_input_flags(); C.set_view_target_with_blend(P,0.0)
            P.set_actor_location(u.Vector(*y),False,True); C.set_control_rotation(u.MathLibrary.find_look_at_rotation(u.Vector(y[0],y[1],y[2]+41),u.Vector(*h))); s.f=1; s.t=time.time(); s.d=[]
        elif s.f==1:
            q=time.time()-s.t
            if q>2: s.d.append(dt*1000)
            if q>5.5:
                D=sorted(s.d); s.R.append([s.i,len(D),round(D[len(D)//2],2)])
                if s.kare: X('HighResShot 960x540 filename="%s_%d.png"'%(K_,s.i))
                s.f=2; s.t=time.time()
        elif time.time()-s.t>1: s.f=0; s.i+=1
    except Exception as e:
        import traceback; u.log('USTOYUN bitti hata '+traceback.format_exc()); u.unregister_slate_post_tick_callback(s.h)
s.h=u.register_slate_post_tick_callback(tik); print('basladi')
