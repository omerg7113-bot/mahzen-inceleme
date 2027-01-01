"""Sahnedeki mutfak modullerine ayri kapak/cekmece parca aktorleri ekler (17.11). Editor ACIKKEN MCP'den calistir:
  exec(open(r'<bu dosya>', encoding='utf-8').read())
Modullerin govde mesh'i artik kapaksiz; parcalar ayni transformla yerlesir.
"""
import traceback
import unreal as u

MATERYAL = {
    "Ahsap": "/Game/AmbientCG/Wood066/MI_Wood066",
    "Metal": "/Game/AmbientCG/Metal021/MI_Metal021",
    "Koyu": "/Game/AmbientCG/Tiles138/MI_Tiles138",
}
PARCALAR = {
    "K_AltKapi60": ["K_AltKapi60_door_01"],
    "K_AltKapi40": ["K_AltKapi40_door_01"],
    "K_AltKapi90": ["K_AltKapi90_door_01", "K_AltKapi90_door_02"],
    "K_AltEvye90": ["K_AltEvye90_door_01", "K_AltEvye90_door_02"],
    "K_AltCekmece60": ["K_AltCekmece60_drawer_%02d" % i for i in range(1, 6)],
    "K_UstKapi60": ["K_UstKapi60_door_01"],
    "K_UstKapi90": ["K_UstKapi90_door_01", "K_UstKapi90_door_02"],
}


def mat_ata(bilesen, sm):
    for i, slot in enumerate(sm.static_materials):
        bilesen.set_material(i, u.load_asset(MATERYAL.get(str(slot.material_slot_name), MATERYAL["Ahsap"])))


try:
    s = u.get_editor_subsystem(u.EditorActorSubsystem)
    moduller = []
    for a in s.get_all_level_actors():
        if isinstance(a, u.StaticMeshActor) and a.static_mesh_component.static_mesh:
            n = a.static_mesh_component.static_mesh.get_name()
            if n in PARCALAR:
                moduller.append((a, n))
    # idempotent: onceki calismanin parcalarini temizle
    var = [a for a in s.get_all_level_actors() if isinstance(a, u.StaticMeshActor)
           and a.static_mesh_component.static_mesh
           and ("_door_" in a.static_mesh_component.static_mesh.get_name() or "_drawer_" in a.static_mesh_component.static_mesh.get_name())
           and a.static_mesh_component.static_mesh.get_name().startswith("K_")]
    for a in var:
        s.destroy_actor(a)
    print("SAHNE: %d modul, %d eski parca silindi" % (len(moduller), len(var)))

    eklenen = 0
    for a, n in moduller:
        sm = a.static_mesh_component.static_mesh
        a.modify()
        mat_ata(a.static_mesh_component, sm)
        konum, donus, olcek = a.get_actor_location(), a.get_actor_rotation(), a.get_actor_scale3d()
        for pn in PARCALAR[n]:
            psm = u.load_asset("/Game/MutfakKit/" + pn)
            p = s.spawn_actor_from_class(u.StaticMeshActor, konum, donus)
            p.set_actor_scale3d(olcek)
            p.static_mesh_component.set_static_mesh(psm)
            p.static_mesh_component.set_mobility(u.ComponentMobility.STATIC)
            mat_ata(p.static_mesh_component, psm)
            p.set_actor_label("%s_%s" % (a.get_actor_label(), pn[len(n) + 1:]))
            try:
                p.set_folder_path(a.get_folder_path())
            except Exception:
                pass
            try:
                p.set_editor_property("is_spatially_loaded", a.get_editor_property("is_spatially_loaded"))
            except Exception:
                pass
            p.modify()
            eklenen += 1
    print("SAHNE: %d parca eklendi" % eklenen)
    u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    print("SAHNE: kaydedildi")
except Exception:
    traceback.print_exc()
