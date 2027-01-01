"""ODA='1salon': yeni mobilya cakismalari, anahtar/kasa noktasi bosluklari, nav yolu. HEDEF=[(ad,(x,y))], BAS=(x,y)."""
import unreal as u, json, traceback
try:
    s=u.get_editor_subsystem(u.EditorActorSubsystem); w=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world(); L=s.get_all_level_actors(); T=u.SystemLibrary; Z=351 if ODA[0]=='1' else 643
    Q=[u.ObjectTypeQuery.OBJECT_TYPE_QUERY1,u.ObjectTypeQuery.OBJECT_TYPE_QUERY2]; on='Oda%s_%sM_'%(ODA[0],ODA[1:].capitalize()); R=[]
    for a in L:
        if a.get_actor_label().startswith(on) and 'Hali' not in a.get_actor_label():
            o,e=a.get_actor_bounds(False); h=T.box_overlap_actors(w,o,u.Vector(max(e.x-5,1),max(e.y-5,1),max(e.z-6,1)),Q,None,[a]) or []
            h=[x.get_actor_label() for x in h if 'Hali' not in x.get_actor_label() and x.get_actor_label().rsplit('_',1)[0]!=a.get_actor_label().rsplit('_',1)[0]]
            if h: R.append([a.get_actor_label()[len(on):],h[:5]])
    N=u.NavigationSystemV1; b=u.Vector(BAS[0],BAS[1],Z+1); K=[]; Y=[]
    def yol(x,y):
        p=N.find_path_to_location_synchronously(w,b,u.Vector(x,y,Z+1)); e=p.path_points[-1] if p and p.path_points else None; return round(((e.x-x)**2+(e.y-y)**2)**.5) if e else 9999
    for t in L:
        l=t.get_actor_label(); p=t.get_actor_location()
        if isinstance(t,u.TargetPoint) and l.startswith(('AnahtarNoktasi','KasaNoktasi')) and X[0]<p.x<X[1] and X[2]<p.y<X[3] and abs(p.z-Z)<60:
            h=[x.get_actor_label() for x in (T.capsule_overlap_actors(w,u.Vector(p.x,p.y,Z+92),34.0,85.0,Q,None,[]) or [])]; d=yol(p.x,p.y)
            if d>110 or any(x.startswith(on) for x in h): K.append([l,d,h])
    for ad,(x,y) in HEDEF: Y.append([ad,yol(x,y)])
    print(json.dumps({'cakisma':R,'sorunlu_nokta':K,'yol':Y},ensure_ascii=False))
except Exception: print(traceback.format_exc())
