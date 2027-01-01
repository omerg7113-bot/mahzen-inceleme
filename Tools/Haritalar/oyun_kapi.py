# PIE icinde: her kapiyi oyunun kendi yoluyla (KapiyiKullan) actirir, icinden yurur; gecilemeyenleri yazar. ~2 sn/kapi
import unreal as u, math
class Kap:
    def __init__(s):
        s.g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); G=u.GameplayStatics; s.P=G.get_player_pawn(s.g,0); s.C=G.get_player_controller(s.g,0)
        s.E=s.P.get_component_by_class(u.EtkilesimSunucu); s.D=[]
        for a in G.get_all_actors_of_class(s.g,u.Actor):
            if a.get_class().get_name().startswith('bp_kap'):
                m=[c for c in a.get_components_by_class(u.StaticMeshComponent) if c.get_name().startswith('kap')][0]; o,e,_=u.SystemLibrary.get_component_bounds(m); s.D.append((a,m,o,e))
        s.fp=[]; s.i=0; s.t=0; s.f=-1; s.kotu=[]; s.acilan=0; s.gecen=0; s.h=u.register_slate_post_tick_callback(s.tik)
    def tik(s,dt):
        try:
            if s.i>=len(s.D):
                u.unregister_slate_post_tick_callback(s.h); print('OYUNKAPI',s.g.get_name(),'kapi',len(s.D),'acilan',s.acilan,'gecilen',s.gecen,'sorun',s.kotu,'fps ort',round(len(s.fp)/sum(s.fp)),'kotu%5',round(1/sorted(s.fp)[int(len(s.fp)*.95)])); return
            s.fp.append(dt); a,m,o,e=s.D[s.i]; x=e.x<e.y; n=u.Vector(1,0,0) if x else u.Vector(0,1,0); s.t+=dt
            if s.f==-1:
                z=a.get_actor_location().z+100; s.ok=False
                for y in (-1,1):
                    q=u.Vector(o.x+n.x*95*y,o.y+n.y*95*y,z)
                    if s.P.set_actor_location(q,False,True) is not None: s.y=-y; break
                s.b=s.P.get_actor_location(); s.C.set_control_rotation(u.MathLibrary.find_look_at_rotation(s.b,u.Vector(o.x,o.y,z+50))); s.r0=m.get_world_rotation(); s.f=0; s.t=0
            elif s.f==0 and s.t>.25: s.E.kapiyi_kullan(a); s.f=1; s.t=0
            elif s.f==1 and s.t>.9:
                r=m.get_world_rotation(); s.aci=abs((r.yaw-s.r0.yaw+180)%360-180); s.acilan+=s.aci>30; s.f=2; s.t=0
            elif s.f==2:
                s.P.add_movement_input(u.Vector(n.x*s.y,n.y*s.y,0),1,True)
                if s.t>.95:
                    k=s.P.get_actor_location(); d=((k.x-o.x)*n.x+(k.y-o.y)*n.y)*s.y
                    if d>20: s.gecen+=1
                    if d<=20 or s.aci<=30: s.kotu.append((a.get_name()[-2:],[round(o.x),round(o.y),round(o.z)],'aci',round(s.aci),'gecis',round(d)))
                    s.i+=1; s.f=-1
        except Exception as ex: u.unregister_slate_post_tick_callback(s.h); print('OYUNKAPI hata',ex)
_kp=Kap()
