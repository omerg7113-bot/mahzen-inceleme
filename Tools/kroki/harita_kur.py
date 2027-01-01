"""Kroki JSON'dan oynanabilir harita kurar (EDITOR Python koprusunde calisir, idempotent adimlar).

Kullanim (editorde acik harita uzerinde):
    KROKI = 'A'            # A/B/C/D
    ADIM = 'envanter'      # envanter | tasi | yapi | kapilar | koridor | navmesh | kaydet
    exec(open(r'<repo>/Tools/kroki/harita_kur.py', encoding='utf8').read())

Adimlar kucuk partilere bolunmustur; her adimin sonunda kayit alinir (kaydet adimi). Hata ayiklama icin
log: Saved/Logs + docs/KROKI_FAZ2/ILERLEME.md (elle).
Kural ozeti:
 - Oda icerigi (oda sinirlari icindeki her aktor; duvar/zemin/tavan/eski kapi/oda-detay decal haric) tek rijit donusumle tasinir.
 - Yapi (duvar/zemin/tavan) yeniden kurulur: kroki koridor+oda alanlari disindaki her sey 10 cm izgarada dolu blok olur,
   kapi acikliklari (90 cm) bos birakilir -> oda-oda gecis YAPISAL olarak imkansiz.
 - Kapilar: eski bp_kapi aktorleri yeniden kullanilir (BP cogaltilmaz), ozellikleri guncellenir.
"""
import json, math, os, collections, traceback
import unreal as u

REPO = u.SystemLibrary.get_project_directory().replace('\\', '/')
KD = REPO + 'Tools/kroki/'
ZT = {1: 351.7, 2: 644.7}
KAT_YUK = 293.0
ODALAR10 = ['Depo', 'Kütüphane', 'Lavabo', 'Merdiven', 'Mutfak', 'Ofis', 'Salon', 'Tapınak', 'Yatak Odası', 'Çocuk Odası']
TUM = ODALAR10 + ['Güvenlik Odası']
KOK = (500, 4000)  # kullanilmiyor, tutarlilik

YAPI_ETIKET = ('Boolean', 'SM_Cube', 'Cube', 'Wall_', 'SM_Wall', 'Zemin2_', 'SM_Plane', 'Plane', 'SM_ChamferCube', 'SM_QuarterCylinder')
YAPI_AD = ('DuvarSupurgelikSilme', 'DuvarBoru', 'DuvarSilmeTavan', 'DuvarPilaster', 'DuvarAplikBraket', 'DuvarZincirTutucu', 'DuvarZincir', 'DuvarKelepce', 'DuvarKancaRaf')
DEKAL_ONEK = ('DuvMz_', 'NemMz_', 'DuvarLeke_', 'DuvarLeke', 'NemTest')


def yukle(ad):
    return json.load(open(KD + ad, encoding='utf8'))


def alt(x):
    return x.get_actor_label()


def kat_of(z):
    # 1. kat esyalari tavana kadar (z<644); 2. kat zemini 644.7'den baslar. (Eski 480 esigi tavan lambalarini yanlis kata atiyordu)
    return 1 if z < 644.0 else 2


def odayi_bul(x, y, z, odalar):
    f = kat_of(z)
    for o in odalar[f]:
        if abs(x - o['merkez'][0]) <= o['yari'][0] + 2 and abs(y - o['merkez'][1]) <= o['yari'][1] + 2:
            return f, o['ad']
    return f, None


def yapi_mi(x):
    cn = x.get_class().get_name(); lb = alt(x)
    if cn == 'DecalActor' and lb.startswith(DEKAL_ONEK): return True
    if isinstance(x, u.StaticMeshActor):
        c = x.static_mesh_component
        mn = c.static_mesh.get_name() if c.static_mesh else ''
        if lb in YAPI_AD or (lb.startswith(YAPI_ETIKET) and mn != 'SM_DoorFrame') or mn.startswith(('SM_Wall_DoorFrame',)):
            return True
    if cn == 'BP_DuvarSupurgelik_C': return True
    return False


# ------------------------------------------------------------------ 1) envanter
def adim_envanter():
    mev = mev_yukle()
    odalar = {1: [], 2: []}
    for f in ('1', '2'):
        kk = mev['kat'][f]
        for o in kk['odalar']:
            odalar[int(f)].append(dict(ad=o['ad'], merkez=o['merkez'], yari=o['yari']))
        odalar[int(f)].append(dict(ad='Güvenlik Odası', merkez=[1202, 1445], yari=[460, 420]))  # Gv_* sinirlayici kutusu + pay
    grup = collections.defaultdict(list); yapi = []; diger = collections.defaultdict(list); kapi_ak = []
    for x in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
        p = x.get_actor_location(); cn = x.get_class().get_name()
        if cn in ('WorldDataLayers', 'WorldSettings', 'LevelBounds', 'Brush', 'DefaultPhysicsVolume', 'AbstractNavData', 'RecastNavMesh', 'NavigationData'):
            continue
        if yapi_mi(x):
            yapi.append(alt(x)); continue
        if cn == 'bp_kapı_C' or (isinstance(x, u.StaticMeshActor) and x.static_mesh_component.static_mesh and x.static_mesh_component.static_mesh.get_name() == 'SM_DoorFrame'):
            kapi_ak.append(alt(x)); continue
        f, ad = odayi_bul(p.x, p.y, p.z, odalar)
        if ad: grup['%d|%s' % (f, ad)].append(alt(x))
        else: diger[cn].append(alt(x))
    json.dump(dict(odalar=grup, yapi=yapi, kapi_aktorleri=kapi_ak, diger={k: v for k, v in diger.items()}), open(KD + 'oda_aktorleri.json', 'w', encoding='utf8'), ensure_ascii=False)
    print('envanter: yapi', len(yapi), 'oda gruplari', {k: len(v) for k, v in sorted(grup.items())}, 'oda disi', {k: len(v) for k, v in diger.items()})


