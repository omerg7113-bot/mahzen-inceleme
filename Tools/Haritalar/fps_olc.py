# PIE icinde: her odanin/koridorun ortasindan sabit bakisla kare suresi + CSV (oyun/cizim/GPU) + isik dokumu.
# fps_olc('Otel','once') -> gunlukte FPSOLC ..., bitis 'FPSOLC BITTI'. CSV: Saved/Profiling/CSV
import unreal as u, traceback, collections
def isik_dok(g):
    C=collections.Counter()
    for a in u.GameplayStatics.get_all_actors_of_class(g,u.Actor):
        for l in a.get_components_by_class(u.LightComponent):
            e='esik' if a.actor_has_tag('LanetEsik') else 'normal'; v=l.is_visible(); s=l.get_editor_property('cast_shadows')
            t='spot' if isinstance(l,u.SpotLightComponent) else 'nokta' if isinstance(l,u.PointLightComponent) else 'diger'
            C[(e,t,'acik' if v else 'kapali','golge' if s else 'golgesiz')]+=1
            if v and l.get_editor_property('volumetric_scattering_intensity')>0 and l.get_editor_property('cast_volumetric_shadow'): C['hacim golgesi']+=1
            if v and s and l.get_editor_property('max_draw_distance')<=0: C['golgeli, cizim siniri yok']+=1
    return dict(C)
class FpsOlc:
    def __init__(s,ad,et,bekle=1.0,olc=.8,csv=True,ac=True,kom=()):
        s.ad=ad; s.et=et; s.b=bekle; s.o=olc; s.csv=csv; s.kom=kom; s.f=0 if ac else 1; s.t=0.; s.i=0; s.R=[]; s.d=[]; s.h=u.register_slate_post_tick_callback(s.tik)
    def bitir(s,m=''): u.unregister_slate_post_tick_callback(s.h); print('FPSOLC BITTI',s.ad,s.et,m)
    def tik(s,dt):
        try:
            g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); X=u.SystemLibrary.execute_console_command
            if not g: return s.bitir('oyun yok')
            s.t+=dt
            if s.f==0:
                if g.get_name()!=s.ad or s.t<0: X(g,'open '+s.ad)
                s.f=1; s.t=0.; return
            if s.f==1:
                if g.get_name()!=s.ad or s.t<9: return
                for c in ('mahzen.HaritaTuru 0','mahzen.DusmanKapali 1','t.MaxFPS 0','r.VSync 0','r.GPUCsvStatsEnabled 1')+tuple(s.kom): X(g,c)
                K=SINIF(s.ad)(0,0); s.L=[]
                for o,r in K.O.items():
                    if o.startswith(('Merdiven','Asans')): continue
                    w,h=r[2]-r[0],r[3]-r[1]; z=K.KATZ[K.K[o]]
                    a,b=((r[0]+min(1.2,w/3),(r[1]+r[3])/2),(r[2],(r[1]+r[3])/2)) if w>=h else (((r[0]+r[2])/2,r[1]+min(1.2,h/3)),((r[0]+r[2])/2,r[3]))
                    s.L.append((o,K.p(a[0],a[1],z+99),K.p(b[0],b[1],z+130)))
                s.P=u.GameplayStatics.get_player_pawn(g,0); s.C=u.GameplayStatics.get_player_controller(g,0); vs=s.C.get_viewport_size(); print('FPSOLC basla',s.ad,s.et,'nokta',len(s.L),'pencere',vs)
                if s.csv: X(g,'csvprofile start')
                s.f=2; s.t=0.; s.y=0; return
            if s.i>=len(s.L):
                if s.csv: X(g,'csvprofile stop')
                q=sorted(x for _,D in s.R for x in D); n=len(q)
                print('FPSOLC',s.ad,s.et,'ort fps',round(n/sum(q),1),'kotu5',round(1/q[int(n*.95)],1),'kotu1',round(1/q[int(n*.99)],1),'kare>50ms',sum(x>.05 for x in q),'/',n)
                print('FPSOLC yer',s.ad,s.et,sorted(((round(len(D)/sum(D)),o) for o,D in s.R)))
                print('FPSOLC isik',s.ad,isik_dok(g)); return s.bitir()
            o,p,t=s.L[s.i]
            if not s.y: s.P.set_actor_location(p,False,True); s.y=1; s.t=0.; s.d=[]
            s.C.set_control_rotation(u.MathLibrary.find_look_at_rotation(p+u.Vector(0,0,62),t))
            if s.t>s.b: s.d.append(dt)
            if s.t>s.b+s.o and len(s.d)>3: s.R.append((o,s.d[1:])); s.i+=1; s.y=0
        except Exception: s.bitir('hata '+traceback.format_exc()[-700:])
def fps_olc(ad,et,**k): globals()['_fo']=FpsOlc(ad,et,**k)
