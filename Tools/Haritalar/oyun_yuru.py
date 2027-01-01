# PIE icinde: karakteri 4 yone 3'er sn yurutur, mesafe ve kare suresi olcer; sonra oyun karesi alir
import unreal as u, math
class Yur:
    def __init__(s):
        s.g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); s.P=u.GameplayStatics.get_player_pawn(s.g,0)
        s.i=0; s.t=0; s.dt=[]; s.b=s.P.get_actor_location(); s.r=[]; s.h=u.register_slate_post_tick_callback(s.tik)
    def tik(s,dt):
        try:
            s.t+=dt; s.dt.append(dt); a=s.i*90
            u.GameplayStatics.get_player_controller(s.g,0).set_control_rotation(u.Rotator(0,0,a))
            s.P.add_movement_input(u.Vector(math.cos(math.radians(a)),math.sin(math.radians(a)),0),1,True)
            if s.t>3:
                k=s.P.get_actor_location(); s.r.append((a,round((k-s.b).length()),round(k.z))); s.b=k; s.t=0; s.i+=1
                if s.i==4:
                    u.unregister_slate_post_tick_callback(s.h); d=sorted(s.dt[5:]); print('OYUNYURU',s.g.get_name(),s.r,'ort fps',round(len(d)/sum(d)),'kotu %5',round(1/d[int(len(d)*.95)]))
        except Exception as e: u.unregister_slate_post_tick_callback(s.h); print('OYUNYURU hata',e)
_y=Yur()
