"""PIE acikken jumpscare'i tetikler, sahneyi verilen saniyelerde dondurup kare alir.
ETIKET, ANLAR (sahne saniyesi), YER (x,y,z), BAK (yaw), KIZ_MES (cm). Cikti Saved/Js/<ETIKET>_<n>.png; gunluk JSCEK"""
import unreal as u, time, json
E_=u.get_editor_subsystem(u.UnrealEditorSubsystem); K_=u.Paths.convert_relative_path_to_full(u.SystemLibrary.get_project_directory())+'Saved/Js/'+ETIKET
class _S: pass
s=_S(); s.f=0; s.i=0; s.t=time.time(); s.R=[]; s.A=globals().get('ANLAR',[0.05,0.2,0.4,0.7,1.0,1.4,1.8,2.2,2.6,2.95]); s.Y=globals().get('YER',(1780,2300,448.1)); s.B=globals().get('BAK',90.0); s.M=globals().get('KIZ_MES',280.0)
def tik(dt):
    try:
        g=E_.get_game_world()
        if g is None: u.unregister_slate_post_tick_callback(s.h); u.log('JSCEK bitti pie yok'); return
        X=lambda c:u.SystemLibrary.execute_console_command(g,c); P=u.GameplayStatics.get_player_pawn(g,0); C=u.GameplayStatics.get_player_controller(g,0); q=time.time()-s.t
        if s.f==0:
            for c in ('mahzen.FenerPilSonsuz 1','mahzen.PilAyarla 1','mahzen.JsSesSeviyesi 0','mahzen.JsSahneSabit %f'%s.A[0]): X(c)
            u.GameplayStatics.set_global_time_dilation(g,1.0)
            C.reset_ignore_input_flags(); C.set_view_target_with_blend(P,0.0); P.set_actor_hidden_in_game(False)
            P.set_actor_location(u.Vector(*s.Y),False,True); C.set_control_rotation(u.Rotator(0,0,s.B)); s.f=1; s.t=time.time()
        elif s.f==1 and q>1.5:
            ks=[a for a in u.GameplayStatics.get_all_actors_of_class(g,u.MyCharacter)]; s.k=[a for a in ks if a.mesh and a.mesh.get_num_bones()>100][0] if len(ks)>1 else ks[0]
            v=u.MathLibrary.get_forward_vector(u.Rotator(0,0,s.B)); z=s.k.get_actor_location().z
            s.k.set_actor_location(u.Vector(s.Y[0]+v.x*s.M,s.Y[1]+v.y*s.M,s.Y[2]),False,True)
            s.R.append([s.k.get_name(),round(z)]); s.k.jumpscare_baslat(); s.f=2; s.t=time.time()
        elif s.f==2 and q>globals().get('ON_BEKLE',0.05): s.f=3; s.t=time.time()
        elif s.f==3:
            if s.i>=len(s.A):
                for c in ('mahzen.JsSesSeviyesi 1','mahzen.FenerPilSonsuz 0'): X(c)
                u.unregister_slate_post_tick_callback(s.h); u.log('JSCEK bitti '+json.dumps(s.R)); return
            X('mahzen.JsSahneSabit %f'%s.A[s.i]); s.f=4; s.t=time.time()
        elif s.f==4 and q>0.7:
            X('HighResShot 960x540 filename="%s_%02d.png"'%(K_,s.i)); s.f=5; s.t=time.time()
        elif s.f==5 and q>0.5: s.i+=1; s.f=3
    except Exception:
        import traceback; u.log('JSCEK bitti hata '+traceback.format_exc().replace('\n',' | ')); u.unregister_slate_post_tick_callback(s.h)
s.h=u.register_slate_post_tick_callback(tik); print('basladi')
