import json, traceback, unreal as u
B=__import__('os').environ.get('MZ_ARA','.') + chr(92)
try:
    sel=json.load(open(B+'decal_plan.json'))
    D='/Game/Mahzen/Materyal/MI_Mahzen_Decal_'
    MAT={'catlak':D+'Catlak','leke':'/Game/Mahzen/Materials/MI_Duvar_Leke','yosun':D+'Yosun','tuz':D+'Tuz','tamirat':D+'Tamirat','siva':D+'Siva','kazima':D+'Kazima'}
    mats={k:u.load_asset(v) for k,v in MAT.items()}
    for i in range(S0,min(S1,len(sel))):
        c=sel[i]
        a=u.EditorLevelLibrary.spawn_actor_from_class(u.DecalActor,u.Vector(*c['p']),u.Rotator(0,c['yaw'],c['roll']))
        a.set_actor_label('DuvMz_%s_%03d'%(c['tp'],i)); a.set_folder_path('Mahzen/DuvarDecal')
        d=a.decal
        d.set_decal_material(mats[c['tp']])
        d.set_editor_property('decal_size',u.Vector(5,c['sy'],c['sz']))
        d.set_editor_property('fade_screen_size',c['fade'])
    print('spawn',S0,min(S1,len(sel)))
except Exception:
    traceback.print_exc()
