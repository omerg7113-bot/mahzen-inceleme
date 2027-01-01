# Kizin hareketini KARE KARE olcer (PIE). Sanal oyuncu odalari gezer, kizi gorunce kacar (kiz_olc.py mantigi, her haritada).
# KK.basla('ad', harita='Karakol', sure=150, hiz=2.0) -> Saved/KizOlc/kare_ad.csv ; ozet: python Tools/Kiz/kiz_kare_ozet.py ad
import unreal as u, math, random, time
exec(open(u.SystemLibrary.get_project_directory()+'Tools/Kiz/kiz_olc.py',encoding='utf-8').read(),globals())
class KizKare(KizOlc):
    def noktalar(s,ad):
        if ad=='Ev': return None
        K=SINIF(ad)(0,0); L=[]
        for o,r in K.O.items():
            if o.startswith(('Merdiven','Asans')): continue
            z=K.KATZ[K.K[o]]
            for fx,fy in ((.5,.5),(.25,.3),(.75,.7),(.3,.75),(.7,.25)): p=K.p(r[0]+(r[2]-r[0])*fx,r[1]+(r[3]-r[1])*fy,z); L.append((o,p.x,p.y,p.z))
        return L
    def navnokta(s,x,y,z):
        if s.har=='Ev': return KizOlc.navnokta(s,x,y,z)
        q=u.NavigationSystemV1.project_point_to_navigation(s.g,u.Vector(x,y,z+10),None,None,u.Vector(140,140,80))
        return q if q and (q.x or q.y) else None
    def bolge(s,L):
        return min(s.N,key=lambda n:(n[1]-L.x)**2+(n[2]-L.y)**2+9*(n[3]+90-L.z)**2)[0]
    def kizuzak(s):
        if s.har not in ('Ev','Karakol'):   # KizOlc yakalaninca oyuncuyu evin koordinatina atiyor
            q=s.navnokta(*s.N[0][1:]); s.p.set_actor_location(u.Vector(q.x,q.y,q.z+97),False,True)
        o=s.p.get_actor_location()
        for i in range(30):
            q=s.navnokta(*s.R.choice(s.N)[1:])
            if q and (q-o).length()>1200 and s.yolbul(q): s.k.set_actor_location(u.Vector(q.x,q.y,q.z+90),False,True); s.isin=time.time(); return
    def basla(s,ad,harita,sure=150,hiz=2.0,tohum=7,kapilar='acik',oyhiz=300.0):
        s.har=harita; s.isin=0; L=s.noktalar(harita); g=s.dunya(); C=u.SystemLibrary.execute_console_command
        for c in ('mahzen.HaritaTuru 0','mahzen.DusmanKapali 0','mahzen.KizIsinmaDk 0.1'): C(g,c)
        s.p=u.GameplayStatics.get_player_pawn(g,0); s.g=g
        if L: q=u.NavigationSystemV1.project_point_to_navigation(g,u.Vector(*L[0][1:]),None,None,u.Vector(150,150,80)); s.p.set_actor_location(u.Vector(q.x,q.y,q.z+97),False,True)
        k=s.kizbul(g); s.dogdu=False
        if not k:   # kizsiz haritalar: yalniz bu oyun icin gecici kiz
            q=[s.navnokta(*n[1:]) for n in L[-20:]]; q=[x for x in q if x][0]
            C(g,'summon '+KIZ_SINIF); k=s.kizbul(g); s.dogdu=True   # bitir-dogur komutu Python'a acik degil
            k.set_actor_location(u.Vector(q.x,q.y,q.z+92),False,True)
            if not k.get_controller(): k.spawn_default_controller()
        KizOlc.basla(s,'kare_'+ad,hiz,sure,kapilar,tohum,oyhiz)
        if L: s.N=L
        s.f2=open(u.SystemLibrary.get_project_directory()+'Saved/KizOlc/kare2_%s.csv'%ad,'w',encoding='utf-8'); s.f2.write('t;x;y;z;yaw;vx;vy;vz;azami;mod;tx;ty;tz;tetik;goruyor;durakli;px;py;pz;gizli;isin;bolge\n'); s.n2=0; s.say=0
        s.ivme=k.character_movement; print('KARE BASLADI',ad,'gecici kiz',s.dogdu,'kontrolcu',bool(k.get_controller()))
    def tik(s,dtg):
        try:
            g=s.dunya(); K=s.k
            if g and u.GameplayStatics.get_time_seconds(g)>s.son:
                l=K.get_actor_location(); v=K.get_velocity(); P=s.p.get_actor_location(); T=s.oku(K,'TetikKonum') or u.Vector(); b=lambda n:1 if s.oku(K,n,False) else 0; s.say+=1
                if s.say%15==1: s.sb=s.bolge(l)
                s.f2.write('%.3f;%.1f;%.1f;%.1f;%.1f;%.0f;%.0f;%.0f;%.0f;%s;%.0f;%.0f;%.0f;%d;%d;%d;%.0f;%.0f;%.0f;%d;%d;%s\n'%(u.GameplayStatics.get_time_seconds(g)-s.t0,l.x,l.y,l.z,K.get_actor_rotation().yaw,v.x,v.y,v.z,s.ivme.get_editor_property('max_walk_speed'),s.oku(K,'GuncelModAdi',''),T.x,T.y,T.z,b('TetikVar'),b('GoruyorMu'),b('Duraklatildi'),P.x,P.y,P.z,int(bool(K.get_editor_property('bHidden'))),int(time.time()-s.isin<.7),s.sb))
        except Exception as e: s.hata+=1; s.sonhata=repr(e)[:200]
        KizOlc.tik(s,dtg)
    def dur(s,sessiz=False):
        ac=s.h is not None; KizOlc.dur(s,True)
        if ac and getattr(s,'f2',None): s.f2.close(); print('KARE BITTI',s.ad,'kare',s.say,'yakalanma',s.yakala,'hata',s.hata,getattr(s,'sonhata',''))
KIZ_SINIF='/Game/blueprint/k\u0131zyurume.k\u0131zyurume_C'
try: KK.dur(True)
except Exception: pass
KK=KizKare()
