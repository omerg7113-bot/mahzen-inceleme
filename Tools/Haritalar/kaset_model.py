# PIE icinde aday modelleri yan yana cizer (kaset sahnesi icin model secimi). Haritaya dokunmaz.
import unreal as u
g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
L=['/Game/ZombieFemale/Asset/Meshes/ZombieFemale_NurseOutfit','/Game/KizIyi/SK_KizTripoIyi','/Game/KizInsan/SK_Kiz_Insan','/Game/KizMH/Ghost/Test90/SK_Kiz90W','/Game/yurume','/Game/FreeKillerDoll/Giyimli/SKM_KillerDollGiyimli','/Game/BebekAnim/Cursed/SKM_CursedDoll','/Game/MetaHumans/MH_Kiz/Body/SKM_MH_Kiz_BodyMesh']
def sp(c,loc,rot=None):
    # PIE dunyasina Python dogrudan aktor koyamiyor: konsolun summon komutu kullanilir
    k=c.static_class(); eski=set(u.GameplayStatics.get_all_actors_of_class(g,k)); u.SystemLibrary.execute_console_command(g,'summon '+k.get_path_name(),u.GameplayStatics.get_player_controller(g,0))
    a=[x for x in u.GameplayStatics.get_all_actors_of_class(g,k) if x not in eski][0]; a.root_component.set_mobility(u.ComponentMobility.MOVABLE); a.set_actor_location_and_rotation(loc,rot or u.Rotator(),False,True); return a
for i,p in enumerate(L):
    m=u.load_asset(p); a=sp(u.SkeletalMeshActor,u.Vector(i*150,0,6000)); c=a.skeletal_mesh_component; c.set_mobility(u.ComponentMobility.MOVABLE); c.set_skeletal_mesh_asset(m)
    b=m.get_bounds(); print(p.split('/')[-1],[round(x) for x in (b.box_extent.x*2,b.box_extent.y*2,b.box_extent.z*2)],'anim iskelet',m.skeleton.get_name(),[str(c.get_bone_name(k)) for k in range(min(c.get_num_bones(),60))])
rt=u.RenderingLibrary.create_render_target2d(g,1800,420,u.TextureRenderTargetFormat.RTF_RGBA8)
s=sp(u.SceneCapture2D,u.Vector(525,1500,6095),u.Rotator(0,0,-90)); k=s.capture_component2d
k.set_editor_property('capture_source',u.SceneCaptureSource.SCS_BASE_COLOR); k.set_editor_property('texture_target',rt); k.set_editor_property('fov_angle',46)
k.set_editor_property('capture_every_frame',True)
import builtins; builtins.kaset_rt=rt
