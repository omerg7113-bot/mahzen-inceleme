# Oyuncuyu bakis noktasina goturur: yer(goz, hedef); kare(ad) oyun karesi alir
import unreal as u, math
def _d(): return u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
def yer(x,y,h):
    g=_d(); pc=u.GameplayStatics.get_player_controller(g,0); p=pc.get_controlled_pawn(); p.set_actor_location(u.Vector(x,y,745),False,True)
    c=u.GameplayStatics.get_player_camera_manager(g,0).get_camera_location(); k=u.Vector(x,y,c.z if abs(c.z-745)<150 else 810)
    r=u.MathLibrary.find_look_at_rotation(k,u.Vector(*h)); pc.set_control_rotation(r); print(p.get_name(),r.to_tuple())
def kare(ad): u.SystemLibrary.execute_console_command(_d(),'HighResShot 960x540 filename="%s"'%(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())+'Karakol/'+ad))
def bak(h):   # yer()'den bir iki kare sonra: gercek kamera noktasindan nisan alir
    g=_d(); pc=u.GameplayStatics.get_player_controller(g,0); c=u.GameplayStatics.get_player_camera_manager(g,0).get_camera_location()
    pc.set_control_rotation(u.MathLibrary.find_look_at_rotation(c,u.Vector(*h))); print('imlec',pc.get_editor_property('show_mouse_cursor'),c.to_tuple())
def dizi():   # butun akis: saati al, cebe koy, bavula git, koy, kare al
    S=(1583,2016,692); B=(965,648,656); T=lambda:u.SystemLibrary.execute_console_command(_d(),'mahzen.tus NotKapi')
    A=[(0,lambda:yer(1583,2130,S)),(.6,lambda:bak(S)),(1,lambda:bak(S)),(1.6,T),(6,lambda:kare('bavul_1.png')),(7,T),(7.6,lambda:yer(1080,680,B)),(8.2,lambda:bak(B)),(8.6,lambda:bak(B)),(9.2,T),(10.5,lambda:kare('bavul_2.png')),(12,lambda:print('DIZI BITTI'))]
    s={'t':0.}
    def f(dt):
        s['t']+=dt
        try:
            while A and s['t']>=A[0][0]: A.pop(0)[1]()
        except Exception as e: print('DIZI HATA',e); A.clear()
        if not A: u.unregister_slate_post_tick_callback(h)
    h=u.register_slate_post_tick_callback(f)
