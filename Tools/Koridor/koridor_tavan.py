"""Tavan dekoru: cesitli asili/tavan nesneleri (avize, fener, sanayi lambasi, zincir demeti, kafes, cıplak ampul, kirik floresan)
+ orumcek agi. EDITORDE calisir, idempotent. Koridor + oda tavanlari.
  PR = unreal.SystemLibrary.get_project_directory(); exec(open(PR + 'Tools/Koridor/koridor_tavan.py', encoding='utf-8-sig').read())
Etiket Dk_Mahzen_TavanDekor_<ad>_###; geri alma: bu oneki Outliner'da ara-sil. Carpisma/navmesh etkisi yok.
Mesh yonleri (ozellikle orumcek agi) PIE'de dogrulanmadi."""
import math, traceback, random
import unreal as u
exec(open(u.SystemLibrary.get_project_directory().replace(chr(92), '/') + 'Tools/Koridor/koridor_ortak.py', encoding='utf-8-sig').read())

ONEK = 'Dk_Mahzen_TavanDekor_'
ZC = {1: 593.0, 2: 874.0}                 # kat tavan (alt yuz) z
PH = '/Game/PolyHaven/Ev/'
D = '/Game/Dungeon/Meshes/Props/'
IS_ORANI = 0.55                           # isikli tariflerin yanan orani (kalani sonuk = karanlik)
ISIK = dict(siddet=1.3, yaricap=420.0, sicaklik=2700.0)
WEB = '/Game/Fishermans_Cabin/Meshes/Modules/SM_Cobwebs_01'     # x -259..261, y -96..714, z 9..389
WEB_OLCEK = 0.2
M = dict(
    avize1=PH + 'Chandelier_01/Chandelier_01_2k/StaticMeshes/Chandelier_01_2k',
    avize3=PH + 'Chandelier_03/Chandelier_03_1k/StaticMeshes/Chandelier_03_1k',
    fenerav=PH + 'lantern_chandelier_01/lantern_chandelier_01_2k/StaticMeshes/lantern_chandelier_01_2k',
    sanayi=PH + 'hanging_industrial_lamp/hanging_industrial_lamp_2k/StaticMeshes/hanging_industrial_lamp_2k',
    kafesl=PH + 'caged_hanging_light/caged_hanging_light_2k/StaticMeshes/caged_hanging_light_2k',
    mutfak='/Game/MutfakKit/K_Avize',
    fener=PH + 'Lantern_01/Lantern_01_1k/StaticMeshes/Lantern_01',
    ahsap=PH + 'wooden_lantern_01/wooden_lantern_01_1k/StaticMeshes/wooden_lantern_01',
    zincir=D + 'SM_Torture_Devices_Chains',
    kafes=D + 'SM_Torture_Devices_Cage',
    soket=PH + 'pull_chain_light_socket/pull_chain_light_socket_2k/StaticMeshes/pull_chain_light_socket',
    soketz=PH + 'pull_chain_light_socket/pull_chain_light_socket_2k/StaticMeshes/pull_chain_light_socket_chain',
    ampul=PH + 'lightbulb_01/lightbulb_01_2k/StaticMeshes/lightbulb_01_2k',
    flora=PH + 'mounted_fluorescent_lights/mounted_fluorescent_lights_1k/StaticMeshes/mounted_fluorescent_lights_a',
    florb=PH + 'mounted_fluorescent_lights/mounted_fluorescent_lights_1k/StaticMeshes/mounted_fluorescent_lights_b',
)
# oda: (ad, (x0,y0,x1,y1) ic alan, ikincil tarif sayisi)   -- olculer 15.11 haritasi; Tapinak'ta kandil zaten var
ODALAR = [
    ('Salon', (70, 1566, 550, 3110)), ('Mutfak', (-165, 3365, 515, 4370)), ('Kutuphane', (780, 2590, 1585, 3210)),
    ('Depo', (75, 560, 625, 1305)), ('Cocuk', (1920, 3260, 2630, 3950)), ('Yatak', (1895, 2205, 2560, 2990)), ('Ofis', (1940, 1040, 2600, 1835)),
]
ANA_ARALIK = 650.0
KOR_TARIF = {'ANA': ['sanayi', 'fenerav', 'asili_fener', 'asili_ahsap', 'cipak_ampul', 'avize3'],
             'SERVIS': ['zincir_demeti', 'cipak_ampul', 'zincir_demeti'],
             'TEHLIKELI': ['kafes_asili', 'zincir_demeti', 'asili_ahsap']}
