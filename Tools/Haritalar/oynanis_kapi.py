# PIE: kilitsiz kapilardan ve bodrumdan ust kata kizin yolu var mi; pano fotografi
import unreal as u
def kapi_yol(foto=None):
    g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); G=u.GameplayStatics; N=u.NavigationSystemV1
    P=lambda x,e=60: N.project_point_to_navigation(g,x,None,None,u.Vector(e,e,60))
    def yol(a,b):
        a,b=P(a),P(b); y=N.find_path_to_location_synchronously(g,a,b) if a and b else None
        return 'nokta yok' if y is None else 'KESIK' if y.is_partial() else 'tam'
    R={}
    for d in G.get_all_actors_of_class(g,u.Actor):
        if d.get_class().get_name().startswith('bp_kap'):
            c=d.get_actor_location()+d.get_actor_forward_vector()*52; rt=d.get_actor_right_vector(); R.setdefault((bool(d.get_editor_property('bKilidiAcildi')),yol(c+rt*-130,c+rt*130)),[]).append(d.get_actor_label()[8:])
    for k,v in R.items(): print('KAPIYOL kilitsiz' if k[0] else 'KAPIYOL kilitli',k[1],len(v),v if k[0] and k[1]!='tam' else '')
    z=next(c for c in G.get_all_actors_of_class(g,u.Character) if 'yurume' in c.get_class().get_name()).get_actor_location()-u.Vector(0,0,85)
    print('KAPIYOL kizdan',[(n,yol(z,q)) for n,q in (('Giris onu',u.Vector(1350,980,656)),('K Orta',u.Vector(2900,1810,656)),('K Ara',u.Vector(1870,2400,656)),('Bekleme',u.Vector(500,400,656)),('K Inis',u.Vector(3400,2400,656)))])
    if foto:
        G.get_player_pawn(g,0).set_actor_location(u.Vector(1330,1425,745),False,True); G.get_player_controller(g,0).set_control_rotation(u.Rotator(0,0,86)); st=[0]
        def f(dt):
            st[0]+=1
            if st[0]>45: u.unregister_slate_post_tick_callback(globals()['_kf']); u.SystemLibrary.execute_console_command(g,'HighResShot 1280x720 filename="'+u.SystemLibrary.get_project_directory()+'Saved/Karakol/oyun/'+foto+'.png"')
        globals()['_kf']=u.register_slate_post_tick_callback(f)
