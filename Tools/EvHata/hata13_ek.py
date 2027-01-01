"""hata13_25_12.py'nin devami: hali degisimi, bati koridoru sonu isigi, mutfak notu, pencere tonu."""
import unreal as u
src = open(u.SystemLibrary.get_project_directory().replace(chr(92), '/') + 'Tools/EvHata/hata13_25_12.py', encoding='utf-8').read().split('\ntry:\n    if u.get_editor')[0]
exec(src)
def gorunur(a, v):
    if not a: return
    a.modify(); c = a.static_mesh_component; c.modify(); a.set_actor_hidden_in_game(not v); c.set_visibility(v)
    c.set_collision_enabled(u.CollisionEnabled.QUERY_AND_PHYSICS if v else u.CollisionEnabled.NO_COLLISION); RAP.append('%s gorunur=%s' % (a.get_actor_label(), v))
try:
    if u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(): raise RuntimeError('PIE ACIK')
    with u.ScopedEditorTransaction('Ev hata ek'):
        gorunur(bul('Dekor_HaliYeni_Cocuk_2'), True); gorunur(bul('theappxr_Tappeto1_NODRACO_standard2'), False)
        t = u.load_asset('/Game/Mahzen/DisMekan/Materyal/MI_Trim'); t.modify(); MEL.set_material_instance_vector_parameter_value(t, 'Ton', u.LinearColor(0.5, 0.48, 0.44, 1)); MEL.update_material_instance(t); u.EditorAssetLibrary.save_loaded_asset(t, False)
        d = demir(); fener = bul('Dk_Mahzen_TavanDekor_asili_fener_106_2').static_mesh_component.static_mesh
        alev = [a.static_mesh_component.static_mesh for a in hepsi() if isinstance(a, u.StaticMeshActor) and a.static_mesh_component.static_mesh and a.static_mesh_component.static_mesh.get_name() == 'vintage_oil_lamp_flame'][0]
        for k, tavan in (('K1', 591.5), ('K2', 874.0)):
            z = tavan - 50.0
            yeni('EvD_BatiFener_' + k, fener, (605, 4250, z), (1.3, 1.3, 1.3), carp=False)
            yeni('EvD_BatiAski_' + k, '/Engine/BasicShapes/Cylinder', (605, 4250, tavan-5.5), (0.012, 0.012, 0.13), d, False)
            f = yeni('EvD_BatiAlev_' + k, alev, (605, 4250, z+12), carp=False); o, e = f.get_actor_bounds(False); f.add_actor_world_offset(V(605-o.x, 4250-o.y, z+15-o.z), False, True)
            ad = 'EvD_BatiIsik_' + k
            for a in hepsi():
                if a.get_actor_label() == ad: S.destroy_actor(a)
            i = S.spawn_actor_from_class(u.PointLight, V(605, 4250, z+15), R()); i.set_actor_label(ad); i.set_folder_path('EvDuzeltme'); i.tags = ['ElektrikDisi']
            c = i.point_light_component; c.set_mobility(u.ComponentMobility.MOVABLE); c.set_editor_property('intensity_units', u.LightUnits.CANDELAS)
            c.set_intensity(150.0); c.set_attenuation_radius(560.0); c.set_light_color(u.LinearColor(1.0, 0.205, 0.026, 1)); c.set_cast_shadows(False); c.set_editor_property('max_draw_distance', 4500.0); c.set_editor_property('max_distance_fade_range', 400.0)
            RAP.append('isik ' + k)
        n = [a for a in hepsi() if a.get_actor_label() == 'Not_06_MutfakKagidi'][0]
        ada = [(a.get_actor_label(), [round(x) for x in (b[0].x-b[1].x, b[0].x+b[1].x, b[0].y-b[1].y, b[0].y+b[1].y, b[0].z-b[1].z, b[0].z+b[1].z)]) for a in hepsi() if a.get_class().get_name() != 'DisMekanYonetici' for b in [a.get_actor_bounds(False)] if 90 < b[0].x < 215 and 3640 < b[0].y < 3880 and 380 < b[0].z < 470]
        RAP.append(str(ada))
except Exception: RAP.append(traceback.format_exc())
print(json.dumps({'rapor': RAP}, ensure_ascii=False))