ODA_ANA_TARIF = ['avize1', 'avize3', 'fenerav', 'sanayi', 'kafesl', 'mutfak', 'asili_fener', 'asili_ahsap', 'cipak_ampul']
ODA_IKINCIL = ['zincir_demeti', 'kafes_asili', 'cipak_ampul', 'zincir_demeti']
WEB_PARCA = {'ANA': 1, 'SERVIS': 2, 'TEHLIKELI': 3}
FLOR_PARCA = {'ANA': 0, 'SERVIS': 2, 'TEHLIKELI': 1}
# tek-mesh tarifler: anahtar -> (mesh anahtari, hedef genislik cm, isikli?)
TEK = {'avize1': ('avize1', 90, True), 'avize3': ('avize3', 80, True), 'fenerav': ('fenerav', 55, True),
       'sanayi': ('sanayi', 45, True), 'kafesl': ('kafesl', 60, True), 'mutfak': ('mutfak', 70, True)}

atlanan = []; istat = {}; no = [0]
MESH = {}


def m(k):
    if k not in MESH: MESH[k] = varlik([M[k] if k in M else k])
    return MESH[k]


def koy(k, loc, yaw, olcek, ad, kat, pitch=0.0):
    mesh = m(k)
    if mesh is None:
        msg = 'mesh yok: ' + str(M.get(k, k))
        if msg not in atlanan: atlanan.append(msg)
        return None
    a = EAS.spawn_actor_from_class(u.StaticMeshActor, u.Vector(*loc), u.Rotator(0, pitch, yaw))
    c = a.static_mesh_component; c.set_static_mesh(mesh)
    a.set_actor_scale3d(u.Vector(olcek, olcek, olcek))
    c.set_collision_profile_name('NoCollision'); c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    c.set_editor_property('can_ever_affect_navigation', False)
    no[0] += 1
    a.set_actor_label('%s%s_%03d%s' % (ONEK, ad, no[0], '' if kat == 1 else '_2'))
    try: a.set_folder_path('Oda_Dekor/Mahzen')
    except Exception: pass
    a.modify(); istat[ad] = istat.get(ad, 0) + 1
    return a


def bb(k):
    mesh = m(k)
    return mesh.get_bounding_box() if mesh else None


def isik_koy(loc, ad, kat, siddet=None, sicak=None):
    a = EAS.spawn_actor_from_class(u.PointLight, u.Vector(*loc))
    c = a.get_component_by_class(u.PointLightComponent)
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_editor_property('intensity', siddet or ISIK['siddet']); c.set_editor_property('attenuation_radius', ISIK['yaricap']); c.set_editor_property('source_radius', 0.0)
    c.set_editor_property('use_temperature', True); c.set_editor_property('temperature', sicak or ISIK['sicaklik'])
    c.set_cast_shadows(False)
    no[0] += 1
    a.set_actor_label('%s%sIsik_%03d%s' % (ONEK, ad, no[0], '' if kat == 1 else '_2')); a.modify()
    try: a.set_folder_path('Oda_Dekor/Mahzen')
    except Exception: pass
    istat[ad + 'Isik'] = istat.get(ad + 'Isik', 0) + 1


