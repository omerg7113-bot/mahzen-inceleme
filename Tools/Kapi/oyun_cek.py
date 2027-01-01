"""PIE acikken fenerle kapi kareleri: 1 karsidan, 2 obur yuz, 3 yakin kilit, 4 acildiktan sonra. Saved/Kapi/oyun_<n>.png"""
import unreal as u, time, json
E_=u.get_editor_subsystem(u.UnrealEditorSubsystem); K_=u.Paths.convert_relative_path_to_full(u.SystemLibrary.get_project_directory())+'Saved/Kapi/'
class _S: pass
s=_S(); s.i=0; s.f=0; s.t=time.time(); s.R=[]
def bul(g):
    L=[a for a in u.GameplayStatics.get_all_actors_of_class(g,u.Actor) if a.get_class().get_name().startswith('bp_kap')]
    return min(L,key=lambda a:(a.get_actor_location()-u.Vector(1931,1305,349)).length())
def tik(dt):
    try:
        g=E_.get_game_world()
        if g is None or s.i>=4: u.unregister_slate_post_tick_callback(s.h); u.log('KAPICEK bitti '+json.dumps(s.R)); return
        P=u.GameplayStatics.get_player_pawn(g,0); C=u.GameplayStatics.get_player_controller(g,0); X=lambda c:u.SystemLibrary.execute_console_command(g,c)
        k=bul(g); m=[c for c in k.get_components_by_class(u.StaticMeshComponent) if c.get_name()=='kapımodeli'][0]; F=[c for c in P.get_components_by_class(u.SpotLightComponent) if c.get_name()=='QuantumSpotLight'][0]
        if s.f==0:
            if s.i==0: X('mahzen.FenerPilSonsuz 1'); X('mahzen.PilAyarla 1'); s.n=k.get_actor_right_vector(); t=m.get_world_transform(); s.b=t.transform_location(u.Vector(114,5,275)); s.k=t.transform_location(u.Vector(200,5,262))
            P.set_actor_hidden_in_game(False); F.set_visibility(True,False)
            if C.get_view_target()!=P: C.reset_ignore_input_flags(); C.set_view_target_with_blend(P,0.0)
            h,y,d=[(s.b,1,190),(s.b,-1,190),(s.k,-1,75),(s.b,-1,230)][s.i]; q=u.Vector(h.x+s.n.x*y*d,h.y+s.n.y*y*d,448.1); P.set_actor_location(q,False,True)
            C.set_control_rotation(u.MathLibrary.find_look_at_rotation(u.Vector(q.x,q.y,q.z+41),h)); s.y0=m.get_world_rotation().yaw
            if s.i==3: X('ct.kapi kullan '+k.get_name())
            s.f=1; s.t=time.time()
        elif s.f==1 and time.time()-s.t>(3 if s.i==3 else 1.8): s.R.append([s.i,round(s.y0),round(m.get_world_rotation().yaw),F.is_visible()]); X('HighResShot 960x540 filename="%soyun_%d.png"'%(K_,s.i)); s.f=2; s.t=time.time()
        elif s.f==2 and time.time()-s.t>1: s.f=0; s.i+=1
    except Exception as e:
        import traceback; u.log('KAPICEK bitti hata '+traceback.format_exc()); u.unregister_slate_post_tick_callback(s.h)
s.h=u.register_slate_post_tick_callback(tik); print('basladi')
