# PIE icinde: kapi boslugunun icine giren susleri (carpismasiz olsa da) yazar
import unreal as u
def bosluk():
    g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); A=u.GameplayStatics.get_all_actors_of_class(g,u.Actor); D=[]; R=[]
    for a in A:
        if a.get_class().get_name().startswith('bp_kap'):
            m=[c for c in a.get_components_by_class(u.StaticMeshComponent) if c.get_name().startswith('kap')][0]
            if not a.get_editor_property('bAcik'): o,e,_=u.SystemLibrary.get_component_bounds(m); D.append((o,e))
    n=0
    for a in A:
        if not isinstance(a,u.StaticMeshActor): continue
        l=a.get_actor_label()
        if any(s in l for s in ('Duvar','Cerceve','Zemin','Tavan','Doseme','Supurge')): continue
        n+=1; o,e=a.get_actor_bounds(False)
        for p,q in D:
            x=q.x<q.y; hx,hy=(14,q.y-6) if x else (q.x-6,14)
            if abs(o.x-p.x)<e.x+hx and abs(o.y-p.y)<e.y+hy and o.z-e.z<p.z+q.z-8 and o.z+e.z>p.z-q.z+8: R.append((l,[round(v) for v in (o.x,o.y,o.z,e.x,e.y,e.z)]))
    print('OYUNBOSLUK',g.get_name(),'kapi',len(D),'bakilan',n,'icinde',R)