def kur(tarif, x, y, zc, kat, olcek_k=1.0):
    """Bir tarifi (x, y) tavan noktasina kurar. Dondurur: (kuruldu?, isik z, isikli?)."""
    yaw = random.uniform(0, 360)
    if tarif in TEK:
        k, hedef, isikli = TEK[tarif]
        b = bb(k)
        if b is None: m(k); return (False, 0, False)
        gen = max(b.max.x - b.min.x, b.max.y - b.min.y, 1.0)
        s = max(0.5, min(3.0, hedef * olcek_k / gen))
        a = koy(k, (x, y, zc - b.max.z * s), yaw, s, tarif, kat)
        return (a is not None, zc - (b.max.z - b.min.z) * s * 0.55, isikli)
    if tarif in ('asili_fener', 'asili_ahsap'):                   # tavandan zincir + altinda fener
        zb = bb('zincir'); fk = 'fener' if tarif == 'asili_fener' else 'ahsap'; fb = bb(fk)
        if zb is None or fb is None: m('zincir'); m(fk); return (False, 0, False)
        cs = 0.9; fs = 1.6 * olcek_k
        koy('zincir', (x, y, zc), yaw, cs, tarif, kat)
        zs = zc + zb.min.z * cs                                  # zincir alt ucu
        koy(fk, (x, y, zs - fb.max.z * fs), yaw, fs, tarif, kat)
        return (True, zs - fb.max.z * fs * 0.5, True)
    if tarif == 'zincir_demeti':                                 # 3 zincir, farkli uzunluk/egim
        zb = bb('zincir')
        if zb is None: m('zincir'); return (False, 0, False)
        for i in range(3):
            ox, oy = random.uniform(-18, 18), random.uniform(-18, 18)
            s = random.uniform(0.7, 1.5)
            koy('zincir', (x + ox, y + oy, zc), random.uniform(0, 360), s, tarif, kat, pitch=random.uniform(-4, 4))
        return (True, 0, False)
    if tarif == 'kafes_asili':                                   # kafes (taban-origin) zincirle asili
        kb = bb('kafes'); zb = bb('zincir')
        if kb is None or zb is None: m('kafes'); m('zincir'); return (False, 0, False)
        cs = 0.7; ks = 0.38 * olcek_k
        koy('zincir', (x, y, zc), yaw, cs, tarif, kat)
        zs = zc + zb.min.z * cs
        koy('kafes', (x, y, zs - kb.max.z * ks), yaw, ks, tarif, kat)
        return (True, 0, False)
    if tarif == 'cipak_ampul':                                   # soket + zincir + ampul
        sb = bb('soket'); ab = bb('ampul')
        if sb is None or ab is None: m('soket'); m('ampul'); return (False, 0, False)
        s = 2.2 * olcek_k
        koy('soket', (x, y, zc), yaw, s, tarif, kat)
        zb2 = zc + sb.min.z * s
        koy('ampul', (x, y, zb2 - ab.max.z * s), yaw, s, tarif, kat)
        return (True, zb2 - 12, True)
    return (False, 0, False)


def tavan_nesneleri(zc_kat):
    r = []
    for a in EAS.get_all_level_actors():
        if a.get_actor_label().startswith(ONEK): continue
        l = a.get_actor_location()
        if zc_kat - 120 < l.z < zc_kat + 40: r.append((l.x, l.y))
    return r


def temiz(x, y, liste, r=110.0):
    return not any((x - a) ** 2 + (y - b) ** 2 < r * r for a, b in liste)


