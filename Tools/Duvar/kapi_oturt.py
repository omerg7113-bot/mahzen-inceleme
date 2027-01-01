"""Kapi kanatlarini cercevenin IC acikligina birebir oturtur (olcek + konum). EDITOR ICINDE:
exec(open(YOL,encoding='utf-8').read()); kapi_hepsi(uygula=False)"""
import unreal as u, collections, traceback

BOSLUK = 0.3   # kanat ile soveler arasinda z-fight olmasin diye payi (cm)


def tum():
    return {a.get_actor_label(): a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()}


def mesh_uclar(comp, filtre=None):
    sm = comp.static_mesh
    dm = u.DynamicMesh()
    lod = u.GeometryScriptMeshReadLOD(lod_type=u.GeometryScriptLODType.MAX_AVAILABLE, lod_index=0)
    dm = u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(sm, dm, u.GeometryScriptCopyMeshFromAssetOptions(), lod)[0]
    T = comp.get_world_transform()
    tris = []
    for t in range(u.GeometryScript_MeshQueries.get_num_triangle_i_ds(dm)):
        ok, p0, p1, p2 = u.GeometryScript_MeshQueries.get_triangle_positions(dm, t)
        tris.append([T.transform_location(p) for p in (p0, p1, p2)])
    return tris


def duzlemler(tris, eksen):
    """eksen 'x'|'y'|'z': o eksene dik yuzlerin duzlem koordinatlari -> alan"""
    d = collections.defaultdict(float)
    for W in tris:
        n = (W[1] - W[0]).cross(W[2] - W[0])
        ln = n.length()
        if ln < 1e-6:
            continue
        n = n / ln
        if abs(getattr(n, eksen)) > 0.98:
            d[round(getattr(W[0], eksen), 1)] += ln / 2
    return d


def cerceve_ic(frame, yon):
    """cerceve ic aciklik: (boyunca0, boyunca1, z_alt, z_ust)"""
    comp = frame.get_components_by_class(u.StaticMeshComponent)[0]
    tr = mesh_uclar(comp)
    al = 'x' if yon == 'X' else 'y'
    pa = sorted(duzlemler(tr, al).keys())
    pz = sorted(duzlemler(tr, 'z').keys())
    if len(pa) != 4 or len(pz) < 2:
        return None
    return pa[1], pa[2], pz[0], pz[0] if len(pz) < 2 else pz[0]


def kanat_bilgi(kapi):
    for c in kapi.get_components_by_class(u.StaticMeshComponent):
        if c.get_name() in ("kap\u0131modeli",) and c.static_mesh:
            return c
    return None


def kapi_hepsi(uygula=False):
    byl = tum()
    ozet = []
    for n, f in byl.items():
        if f.get_class().get_name() != "StaticMeshActor" or not (n.startswith("SM_DoorFrame") or n.startswith("YolAc_Cerceve")):
            continue
        o, e = f.get_actor_bounds(False)
        if e.z * 2 < 150:
            continue
        yon = 'X' if e.x >= e.y else 'Y'
        pl = o.y if yon == 'X' else o.x
        fz0 = o.z - e.z
        comp = f.get_components_by_class(u.StaticMeshComponent)[0]
        tr = mesh_uclar(comp)
        al = 'x' if yon == 'X' else 'y'
        pa = sorted(duzlemler(tr, al).keys())
        pz = sorted(duzlemler(tr, 'z').keys())
        if len(pa) != 4 or len(pz) < 2:
            ozet.append((n, "IC ACIKLIK BULUNAMADI", pa, pz))
            continue
        in0, in1 = pa[1], pa[2]
        ztop = pz[0]   # ic ust (kucuk olan): header alt yuzu
        for k in f.get_attached_actors():
            kc = kanat_bilgi(k)
            if not kc:
                continue
            ktr = mesh_uclar(kc)
            kal = 'y' if yon == 'X' else 'x'
            ka0 = min(getattr(w, al) for W in ktr for w in W)
            ka1 = max(getattr(w, al) for W in ktr for w in W)
            kz0 = min(w.z for W in ktr for w in W)
            kz1 = max(w.z for W in ktr for w in W)
            kd = sorted(duzlemler(ktr, kal).items(), key=lambda kv: -kv[1])[:2]
            slab = sum(k_[0] for k_ in kd) / len(kd) if kd else (ka0 + ka1) / 2
            hedef_a0, hedef_a1 = in0 + BOSLUK, in1 - BOSLUK
            hedef_z0, hedef_z1 = fz0 + BOSLUK, ztop - BOSLUK
            sa = (hedef_a1 - hedef_a0) / (ka1 - ka0)
            sz = (hedef_z1 - hedef_z0) / (kz1 - kz0)
            d_kal = pl - slab
            ozet.append((n, k.get_actor_label(), yon, "ic", round(in0, 2), round(in1, 2), round(fz0, 1), round(ztop, 2), "kanat", round(ka0, 2), round(ka1, 2), round(kz0, 2), round(kz1, 2), "olcek a/z", round(sa, 4), round(sz, 4), "kalinlik kayma", round(d_kal, 2)))
            if uygula:
                k.modify()
                yaw = round(k.get_actor_rotation().yaw) % 180
                yerel_a = 'x' if ((yaw == 0) == (al == 'x')) else 'y'
                sc = k.get_actor_scale3d()
                k.set_actor_scale3d(u.Vector(sc.x * (sa if yerel_a == 'x' else 1.0), sc.y * (sa if yerel_a == 'y' else 1.0), sc.z * sz))
                ktr2 = mesh_uclar(kc)
                na0 = min(getattr(w, al) for W in ktr2 for w in W)
                nz0 = min(w.z for W in ktr2 for w in W)
                kd2 = sorted(duzlemler(ktr2, kal).items(), key=lambda kv: -kv[1])[:2]
                slab2 = sum(k_[0] for k_ in kd2) / len(kd2) if kd2 else slab
                l = k.get_actor_location()
                da = hedef_a0 - na0
                dz = hedef_z0 - nz0
                dk = pl - slab2
                k.set_actor_location(u.Vector(l.x + (da if al == 'x' else dk), l.y + (da if al == 'y' else dk), l.z + dz), False, False)
    for r in ozet:
        print(r)
    if uygula:
        u.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
