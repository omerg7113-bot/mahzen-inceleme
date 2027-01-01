# Kritik esya denemesi: secilen iki kasetin esyasini odasindan alir, bavula koyar. Editorde: exec + dene('Oda1','Oda2')
import unreal as u
# oda: (dunya kokeni, esya yeri, durulan yer)  -- kaset_yaz.py IPUCU ile ayni olmali
Y={'Bekleme':((200,0,648),(395,416,49),(395,330)),'Sorgu odası':((1540,1140,648),(235,268,78),(235,350)),'Kanıt deposu':((2720,1980,648),(118,57,92),(118,150)),
   'Temizlik':((1200,1940,648),(383,76,43),(383,190)),'Nezarethane':((540,2720,648),(572,555,0),(572,455)),'Kazan dairesi':((860,390,356),(410,490,0),(430,400))}
def _d(): return u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
def dene(*odalar):
    g=lambda:_d(); pc=lambda:u.GameplayStatics.get_player_controller(g(),0); T=lambda:u.SystemLibrary.execute_console_command(g(),'mahzen.tus NotKapi')
    def git(x,y,z): pc().get_controlled_pawn().set_actor_location(u.Vector(x,y,z+97),False,True)
    def bak(h): c=u.GameplayStatics.get_player_camera_manager(g(),0).get_camera_location(); pc().set_control_rotation(u.MathLibrary.find_look_at_rotation(c,u.Vector(*h)))
    def kare(ad): u.SystemLibrary.execute_console_command(g(),'HighResShot 960x540 filename="%s"'%(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())+'Karakol/kritik/'+ad))
    A=[]; t=0
    for i,o in enumerate(odalar):
        O,p,d=Y[o]; h=(O[0]+p[0],O[1]+p[1],O[2]+p[2]+4); f=o.split()[0]
        A+=[(t,lambda O=O,d=d:git(O[0]+d[0],O[1]+d[1],O[2]))]+[(t+k,lambda h=h:bak(h)) for k in (.4,.8,1.2)]+[(t+1.5,lambda f=f:kare(f+'_1.png')),(t+2.1,T),(t+3.9,lambda f=f:kare(f+'_2.png')),(t+4.6,T)]; t+=5.2
    B=(965,648,656); A+=[(t,lambda:git(1080,680,648))]+[(t+k,lambda:bak(B)) for k in (.4,.8,1.2)]+[(t+1.4,lambda:kare('bavul_once.png')),(t+2,T),(t+3,lambda:kare('bavul_sonra.png')),(t+3.6,lambda:u.log('KRITIK DENEME BITTI'))]
    s={'t':0.}
    def f(dt):
        s['t']+=dt
        try:
            while A and s['t']>=A[0][0]: A.pop(0)[1]()
        except Exception as e: u.log_warning('KRITIK HATA %s'%e); A.clear()
        if not A: u.unregister_slate_post_tick_callback(hh)
    hh=u.register_slate_post_tick_callback(f)
