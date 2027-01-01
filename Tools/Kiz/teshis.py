
import unreal as u, math
try: TS.dur()
except Exception: pass
class Teshis:
    def __init__(s,KO,ad): s.KO=KO; s.b=None; s.t=0; s.sn=0; s.f=open(u.SystemLibrary.get_project_directory()+'Saved/KizOlc/'+ad,'w',encoding='utf-8'); s.h=u.register_slate_post_tick_callback(s.tik)
    def tik(s,d):
        try:
            if s.KO.h is None: s.dur(); return
            k=s.KO.k; t=u.GameplayStatics.get_time_seconds(s.KO.g); L=k.get_actor_location()
            if s.b is None or math.hypot(L.x-s.b.x,L.y-s.b.y)>45: s.b=L; s.t=t; return
            if t-s.t>4 and t-s.sn>4:
                s.sn=t; c=k.get_controller(); o=lambda n:k.get_editor_property(n); m=o('GezintiMerkezi'); h=o('GezintiHedefi'); tk=o('TetikKonum'); mv=k.character_movement
                hd=c.get_immediate_move_destination() if hasattr(c,'get_immediate_move_destination') else u.Vector()
                en=[]
                for q in ((1,0),(-1,0),(0,1),(0,-1)):
                    r=u.SystemLibrary.capsule_trace_single_by_profile(s.KO.g,L+u.Vector(0,0,8),L+u.Vector(q[0]*60,q[1]*60,8),33,84,'Pawn',False,[k,s.KO.p],u.DrawDebugTrace.NONE,True)
                    en.append(next((a.get_actor_label() for a in r.to_tuple() if isinstance(a,u.Actor)),'?') if r else '-')
                s.f.write('%d sn durdu %d | %s | (%d,%d,%d) | durum %s | hiz %d ivme %d | ara hedef (%d,%d,%d) | gez say %s merkez (%d,%d,%d) hedef (%d,%d,%d) | tetik %s (%d,%d,%d) | engel %s | yuru %s\n'%(t-s.KO.t0,t-s.t,o('GuncelModAdi'),L.x,L.y,L.z,str(c.get_move_status())[-12:],k.get_velocity().length(),mv.get_current_acceleration().length(),hd.x,hd.y,hd.z,o('GezintiSayaci'),m.x,m.y,m.z,h.x,h.y,h.z,o('TetikVar'),tk.x,tk.y,tk.z,en,mv.get_editor_property('movement_mode'))); s.f.flush()
        except Exception as e: s.f.write(repr(e)[:200]+'\n'); s.f.flush()
    def dur(s):
        if s.h: u.unregister_slate_post_tick_callback(s.h); s.h=None; s.f.close()
