"""Duvarlari kroki verisinden (mevcut yerlesim) TEK TEMIZ MESH / duvar cizgisi olarak yeniden kurar. EDITOR ICINDE (MCP exec) calisir.
Her duvar cizgisi: ayni kat+eksen+duzlem kumesindeki eski parcalar (Boolean*, Cube*, Wall_DoorFrame*, YolAc_*duvar) silinir,
yerine kapi acikliklari cerceve dis olcusune BIREBIR olan tek mesh konur (ust uste binen yuzey yok, cikinti yok).
Yedek: Saved/DuvarYedek_20_11. Kullanim:  exec(open(YOL,encoding='utf-8').read()); calistir(kat=1, yon='X', pl=826.0, uygula=False)
"""
import unreal as u, collections, json, traceback

PROJE = u.SystemLibrary.get_project_directory()
KLASOR = "/Game/Mahzen/DuvarKroki"
EAS = u.get_editor_subsystem(u.EditorActorSubsystem)
AT = u.AssetToolsHelpers.get_asset_tools()
KAT_ZEMIN = {1: 351.0, 2: 643.0}
ONEKLER = ("Boolean", "Cube", "Wall_DoorFrame", "YolAc_")
ATLA = ("YolAc_Cerceve", "YolAc_Plaka", "YolAc_Tavan")


def tum():
    return {a.get_actor_label(): a for a in EAS.get_all_level_actors()}


def parca_bilgi(a):
    o, e = a.get_actor_bounds(False)
    yon = "X" if e.x >= e.y else "Y"
    return dict(a=a, n=a.get_actor_label(), yon=yon, kal=min(e.x, e.y) * 2, uz=max(e.x, e.y) * 2,
                pl=(o.y if yon == "X" else o.x), a0=(o.x - e.x if yon == "X" else o.y - e.y),
                a1=(o.x + e.x if yon == "X" else o.y + e.y), z0=o.z - e.z, z1=o.z + e.z,
                kat=1 if o.z < 600 else 2)


def duvar_parcalari(byl):
    out = []
    for n, a in byl.items():
        if a.get_class().get_name() != "StaticMeshActor":
            continue
        if not n.startswith(ONEKLER) or n.startswith(ATLA):
            continue
        p = parca_bilgi(a)
        if p["z1"] - p["z0"] < 150 or p["kal"] > 40 or p["uz"] < 60:
            continue   # 100 cm'lik dev bloklar (YolAc_Ust*, BatiUst) ve kucuk parcalar dokunulmaz
        out.append(p)
    return out


def cerceveler(byl):
    out = []
    for n, a in byl.items():
        if a.get_class().get_name() != "StaticMeshActor":
            continue
        if not (n.startswith("SM_DoorFrame") or n.startswith("YolAc_Cerceve")):
            continue
        p = parca_bilgi(a)
        if p["z1"] - p["z0"] < 150:
            continue
        p["c"] = (p["a0"] + p["a1"]) / 2.0
        p["hw"] = p["uz"] / 2.0
        out.append(p)
    return out


def tsinif(kal):
    return 12.0 if kal < 16 else (20.0 if kal < 25 else (30.0 if kal < 40 else float(round(kal))))


def kumeler(P):
    """(kat, yon, kalinlik sinifi) icinde duzlemi 3 cm icinde olan parcalari kumele."""
    k = []
    for kat in (1, 2):
        for yon in "XY":
            for ts in sorted(set(tsinif(p["kal"]) for p in P)):
                L = sorted([p for p in P if p["kat"] == kat and p["yon"] == yon and tsinif(p["kal"]) == ts], key=lambda p: p["pl"])
                i = 0
                while i < len(L):
                    j = i
                    while j + 1 < len(L) and L[j + 1]["pl"] - L[j]["pl"] <= 3.0:
                        j += 1
                    k.append(L[i:j + 1])
                    i = j + 1
    return k


def birlesim(aralik):
    aralik = sorted(tuple(x) for x in aralik)
    out = []
    for a0, a1 in aralik:
        if out and a0 <= out[-1][1] + 1.0:
            out[-1][1] = max(out[-1][1], a1)
        else:
            out.append([a0, a1])
    return out


