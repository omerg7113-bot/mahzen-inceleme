"""PIE acikken: el animasyonlari + fener kareleri (Saved/Fener/el_<n>.png)"""
import unreal as u, time
E_=u.get_editor_subsystem(u.UnrealEditorSubsystem); K_=u.Paths.convert_relative_path_to_full(u.SystemLibrary.get_project_directory())+'Saved/Fener/'
class _S: pass
s=_S(); s.i=0; s.f=0; s.t=time.time(); s.L=[(1,(723,2050,448),(563,2050,480)),(3,(723,2050,448),(563,2050,480)),(7,(1500,2050,448),(1380,2050,352)),(0,(1780,2300,448),(1780,2500,352))]
def tik(dt):
    g=E_.get_game_world()
    if g is None or s.i>=len(s.L): u.unregister_slate_post_tick_callback(s.h); u.log('FENEREL bitti'); return
    n,y,h=s.L[s.i]; P=u.GameplayStatics.get_player_pawn(g,0); C=u.GameplayStatics.get_player_controller(g,0); X=u.SystemLibrary.execute_console_command
    if s.f==0:
        P.set_actor_location(u.Vector(*y),False,True); C.set_control_rotation(u.MathLibrary.find_look_at_rotation(u.Vector(y[0],y[1],y[2]+41),u.Vector(*h))); s.f=1; s.t=time.time()
    elif s.f==1 and time.time()-s.t>1.5:
        if n: X(g,'mahzen.KullanmaTest %d'%n)
        s.f=2; s.t=time.time()
    elif s.f==2 and time.time()-s.t>.7: X(g,'HighResShot 960x540 filename="%sel_%d.png"'%(K_,n)); s.f=3; s.t=time.time()
    elif s.f==3 and time.time()-s.t>2: s.f=0; s.i+=1
s.h=u.register_slate_post_tick_callback(tik); print('basladi')
