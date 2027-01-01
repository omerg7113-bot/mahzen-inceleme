# Tur suresince her haritada bir kapiya bakip F olayini (mahzen.tus NotKapi) tetikler; once kapali, sonra acik mi yazar
import unreal as u
class Tus:
    def __init__(s): s.son=None; s.t=0; s.f=0; s.gor=set(); s.h=u.register_slate_post_tick_callback(s.tik)
    def tik(s,dt):
        try:
            g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
            if not g: return
            ad=g.get_name(); G=u.GameplayStatics
            if ad!=s.son: s.son=ad; s.t=0; s.f=0
            if ad in s.gor: return
            s.t+=dt; P=G.get_player_pawn(g,0); C=G.get_player_controller(g,0)
            if s.f==0 and s.t>4 and P:
                D=[a for a in G.get_all_actors_of_class(g,u.Actor) if a.get_class().get_name().startswith('bp_kap')]; s.d=min(D,key=lambda a:(a.get_actor_location()-P.get_actor_location()).length())
                m=[c for c in s.d.get_components_by_class(u.StaticMeshComponent) if c.get_name().startswith('kap')][0]; o,e,_=u.SystemLibrary.get_component_bounds(m); n=u.Vector(1,0,0) if e.x<e.y else u.Vector(0,1,0); y=-1 if (P.get_actor_location()-o).dot(n)<0 else 1
                q=u.Vector(o.x+n.x*110*y,o.y+n.y*110*y,s.d.get_actor_location().z+98); P.set_actor_location(q,False,True); C.set_control_rotation(u.MathLibrary.find_look_at_rotation(u.Vector(q.x,q.y,q.z+60),u.Vector(o.x,o.y,q.z+30))); s.f=1; s.t=0
            elif s.f==1 and s.t>1: s.o=s.d.get_editor_property('bAcik'); u.SystemLibrary.execute_console_command(g,'mahzen.tus NotKapi'); s.f=2; s.t=0
            elif s.f==2 and s.t>1: s.gor.add(ad); print('OYUNTUS',ad,'once',s.o,'sonra',s.d.get_editor_property('bAcik'),'mod',u.OyunDurumu.mod())
            if len(s.gor)>=getattr(s,'hedef',4): u.unregister_slate_post_tick_callback(s.h); print('OYUNTUS bitti')
        except Exception as ex: u.unregister_slate_post_tick_callback(s.h); print('OYUNTUS hata',ex)
_ts=Tus()