def kume_plani(kume, C):
    kat, yon = kume[0]["kat"], kume[0]["yon"]
    T = tsinif(min(p["kal"] for p in kume))
    pl = sum(p["pl"] for p in kume) / len(kume)
    pl = round(pl * 2) / 2.0
    z0 = KAT_ZEMIN[kat] - 5.0
    z1 = max(p["z1"] for p in kume)
    araliklar = birlesim([(p["a0"], p["a1"]) for p in kume])
    acik = [f for f in C if f["kat"] == kat and f["yon"] == yon and abs(f["pl"] - pl) <= T / 2 + 7.0]
    # cerceve aralik icindeyse onu da birlesime kat (YolAc a/b arasindaki bosluk cerceveye kadar acilir)
    def yakin(f):
        return min(max(a0 - f["c"], 0.0, f["c"] - a1) for a0, a1 in araliklar) <= 160.0
    acik = [f for f in acik if araliklar[0][0] - 5 <= f["c"] <= araliklar[-1][1] + 5 and yakin(f)]
    ek = [(f["c"] - f["hw"], f["c"] + f["hw"]) for f in acik]
    araliklar = birlesim(araliklar + ek)
    return dict(kat=kat, yon=yon, T=T, pl=pl, z0=z0, z1=z1, araliklar=araliklar,
                acikliklar=acik,
                parcalar=[p["n"] for p in kume])


def kutular(plan):
    """[(a0, a1, z0, z1)] : segmentler + lento. Aciklik: cerceve dis olcusu (genislik) x (z0 .. cerceve ustu)."""
    out = []
    for a0, a1 in plan["araliklar"]:
        op = sorted([(f["c"] - f["hw"], f["c"] + f["hw"], f["z1"]) for f in plan["acikliklar"] if a0 - 5 <= f["c"] <= a1 + 5])
        cur = a0
        for o0, o1, oz in op:
            if o0 - cur > 0.05:
                out.append((cur, o0, plan["z0"], plan["z1"]))
            if plan["z1"] - oz > 0.05:
                out.append((o0, o1, oz, plan["z1"]))   # lento
            cur = o1
        if a1 - cur > 0.05:
            out.append((cur, a1, plan["z0"], plan["z1"]))
    return out


def malzeme_sec(kume_adlari, byl, yon, sag):
    """Cizgi tarafi icin baskin malzeme (alan agirlikli) - yuzler kalinlik eksenine dik, normal isareti 'sag'."""
    alan = collections.defaultdict(float)
    for n in kume_adlari:
        a = byl.get(n)
        if not a:
            continue
        c = a.get_components_by_class(u.StaticMeshComponent)[0]
        sm = c.static_mesh
        mats = c.get_materials()
        dm = u.DynamicMesh()
        lod = u.GeometryScriptMeshReadLOD(lod_type=u.GeometryScriptLODType.MAX_AVAILABLE, lod_index=0)
        dm = u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(sm, dm, u.GeometryScriptCopyMeshFromAssetOptions(), lod)[0]
        T = a.get_actor_transform()
        for t in range(u.GeometryScript_MeshQueries.get_num_triangle_i_ds(dm)):
            ok, p0, p1, p2 = u.GeometryScript_MeshQueries.get_triangle_positions(dm, t)
            W = [T.transform_location(p) for p in (p0, p1, p2)]
            nr = (W[1] - W[0]).cross(W[2] - W[0])
            ln = nr.length()
            if ln < 1e-6:
                continue
            nr = nr / ln
            ax = nr.y if yon == "X" else nr.x
            if abs(ax) < 0.98 or (ax > 0) != sag:
                continue
            r = u.GeometryScript_Materials.get_triangle_material_id(dm, t)
            mid = r[0] if isinstance(r, tuple) else r
            if 0 <= mid < len(mats) and mats[mid]:
                alan[mats[mid].get_path_name()] += ln / 2
    if not alan:
        return None
    return u.load_asset(max(alan.items(), key=lambda kv: kv[1])[0])