# ------------------------------------------------------------------ yardimcilar
def rot_p(px, py, th):
    c = math.cos(math.radians(th)); s = math.sin(math.radians(th))
    return px * c - py * s, px * s + py * c


def rijit(obj, c0x, c0y, cx, cy, th):
    """Aktoru (c0x,c0y) merkezli th derece Z-donusumu + (cx,cy)'ye oteleme ile tasir. Euler yerine Transform bileseni
    kullanilir (pitch +-90 aktorlerde yaw eklemek gimbal-lock nedeniyle yanlis sonuc verir)."""
    M = u.MathLibrary
    T0 = obj.get_actor_transform()
    A = u.Transform(u.Vector(-c0x, -c0y, 0), u.Rotator(0, 0, 0), u.Vector(1, 1, 1))
    R = u.Transform(u.Vector(0, 0, 0), u.Rotator(0, 0, th), u.Vector(1, 1, 1))   # Rotator(roll, pitch, yaw)
    C = u.Transform(u.Vector(cx, cy, 0), u.Rotator(0, 0, 0), u.Vector(1, 1, 1))
    N = M.compose_transforms(M.compose_transforms(M.compose_transforms(T0, A), R), C)
    obj.modify(); obj.set_actor_transform(N, False, True)

MER_ESKI = dict(merkez=[1351, 690], yari=[617, 131])   # iki katin merdiven odasi + rampa sinirlayici kutusu (eski dunya)
RAMPA_ESKI = [983, 713, 1280, 820]                     # 1. kat rampa kutusu (eski dunya)


def mev_yukle():
    m = yukle('mevcut_kroki.json')
    for f in ('1', '2'):
        for o in m['kat'][f]['odalar']:
            if o['ad'] == 'Merdiven':
                o['merkez'] = list(MER_ESKI['merkez']); o['yari'] = list(MER_ESKI['yari'])
    return m


def merdiven_th(krok, mev):
    eo = next(o for o in mev['kat']['1']['odalar'] if o['ad'] == 'Merdiven')
    yn = next(o for o in krok['kat']['1']['odalar'] if o['ad'] == 'Merdiven')
    ek = [d['konum'][:2] for d in mev['kat']['1']['kapilar'] if d['oda_adi'] == 'Merdiven' and d['tur'] != 'oda-oda']
    yk = [k['konum'] for k in yn['kapilar']]
    return oda_donusumu(eo, yn, ek, yk), eo, yn


def merdiven_deligi(krok, mev):
    th, eo, yn = merdiven_th(krok, mev)
    r = RAMPA_ESKI; pay = 40
    pts = [(r[0] - pay, r[1] - pay), (r[2] + pay, r[1] - pay), (r[2] + pay, r[3] + pay), (r[0] - pay, r[3] + pay)]
    out = []
    for x, y in pts:
        dx, dy = rot_p(x - eo['merkez'][0], y - eo['merkez'][1], th)
        out.append((yn['merkez'][0] + dx, yn['merkez'][1] + dy))
    xs = [q[0] for q in out]; ys = [q[1] for q in out]
    rr = yn['dikdortgen']
    return (max(min(xs), rr[0]), max(min(ys), rr[1]), min(max(xs), rr[2]), min(max(ys), rr[3]))


def parcala(rect, hole):
    X0, Y0, X1, Y1 = rect
    h0, h1, h2, h3 = max(hole[0], X0), max(hole[1], Y0), min(hole[2], X1), min(hole[3], Y1)
    if h0 >= h2 or h1 >= h3: return [rect]
    out = []
    if h0 > X0: out.append((X0, Y0, h0, Y1))
    if h2 < X1: out.append((h2, Y0, X1, Y1))
    if h1 > Y0: out.append((h0, Y0, h2, h1))
    if h3 < Y1: out.append((h0, h3, h2, Y1))
    return out



def oda_donusumu(eski, yeni, eski_kapilar, yeni_kapilar):
    """Yeni oda dikdortgeni (dikdortgen) ve kapi yonune gore {0,90,180,270}'den uygun donus."""
    if 'th' in yeni: return yeni['th']
    w, h = 2 * eski['yari'][0], 2 * eski['yari'][1]
    x0, y0, x1, y1 = yeni['dikdortgen']; nw, nh = x1 - x0, y1 - y0
    ayni = abs(w - nw) < 15 and abs(h - nh) < 15
    cands = (0, 180) if ayni else (90, 270)
    if not ayni and not (abs(w - nh) < 15 and abs(h - nw) < 15): cands = (0, 90, 180, 270)
    # kapi yon hizalama
    best = (1e9, cands[0])
    if eski_kapilar and yeni_kapilar:
        ek = eski_kapilar[0]; yk = yeni_kapilar[0]
        ea = math.degrees(math.atan2(ek[1] - eski['merkez'][1], ek[0] - eski['merkez'][0]))
        ya = math.degrees(math.atan2(yk[1] - yeni['merkez'][1], yk[0] - yeni['merkez'][0]))
        for th in cands:
            d = abs((ea + th - ya + 180) % 360 - 180)
            if d < best[0]: best = (d, th)
    return best[1]