def calis():
    sil = 0
    for a in EAS.get_all_level_actors():
        if a.get_actor_label().startswith(ONEK): a.destroy_actor(); sil += 1
    print('eski silinen', sil)
    kap_hepsi = kapilar()
    for kat in (1, 2):
        zc = ZC[kat]; zf = ZEMIN_Z[1] + (0.0 if kat == 1 else KAT2_DZ)
        mevcut = tavan_nesneleri(zc)
        tohum('tavan2', kat)
        havuz = ODA_ANA_TARIF[:]; random.shuffle(havuz)            # her odaya FARKLI ana tarif
        for i, (ad, (x0, y0, x1, y1)) in enumerate(ODALAR):
            cx, cy = (x0 + x1) / 2.0, (y0 + y1) / 2.0
            tarif = havuz[i % len(havuz)]
            aday = [(cx, cy), (cx + 90, cy), (cx - 90, cy), (cx, cy + 90), (cx, cy - 90), (cx + 160, cy + 160), (cx - 160, cy - 160)]
            yer = next(((x, y) for x, y in aday if temiz(x, y, mevcut, 100)), None)
            if yer is None: atlanan.append('%s kat%d: tavan nesnesi icin bos yer yok' % (ad, kat)); continue
            x, y = yer
            ok, lz, isikli = kur(tarif, x, y, zc, kat, 1.5 if tarif in ('asili_fener', 'asili_ahsap', 'cipak_ampul') else 1.0)
            if ok:
                mevcut.append((x, y))
                if isikli and random.random() < IS_ORANI: isik_koy((x, y, lz), tarif, kat)
            # ikincil: odanin bir kenarinda baska tur nesne
            sec = random.choice(ODA_IKINCIL); sx = cx + random.choice((-1, 1)) * (x1 - x0) * 0.3; sy = cy + random.choice((-1, 1)) * (y1 - y0) * 0.3
            if temiz(sx, sy, mevcut, 100):
                ok2, lz2, il2 = kur(sec, sx, sy, zc, kat, 1.2)
                if ok2:
                    mevcut.append((sx, sy))
                    if il2 and random.random() < IS_ORANI: isik_koy((sx, sy, lz2), sec, kat, siddet=0.8, sicak=3000.0)
            for sxk, syk in random.sample([(1, 1), (-1, 1), (1, -1), (-1, -1)], 2):          # orumcek agi (kose)
                px = (x1 - 6) if sxk > 0 else (x0 + 6); py = (y1 - 6) if syk > 0 else (y0 + 6)
                koy(WEB, (px, py, zc - 389 * WEB_OLCEK), math.degrees(math.atan2(-syk, -sxk)) - 90.0, WEB_OLCEK * 1.1, 'Orumcek', kat)
        for k in tipler():
            tp = k['tip']; r = k['dikdortgen']; ek = eksen(r); L = uzunluk(r)
            kap = [(kx, ky, kz) for kx, ky, kz in kap_hepsi if abs(kz - zf) < 120]
            L0 = r[1] if ek == 'y' else r[0]
            n = max(1, int(L // ANA_ARALIK)) if tp == 'ANA' else (1 if L > 450 else 0)
            for j in range(n):                                           # koridor tavan nesnesi (cesitli tarif)
                s = L0 + UC_PAYI + (L - 2 * UC_PAYI) * (j + 0.5) / n
                x, y, _ = yerlestir(r, s, 0, 0)
                if kapida_mi(x, y, kap, 110) or not temiz(x, y, mevcut, 90): continue
                tarif = random.choice(KOR_TARIF[tp])
                ok, lz, isikli = kur(tarif, x, y, zc, kat, 0.8)
                if ok:
                    mevcut.append((x, y))
                    if isikli and random.random() < IS_ORANI: isik_koy((x, y, lz), tarif, kat, siddet=0.9)
            for _ in range(FLOR_PARCA[tp]):                              # kirik floresan (sonuk)
                s = L0 + UC_PAYI + random.random() * max(1.0, L - 2 * UC_PAYI)
                x, y, _y = yerlestir(r, s, 0, 0)
                if kapida_mi(x, y, kap, 90) or not temiz(x, y, mevcut, 100): continue
                koy(random.choice(('flora', 'florb')), (x, y, zc), (90.0 if ek == 'y' else 0.0) + random.uniform(-3, 3), 1.0, 'KirikFloresan', kat)
                mevcut.append((x, y))
            for _ in range(WEB_PARCA[tp]):                               # orumcek agi (duvar-tavan kenari)
                s = L0 + UC_PAYI * 0.5 + random.random() * max(1.0, L - UC_PAYI)
                x, y, nyaw = yerlestir(r, s, random.choice((-1, 1)), 4)
                koy(WEB, (x, y, zc - 389 * WEB_OLCEK), nyaw - 90, WEB_OLCEK, 'Orumcek', kat)
    print('tavan dekor:', istat)
    print('ATLANAN:'); [print('  -', s) for s in atlanan]


try:
    calis()
except Exception:
    traceback.print_exc()
