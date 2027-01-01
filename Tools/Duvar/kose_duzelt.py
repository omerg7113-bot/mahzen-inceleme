"""Duvar cizgilerinin uclarini komsu (dik) duvara birebir oturtur ve meshleri yerinde yeniden uretir.
Kural: T birlesim -> uc, komsunun YAKIN yuzune dayanir. L kose -> yatay (X) duvar UZAK yuze uzanir, dikey (Y) duvar YAKIN yuze dayanir.
Girdi: Saved/DuvarYedek_20_11/cizgiler.json (kurulum_log'dan). exec(open(YOL).read()); kose_hepsi(uygula=False)"""
import unreal as u, json, traceback

PROJE = u.SystemLibrary.get_project_directory()
KLASOR = "/Game/Mahzen/DuvarKroki"


def yukle_cizgiler():
    d = json.load(open(PROJE + "Saved/DuvarYedek_20_11/cizgiler.json"))
    out = {}
    for k, v in d.items():
        v["ar"] = [list(x) for x in v["ar"]]
        out[(v["kat"], v["yon"], round(v["pl"]), int(v["T"]))] = v
    return out


def hedef_hesapla(runs):
    """{ (key, aralik_idx, 'lo'|'hi'): yeni_deger }"""
    degisim = {}
    for k, R in runs.items():
        for ii, (a0, a1) in enumerate(R["ar"]):
            for end, val in (("lo", a0), ("hi", a1)):
                adaylar = []
                for k2, S in runs.items():
                    if S["kat"] != R["kat"] or S["yon"] == R["yon"]:
                        continue
                    if abs(val - S["pl"]) > S["T"] / 2 + 45:
                        continue
                    cover = [(s0, s1) for s0, s1 in S["ar"] if s0 - R["T"] / 2 - 45 <= R["pl"] <= s1 + R["T"] / 2 + 45]
                    if cover:
                        adaylar.append((abs(val - S["pl"]), S, cover[0]))
                if not adaylar:
                    continue
                adaylar.sort(key=lambda t: t[0])
                d0 = adaylar[0][0]
                grup = [t for t in adaylar if t[0] <= d0 + 3.0]
                d, S, (s0, s1) = max(grup, key=lambda t: t[1]["T"])
                gec = s0 < R["pl"] - R["T"] / 2 - 1 and s1 > R["pl"] + R["T"] / 2 + 1
                hi = end == "hi"
                if gec or R["yon"] == "Y":
                    hedef = (S["pl"] - S["T"] / 2) if hi else (S["pl"] + S["T"] / 2)
                else:
                    hedef = (S["pl"] + S["T"] / 2) if hi else (S["pl"] - S["T"] / 2)
                if 0.3 < abs(hedef - val) <= 32:
                    degisim[(k, ii, end)] = hedef
    return degisim


def kutular(R):
    out = []
    for a0, a1 in R["ar"]:
        op = sorted([(o0, o1, oz) for o0, o1, oz in R["ac"] if a0 - 5 <= (o0 + o1) / 2 <= a1 + 5])
        cur = a0
        for o0, o1, oz in op:
            if o0 - cur > 0.05:
                out.append((cur, o0, R["z0"], R["z1"]))
            if R["z1"] - oz > 0.05:
                out.append((o0, o1, oz, R["z1"]))
            cur = o1
        if a1 - cur > 0.05:
            out.append((cur, a1, R["z0"], R["z1"]))
    return out


def yeniden_uret(R, actor, sm):
    loc = actor.get_actor_location()
    dm = u.DynamicMesh()
    op = u.GeometryScriptPrimitiveOptions()
    for a0, a1, z0, z1 in kutular(R):
        la, hh = a1 - a0, z1 - z0
        if R["yon"] == "X":
            l = u.Vector((a0 + a1) / 2 - loc.x, R["pl"] - loc.y, (z0 + z1) / 2)
            dx, dy = la, R["T"]
        else:
            l = u.Vector(R["pl"] - loc.x, (a0 + a1) / 2 - loc.y, (z0 + z1) / 2)
            dx, dy = R["T"], la
        u.GeometryScript_Primitives.append_box(dm, op, u.Transform(l), dx, dy, hh, 0, 0, 0, u.GeometryScriptPrimitiveOriginMode.CENTER)
    for t in range(u.GeometryScript_MeshQueries.get_num_triangle_i_ds(dm)):
        ok, p0, p1, p2 = u.GeometryScript_MeshQueries.get_triangle_positions(dm, t)
        nr = (p1 - p0).cross(p2 - p0)
        nr = nr / max(nr.length(), 1e-9)
        ax = nr.y if R["yon"] == "X" else nr.x
        u.GeometryScript_Materials.set_triangle_material_id(dm, t, 0 if ax > 0.98 else 1)
    u.GeometryScript_Normals.set_per_face_normals(dm)
    opts = u.GeometryScriptCopyMeshToAssetOptions()
    opts.set_editor_property("enable_recompute_normals", False)
    opts.set_editor_property("enable_recompute_tangents", True)
    opts.set_editor_property("enable_remove_degenerates", True)
    opts.set_editor_property("replace_materials", False)
    u.GeometryScript_AssetUtils.copy_mesh_to_static_mesh(dm, sm, opts, u.GeometryScriptMeshWriteLOD(lod_index=0))
    bs = sm.get_editor_property("body_setup")
    if bs:
        bs.set_editor_property("collision_trace_flag", u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    u.EditorAssetLibrary.save_loaded_asset(sm)


def kose_hepsi(uygula=False):
    runs = yukle_cizgiler()
    # acikliklar: log'daki (a, b, ad) -> (a, b, cerceve z1)
    byl = {a.get_actor_label(): a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()}
    for R in runs.values():
        yeni = []
        for a, b, ad in R["ac"]:
            f = byl.get(ad)
            if f:
                o, e = f.get_actor_bounds(False)
                yeni.append((a, b, o.z + e.z))
        R["ac"] = yeni
    degisim = hedef_hesapla(runs)
    print("DEGISECEK UC", len(degisim))
    etk = set()
    for (k, ii, end), h in degisim.items():
        R = runs[k]
        R["ar"][ii][0 if end == "lo" else 1] = h
        etk.add(k)
    print("ETKILENEN CIZGI", len(etk))
    if not uygula:
        for (k, ii, end), h in sorted(degisim.items()):
            print(k, ii, end, "->", round(h, 1))
        return
    for k in sorted(etk):
        R = runs[k]
        ad = "KrokiDuvar_K%d_%s%d_T%d" % (k[0], k[1], k[2], k[3])
        a = byl.get(ad)
        if not a:
            print("YOK", ad)
            continue
        sm = a.get_components_by_class(u.StaticMeshComponent)[0].static_mesh
        yeniden_uret(R, a, sm)
        print("YENIDEN", ad)
    json.dump({str(k): v for k, v in runs.items()}, open(PROJE + "Saved/DuvarYedek_20_11/cizgiler_kose.json", "w"))
    u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