# ------------------------------------------------------------------ 2) tasi
def adim_tasi(krok, mev, env):
    sub = u.get_editor_subsystem(u.EditorActorSubsystem)
    acts = {alt(x): x for x in sub.get_all_level_actors()}
    log = []
    for f in (1, 2):
        yeni_odalar = {o['ad']: o for o in krok['kat'][str(f)]['odalar']}
        for eo in mev['kat'][str(f)]['odalar'] + [dict(ad='Güvenlik Odası', merkez=[1202, 1445], yari=[460, 420])]:
            ad = eo['ad']
            if ad not in yeni_odalar: log.append('oda yok %s' % ad); continue
            yn = yeni_odalar[ad]
            ek = [d['konum'][:2] for d in mev['kat'][str(f)]['kapilar'] if d['oda_adi'] == ad and d['tur'] != 'oda-oda'] if ad != 'Güvenlik Odası' else []
            yk = [k['konum'] for k in yn['kapilar']]
            th = merdiven_th(krok, mev)[0] if ad == 'Merdiven' else oda_donusumu(eo, yn, ek, yk)
            etiketler = env['odalar'].get('%d|%s' % (f, ad), [])
            for lb in etiketler:
                x = acts.get(lb)
                if not x: continue
                rijit(x, eo['merkez'][0], eo['merkez'][1], yn['merkez'][0], yn['merkez'][1], th)
            log.append('%d|%s: %d aktor, donus %d' % (f, ad, len(etiketler), th))
    print('\n'.join(log))
    return log


# ------------------------------------------------------------------ 3) yapi (esik tabanli izgara bloklari)
def yapi_bloklari(krok, f):
    """Dolu (duvar) bloklari: footprint - (koridor + oda ici + kapi aciklari); 10 cm izgara, saf python."""
    kk = krok['kat'][str(f)]
    tk = [krok['kat'][g] for g in ('1', '2')]
    xs = [r[0] for k_ in tk for r in k_['koridor_dikdortgen']] + [o['dikdortgen'][0] for k_ in tk for o in k_['odalar']]
    ys = [r[1] for k_ in tk for r in k_['koridor_dikdortgen']] + [o['dikdortgen'][1] for k_ in tk for o in k_['odalar']]
    xe = [r[2] for k_ in tk for r in k_['koridor_dikdortgen']] + [o['dikdortgen'][2] for k_ in tk for o in k_['odalar']]
    ye = [r[3] for k_ in tk for r in k_['koridor_dikdortgen']] + [o['dikdortgen'][3] for k_ in tk for o in k_['odalar']]
    X0, Y0, X1, Y1 = min(xs) - 60, min(ys) - 60, max(xe) + 60, max(ye) + 60
    C = 10
    nx = int(math.ceil((X1 - X0) / C)); ny = int(math.ceil((Y1 - Y0) / C))
    bos = [bytearray(nx) for _ in range(ny)]
    def doldur(r, v):
        i0 = max(int(math.floor((r[0] - X0) / C)), 0); i1 = min(int(math.ceil((r[2] - X0) / C)), nx)
        j0 = max(int(math.floor((r[1] - Y0) / C)), 0); j1 = min(int(math.ceil((r[3] - Y0) / C)), ny)
        if i1 <= i0: return
        bl = bytes([v]) * (i1 - i0)
        for j in range(j0, j1): bos[j][i0:i1] = bl
    for r in kk['koridor_dikdortgen']: doldur(r, 1)
    for g in kk.get('gecitler', []):
        gx, gy = g['konum']; sr = g['segrect']
        if g['kenar'] == 'sol':   # yatay olmayan (dikey) koridor => kapi X boyunca: cubuk x=segrect, y sabit
            pass
        if g['eksen'] == 'x':      # dikey koridor, kapi X boyunca
            doldur((sr[0], gy - 12, sr[2], gy + 12), 0); doldur((gx - 45, gy - 12, gx + 45, gy + 12), 1)
        else:                      # yatay koridor, kapi Y boyunca
            doldur((gx - 12, sr[1], gx + 12, sr[3]), 0); doldur((gx - 12, gy - 45, gx + 12, gy + 45), 1)
    for o in kk['odalar']:
        doldur(o['dikdortgen'], 1)
        for k in o['kapilar']:
            kx, ky = k['konum']; h = 45
            if k['kenar'] in ('sol', 'sag'): doldur((kx - 12, ky - h, kx + 12, ky + h), 1)
            else: doldur((kx - h, ky - 12, kx + h, ky + 12), 1)
    # ince kabuk: bos hucrelerin 3 hucre (30 cm) cevresi dolu; gerisi hic yapilmaz (disaridan katı blok gorunmesin)
    R = 3
    yat = []
    for j in range(ny):
        row = bos[j]; pre = [0] * (nx + 1)
        for i in range(nx): pre[i + 1] = pre[i] + row[i]
        yat.append(bytearray(1 if pre[min(nx, i + R + 1)] - pre[max(0, i - R)] else 0 for i in range(nx)))
    dil = []
    for j in range(ny):
        r_ = bytearray(nx)
        for jj in range(max(0, j - R), min(ny, j + R + 1)):
            rr = yat[jj]
            for i in range(nx):
                if rr[i]: r_[i] = 1
        dil.append(r_)
    kabuk = [[1 if (dil[j][i] and not bos[j][i]) else 0 for i in range(nx)] for j in range(ny)]
    iz = [[1 if dil[j][i] else 0 for i in range(nx)] for j in range(ny)]

    def birlestir(rows):
        out = []; acik = {}
        for j in range(ny + 1):
            satir = [0] * nx if j >= ny else rows[j]
            kosu = []; i = 0
            while i < nx:
                if satir[i]:
                    k2 = i
                    while k2 + 1 < nx and satir[k2 + 1]: k2 += 1
                    kosu.append((i, k2 + 1)); i = k2 + 1
                else: i += 1
            yeni_ = {}
            for kz in kosu: yeni_[kz] = acik.pop(kz) if kz in acik else j
            for kz, j0 in acik.items(): out.append((kz[0], j0, kz[1], j))
            acik = yeni_
        return [(X0 + b_[0] * C, Y0 + b_[1] * C, X0 + b_[2] * C, Y0 + b_[3] * C) for b_ in out]
    return birlestir(kabuk), (X0, Y0, X1, Y1), birlestir(iz)


