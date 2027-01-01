"""Acik oyunda fener adayi dener (kaydetmez). A={Ayar adi: deger}, CV={cvar: deger}"""
import unreal as u
g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); P=u.GameplayStatics.get_player_pawn(g,0)
D=u.get_default_object(u.load_class(None,'/Script/MyProject2.MahzenFenerAyar'))
for k,v in A.items(): D.set_editor_property(k,v)
for k,v in CV.items(): u.SystemLibrary.execute_console_command(g,'%s %s'%(k,v))
for c in P.get_components_by_class(u.SpotLightComponent):
    if c.get_name()=='QuantumSpotLight':
        c.set_outer_cone_angle(D.get_editor_property('DisKoni')); c.set_inner_cone_angle(D.get_editor_property('IcKoni')); c.set_source_radius(D.get_editor_property('KaynakYaricap')); c.set_specular_scale(D.get_editor_property('YansimaOlcegi')); c.set_volumetric_scattering_intensity(D.get_editor_property('SisIsigi'))
    print(c.get_name(),round(c.intensity),c.inner_cone_angle,c.outer_cone_angle,c.is_visible())
