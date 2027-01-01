"""Duvar cizgilerinin iki yuzune supurgelik (14x2) + tavan alti silme (9x3) uretir; kapi acikliklarinda supurgelik durur.
Girdi: Saved/DuvarYedek_20_11/cizgiler_kose.json.  exec(open(YOL,encoding='utf-8').read()); silme_hepsi()"""
import unreal as u, json, traceback

PROJE = u.SystemLibrary.get_project_directory()
KLASOR = "/Game/Mahzen/DuvarKroki"
EAS = u.get_editor_subsystem(u.EditorActorSubsystem)
ZEMIN = {1: 351.0, 2: 643.0}
TAVAN_ALT = {1: 591.9, 2: 874.0}
SB_H, SB_P = 14.0, 2.0
KR_H, KR_P = 9.0, 3.0


def parcalar(R):
    """supurgelik icin kesintisiz aralik listesi (aciklik haric), tavan silmesi icin tam aralik"""
    sb = []
    for a0, a1 in R["ar"]:
        op = sorted([(o0, o1) for o0, o1, oz in R["ac"] if a0 - 5 <= (o0 + o1) / 2 <= a1 + 5])
        cur = a0
        for o0, o1 in op:
            if o0 - cur > 1.0:
                sb.append((cur, o0))
            cur = o1
        if a1 - cur > 1.0:
            sb.append((cur, a1))
    return sb, [tuple(x) for x in R["ar"]]


def uret(R, mat):
    dm = u.DynamicMesh()
    op = u.GeometryScriptPrimitiveOptions()
    kat, yon, pl, T = R["kat"], R["yon"], R["pl"], R["T"]
    sbl, krl = parcalar(R)

    def kutu(a0, a1, off, kal, z0, h):
        la = a1 - a0
        mid = (a0 + a1) / 2.0
        zc = z0 + h / 2.0
        if yon == "X":
            loc = u.Vector(mid, pl + off, zc)
            dx, dy = la, kal
        else:
            loc = u.Vector(pl + off, mid, zc)
            dx, dy = kal, la
        u.GeometryScript_Primitives.append_box(dm, op, u.Transform(loc), dx, dy, h, 0, 0, 0, u.GeometryScriptPrimitiveOriginMode.CENTER)
    for sgn in (1, -1):
        for a0, a1 in sbl:
            kutu(a0, a1, sgn * (T / 2 + SB_P / 2), SB_P, ZEMIN[kat], SB_H)
        for a0, a1 in krl:
            kutu(a0, a1, sgn * (T / 2 + KR_P / 2), KR_P, TAVAN_ALT[kat] - KR_H, KR_H)
    return dm


def silme_hepsi(mat_yolu="/Game/AmbientCG/Wood066/MI_Wood066"):
    mat = u.load_asset(mat_yolu)
    d = json.load(open(PROJE + "Saved/DuvarYedek_20_11/cizgiler_kose.json"))
    u.EditorAssetLibrary.make_directory(KLASOR)
    sayi = 0
    for k, R in d.items():
        R["ar"] = [list(x) for x in R["ar"]]
        R["ac"] = [tuple(x) for x in R["ac"]]
        ad = "SM_KrokiSilme_K%d_%s%d_T%d" % (R["kat"], R["yon"], round(R["pl"]), int(R["T"]))
        dm = uret(R, mat)
        u.GeometryScript_UVs.set_mesh_u_vs_from_box_projection(dm, 0, u.Transform(scale=u.Vector(70, 70, 70)), u.GeometryScriptMeshSelection(), 2)
        u.GeometryScript_Normals.set_per_face_normals(dm)
        yol = KLASOR + "/" + ad
        if u.EditorAssetLibrary.does_asset_exist(yol):
            u.EditorAssetLibrary.delete_asset(yol)
        sm = u.EditorAssetLibrary.duplicate_asset("/Engine/BasicShapes/Cube", yol)
        opts = u.GeometryScriptCopyMeshToAssetOptions()
        opts.set_editor_property("enable_recompute_normals", False)
        opts.set_editor_property("enable_recompute_tangents", True)
        opts.set_editor_property("enable_remove_degenerates", True)
        opts.set_editor_property("replace_materials", True)
        opts.set_editor_property("new_materials", [mat])
        opts.set_editor_property("new_material_slot_names", [u.Name("Silme")])
        u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dm, sm, opts, u.GeometryScriptMeshWriteLOD(lod_index=0))
        u.EditorAssetLibrary.save_loaded_asset(sm)
        a = EAS.spawn_actor_from_class(u.StaticMeshActor, u.Vector(0, 0, 0))
        a.set_actor_label("KrokiSilme_K%d_%s%d_T%d" % (R["kat"], R["yon"], round(R["pl"]), int(R["T"])))
        c = a.get_components_by_class(u.StaticMeshComponent)[0]
        c.set_static_mesh(sm)
        c.set_mobility(u.ComponentMobility.STATIC)
        c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
        c.set_cast_shadow(False)
        sayi += 1
    print("SILME", sayi)
    u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
