"""Editor karesi: iki kapinin iki yuzu + yakin kilit"""
import unreal as u
CEK=[]
for i,ad in enumerate(('bp_kapı6','bp_kapı15')):
    a=[x for x in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors() if x.get_actor_label()==ad][0]
    t=[x for x in a.get_components_by_class(u.StaticMeshComponent) if x.get_name()=='kapımodeli'][0].get_world_transform(); n=a.get_actor_right_vector(); b=t.transform_location(u.Vector(114,5,275)); k=t.transform_location(u.Vector(180,5,265))
    for s in (1,-1): CEK.append(('kapi%d%s'%(i,'a' if s>0 else 'b'),(b.x+n.x*s*210,b.y+n.y*s*210,b.z+20),(b.x,b.y,b.z)))
    CEK.append(('kapi%dc'%i,(k.x+n.x*70,k.y+n.y*70,k.z+22),(k.x,k.y,k.z)))
CD=globals().get('CD',4500.0)
exec(open(u.SystemLibrary.get_project_directory()+'Tools/Odalar/ic_cek.py',encoding='utf-8').read())
