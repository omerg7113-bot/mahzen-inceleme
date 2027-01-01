# yap('Karakol'|'Mezbaha'|'YatiliOkul'|'Otel') : /Game/FirstPerson/Maps/<ad> haritasini sifirdan olusturur ve kaydeder (gezinti surumu: kapilar kilitsiz, kiz yok)
import unreal as u, json, time, traceback
_k=u.SystemLibrary.get_project_directory()+'Tools/Haritalar/'
for _f in ('cek','karakol_kur','haritalar_kur','kimlik','sinema','detay','dolgu','atmosfer','karakol_cila','uclu','yuz','tum_cek','yuru'): exec(open(_k+_f+'.py',encoding='utf-8').read(),globals())
class _ELV:                                                                       # 30.12: kurulum icinde malzeme kaydi kucuk resim cizdirip ekran kartini kilitliyordu; kayit sonraya kalir
    def __init__(s): s.k={}
    def __getattr__(s,n): return getattr(u.EditorAssetLibrary,n)
    gec=None
    def save_asset(s,y,*z):
        y=y.split('.')[0]
        if s.gec!=y: s.k[y]=1
        s.gec=None; return True
    def save_loaded_asset(s,a,*z): return s.save_asset(a.get_path_name())
    def bosalt(s,n=6):
        for y in list(s.k)[:n]: s.k.pop(y); u.EditorAssetLibrary.save_asset(y,True)
        return len(s.k)
EL=_ELV()
class _MLV:                                                                       # her malzeme guncellemesi sahnedeki BUTUN esyayi yeniden yukletir (4152 esya x 40 = GPU kilidi): degismeyeni guncelleme
    def __init__(s): s.d=set(); s.n=0; s.a=0
    def __getattr__(s,n): return getattr(u.MaterialEditingLibrary,n)
    def _es(s,m,f,p,v):
        g=getattr(u.MaterialEditingLibrary,'get_'+f)(m,p)
        if isinstance(v,u.LinearColor): es=all(abs(x-y)<1e-4 for x,y in zip(g.to_tuple(),v.to_tuple()))
        elif f.endswith('texture_parameter_value'): es=g==v
        else: es=abs(g-v)<1e-4
        ov={'s':'scalar_parameter_values','v':'vector_parameter_values','t':'texture_parameter_values'}[f.split('_')[2][0]]
        if es and any(str(q.parameter_info.name)==p for q in m.get_editor_property(ov)): return True
        s.d.add(m.get_path_name()); return getattr(u.MaterialEditingLibrary,'set_'+f)(m,p,v)
    def set_material_instance_scalar_parameter_value(s,m,p,v): return s._es(m,'material_instance_scalar_parameter_value',p,float(v))
    def set_material_instance_vector_parameter_value(s,m,p,v): return s._es(m,'material_instance_vector_parameter_value',p,v)
    def set_material_instance_texture_parameter_value(s,m,p,v): return s._es(m,'material_instance_texture_parameter_value',p,v)
    def set_material_instance_parent(s,m,p):
        if m.get_editor_property('parent')!=p: s.d.add(m.get_path_name()); u.MaterialEditingLibrary.set_material_instance_parent(m,p)
    def update_material_instance(s,m):
        y=m.get_path_name()
        if y in s.d: s.d.discard(y); s.n+=1; u.MaterialEditingLibrary.update_material_instance(m)
        else: s.a+=1; EL.k.pop(y.split('.')[0],None); EL.gec=y.split('.')[0]
