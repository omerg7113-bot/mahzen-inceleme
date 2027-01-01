# PIE icinde tek satirda butun sinama araclari
import unreal as u
_y=u.SystemLibrary.get_project_directory()+'Tools/'
for _f in ('Haritalar/harita_yap.py','Haritalar/fps_olc.py','Haritalar/fps_dene.py','Kiz/kiz_kare.py'): exec(open(_y+_f,encoding='utf-8').read(),globals())
def fps_sira(L,et,**k):
    st=dict(i=0,b=0,s=0)
    def f(dt):
        if st['i']>=len(L): u.unregister_slate_post_tick_callback(globals()['_fs']); print('FPSSIRA BITTI',et); return
        if not st['b']: fps_olc(L[st['i']],et,**k); st['b']=1; return
        if _fo.f==2 and _fo.i>=len(_fo.L): st['s']+=1
        if st['s']>30: st.update(i=st['i']+1,b=0,s=0)
    globals()['_fs']=u.register_slate_post_tick_callback(f)
