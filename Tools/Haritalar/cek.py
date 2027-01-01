import unreal as u
def cek(ad,konum,hedef=None,rot=None,fov=80,w=960,h=540,poz=None):
    S=u.get_editor_subsystem(u.EditorActorSubsystem); W=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    r=rot or u.MathLibrary.find_look_at_rotation(konum,hedef)
    a=S.spawn_actor_from_class(u.SceneCapture2D,konum,r); a.set_actor_label('KK_Cek'); c=a.capture_component2d
    rt=u.RenderingLibrary.create_render_target2d(W,w,h,u.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
    c.set_editor_property('texture_target',rt); c.set_editor_property('capture_source',u.SceneCaptureSource.SCS_FINAL_COLOR_LDR); c.set_editor_property('fov_angle',fov)
    c.set_editor_property('capture_every_frame',False); c.set_editor_property('always_persist_rendering_state',True)
    if poz is not None:
        p=c.get_editor_property('post_process_settings')
        for n,v in (('override_auto_exposure_method',True),('auto_exposure_method',u.AutoExposureMethod.AEM_MANUAL),('override_auto_exposure_bias',True),('auto_exposure_bias',poz),('override_auto_exposure_apply_physical_camera_exposure',True),('auto_exposure_apply_physical_camera_exposure',False)): p.set_editor_property(n,v)
        c.set_editor_property('post_process_settings',p); c.set_editor_property('post_process_blend_weight',1.0)
    for i in range(6): c.capture_scene()
    u.RenderingLibrary.export_render_target(W,rt,u.SystemLibrary.get_project_directory()+'Saved/Karakol',ad+'.png')
    S.destroy_actor(a)
def oda_cek(KK,on,liste,w=560,h=315):
    """liste: (dosya, oda, (fx,fy) goz, (fx,fy) hedef)"""
    for ad,o,a,b in liste:
        r=KK.O[o]; z=Z[KK.K[o]]; q=lambda f,hh: KK.p(r[0]+(r[2]-r[0])*f[0],r[1]+(r[3]-r[1])*f[1],z+hh); cek(on+ad,q(a,165),q(b,90),fov=88,w=w,h=h)
