# Kiz davranis olcumu (PIE icinde). Sanal oyuncu ev icinde esya arar, kizi gorunce kacar.
# Kullanim: exec(open(...).read()); KO.basla('ad', hiz=3.0, sure=1200, kapilar='acik'|'kilitli') ; KO.durum() ; KO.dur()
import unreal as u, math, random, os, csv, time
class KizOlc:
    def __init__(s): s.h=None
    def dunya(s): return u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
    def kizbul(s,g):
        for a in u.GameplayStatics.get_all_actors_of_class(g,u.Character):
            if a.get_class().get_name().startswith('k\u0131zy'): return a
    def oku(s,o,n,v=None):
        try: return o.get_editor_property(n)
        except Exception: return v
    def basla(s,ad,hiz=3.0,sure=1200,kapilar='acik',tohum=7,oyhiz=300.0):
        s.dur(True); g=s.dunya(); s.g=g; s.k=s.kizbul(g); s.p=u.GameplayStatics.get_player_pawn(g,0)
        s.R=random.Random(tohum); s.ad=ad; s.sure=sure; s.oyhiz=oyhiz; s.kapilar=kapilar; s.hata=0
        kok=u.SystemLibrary.get_project_directory()
        s.N=[(r['bolge'],float(r['x']),float(r['y']),float(r['z'])) for r in csv.DictReader(open(kok+'Tools/Kiz/noktalar.csv',encoding='utf-8-sig'),delimiter=';')]
        s.nav=u.NavigationSystemV1.get_navigation_system(g)
        s.k.set_editor_property('OlumMesafesiBP',0.0)
        if kapilar=='acik':
            for d in u.GameplayStatics.get_all_actors_of_class(g,u.Actor):
                if d.get_class().get_name().startswith('bp_kap'):
                    d.set_editor_property('bKilidiAcildi',True)
                    try:
                        if not d.get_editor_property('bAcik'): d.call_method('KapiyiKullan')
                    except Exception as e: s.hata+=1; s.sonhata=repr(e)[:200]
        u.GameplayStatics.set_global_time_dilation(g,hiz)
        s.t0=u.GameplayStatics.get_time_seconds(g); s.son=s.t0; s.sonorn=0; s.yol=[]; s.bekle=0; s.kac=0; s.yakala=0; s.sonyak=-99; s.takili=0
        s.f=open(kok+'Saved/KizOlc/%s.csv'%ad,'w',encoding='utf-8'); s.f.write('t;mod;kx;ky;kz;hiz;azami;px;py;pz;mesafe;gizli;gorus;kadraj;tetik;goruyor;durakli;kapiodak;kose;kbolge;pbolge;durum;carp\n')
        s.h=u.register_slate_post_tick_callback(s.tik); s.sat=0
        print('basladi',ad,'yer',len(s.N),'hata',s.hata,getattr(s,'sonhata',''))
    def bolge(s,L):
        kat=0 if L.z<620 else 1; e=None;m=1e18
        for b,x,y,z in s.N:
            if (0 if z<620 else 1)!=kat: continue
            d=(x-L.x)**2+(y-L.y)**2
            if d<m: m=d;e=b
        return e
    def yolbul(s,hedef):
        y=u.NavigationSystemV1.find_path_to_location_synchronously(s.g,s.p.get_actor_location()-u.Vector(0,0,90),hedef)
        if not y or not y.is_valid() or y.is_partial(): return None
        return [u.Vector(q.x,q.y,q.z) for q in y.path_points]
    def navnokta(s,x,y,z):
        zt=351 if z<620 else 643
        q=s.nav.project_point_to_navigation(s.g,u.Vector(x,y,zt),None,None,u.Vector(140,140,80)) if s.nav else None
        return q if q and (q.x or q.y) else None
    def kizuzak(s): # oyundaki KizDevamEt gibi: kiz yakalamadan sonra uzak bir noktaya tasinir
        o=u.Vector(1700,1750,440); en=None
        for i in range(30):
            q=s.navnokta(*s.R.choice(s.N)[1:]); 
            if q and (q-o).length()>1200 and s.yolbul(q): en=q; break
        if en: s.k.set_actor_location(u.Vector(en.x,en.y,en.z+90),False,True)
    def yenihedef(s,kacis=False):
        kl=s.k.get_actor_location(); pl=s.p.get_actor_location(); en=None;ep=-1e18
        for i in range(14 if kacis else 6):
            b,x,y,z=s.R.choice(s.N); q=s.navnokta(x,y,z)
            if not q: continue
            if not kacis:
                y2=s.yolbul(q)
                if y2 and len(y2)>1: s.yol=y2[1:]; return True
                continue
            # kacis: kizdan uzak, ilk adimi kiza dogru olmayan yol
            y2=s.yolbul(q)
            if not y2 or len(y2)<2: continue
            a=y2[1]-pl; c=kl-pl; ac=(a.x*c.x+a.y*c.y)/(math.hypot(a.x,a.y)*math.hypot(c.x,c.y)+1e-3)
            pu=(q-kl).length()-1500*max(0,ac)
            if pu>ep: ep=pu; en=y2
        if en: s.yol=en[1:]; return True
        return False
    def tik(s,dtg):
        try:
            g=s.dunya()
            if not g: s.dur(True); return
            t=u.GameplayStatics.get_time_seconds(g); dt=t-s.son
            if dt<=0: return
            s.son=t
            if t-s.t0>s.sure: s.dur(); return
            P=s.p; K=s.k; pl=P.get_actor_location(); kl=K.get_actor_location(); d=(kl-pl).length(); giz=bool(K.get_editor_property('bHidden'))
            if t-s.sonorn>=0.25:
                s.sonorn=t
                kam=pl+u.Vector(0,0,64); h=u.SystemLibrary.line_trace_single(g,kam,kl+u.Vector(0,0,50),u.TraceTypeQuery.TRACE_TYPE_QUERY1,False,[P,K],u.DrawDebugTrace.NONE,True)
                s.los=(h is None); il=P.get_control_rotation().get_forward_vector(); y=(kl-kam); dt2=(y.x*il.x+y.y*il.y)/(math.hypot(y.x,y.y)+1e-3)
                s.kad=dt2>0.79; v=K.get_velocity(); o=lambda n:1 if s.oku(K,n,False) else 0
                s.f.write(';'.join(map(str,(round(t-s.t0,2),s.oku(K,'GuncelModAdi',''),round(kl.x),round(kl.y),round(kl.z),round(math.hypot(v.x,v.y)),round(K.character_movement.get_editor_property('max_walk_speed')),round(pl.x),round(pl.y),round(pl.z),round(d),int(giz),int(s.los),int(s.kad),o('TetikVar'),o('GoruyorMu'),o('Duraklatildi'),o('KapiyaOdaklandi'),o('KoseTahmini'),s.bolge(kl),s.bolge(pl),'kac' if s.kac>t else ('ara' if s.bekle>t else 'yuru'),int(K.capsule_component.get_collision_enabled()!=u.CollisionEnabled.NO_COLLISION))))+'\n'); s.sat+=1
                if s.sat%40==0: s.f.flush()
                if not giz and s.los and d<125 and t-s.sonyak>6 and s.oku(K,'GuncelModAdi','')!='Hayalet':
                    s.yakala+=1; s.sonyak=t; s.f.write('#YAKALANDI;%.2f;%s\n'%(t-s.t0,'kac' if s.kac>t else ('ara' if s.bekle>t else 'yuru')))
                    # ilk dogus yerine don (oyundaki gibi)
                    P.set_actor_location(u.Vector(1700,1750,448),False,True); s.yol=[]; s.kac=0; s.bekle=t+3; s.kizuzak(); u.SystemLibrary.execute_console_command(g,'mahzen.test.kizsakin'); return
                # oyuncu kizi fark eder: gorur gormez (yarim sn tepki) kacar
                if not giz and s.los and d<1600 and (s.kad or d<350):
                    if s.kac<=t: s.yenihedef(True); s.bekle=0
                    s.kac=t+6
            if s.bekle>t: # arama yaparken etrafina bakinir
                r=P.get_control_rotation(); P.get_controller().set_control_rotation(u.Rotator(0,0,r.yaw+40*dt)); return
            if not s.yol:
                if s.kac<=t and s.R.random()<0.75 and s.takili==0: s.bekle=t+s.R.uniform(4,10); s.takili=1; return
                s.takili=0
                if not s.yenihedef(s.kac>t): s.bekle=t+1; return
            kal=s.oyhiz*dt
            while kal>0 and s.yol:
                h=s.yol[0]; a=u.Vector(h.x-pl.x,h.y-pl.y,0); m=math.hypot(a.x,a.y)
                if m<=kal: pl=u.Vector(h.x,h.y,h.z+97); kal-=m; s.yol.pop(0)
                else:
                    f=kal/m; pl=u.Vector(pl.x+a.x*f,pl.y+a.y*f,pl.z+(h.z+97-pl.z)*f); kal=0
                if m>1: s.yaw=math.degrees(math.atan2(a.y,a.x))
            P.set_actor_location(pl,False,True)
            if s.yol: P.get_controller().set_control_rotation(u.Rotator(0,0,s.yaw))
        except Exception as e:
            s.hata+=1; s.sonhata=repr(e)[:300]
            if s.hata>60: s.dur()
    def dur(s,sessiz=False):
        if s.h is not None:
            try: u.unregister_slate_post_tick_callback(s.h)
            except Exception: pass
            s.h=None; s.f.write('#BITTI;%s\n'%s.hata); s.f.close()
            g=s.dunya()
            if g: u.GameplayStatics.set_global_time_dilation(g,1.0)
        if not sessiz: print('durdu')
    def durum(s): print('calisiyor' if s.h else 'kapali',round(s.son-s.t0),'/',s.sure,'satir',s.sat,'yakalanma',s.yakala,'hata',s.hata,getattr(s,'sonhata',''))
try: KO.dur(True)
except Exception: pass
KO=KizOlc()
