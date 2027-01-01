
import unreal as u, traceback
def hepsi(sinif):
    k=u.SystemLibrary.get_project_directory()+'Tools/Haritalar/'
    K=sinif(0,0); Z.clear(); Z.update(K.KATZ); L=[]
    for a in K.O:
        if a.startswith('Merdiven') and K.K[a]!=K.katlar[0]: L.append((a,K.yon(a),Z[K.katlar[K.katlar.index(K.K[a])-1]]))
    exec(open(k+'oyun_merdiven.py',encoding='utf-8').read(),globals()); exec(open(k+'oyun_kapi.py',encoding='utf-8').read(),globals())
    def bekle(dt):
        if _kp.i>=len(_kp.D):
            u.unregister_slate_post_tick_callback(globals()['_bk'])
            if L: merdiven_sina(K,L)
            else: print('OYUNMERDIVEN',_kp.g.get_name(),'merdiven yok')
    globals()['_bk']=u.register_slate_post_tick_callback(bekle); print('kapi',len(_kp.D),'merdiven',L)
