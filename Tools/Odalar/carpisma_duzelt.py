"""25.12: gizlenen eski mobilya oyunda gorunmez engel oluyordu (StaticMeshComponent 'varsayilan carpisma' oyun basinda kapatmayi siliyor). Profil kalici NoCollision yapilir.
Banyo perdeleri ve gizli ceset: yalniz oyuncu/kiz icinden gecer (IgnoreOnlyPawn). Once: Saved/carpisma_once.json. Tekrar calistirilabilir; kaydetmez."""
import unreal as u, json, os, traceback
_p=u.SystemLibrary.get_project_directory(); R=[]; O={}
BILEREK=('Merdiven_Rampa','DM_Sinir','Asansor')      # bilerek gorunmez / C++ yonetir
try:
    for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
        l=a.get_actor_label()
        if isinstance(a,u.Pawn) or l.startswith(BILEREK): continue
        for c in a.get_components_by_class(u.StaticMeshComponent):
            m=c.static_mesh
            if not m: continue
            o,e,_=u.SystemLibrary.get_component_bounds(c)
            if not(-250<o.x<2700 and 450<o.y<4400 and 330<o.z<900): continue
            pr=str(c.get_collision_profile_name()); q='NO_COLL' in str(c.get_collision_enabled()); h=a.get_editor_property('hidden') or not c.get_editor_property('visible')
            if l.startswith('low_poly_dead_body') and h or m.get_name()=='retro_patterned_curtain': y='IgnoreOnlyPawn'
            elif isinstance(a,u.StaticMeshActor) and (h or q): y='NoCollision'
            else: continue
            if pr==y: continue
            O.setdefault(l,pr); a.modify(); c.modify(); c.set_collision_profile_name(y); R.append((l,pr,y))
    f=_p+'Saved/carpisma_once.json'
    if not os.path.exists(f): json.dump(O,open(f,'w',encoding='utf-8'),ensure_ascii=False,indent=0)
    print('duzeltilen',len(R)); print([r[0] for r in R if not r[0].startswith('Dekor_Kutuphane_Kitap')])
except Exception: print(traceback.format_exc())
