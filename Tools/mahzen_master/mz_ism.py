import json, traceback, unreal as u
B=__import__('os').environ.get('MZ_ARA','.') + chr(92)
try:
    plan=json.load(open(B+'plan.json'))
    sub=u.get_editor_subsystem(u.EditorActorSubsystem)
    cls=u.EditorAssetLibrary.load_blueprint_class('/Game/Mahzen/BP_DuvarSupurgelik')
    ref=[x for x in sub.get_all_level_actors() if x.get_actor_label()=='DuvarSupurgelikSilme'][0]
    print('ref',ref.get_actor_location(),ref.get_actor_rotation(),ref.get_actor_scale3d())
    for x in list(sub.get_all_level_actors()):
        if x.get_actor_label() in ('DuvarSilmeTavan','DuvarPilaster','DuvarAplikBraket','DuvarZincirTutucu','DuvarZincir','DuvarKelepce','DuvarKancaRaf'):
            x.destroy_actor()
    TAS=u.load_asset('/Game/Mahzen/Materyal/MI_Mahzen_Duvar_Tas_A')
    CUBE=u.load_asset('/Engine/BasicShapes/Cube')
    def yap(ad, mesh, mat, items, kind):
        a=u.EditorLevelLibrary.spawn_actor_from_class(cls,u.Vector(0,0,0))
        a.set_actor_label(ad); a.set_folder_path('Mahzen/DuvarDetay')
        c=a.get_components_by_class(u.InstancedStaticMeshComponent)[0]
        c.set_static_mesh(mesh)
        for i in range(len(c.get_materials())):
            c.set_material(i, mat if mat else mesh.get_material(i))
        c.clear_instances()
        c.set_cast_shadow(False) if kind=='cube' else None
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        for it in items:
            c=a.get_components_by_class(u.InstancedStaticMeshComponent)[0]
            if kind=='cube':
                t=u.Transform(u.Vector(*it['c']),u.Rotator(0,0,0),u.Vector(it['s'][0]/100,it['s'][1]/100,it['s'][2]/100))
            else:
                p=it['p']; off=it.get('off',0.0)
                t=u.Transform(u.Vector(p[0]+it['n'][0]*off,p[1]+it['n'][1]*off,p[2]+it.get('dz',0.0)),u.Rotator(0,it['yaw'],0),u.Vector(1,1,1))
            c.add_instance(t,False)
        c=a.get_components_by_class(u.InstancedStaticMeshComponent)[0]
        print(ad,c.get_instance_count(),[m.get_name() if m else None for m in c.get_materials()][:3])
        return a
    M=lambda p:u.load_asset(p)
    yap('DuvarSilmeTavan',CUBE,TAS,plan['silme'],'cube')
    yap('DuvarPilaster',CUBE,TAS,plan['pilaster'],'cube')
    yap('DuvarAplikBraket',M('/Game/PolyHaven/Ev/industrial_wall_sconce/industrial_wall_sconce_2k/StaticMeshes/industrial_wall_sconce_2k'),None,plan['sconce'],'mesh')
    yap('DuvarZincirTutucu',M('/Game/Dungeon/Meshes/Props/SM_Dungeon_chain_holder'),None,plan['holder'],'mesh')
    yap('DuvarZincir',M('/Game/Dungeon/Meshes/Props/SM_Torture_Devices_Chains'),None,[dict(i,off=4.0,dz=-8.0) for i in plan['chain']],'mesh')
    yap('DuvarKelepce',M('/Game/Dungeon/Meshes/Props/SM_Dungeon_shackles_03'),None,plan['shackle'],'mesh')
    yap('DuvarKancaRaf',M('/Game/Fab/Wooden_hook_rack/wooden_hook_rack/StaticMeshes/wooden_hook_rack'),None,plan['hook'],'mesh')
except Exception:
    traceback.print_exc()
