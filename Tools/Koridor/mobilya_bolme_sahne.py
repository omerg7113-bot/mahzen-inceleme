"""Bolunmus mobilya parcalarini sahnedeki orijinal aktorlere uygular (17.11). Editor ACIKKEN MCP'den:
  exec(open(r'<bu dosya>', encoding='utf-8').read())
Her orijinal aktor: mesh -> <ad>_Govde (materyaller korunur), ayni transformla parca aktorleri eklenir.
Yedek: Saved/MobilyaBolme_yedek.json (eski mesh yollari; geri almak icin mesh'i eskisine ver, parca aktorlerini sil).
"""
import json
import traceback
import unreal as u

ASSETLER = {
    "tv_stand": {"orijinal": "/Game/Fab/TV_stand_02_game_ready_asset/tv_stand/StaticMeshes/tv_stand",
                 "parcalar": ["tv_stand_door_01", "tv_stand_door_02"]},
    "rustic_desk": {"orijinal": "/Game/Fab/Rustic_Wooden_Desk_with_Drawers/rustic_desk_with_drawers/StaticMeshes/rustic_desk_with_drawers",
                    "parcalar": ["rustic_desk_drawer_%02d" % i for i in range(1, 4)]},
    "antique_desk": {"orijinal": "/Game/Fab/Antique_Desk/antique_desk/StaticMeshes/antique_desk",
                     "parcalar": ["antique_desk_drawer_%02d" % i for i in range(1, 10)]},
    "nightstand": {"orijinal": "/Game/PolyHaven/Ev/ClassicNightstand_01/ClassicNightstand_01_2k/StaticMeshes/ClassicNightstand_01_2k",
                   "parcalar": ["nightstand_drawer_01", "nightstand_drawer_02"]},
    "banyo": {"orijinal": "/Game/Fab/Bathroom_sink_and_cabinet/scene/StaticMeshes/scene",
              "parcalar": ["banyo_door_01", "banyo_door_02"]},
}
ASSETLER["dressing"] = {"orijinal": "/Game/Fab/Dressing_Table/fbx/StaticMeshes/fbx",
                        "parcalar": ["dressing_drawer_01", "dressing_drawer_02"]}
# Yalniz secili aileleri isle: exec oncesi SADECE = {"dressing"} tanimla (aksi halde hepsi; eski aileler zaten Govde'ye gecmis olur)
if globals().get("SADECE"):
    ASSETLER = {k: v for k, v in ASSETLER.items() if k in SADECE}
HEDEF = "/Game/MobilyaBolme/"
YEDEK = u.SystemLibrary.get_project_directory() + "Saved/MobilyaBolme_yedek.json"

try:
    s = u.get_editor_subsystem(u.EditorActorSubsystem)
    tum = s.get_all_level_actors()
    yedek = []
    # onceki calisma parca aktorlerini temizle (idempotent)
    ad_oneki = tuple(k + "_" for k in ASSETLER)   # (ASSETLER yukarida SADECE ile daraltilmis olabilir)
    for a in tum:
        if isinstance(a, u.StaticMeshActor) and a.static_mesh_component.static_mesh:
            n = a.static_mesh_component.static_mesh.get_name()
            if n.startswith(ad_oneki) and ("_door_" in n or "_drawer_" in n):
                s.destroy_actor(a)
    tum = s.get_all_level_actors()
    toplam = 0
    for ad, v in ASSETLER.items():
        orj = u.load_asset(v["orijinal"])
        govde = u.load_asset(HEDEF + ad + "_Govde")
        if not orj or not govde:
            print("SAHNE: eksik asset", ad)
            continue
        hedefler = [a for a in tum if isinstance(a, u.StaticMeshActor) and a.static_mesh_component.static_mesh
                    and a.static_mesh_component.static_mesh.get_path_name().split(".")[0] == v["orijinal"]]
        for a in hedefler:
            c = a.static_mesh_component
            a.modify()
            mats = [c.get_material(i) for i in range(c.get_num_materials())]
            yedek.append({"etiket": a.get_actor_label(), "ad": a.get_name(), "mesh": v["orijinal"]})
            c.set_static_mesh(govde)
            for i, slot in enumerate(govde.static_materials):
                if slot.material_interface:
                    c.set_material(i, slot.material_interface)
            konum, donus, olcek = a.get_actor_location(), a.get_actor_rotation(), a.get_actor_scale3d()
            for pn in v["parcalar"]:
                psm = u.load_asset(HEDEF + pn)
                p = s.spawn_actor_from_class(u.StaticMeshActor, konum, donus)
                p.set_actor_scale3d(olcek)
                p.static_mesh_component.set_static_mesh(psm)
                p.static_mesh_component.set_mobility(u.ComponentMobility.STATIC)
                for i, slot in enumerate(psm.static_materials):
                    if slot.material_interface:
                        p.static_mesh_component.set_material(i, slot.material_interface)
                p.set_actor_label("%s_%s" % (a.get_actor_label(), pn[len(ad) + 1:]))
                try:
                    p.set_folder_path(a.get_folder_path())
                    p.set_editor_property("is_spatially_loaded", a.get_editor_property("is_spatially_loaded"))
                except Exception:
                    pass
                p.modify()
                toplam += 1
        print("SAHNE: %s -> %d aktor" % (ad, len(hedefler)))
    json.dump(yedek, open(YEDEK, "w", encoding="utf-8"), indent=1)
    print("SAHNE: %d parca aktoru eklendi" % toplam)
    u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    print("SAHNE: kaydedildi")
except Exception:
    traceback.print_exc()
