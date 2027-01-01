"""Editorde bahcenin oyundaki haline benzer onizleme goruntuleri alir (yerel sisler gizli, ince mavi sis).
Isler bitince editor ayarlarini geri verir; hicbir sey kaydetmez. Cikti: Saved/Screenshots/WindowsEditor."""
import unreal as u

sub = u.get_editor_subsystem(u.EditorActorSubsystem)
ues = u.get_editor_subsystem(u.UnrealEditorSubsystem)
les = u.get_editor_subsystem(u.LevelEditorSubsystem)
dunya = ues.get_editor_world()
GORUNUMLER = [((5440, 2080, 520), 180, -12), ((4350, 1950, 515), 178, 8), ((3330, 1700, 500), 150, 9),
              ((5250, 850, 760), 142, -9), ((4300, 2150, 520), 128, -6), ((2350, 2050, 500), 0, -2)]
def konsol(k):
    u.SystemLibrary.execute_console_command(dunya, k)


def hazirla(bahce):
    sis = [a for a in sub.get_all_level_actors() if a.get_actor_label() == "ExponentialHeightFog2"][0].component
    sis.set_fog_density(0.016 if bahce else 0.2)
    sis.set_fog_inscattering_color(u.LinearColor(0.006, 0.011, 0.024, 1) if bahce else u.LinearColor(0.05, 0.13, 0.065, 1))
    sis.set_volumetric_fog_extinction_scale(0.5 if bahce else 5.0)
    sis.set_volumetric_fog_albedo(u.Color(r=105, g=125, b=170, a=255) if bahce else u.Color(r=150, g=160, b=155, a=255))
    for a in sub.get_all_level_actors():
        if "LocalFog" in a.get_class().get_name():
            a.set_is_temporarily_hidden_in_editor(bahce)
            a.set_actor_hidden_in_game(bahce)
            for c in a.get_components_by_class(u.LocalFogVolumeComponent):
                c.set_visibility(not bahce)


durum = {"i": 0, "t": 0, "h": None}
les.editor_set_game_view(True)
hazirla(True)


def tik(dt):
    durum["t"] += 1
    i, t = durum["i"], durum["t"]
    if i >= len(GORUNUMLER):
        u.unregister_slate_post_tick_callback(durum["h"])
        hazirla(False)
        les.editor_set_game_view(False)
        print("ONIZLE BITTI")
        return
    if t == 1:
        yer, yaw, pitch = GORUNUMLER[i]
        if i == 5:
            hazirla(False)
        r = u.Rotator()
        r.yaw, r.pitch, r.roll = yaw, pitch, 0
        ues.set_level_viewport_camera_info(u.Vector(*yer), r)
        les.editor_invalidate_viewports()
    elif t == 30:
        konsol("HighResShot 1280x720")
    elif t < 30:
        les.editor_invalidate_viewports()
    elif t >= 55:
        durum["i"], durum["t"] = i + 1, 0


durum["h"] = u.register_slate_post_tick_callback(tik)
print('{"basladi":1}')