def adim_yapi(krok, mev, env, kisim):
    """kisim: 'sil' | 'bloklar1' | 'bloklar2' | 'plakalar'"""
    sub = u.get_editor_subsystem(u.EditorActorSubsystem)
    D = '/Game/Mahzen/Materyal/'
    cube = u.load_asset('/Engine/BasicShapes/Cube')
    mats = [u.load_asset(D + n) for n in ('MI_Mahzen_Duvar_Tugla_A', 'MI_Mahzen_Duvar_Tas_A', 'MI_Mahzen_Duvar_Tugla_B', 'MI_Mahzen_Duvar_Tas_B')]
    if kisim == 'sil':
        acts = {alt(x): x for x in sub.get_all_level_actors()}
        n = 0
        for lb in env['yapi']:
            x = acts.get(lb)
            if x:
                x.destroy_actor(); n += 1
        for x in list(sub.get_all_level_actors()):
            if alt(x).startswith('KrokiV2_'): x.destroy_actor()
        print('yapi silindi', n)
        return
    f = int(kisim[-1]) if kisim.startswith('bloklar') else None
    if f:
        bl, (X0, Y0, X1, Y1), _iz = yapi_bloklari(krok, f)
        zt = ZT[f]
        for i, b in enumerate(bl):
            w, h = b[2] - b[0], b[3] - b[1]
            a = u.EditorLevelLibrary.spawn_actor_from_class(u.StaticMeshActor, u.Vector((b[0] + b[2]) / 2, (b[1] + b[3]) / 2, zt + 134))
            a.set_actor_label('KrokiV2_Duvar_K%d_%04d' % (f, i)); a.set_folder_path('Mahzen/KrokiV2')
            c = a.static_mesh_component; c.set_static_mesh(cube); c.set_material(0, mats[((int(b[0] // 800) * 7 + int(b[1] // 800) * 13) % 4)])
            a.set_actor_scale3d(u.Vector(w / 100, h / 100, 2.68))
        print('kat', f, 'blok', len(bl), 'sinir', X0, Y0, X1, Y1)
    if kisim == 'plakalar':
        hole = merdiven_deligi(krok, mev)
        plan = [(1, 'Zemin', ZT[1] - 12.5, 25, 'MI_Mahzen_Zemin_TasPlaka_A', False), (1, 'Tavan', ZT[1] + 268 - 2.5, 5, 'MI_Mahzen_Tavan_Siva', True),
                (2, 'Zemin', ZT[2] - 12.5, 25, 'MI_Mahzen_Zemin_TasPlaka_A', True), (2, 'Tavan', ZT[2] + 268 - 2.5, 5, 'MI_Mahzen_Tavan_Siva', False),
                (2, 'Cati', ZT[2] + 268 + 12.5, 25, 'MI_Mahzen_Duvar_Tas_A', False)]
        sn = 0
        for f, tur, z, kal, mat, delikli in plan:
            _, _sn, iz_ = yapi_bloklari(krok, f)
            parcalar = [q for r0 in iz_ for q in (parcala(r0, hole) if delikli else [r0])]
            for r in parcalar:
                a_ = u.EditorLevelLibrary.spawn_actor_from_class(u.StaticMeshActor, u.Vector((r[0] + r[2]) / 2, (r[1] + r[3]) / 2, z))
                a_.set_actor_label('KrokiV2_%s_K%d_%d_%02d' % (tur, f, int(kal), sn)); sn += 1; a_.set_folder_path('Mahzen/KrokiV2')
                c = a_.static_mesh_component; c.set_static_mesh(cube); c.set_material(0, u.load_asset(D + mat))
                a_.set_actor_scale3d(u.Vector((r[2] - r[0]) / 100, (r[3] - r[1]) / 100, kal / 100))
        print('plakalar tamam; merdiven deligi', [round(v) for v in hole])


# ------------------------------------------------------------------ 4) kapilar (v2: kapi kasasi ana, kapi cocuk)
def adim_kapilar(krok, mev, env):
    """bp_kapi aktorleri SM_DoorFrame kasalarinin COCUGUDUR: kasa tasininca kapi izler. Kasa (ya da kasasiz kapi)
    yaw-rotasyon + oteleme ile (eski kapi merkezi -> yeni kapi merkezi) rijit tasinir; pitch/roll korunur."""
    sub = u.get_editor_subsystem(u.EditorActorSubsystem)
    tum = sub.get_all_level_actors()
    kapilar = [x for x in tum if x.get_class().get_name() == 'bp_kapı_C']

    def oku(x, k):
        try:
            return x.get_editor_property(k)
        except Exception:
            return None
    eski = {1: [], 2: []}
    for d in kapilar:
        p = d.get_actor_location(); f = kat_of(p.z)
        par = d.get_attach_parent_actor()
        fw = d.get_actor_forward_vector(); L = math.hypot(fw.x, fw.y)
        if L < 0.3:   # yatay degil: yaw'dan turet
            yw = d.get_actor_rotation().yaw; fw = u.Vector(math.cos(math.radians(yw)), math.sin(math.radians(yw)), 0); L = 1.0
        fxy = (fw.x / L, fw.y / L)
        eski[f].append(dict(a=d, ad=alt(d), p=p, f=fxy, par=par, key=str(oku(d, 'gerekenanahtar') or ''), muhur=str(oku(d, 'GerekliMuhurAdi') or ''), oda=str(oku(d, 'OdaAdi') or '')))
    log = []; kullanilan = set()
    for f in (1, 2):
        kk = krok['kat'][str(f)]
        slotlar = []
        for o in kk['odalar']:
            for i, kp in enumerate(o['kapilar']): slotlar.append((o, i, kp))
        for g in kk.get('gecitler', []):
            slotlar.append((dict(ad='#GECIT', merkez=[0, 0], yari=[0, 0]), 0, dict(konum=g['konum'], kenar=g['kenar'], eski=g['eski'])))
        for o, i, kp in slotlar:
            ad = o['ad']; hedef = None
            if kp.get('eski'):
                hedef = next((e for e in eski[f] if e['ad'] == kp['eski'] and e['ad'] not in kullanilan), None)
            for e in ([] if hedef else eski[f]):
                if e['ad'] in kullanilan: continue
                ok = ('güvenlik' in e['key'].lower()) if ad == 'Güvenlik Odası' else (e['oda'] == ad)
                if ok: hedef = e; break
            if hedef is None:
                for e in eski[f]:
                    if e['ad'] not in kullanilan: hedef = e; break
            if hedef is None:
                log.append('KAPI YOK: %d %s' % (f, ad)); continue
            kullanilan.add(hedef['ad'])
            ref = next((e for e in eski[f] if 'güvenlik' in e['key'].lower()), None) if ad == 'Güvenlik Odası' else next((e for e in eski[f] if e['oda'] == ad and e['key']), None)
            a = hedef['a']
            if ad == '#GECIT': ref = None
            if ref:
                a.set_editor_property('gerekenanahtar', ref['key']); a.set_editor_property('GerekliMuhurAdi', ref['muhur'])
            zc = 445.0 if f == 1 else 740.0
            if ad != '#GECIT':
                a.set_editor_property('OdaAdi', ad)
                a.set_editor_property('OdaMerkez', u.Vector(o['merkez'][0], o['merkez'][1], zc))
                a.set_editor_property('OdaYariBoyut', u.Vector(o['yari'][0], o['yari'][1], 155.0))
            # eski kapi merkezi (menteşe + ileri*52) ve yeni merkez
            fx, fy = hedef['f']; cx0, cy0 = hedef['p'].x + fx * 52, hedef['p'].y + fy * 52
            cx, cy = kp['konum']
            # yeni genislik yonu: duvar normaline dik; iki adaydan donusu kucuk olan
            cands = [(0.0, 1.0), (0.0, -1.0)] if kp['kenar'] in ('sol', 'sag') else [(1.0, 0.0), (-1.0, 0.0)]
            a0 = math.degrees(math.atan2(fy, fx)); best = None
            for cxn, cyn in cands:
                dlt = (math.degrees(math.atan2(cyn, cxn)) - a0 + 180) % 360 - 180
                if best is None or abs(dlt) < abs(best): best = dlt
            dlt = best
            # kapi kasasina bagliysa bagi kopar (dunya konumu korunur); kasa ve kapi ayri ayri, dunya Z ekseninde kuvaterniyonla doner
            par = hedef['par']
            if par:
                try: a.detach_from_actor(u.DetachmentRule.KEEP_WORLD, u.DetachmentRule.KEEP_WORLD, u.DetachmentRule.KEEP_WORLD)
                except Exception as ex: log.append('detach hata %s: %s' % (alt(a), str(ex)[:80]))
            for obj in ([a] + ([par] if par else [])):
                rijit(obj, cx0, cy0, cx, cy, dlt)
            ana = par if par else a
            hedef['yeni_slot'] = (ad, i)
            log.append('%d %s kapi%d -> %s (%.0f,%.0f) donus %.0f ana=%s' % (f, ad, i, hedef['ad'], cx, cy, dlt, alt(ana)))
    for f in (1, 2):
        grup = collections.defaultdict(list)
        for e in eski[f]:
            if 'yeni_slot' in e: grup[e['yeni_slot'][0]].append(e)
        for ad, lst in grup.items():
            if len(lst) == 2:
                lst[0]['a'].set_editor_property('EslesenKapi', lst[1]['a']); lst[1]['a'].set_editor_property('EslesenKapi', lst[0]['a'])
            else:
                lst[0]['a'].set_editor_property('EslesenKapi', None)
    sil = 0
    for f in (1, 2):
        for e in eski[f]:
            if 'yeni_slot' not in e:
                par = e['par']; e['a'].destroy_actor(); sil += 1
                if par:
                    try: par.destroy_actor()
                    except Exception: pass
    # kapisiz kalan kasalar
    kaybolan = 0
    kasa_kullanilan = {alt(e['par']) for f in (1, 2) for e in eski[f] if 'yeni_slot' in e and e['par']}
    for x in sub.get_all_level_actors():
        if isinstance(x, u.StaticMeshActor) and x.static_mesh_component.static_mesh and x.static_mesh_component.static_mesh.get_name() == 'SM_DoorFrame':
            if x.get_actor_label() not in kasa_kullanilan:
                x.destroy_actor(); kaybolan += 1
    print('\n'.join(log)); print('kullanilmayan kapi silindi', sil, 'kapisiz kasa silindi', kaybolan)


# ------------------------------------------------------------------ 5) koridor aktorleri
def yol_ornekleri(kk, aralik):
    pts = []
    for y in kk['koridor_yollar']:
        n = y['noktalar']
        for a, b in zip(n[:-1], n[1:]):
            L = math.hypot(b[0] - a[0], b[1] - a[1])
            if L < 1: continue
            k = max(1, int(L // aralik))
            for i in range(k + 1):
                t = i / k; pts.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, math.degrees(math.atan2(b[1] - a[1], b[0] - a[0]))))
    out = []
    for p in pts:
        if all(math.hypot(p[0] - q[0], p[1] - q[1]) > aralik * 0.5 for q in out): out.append(p)
    return out


def adim_koridor(krok, mev, env):
    import random
    rnd = random.Random(1411)
    sub = u.get_editor_subsystem(u.EditorActorSubsystem)
    tum = sub.get_all_level_actors()
    kd = {f: krok['kat'][str(f)] for f in (1, 2)}
    odalar = {f: [dict(ad=o['ad'], merkez=o['merkez'], yari=o['yari']) for o in mev['kat'][str(f)]['odalar']] + [dict(ad='Güvenlik Odası', merkez=[1202, 1445], yari=[460, 420])] for f in (1, 2)}
    yeni_oda = {f: [dict(ad=o['ad'], merkez=o['merkez'], yari=o['yari']) for o in kd[f]['odalar']] for f in (1, 2)}
    dagit = collections.defaultdict(lambda: {1: [], 2: []})
    sil = []
    for x in tum:
        cn = x.get_class().get_name(); lb = alt(x)
        if lb.startswith('KrokiV2_'): continue
        p = x.get_actor_location()
        f, ad = odayi_bul(p.x, p.y, p.z, yeni_oda)   # tasinan icerik yeni oda kutularinda
        if ad: continue
        if cn in ('TargetPoint', 'PointLight', 'LocalFogVolume', 'CameraActor', 'SkeletalMeshActor', 'bm_key_C', 'RectLight'):
            dagit[cn][f].append(x)
        elif cn in ('DecalActor', 'BP_KoridorDekor_C') or (isinstance(x, u.StaticMeshActor) and not (x.static_mesh_component.static_mesh and x.static_mesh_component.static_mesh.get_name() == 'SM_DoorFrame')):
            sil.append(x)
    n_sil = 0
    for x in sil:
        try:
            x.destroy_actor(); n_sil += 1
        except Exception:
            pass
    say = {}
    for cn, byf in dagit.items():
        for f, lst in byf.items():
            if not lst: continue
            toplam = sum(abs(a[0] - b[0]) + abs(a[1] - b[1]) for y in kd[f]['koridor_yollar'] for a, b in zip(y['noktalar'][:-1], y['noktalar'][1:]))
            aralik = max(70.0, toplam / max(1, len(lst)))
            ornek = yol_ornekleri(kd[f], aralik)
            if cn in ('SkeletalMeshActor', 'bm_key_C'): rnd.shuffle(ornek)
            for i, x in enumerate(lst):
                s = ornek[i % len(ornek)]; p = x.get_actor_location(); r = x.get_actor_rotation()
                x.modify(); x.set_actor_location_and_rotation(u.Vector(s[0], s[1], p.z), u.Rotator(r.roll, r.pitch, s[2] if cn == 'CameraActor' else r.yaw), False, True)  # Rotator(roll, pitch, yaw)
            say['%s kat%d' % (cn, f)] = len(lst)
    for x in tum:
        if x.get_class().get_name() == 'PlayerStart':
            b = kd[1]['baslangic']; p = x.get_actor_location(); x.modify(); x.set_actor_location(u.Vector(b[0], b[1], p.z), False, True)
            print('PlayerStart ->', b)
    print('koridor: silinen', n_sil, 'dagitilan', say)


# ------------------------------------------------------------------ 6) navmesh
def adim_navmesh(krok, mev, env):
    xs = []; ys = []
    for f in ('1', '2'):
        for r in krok['kat'][f]['koridor_dikdortgen']: xs += [r[0], r[2]]; ys += [r[1], r[3]]
        for o in krok['kat'][f]['odalar']: xs += [o['dikdortgen'][0], o['dikdortgen'][2]]; ys += [o['dikdortgen'][1], o['dikdortgen'][3]]
    cx, cy = (min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2; w, h = max(xs) - min(xs) + 400, max(ys) - min(ys) + 400
    for x in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
        if x.get_class().get_name() == 'NavMeshBoundsVolume':
            o, e = x.get_actor_bounds(False); sc = x.get_actor_scale3d()
            hx, hy, hz = w / 2, h / 2, 650.0
            x.modify(); x.set_actor_location(u.Vector(cx, cy, 660.0), False, True)
            x.set_actor_scale3d(u.Vector(sc.x * hx / e.x, sc.y * hy / e.y, sc.z * hz / e.z))
            print('NavMeshBoundsVolume -> merkez', cx, cy, 'yari', hx, hy, hz)

# ------------------------------------------------------------------ 7) kapi onu acma (tasinan esyalar kapiyi kapatmasin)
def adim_kapi_onu(krok, mev, env):
    """Her kapinin iki yaninda (genislik 130, derinlik 2x130, yukseklik 10-190 cm) kalan esyayi kapi eksenine dik
    yonde, kapidan uzaga kaydirir (en az kaydirma). K1: icerik ayni, yalniz birkac esya birkac on cm yana kayar."""
    sub = u.get_editor_subsystem(u.EditorActorSubsystem)
    tum = sub.get_all_level_actors()
    kapilar = [x for x in tum if x.get_class().get_name() == 'bp_kapı_C' and (not globals().get('KAPI_FILTRE') or alt(x) in KAPI_FILTRE)]
    atla = ('bp_kapı_C', 'TargetPoint', 'PointLight', 'RectLight', 'DecalActor', 'LocalFogVolume', 'CameraActor', 'PlayerStart', 'NavMeshBoundsVolume', 'bm_key_C', 'neckale_C', 'BP_Not_C')
    adaylar = []
    for x in tum:
        cn = x.get_class().get_name(); lb = alt(x)
        if cn in atla or lb.startswith('KrokiV2_'): continue
        if isinstance(x, u.StaticMeshActor):
            mn = x.static_mesh_component.static_mesh.get_name() if x.static_mesh_component.static_mesh else ''
            if mn == 'SM_DoorFrame': continue
        o, e = x.get_actor_bounds(False)
        if e.x > 600 or e.y > 600: continue
        adaylar.append((x, o, e))
    tas = []; sayi = 0
    for d in kapilar:
        p = d.get_actor_location(); f = d.get_actor_forward_vector(); L = math.hypot(f.x, f.y)
        if L < 0.3:
            yw = math.radians(d.get_actor_rotation().yaw); fx, fy = math.cos(yw), math.sin(yw)
        else: fx, fy = f.x / L, f.y / L
        cx, cy = p.x + fx * 52, p.y + fy * 52; nx, ny = -fy, fx
        z0 = 351.7 if p.z < 500 else 644.7
        for x, o, e in adaylar:
            if o.z + e.z < z0 + 10 or o.z - e.z > z0 + 190 or e.z < 6: continue
            uu = (o.x - cx) * fx + (o.y - cy) * fy; vv = (o.x - cx) * nx + (o.y - cy) * ny
            eu = abs(fx) * e.x + abs(fy) * e.y; ev = abs(nx) * e.x + abs(ny) * e.y
            if abs(uu) < 65 + eu and vv - ev < 130 and vv + ev > -130:
                yon = 1.0 if uu >= 0 else -1.0
                kay = yon * (65 + eu + 10) - uu
                q = x.get_actor_location(); x.modify()
                x.set_actor_location(u.Vector(q.x + fx * kay, q.y + fy * kay, q.z), False, True)
                tas.append('%s <- %s (%.0f cm)' % (alt(x), alt(d), kay)); sayi += 1
    print('kapi onu acildi: %d esya kaydirildi' % sayi)
    for t in tas[:40]: print('  ', t)


# ------------------------------------------------------------------ 8) yapi icinde kalan oyun nesnelerini yurunebilir alana al
def adim_duzelt_dis(krok, mev, env):
    """TargetPoint/anahtar/kasa/muhur/not nesneleri dolu (duvar) alanda kaldiysa en yakin yurunebilir dikdortgenin icine alinir."""
    sub = u.get_editor_subsystem(u.EditorActorSubsystem)
    sinif_adlari = ('TargetPoint', 'bm_key_C', 'Bp_Kasa_C', 'neckale_C', 'BP_Not_C', 'SkeletalMeshActor')
    n = 0; log = []
    for x in sub.get_all_level_actors():
        if x.get_class().get_name() not in sinif_adlari: continue
        p = x.get_actor_location(); f = 1 if p.z < 644.0 else 2; kk = krok['kat'][str(f)]
        dikd = [o['dikdortgen'] for o in kk['odalar']] + [r for r in kk['koridor_dikdortgen']]
        if any(r[0] + 15 <= p.x <= r[2] - 15 and r[1] + 15 <= p.y <= r[3] - 15 for r in dikd): continue
        best = None
        for r in dikd:
            cx = min(max(p.x, r[0] + 40), r[2] - 40); cy = min(max(p.y, r[1] + 40), r[3] - 40)
            d = math.hypot(cx - p.x, cy - p.y)
            if best is None or d < best[0]: best = (d, cx, cy)
        x.modify(); x.set_actor_location(u.Vector(best[1], best[2], p.z), False, True); n += 1
        log.append('%s %s %.0f cm' % (x.get_class().get_name(), alt(x), best[0]))
    print('yapi icinde kalan %d nesne yurunebilir alana alindi' % n)
    for l in log[:30]: print('  ', l)


# ------------------------------------------------------------------ 9) koridora denk gelen oda esyalarini odasina al
def adim_koridor_temizle(krok, mev, env):
    """Merkezi koridor dikdortgeninin icine dusen esyalar (oda kenarinda kalip tasinirken koridora taşan) odanin icine alinir:
    adinda oda adi varsa o oda, yoksa en yakin oda. Boylece koridor yurunebilir kalir (navmesh)."""
    import random
    rnd = random.Random(7)
    sub = u.get_editor_subsystem(u.EditorActorSubsystem)
    ipucu = {'yatak': 'Yatak Odası', 'cocuk': 'Çocuk Odası', 'depo': 'Depo', 'kutuphane': 'Kütüphane', 'lavabo': 'Lavabo', 'mutfak': 'Mutfak', 'mut_': 'Mutfak',
             'ofis': 'Ofis', 'salon': 'Salon', 'tapinak': 'Tapınak', 'merdiven': 'Merdiven', 'gv_': 'Güvenlik Odası', 'guvenlik': 'Güvenlik Odası'}
    atla = ('TargetPoint', 'PointLight', 'RectLight', 'DecalActor', 'LocalFogVolume', 'CameraActor', 'PlayerStart', 'NavMeshBoundsVolume', 'bp_kapı_C',
            'bm_key_C', 'AnahtarDagitici', 'Emitter', 'AmbientSound', 'SkyAtmosphere', 'ExponentialHeightFog', 'VolumetricCloud', 'WorldPartitionMiniMap')
    n = 0; log = []
    for x in sub.get_all_level_actors():
        cn = x.get_class().get_name(); lb = alt(x)
        if cn in atla or lb.startswith('KrokiV2_'): continue
        if isinstance(x, u.StaticMeshActor) and x.static_mesh_component.static_mesh and x.static_mesh_component.static_mesh.get_name() == 'SM_DoorFrame': continue
        p = x.get_actor_location(); f = 1 if p.z < 644.0 else 2; kk = krok['kat'][str(f)]
        in_oda = any(o['dikdortgen'][0] <= p.x <= o['dikdortgen'][2] and o['dikdortgen'][1] <= p.y <= o['dikdortgen'][3] for o in kk['odalar'])
        if in_oda: continue
        if not any(r[0] + 15 <= p.x <= r[2] - 15 and r[1] + 15 <= p.y <= r[3] - 15 for r in kk['koridor_dikdortgen']): continue
        o_e, e_e = x.get_actor_bounds(False)
        if e_e.x > 400 or e_e.y > 400: continue
        adn = None; k = lb.lower().replace('ç', 'c').replace('ı', 'i').replace('ş', 's').replace('ğ', 'g').replace('ö', 'o').replace('ü', 'u')
        for ip, oad in ipucu.items():
            if ip in k: adn = oad; break
        odalar = kk['odalar']
        if adn: odalar = [o for o in odalar if o['ad'] == adn] or odalar
        best = min(odalar, key=lambda o: math.hypot(o['merkez'][0] - p.x, o['merkez'][1] - p.y))
        hx, hy = max(30, best['yari'][0] - 90), max(30, best['yari'][1] - 90)
        nx_ = best['merkez'][0] + rnd.uniform(-hx, hx); ny_ = best['merkez'][1] + rnd.uniform(-hy, hy)
        x.modify(); x.set_actor_location(u.Vector(nx_, ny_, p.z), False, True); n += 1
        log.append('%s -> %s' % (lb, best['ad']))
    print('koridora denk gelen %d esya odasina alindi' % n)
    for l in log[:30]: print('  ', l)


# ------------------------------------------------------------------ 3b) kapi konumu: oda icerigi tasindiktan sonra kapi onu bos yeri sec
def adim_kapi_konum(krok, mev, env):
    """Odanin koridora bakan duvari boyunca kapi icin 90 cm acikligin onunde esya OLMAYAN en uygun (ortaya yakin) konumu secer;
    krok JSON'u guncellenip kroki_<X>_son.json olarak yazilir (yapi bloklari bunu kullanir). Esya KAYDIRILMAZ."""
    sub = u.get_editor_subsystem(u.EditorActorSubsystem)
    tum = {alt(x): x for x in sub.get_all_level_actors()}
    atla = ('TargetPoint', 'PointLight', 'RectLight', 'DecalActor', 'LocalFogVolume', 'CameraActor', 'PlayerStart', 'bm_key_C', 'neckale_C', 'BP_Not_C')
    log = []
    for f in (1, 2):
        z0 = ZT[f]
        for o in krok['kat'][str(f)]['odalar']:
            etik = env['odalar'].get('%d|%s' % (f, o['ad']), [])
            kutu = []
            for lb in etik:
                x = tum.get(lb)
                if not x or x.get_class().get_name() in atla: continue
                oo, ee = x.get_actor_bounds(False)
                if ee.z < 6 or oo.z + ee.z < z0 + 10 or oo.z - ee.z > z0 + 190: continue
                kutu.append((oo.x, oo.y, ee.x, ee.y))
            for kp in o['kapilar']:
                d = o['dikdortgen']; k = kp['kenar']
                if k in ('alt', 'ust'):
                    uzun0, uzun1 = d[0] + 75, d[2] - 75; sabit = d[1] if k == 'alt' else d[3]; ic = 1.0 if k == 'alt' else -1.0
                else:
                    uzun0, uzun1 = d[1] + 75, d[3] - 75; sabit = d[0] if k == 'sol' else d[2]; ic = 1.0 if k == 'sol' else -1.0
                orta = kp['konum'][0] if k in ('alt', 'ust') else kp['konum'][1]
                adaylar = sorted([uzun0 + i * 30 for i in range(int(max(0, uzun1 - uzun0) // 30) + 1)], key=lambda t: abs(t - orta))
                kd_ = krok['kat'][str(f)]; sg_ = o.get('segment')
                if sg_ in kd_.get('koridor_adlari', []):
                    sr_ = kd_['koridor_dikdortgen'][kd_['koridor_adlari'].index(sg_)]; yat_ = (sr_[2] - sr_[0]) >= (sr_[3] - sr_[1])
                    a0_, a1_ = (sr_[0] + 80, sr_[2] - 80) if yat_ else (sr_[1] + 80, sr_[3] - 80)
                    gec_ = [(g_['konum'][0] if yat_ else g_['konum'][1]) for g_ in kd_.get('gecitler', []) if g_['segment'] == sg_]
                    flt = [t for t in adaylar if a0_ <= t <= a1_ and abs(t - orta) <= 150 and all(abs(t - gg) >= 160 for gg in gec_)]
                    if flt: adaylar = flt
                en = None
                for t in adaylar:
                    cnt = 0
                    for ox, oy, ex, ey in kutu:
                        if k in ('alt', 'ust'):
                            uu = ox - t; vv = (oy - sabit) * ic; eu, ev = ex, ey
                        else:
                            uu = oy - t; vv = (ox - sabit) * ic; eu, ev = ey, ex
                        if abs(uu) < 65 + eu and vv - ev < 130 and vv + ev > -10: cnt += 1
                    if en is None or cnt < en[0]: en = (cnt, t)
                    if cnt == 0: break
                t = en[1]
                eski = list(kp['konum'])
                kp['konum'] = [round(t), eski[1]] if k in ('alt', 'ust') else [eski[0], round(t)]
                log.append('%d %s: %s -> %s (engelleyen %d)' % (f, o['ad'], eski, kp['konum'], en[0]))
    json.dump(krok, open(KD + 'kroki_%s_son.json' % KROKI, 'w', encoding='utf8'), ensure_ascii=False)
    print('\n'.join(log))



def calistir():
    krok = yukle('kroki_%s_son.json' % KROKI) if (os.path.exists(KD + 'kroki_%s_son.json' % KROKI) and ADIM != 'kapi_konum') else yukle('kroki_%s.json' % KROKI)
    mev = mev_yukle()
    if ADIM == 'envanter':
        return adim_envanter()
    env = yukle('oda_aktorleri.json')
    if ADIM == 'tasi': return adim_tasi(krok, mev, env)
    if ADIM.startswith('yapi:'): return adim_yapi(krok, mev, env, ADIM.split(':')[1])
    if ADIM == 'kapilar': return adim_kapilar(krok, mev, env)
    if ADIM == 'koridor': return adim_koridor(krok, mev, env)
    if ADIM == 'navmesh': return adim_navmesh(krok, mev, env)
    if ADIM == 'kapi_onu': return adim_kapi_onu(krok, mev, env)
    if ADIM == 'kapi_konum': return adim_kapi_konum(krok, mev, env)
    if ADIM == 'duzelt_dis': return adim_duzelt_dis(krok, mev, env)
    if ADIM == 'koridor_temizle': return adim_koridor_temizle(krok, mev, env)
    print('bilinmeyen adim', ADIM)


try:
    calistir()
except Exception:
    traceback.print_exc()
