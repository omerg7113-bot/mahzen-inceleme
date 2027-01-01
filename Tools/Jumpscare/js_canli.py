"""PIE acikken jumpscare'i gercek hizinda oynatir, ARALIK sn'de bir kare alir; bitince durumu yazar. ETIKET; gunluk JSCEK"""
import unreal as u, time, json
E_=u.get_editor_subsystem(u.UnrealEditorSubsystem); K_=u.Paths.convert_relative_path_to_full(u.SystemLibrary.get_project_directory())+'Saved/Js/'+ETIKET
class _S: pass
s=_S(); s.f=0; s.i=0; s.t=time.time(); s.d=[]; s.A=globals().get('ARALIK',0.35); s.Y=globals().get('YER',(1780,2300,448.1)); s.B=globals().get('BAK',90.0); s.N=globals().get('SURE',9.0); s.R={}
def durum(g,P):
    c=P.get_component_by_class(u.CameraComponent); p=c.post_process_settings; f=[x for x in P.get_components_by_class(u.SpotLightComponent)][0]
    return {'fov':round(c.field_of_view,1),'poz':[p.override_auto_exposure_bias,round(p.auto_exposure_bias,2)],'doygun':round(p.color_saturation.x,2),'fener':f.is_visible(),'isik':len(s.k.get_components_by_class(u.LightComponent)) if s.k else None}
def tik(dt):
    try:
        g=E_.get_game_world()
        if g is None: u.unregister_slate_post_tick_callback(s.h); u.log('JSCEK bitti pie yok'); return
        X=lambda c:u.SystemLibrary.execute_console_command(g,c); P=u.GameplayStatics.get_player_pawn(g,0); C=u.GameplayStatics.get_player_controller(g,0); q=time.time()-s.t
        if s.f==0:
            for c in ('mahzen.FenerPilSonsuz 1','mahzen.PilAyarla 1','mahzen.JsSesSeviyesi 0','mahzen.JsSahneSabit -1'): X(c)
            u.GameplayStatics.set_global_time_dilation(g,1.0); C.reset_ignore_input_flags(); C.set_view_target_with_blend(P,0.0); P.set_actor_hidden_in_game(False)
            P.set_actor_location(u.Vector(*s.Y),False,True); C.set_control_rotation(u.Rotator(0,0,s.B)); s.f=1; s.t=time.time()
        elif s.f==1 and q>1.5:
            s.k=u.GameplayStatics.get_all_actors_of_class(g,u.MyCharacter)[0]; s.R['once']=durum(g,P); v=u.MathLibrary.get_forward_vector(u.Rotator(0,0,s.B))
            s.k.set_actor_location(u.Vector(s.Y[0]+v.x*200,s.Y[1]+v.y*200,s.Y[2]),False,True); s.P=P; s.k.jumpscare_baslat(); s.f=2; s.t=time.time()
        elif s.f==2:
            s.d.append(dt*1000)
            if q>=s.i*s.A and q<5.6: X('HighResShot 640x360 filename="%s_%02d.png"'%(K_,s.i)); s.i+=1
            if q>s.N:
                for c in ('mahzen.JsSesSeviyesi 1','mahzen.FenerPilSonsuz 0'): X(c)
                D=sorted(s.d); s.R['ms']=[round(D[len(D)//2],1),round(D[-3],1)]
                try: s.R['sonra']=durum(g,s.P)
                except Exception as e: s.R['sonra']=str(e)[:80]
                u.unregister_slate_post_tick_callback(s.h); u.log('JSCEK bitti '+json.dumps(s.R))
    except Exception:
        import traceback; u.log('JSCEK bitti hata '+traceback.format_exc().replace('\n',' | ')); u.unregister_slate_post_tick_callback(s.h)
s.h=u.register_slate_post_tick_callback(tik); print('basladi')