ML=_MLV()
Karakol.kapisinif=lambda s: u.load_class(None,'/Game/blueprint/bp_kap\u0131.bp_kap\u0131_C')
SINIF=lambda ad: {'Karakol':Karakol8,'Mezbaha':Mezbaha8,'YatiliOkul':Okul8,'Otel':Otel8}[ad]
def yap(ad,yeniden=False,kaydet=True):
    t=time.time(); L=u.get_editor_subsystem(u.LevelEditorSubsystem); y='/Game/FirstPerson/Maps/'+ad
    if EL.does_asset_exist(y):
        if not yeniden: print('YAPILDI',ad,'ZATEN VAR'); return
        w=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
        if w.get_path_name().split('.')[0]!=y and not L.load_level(y): print('YAPILDI',ad,'HATA: yuklenemedi'); return
        for a in S.get_all_level_actors():
            if a.get_actor_label().startswith('KK_'): S.destroy_actor(a)
    elif not L.new_level(y,False): print('YAPILDI',ad,'HATA: harita acilamadi'); return
    K=SINIF(ad)(0,0)
    globals()['KK']=K; K.kur(); print('MALZEME guncellenen',ML.n,'atlanan',ML.a)
    for a in K.akt:
        if a.get_actor_label().startswith('KK_Kapi_'):
            for p in ('TestModu_KilitsizAc','bKilidiAcildi'):
                try: a.set_editor_property(p,True)
                except Exception as e: print('kapi',p,str(e)[:80]); break
    d=json.load(open(_k+'ev_isik.json',encoding='utf-8'))
    v=S.spawn_actor_from_class(u.PostProcessVolume,u.Vector(0,0,400)); s=u.PostProcessSettings(); s.import_text(d['ppv']); [(s.set_editor_property('override_'+q,True),s.set_editor_property(q,u.Vector4(x,x,x,1) if q.startswith('color') else x)) for q,x in getattr(K,'PPV',{}).items()]; v.set_editor_property('settings',s); v.set_editor_property('unbound',True); v.set_actor_label('KK_PostProcess')
    f=S.spawn_actor_from_class(u.ExponentialHeightFog,u.Vector(0,0,445)); c=f.get_component_by_class(u.ExponentialHeightFogComponent); q=d['fog'][1]
    for n,x in (('fog_density',q[1]),('fog_height_falloff',q[2]),('start_distance',q[3]),('enable_volumetric_fog',q[4])): c.set_editor_property(n,x)
    f.set_actor_label('KK_Sis')
    N,G_=yuru(K,.12); B=K.h['basla']; r=K.O[B]; cx,cy=(r[0]+r[2])/2,(r[1]+r[3])/2
    (i,j),g=min(((k,g) for k,g in G_ if N[k][g]==B),key=lambda n:abs((n[0][0]+.5)*.12-cx)+abs((n[0][1]+.5)*.12-cy))
    p=S.spawn_actor_from_class(u.PlayerStart,K.p((i+.5)*.12,(j+.5)*.12,g+100),u.Rotator(0,0,90)); p.set_actor_label('KK_Baslangic')
    print('YAPILDI',ad,'kayit',L.save_current_level() if kaydet else 'YOK','aktor',len(S.get_all_level_actors()),'sn',round(time.time()-t))
def bos_bellek():
    import ctypes
    class M(ctypes.Structure): _fields_=[('n',ctypes.c_ulong),('l',ctypes.c_ulong)]+[(k,ctypes.c_ulonglong) for k in ('tp','ap','tf','af','tv','av','ex')]
    m=M(); m.n=ctypes.sizeof(M); ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(m)); return m.af/2**30
def sirayla(L,kaydet=True,cek_=True):
    """L: harita adlari. Her adim ayri bir slate karesinde (motor tick'i DISINDA) calisir: MCP cagrisi icinde load_level cokertir (29.12)."""
    D=dict(Karakol='k_',Mezbaha='m_',YatiliOkul='o_',Otel='t_'); I=[]
    for ad in L:
        I+= [('yukle',ad),('kur',ad),('malzeme',ad)]
        if cek_: I+=[('cek',ad)]
    st={'i':0,'bek':0,'m':0}
    def adim(dt):
        if st['m']: return                                                         # kayit penceresi slate'i ic ice calistirir
        st['bek']+=1
        if st['bek']<25: return
        st['bek']=0
        if st['i']>=len(I): u.unregister_slate_post_tick_callback(globals()['_sr']); print('SIRA BITTI'); return
        t,ad=I[st['i']]; st['i']+=1; st['m']=1
        try:
            if t=='malzeme':
                if EL.bosalt(): st['i']-=1; st['bek']=20
                else: print('MALZEME kaydedildi')
                return
            u.SystemLibrary.execute_console_command(None,'TRANSACTION RESET'); u.SystemLibrary.collect_garbage(); b=bos_bellek(); print('BELLEK',t,ad,round(b,1))
            if b<6: raise Exception('bellek az, durdum')
            if t=='yukle':
                y='/Game/FirstPerson/Maps/'+ad
                if u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world().get_path_name().split('.')[0]!=y: globals().pop('KK',None); _B.clear(); import gc; gc.collect(); print('yuklendi',ad,u.get_editor_subsystem(u.LevelEditorSubsystem).load_level(y))
            elif t=='kur': yap(ad,True,kaydet)
            else: tum_cek(KK,D[ad])
        except Exception: print('SIRA HATA',t,ad,traceback.format_exc()[-1500:]); st['i']=len(I)
        finally: st['m']=0
    globals()['_sr']=u.register_slate_post_tick_callback(adim); print('sira',len(I))
