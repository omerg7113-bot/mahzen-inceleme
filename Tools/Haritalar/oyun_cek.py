# PIE icinde: gercek oyun goruntusunden kare. oyun_cek(K,onek,[(ad,oda,(fx,fy),(hx,hy)[,hz])]) ; fener=False feneri kapatmaz, yalniz arayuzsuz kare alir
import unreal as u, math, traceback
def kapi_goz(K,o):
    r=K.O[o]; z=Z[K.K[o]]; mx,my=(r[0]+r[2])/2,(r[1]+r[3])/2; en=None
    for kz,x0,y0,x1,y1,k in K.kn:
        if kz!=z or o not in k.split('/'): continue
        cx,cy=(x0+x1)/2,(y0+y1)/2; i=x1-x0<y1-y0
        p=(cx,cy+(.6 if abs(cy-r[1])<.02 else -.6)) if i else (cx+(.6 if abs(cx-r[0])<.02 else -.6),cy); d=math.hypot(p[0]-mx,p[1]-my)
        if en is None or d>en[0]: en=(d,p)
    p=en[1]; return p,(mx+(mx-p[0])*.4,my+(my-p[1])*.4)
class OCek:
    def __init__(s,onek,L):
        s.g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); s.P=u.GameplayStatics.get_player_pawn(s.g,0); s.C=u.GameplayStatics.get_player_controller(s.g,0); s.L=L; s.o=onek; s.i=0; s.t=0; s.f=0; s.m=False; s.h=u.register_slate_post_tick_callback(s.tik)
    def tik(s,dt):
        if s.m: return
        s.m=True
        try:
            if s.i>=len(s.L): u.unregister_slate_post_tick_callback(s.h); print('OYUNCEK bitti',s.g.get_name(),len(s.L)); return
            ad,p,t=s.L[s.i]; s.t+=dt
            if s.f==0: s.P.set_actor_location(p,False,True); s.f=1; s.t=0
            if s.f==1:
                k=s.P.get_actor_location(); e=u.Vector(k.x,k.y,k.z+62); s.C.set_control_rotation(u.MathLibrary.find_look_at_rotation(e,t))
                if s.t>1.3: u.SystemLibrary.execute_console_command(s.g,'HighResShot 1280x720 filename="%sSaved/Karakol/oyun/%s%s.png"'%(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()),s.o,ad)); s.f=2; s.t=0
            elif s.f==2 and s.t>.35: s.i+=1; s.f=0
        except Exception: u.unregister_slate_post_tick_callback(s.h); print('OYUNCEK hata',traceback.format_exc()[-600:])
        finally: s.m=False
def oyun_cek(K,onek,odalar,ters=False):
    L=[]
    for n,o in enumerate(odalar):
        z=Z[K.K[o]]
        if o.startswith('K '): r=K.O[o]; w=r[2]-r[0]>r[3]-r[1]; p=(r[0]+1,(r[1]+r[3])/2) if w else ((r[0]+r[2])/2,r[1]+1); t=(r[2],(r[1]+r[3])/2) if w else ((r[0]+r[2])/2,r[3])
        else:
            p,t=kapi_goz(K,o)
            if ters: r=K.O[o]; mx,my=(r[0]+r[2])/2,(r[1]+r[3])/2; q=(min(max(2*mx-p[0],r[0]+.7),r[2]-.7),min(max(2*my-p[1],r[1]+.7),r[3]-.7)); t=p; p=q
        L.append(('%02d'%n,K.p(p[0],p[1],z+99),K.p(t[0],t[1],z+100)))
    globals()['_oc']=OCek(onek,L); print('cekilecek',len(L))
def kn_yap(K):
    g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); K.kn=[]
    for a in u.GameplayStatics.get_all_actors_of_class(g,u.Actor):
        if not a.get_class().get_name().startswith('bp_kap'): continue
        m=[c for c in a.get_components_by_class(u.StaticMeshComponent) if c.get_name().startswith('kap')][0]; o,e,_=u.SystemLibrary.get_component_bounds(m); x,y=o.x/100,o.y/100; z=min(K.KATZ.values(),key=lambda q:abs(q+103-o.z)); od=[r for r in K.O if K.KATZ[K.K[r]]==z and K.O[r][0]-.2<x<K.O[r][2]+.2 and K.O[r][1]-.2<y<K.O[r][3]+.2]
        K.kn.append((z,)+((x-.55,y-.95,x+.55,y+.95) if e.x>e.y else (x-.95,y-.55,x+.95,y+.55))+('/'.join(od),))
def turla(L,fener=None):
    """L: [(harita, onek, odalar|None[, ters])] sirayla acar ve ceker. odalar None: hepsi"""
    st=dict(i=0,t=0.,f=0)
    def f(dt):
        try:
            g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); st['t']+=dt
            if not g: raise Exception('oyun kapandi')
            if st['i']>=len(L): u.unregister_slate_post_tick_callback(globals()['_tl']); print('TURLA bitti'); return
            ad,on,od=L[st['i']][:3]; te=len(L[st['i']])>3 and L[st['i']][3]
            if st['f']==0:
                if g.get_name()!=ad: u.SystemLibrary.execute_console_command(g,'open '+ad)
                st.update(f=1,t=0.)
            elif st['f']==1 and st['t']>11 and g.get_name()==ad:
                u.SystemLibrary.execute_console_command(g,'mahzen.HaritaTuru 0'); K=SINIF(ad)(0,0); Z.clear(); Z.update(K.KATZ); kn_yap(K); oyun_cek(K,on,od or [o for o in K.O if not o.startswith(('Merdiven','Asans'))],te); st['f']=2
            elif st['f']==2 and _oc.i>=len(_oc.L): st.update(i=st['i']+1,f=0)
        except Exception: u.unregister_slate_post_tick_callback(globals()['_tl']); print('TURLA bitti hata',traceback.format_exc()[-600:])
    globals()['_tl']=u.register_slate_post_tick_callback(f)
