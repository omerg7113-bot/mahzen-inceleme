# PIE: ayni tohumla eski/yeni kovalama ayarlarini oynatir, yakalanma sayar. kacis_ab(harita, sure, hiz, tohumlar)
import unreal as u, traceback
ESKI=dict(KizHizTakipci=280,KizHizAgresif=335,KizHizDevriye=200,KizHizAgresifArama=260,KizAgresifYakin=700,KizIzSn=3,KizKacisPayi=0,KizHizTavan=0)
YENI=dict(KizHizTakipci=245,KizHizAgresif=275,KizHizDevriye=180,KizHizAgresifArama=215,KizAgresifYakin=1000,KizIzSn=1.5,KizKacisPayi=18,KizHizTavan=290)
def ayar(D):
    g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
    for k,v in D.items(): u.SystemLibrary.execute_console_command(g,'mahzen.%s %s'%(k,v))
def kacis_ab(harita='Karakol',sure=150,hiz=2.0,tohumlar=(7,)):
    W=[(n,D,t) for t in tohumlar for n,D in (('eski',ESKI),('yeni',YENI))]; st=dict(i=0,b=0)
    def f(dt):
        try:
            if st['b'] and KK.h is not None: return
            if st['b']: print('KACIS',W[st['i']][0],'tohum',W[st['i']][2],'yakalanma',KK.yakala,'hata',KK.hata); st['i']+=1; st['b']=0; return
            if st['i']>=len(W): ayar(YENI); u.unregister_slate_post_tick_callback(globals()['_ka']); print('KACIS BITTI'); return
            n,D,t=W[st['i']]; ayar(D); KK.basla('kacis_%s_%d'%(n,t),harita,sure,hiz,tohum=t); st['b']=1
        except Exception: u.unregister_slate_post_tick_callback(globals()['_ka']); ayar(YENI); print('KACIS BITTI hata',traceback.format_exc()[-400:])
    globals()['_ka']=u.register_slate_post_tick_callback(f)
