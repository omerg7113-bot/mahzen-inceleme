"""Editorde butun odalar: oda icinden kapilara ve anahtar/kasa noktalarina yol. Degisiklikten ~15 sn sonra calistir."""
import unreal as u, json, traceback
try:
    exec(open(u.SystemLibrary.get_project_directory()+'Tools/Odalar/mobilya_plan.py',encoding='utf-8').read())
    w=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world(); N=u.NavigationSystemV1; T=[(t.get_actor_label(),t.get_actor_location()) for t in u.GameplayStatics.get_all_actors_of_class(w,u.TargetPoint)]; R={}; n=0
    for kt,z in (('1',352),('2',644)):
        for o,((x0,y0,x1,y1),kp) in IC.items():
            kp=[(x,(2520 if kt=='1' else 2603) if y=='K' else y) for x,y in kp]; b=u.Vector(kp[0][0],kp[0][1],z)
            for ad,x,y,tol in [('KAPI%d'%i,x,y,60) for i,(x,y) in enumerate(kp[1:])]+[(l[-9:],p.x,p.y,110) for l,p in T if l.startswith(('AnahtarNoktasi','KasaNoktasi')) and x0<p.x<x1 and y0<p.y<y1 and abs(p.z-z)<60]:
                q=N.find_path_to_location_synchronously(w,b,u.Vector(x,y,z)); e=q.path_points[-1] if q and q.path_points else None; d=round(((e.x-x)**2+(e.y-y)**2)**.5) if e else 9999; n+=1
                if d>tol: R.setdefault(kt+o,[]).append([ad,round(x),round(y),d])
    print(json.dumps({'insa':N.is_navigation_being_built(w),'hedef':n,'sorun':R},ensure_ascii=False))
except Exception: print(traceback.format_exc())
