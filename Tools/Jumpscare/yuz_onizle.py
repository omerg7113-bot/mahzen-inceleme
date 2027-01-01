"""Editorde (PIE gerekmez) kizin yuzunu farkli morph kombinasyonlariyla cekip PNG'ye yazar.
MCP execute_python icinde: exec(open(yol).read()); onizle(kombinasyonlar, cikti_klasoru, kaynak)
kaynak: 'baz' = BaseColor (isiktan bagimsiz, sekil kontrolu), 'son' = SceneColor.
Gecici aktorler cekimden sonra silinir.
"""
import unreal as u

MESH = '/Game/ZombieFemale/Asset/Meshes/ZombieFemale_NurseOutfit'


def onizle(kombinasyonlar, klasor, kaynak='baz', mesafe=38.0, yon=1.0, boyut=512, gozmat=None):
    es = u.get_editor_subsystem(u.EditorActorSubsystem)
    dunya = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    P = u.Vector(0, 0, -20000)
    a = es.spawn_actor_from_class(u.SkeletalMeshActor, P, u.Rotator(0, 0, 0))
    kam = None
    try:
        sk = a.skeletal_mesh_component
        sk.set_skeletal_mesh_asset(u.load_asset(MESH))
        if gozmat:
            m = u.load_asset(gozmat)
            for slot in ('EyeballRight', 'EyeballLeft'):
                i = sk.get_material_index(slot)
                if i >= 0:
                    sk.set_material(i, m)
        bas = sk.get_socket_location('head')
        yuz = bas + u.Vector(0, 0, 9)
        kp = yuz + u.Vector(0, mesafe * yon, 0)
        kam = es.spawn_actor_from_class(u.SceneCapture2D, kp, u.Rotator(0, 0, -90 if yon > 0 else 90))
        cc = kam.capture_component2d
        rt = u.RenderingLibrary.create_render_target2d(dunya, boyut, boyut, u.TextureRenderTargetFormat.RTF_RGBA8)
        cc.set_editor_property('texture_target', rt)
        cc.set_editor_property('fov_angle', 50.0)
        cc.set_editor_property('capture_source', u.SceneCaptureSource.SCS_BASE_COLOR if kaynak == 'baz' else u.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
        cc.set_editor_property('capture_every_frame', False)
        cc.set_editor_property('primitive_render_mode', u.SceneCapturePrimitiveRenderMode.PRM_USE_SHOW_ONLY_LIST)
        cc.show_only_actor_components(a)
        yazilan = []
        for ad, morphs in kombinasyonlar:
            sk.clear_morph_targets()
            for k, v in morphs.items():
                sk.set_morph_target(k, v)
            cc.capture_scene()
            cc.capture_scene()
            u.RenderingLibrary.export_render_target(dunya, rt, klasor, ad)
            yazilan.append(ad)
        return yazilan, bas
    finally:
        if kam:
            kam.destroy_actor()
        a.destroy_actor()
