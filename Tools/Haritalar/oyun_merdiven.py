# PIE icinde: her merdiveni yuruyerek cikar ve iner. merdiven_sina(K, [(oda, yon, alt_z)])
import unreal as u
class Mer:
    def __init__(s,K,L):
        s.g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); s.P=u.GameplayStatics.get_player_pawn(s.g,0); s.C=u.GameplayStatics.get_player_controller(s.g,0); s.W=[]; s.R=[]
        for oda,yon,z in L:
            x0,y0,x1,y1=K.O[oda]; X=(lambda q:x1-q) if yon>0 else (lambda q:x0+q)
            Y=[(X(.8),y0+1.45,z),(X(4.75),y0+1.45,z+146),(X(4.75),(y0+3.1+y1)/2,z+146),(X(.8),(y0+3.1+y1)/2,z+292)]
            for ad,yol in (('cik',Y),('in',Y[::-1])): s.W.append((oda+' '+ad,[K.p(*q) for q in yol]))
        s.i=0; s.k=0; s.t=0; s.h=u.register_slate_post_tick_callback(s.tik)
    def tik(s,dt):
        try:
            if s.i>=len(s.W): u.unregister_slate_post_tick_callback(s.h); print('OYUNMERDIVEN',s.g.get_name(),s.R); return
            ad,Y=s.W[s.i]; s.t+=dt
            if s.k==0: s.P.set_actor_location(u.Vector(Y[0].x,Y[0].y,Y[0].z+100),False,True); s.k=1; s.t=0; return
            q=Y[s.k]; a=s.P.get_actor_location(); d=u.Vector(q.x-a.x,q.y-a.y,0)
            if d.length()<22:
                s.k+=1; s.t=0
                if s.k==4: s.R.append((ad,'TAMAM' if abs(a.z-98-q.z)<25 else 'YANLIS KAT %d/%d'%(a.z-98,q.z))); s.i+=1; s.k=0
                return
            if s.t>4: s.R.append((ad,'TAKILDI',s.k,[round(a.x),round(a.y),round(a.z)])); s.i+=1; s.k=0; return
            d.normalize(); s.P.add_movement_input(d,1,True)
        except Exception as ex: u.unregister_slate_post_tick_callback(s.h); print('OYUNMERDIVEN hata',ex)
def merdiven_sina(K,L):
    if not getattr(K,'O',None): K.O={a:r for v in K.h['katlar'].values() for a,r in v.items()}
    globals()['_mr']=Mer(K,L)
