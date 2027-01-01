"""Editor icinde, oyun acmadan oda karesi. CEK=[(ad,(x,y,z),(hedef))]. Gecici isik+kamera eklenir, hemen kaldirilir; kaydetmez."""
import unreal as u, json, traceback, os
_r=[]; _t=[]
try:
    S_=u.get_editor_subsystem(u.EditorActorSubsystem); W_=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    D_=u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())+'Zemin24/ic/'; os.makedirs(D_,exist_ok=True)
    rt=u.RenderingLibrary.create_render_target2d(W_,960,540,u.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
    for ad,p,h in CEK:
        p,h=u.Vector(*p),u.Vector(*h); r=u.MathLibrary.find_look_at_rotation(p,h)
        a=S_.spawn_actor_from_class(u.SceneCapture2D,p,r,True); l=S_.spawn_actor_from_class(u.SpotLight,p,r,True); _t+=[a,l]
        c=l.get_component_by_class(u.SpotLightComponent); c.set_mobility(u.ComponentMobility.MOVABLE); c.set_editor_property('intensity_units',u.LightUnits.CANDELAS); c.set_editor_property('intensity',globals().get('CD',9000.0)); c.set_editor_property('outer_cone_angle',55.0); c.set_editor_property('inner_cone_angle',10.0); c.set_editor_property('attenuation_radius',1600.0)
        k=a.get_component_by_class(u.SceneCaptureComponent2D); k.set_editor_property('texture_target',rt); k.set_editor_property('capture_source',u.SceneCaptureSource.SCS_FINAL_COLOR_LDR); k.set_editor_property('fov_angle',85.0); k.set_editor_property('capture_every_frame',False); k.set_editor_property('capture_on_movement',False); k.set_editor_property('always_persist_rendering_state',True)
        for _ in range(6): k.capture_scene()
        u.RenderingLibrary.export_render_target(W_,rt,D_,ad+'.png'); S_.destroy_actor(a); S_.destroy_actor(l); _t=[]; _r.append(ad)
except Exception: _r.append(traceback.format_exc())
for a in _t:
    try: S_.destroy_actor(a)
    except Exception: pass
print(json.dumps(_r,ensure_ascii=False))