def mesh_uret(plan, ad, matA, matB):
    dm = u.DynamicMesh()
    op = u.GeometryScriptPrimitiveOptions()
    ort_a = (plan["araliklar"][0][0] + plan["araliklar"][-1][1]) / 2.0
    cx, cy = (ort_a, plan["pl"]) if plan["yon"] == "X" else (plan["pl"], ort_a)
    for a0, a1, z0, z1 in kutular(plan):
        la, hh = a1 - a0, z1 - z0
        mid = (a0 + a1) / 2.0 - ort_a
        loc = u.Vector(mid, 0, (z0 + z1) / 2.0) if plan["yon"] == "X" else u.Vector(0, mid, (z0 + z1) / 2.0)
        dx, dy = (la, plan["T"]) if plan["yon"] == "X" else (plan["T"], la)
        u.GeometryScript_Primitives.append_box(dm, op, u.Transform(loc), dx, dy, hh, 0, 0, 0, u.GeometryScriptPrimitiveOriginMode.CENTER)
    # malzeme kimlikleri: kalinlik ekseni +yuz -> 0 (matA), digerleri -> 1 (matB)
    for t in range(u.GeometryScript_MeshQueries.get_num_triangle_i_ds(dm)):
        ok, p0, p1, p2 = u.GeometryScript_MeshQueries.get_triangle_positions(dm, t)
        nr = (p1 - p0).cross(p2 - p0)
        nr = nr / max(nr.length(), 1e-9)
        ax = nr.y if plan["yon"] == "X" else nr.x
        u.GeometryScript_Materials.set_triangle_material_id(dm, t, 0 if ax > 0.98 else 1)
    u.GeometryScript_Normals.set_per_face_normals(dm)   # sert kenar: koselerde normal yumusamasi doku cizgisi yapiyordu
    yol = KLASOR + "/" + ad
    if u.EditorAssetLibrary.does_asset_exist(yol):
        u.EditorAssetLibrary.delete_asset(yol)
    kaynak = u.load_asset("/Engine/BasicShapes/Cube")
    u.EditorAssetLibrary.make_directory(KLASOR)
    sm = u.EditorAssetLibrary.duplicate_asset("/Engine/BasicShapes/Cube", yol)
    opts = u.GeometryScriptCopyMeshToAssetOptions()
    opts.set_editor_property("enable_recompute_normals", False)
    opts.set_editor_property("enable_recompute_tangents", True)
    opts.set_editor_property("enable_remove_degenerates", True)
    opts.set_editor_property("replace_materials", True)
    opts.set_editor_property("new_materials", [matA, matB])
    opts.set_editor_property("new_material_slot_names", [u.Name("DuvarA"), u.Name("DuvarB")])
    lod = u.GeometryScriptMeshWriteLOD(lod_index=0)
    u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dm, sm, opts, lod)
    bs = sm.get_editor_property("body_setup")
    if bs:
        bs.set_editor_property("collision_trace_flag", u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    u.EditorAssetLibrary.save_loaded_asset(sm)
    return sm, (cx, cy)


def calistir(kat, yon, pl, uygula=False, byl=None):
    byl = byl or tum()
    P = duvar_parcalari(byl)
    C = cerceveler(byl)
    for kume in kumeler(P):
        if kume[0]["kat"] != kat or kume[0]["yon"] != yon or abs(sum(p["pl"] for p in kume) / len(kume) - pl) > 4:
            continue
        plan = kume_plani(kume, C)
        kb = kutular(plan)
        print("PLAN", plan["kat"], plan["yon"], plan["pl"], "T", plan["T"], "z", plan["z0"], plan["z1"], "aralik", plan["araliklar"], "acik", [(round(f["c"] - f["hw"], 2), round(f["c"] + f["hw"], 2), f["n"]) for f in plan["acikliklar"]], "kutu", len(kb), "parca", plan["parcalar"])
        if not uygula:
            continue
        matA = malzeme_sec(plan["parcalar"], byl, plan["yon"], True) or u.load_asset("/Game/Mahzen/DuvarKroki/../../Materials/WorldGridMaterial")
        matB = malzeme_sec(plan["parcalar"], byl, plan["yon"], False) or matA
        ad = "SM_KrokiDuvar_K%d_%s%d_T%d" % (plan["kat"], plan["yon"], int(round(plan["pl"])), int(plan["T"]))
        sm, (cx, cy) = mesh_uret(plan, ad, matA, matB)
        yeni = EAS.spawn_actor_from_class(u.StaticMeshActor, u.Vector(cx, cy, 0))
        yeni.set_actor_label("KrokiDuvar_K%d_%s%d_T%d" % (plan["kat"], plan["yon"], int(round(plan["pl"])), int(plan["T"])))
        c = yeni.get_components_by_class(u.StaticMeshComponent)[0]
        c.set_static_mesh(sm)
        c.set_mobility(u.ComponentMobility.STATIC)
        for n in plan["parcalar"]:
            a = byl.get(n)
            if a:
                EAS.destroy_actor(a)
        print("KURULDU", yeni.get_actor_label(), "matA", matA.get_name() if matA else None, "matB", matB.get_name() if matB else None, "silinen", len(plan["parcalar"]))


def hepsi(uygula=False, atla=()):
    byl = tum()
    P = duvar_parcalari(byl)
    liste = []
    for kume in kumeler(P):
        pl = sum(p["pl"] for p in kume) / len(kume)
        liste.append((kume[0]["kat"], kume[0]["yon"], pl, len(kume)))
    print("CIZGI SAYISI", len(liste))
    for kat, yon, pl, n in liste:
        if (kat, yon, round(pl)) in atla:
            continue
        calistir(kat, yon, pl, uygula=uygula, byl=(byl if not uygula else None))
