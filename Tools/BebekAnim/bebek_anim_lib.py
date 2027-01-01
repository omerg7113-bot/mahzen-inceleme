"""Bebek animasyon kutuphanesi (saf Python, UE/Blender gerektirmez).

Koordinat: bebegin mesh uzayi. Ileri = +Y, sag taraf = -X, yukari = +Z (cm). Sol/sag kemik adlari _l/_r.
Poz, parametre sozlugunden uretilir; kollar/bacaklar "aim" (yon vektoru) ile, omurga/bas Euler ile kurulur.
Cikti: her kare icin tum kemiklerin YEREL (ebeveyne gore) konum+kuaterniyonu (UE ile ayni kural: global = ebeveyn * yerel).
"""
import json, math, os

JSON_YOLU = os.environ.get('BEBEK_ISK', r"C:\Users\KULLANICI\Documents\Unreal Projects\anaoyun\SourceAssets\BebekAnim\bebek_iskelet.json")
FPS = 30

# ---------------------------------------------------------------- kuaterniyon (x,y,z,w), Hamilton
def mul(a, b):
    ax, ay, az, aw = a; bx, by, bz, bw = b
    return (aw*bx + ax*bw + ay*bz - az*by, aw*by - ax*bz + ay*bw + az*bx,
            aw*bz + ax*by - ay*bx + az*bw, aw*bw - ax*bx - ay*by - az*bz)
def conj(q): return (-q[0], -q[1], -q[2], q[3])
def norm(q):
    n = math.sqrt(sum(c*c for c in q)) or 1.0
    return tuple(c/n for c in q)
def rot(q, v):
    r = mul(mul(q, (v[0], v[1], v[2], 0.0)), conj(q)); return (r[0], r[1], r[2])
def aa(axis, deg):
    n = math.sqrt(sum(c*c for c in axis)) or 1.0; h = math.radians(deg) / 2; s = math.sin(h) / n
    return (axis[0]*s, axis[1]*s, axis[2]*s, math.cos(h))
IDQ = (0.0, 0.0, 0.0, 1.0)
def euler(rx, ry, rz): return mul(aa((0, 0, 1), rz), mul(aa((0, 1, 0), ry), aa((1, 0, 0), rx)))
def vsub(a, b): return (a[0]-b[0], a[1]-b[1], a[2]-b[2])
def vadd(a, b): return (a[0]+b[0], a[1]+b[1], a[2]+b[2])
def vlen(a): return math.sqrt(a[0]**2 + a[1]**2 + a[2]**2)
def vnorm(a):
    n = vlen(a) or 1.0; return (a[0]/n, a[1]/n, a[2]/n)
def cross(a, b): return (a[1]*b[2]-a[2]*b[1], a[2]*b[0]-a[0]*b[2], a[0]*b[1]-a[1]*b[0])
def dot(a, b): return a[0]*b[0] + a[1]*b[1] + a[2]*b[2]
def arc(a, b):
    """a -> b en kisa yay donusu."""
    d = dot(a, b)
    if d < -0.999999:
        ax = cross(a, (1, 0, 0));
        if vlen(ax) < 1e-3: ax = cross(a, (0, 1, 0))
        return norm((*vnorm(ax), 0.0))
    c = cross(a, b); return norm((c[0], c[1], c[2], 1.0 + d))
def slerp_pozitif(a, b, t):
    d = sum(x*y for x, y in zip(a, b))
    if d < 0: b = tuple(-x for x in b); d = -d
    if d > 0.9995: return norm(tuple(x + (y-x)*t for x, y in zip(a, b)))
    th = math.acos(d); s = math.sin(th)
    return tuple((math.sin((1-t)*th)*x + math.sin(t*th)*y) / s for x, y in zip(a, b))

# ---------------------------------------------------------------- iskelet
_ISK = json.load(open(JSON_YOLU))
SIRA = [b['ad'] for b in _ISK]
EBV = {b['ad']: (b['ebeveyn'] if b['ebeveyn'] not in (None, 'None', '') else None) for b in _ISK}
def _temiz(v): return tuple(0.0 if math.isnan(c) else c for c in v)
BOZUK = {b['ad'] for b in _ISK if any(math.isnan(c) for c in b['yerel']['t'] + b['global_']['t'])}   # kaynakta NaN: duzeltici kemikler, yazilmaz
RT = {b['ad']: _temiz(b['yerel']['t']) for b in _ISK}
# kok kemik olcegi (Blender FBX bazen 100 verir: cocuk yerel konumlar metre biriminde kalir)
UNIT = float(_ISK[0]['yerel']['s'][0]) if _ISK[0]['yerel']['s'][0] > 1e-6 else 1.0
RQ = {b['ad']: tuple(b['yerel']['q']) for b in _ISK}
RGQ = {b['ad']: tuple(b['global_']['q']) for b in _ISK}
RGT = {b['ad']: _temiz(b['global_']['t']) for b in _ISK}
COCUK = {}
for _b in SIRA:
    if EBV[_b]: COCUK.setdefault(EBV[_b], []).append(_b)

def yon_ref(b, c):
    return vnorm(vsub(RGT[c], RGT[b]))
# aim kemikleri ve hedef cocuklari
AIM_COCUK = {}
for s in 'rl':
    AIM_COCUK.update({f'upperarm_{s}': f'lowerarm_{s}', f'lowerarm_{s}': f'hand_{s}',
                      f'thigh_{s}': f'calf_{s}', f'calf_{s}': f'foot_{s}', f'foot_{s}': f'ball_{s}'})
    for _c in (f'middle_metacarpal_{s}', f'middle_01_{s}'):
        if _c in RT: AIM_COCUK[f'hand_{s}'] = _c; break
AIM_COCUK = {b: c for b, c in AIM_COCUK.items() if b in RT and c in RT}      # eksik kemikli iskeletler (parmaksiz bebek)
# varsayilan (dinlenme) yonler
REST_YON = {b: yon_ref(b, c) for b, c in AIM_COCUK.items()}

PARMAK = {}
for s in 'rl':
    palm_n = (1.0, 0.0, 0.0) if s == 'r' else (-1.0, 0.0, 0.0)      # avuc ici vucuda bakar (A-poz)
    zincirler = [(f'thumb_01_{s}', f'thumb_02_{s}', f'thumb_03_{s}'),
                 (f'index_01_{s}', f'index_02_{s}', f'index_03_{s}'),
                 (f'middle_01_{s}', f'middle_02_{s}', f'middle_03_{s}'),
                 (f'ring_01_{s}', f'ring_02_{s}', f'ring_03_{s}'),
                 (f'pinky_01_{s}', f'pinky_02_{s}', f'pinky_03_{s}')]
    for z in zincirler:
        agirlik = (25, 40, 40) if z[0].startswith('thumb') else (60, 85, 60)
        for i, b in enumerate(z):
            if b not in RT: continue
            if COCUK.get(b): d = yon_ref(b, COCUK[b][0])
            else: d = vnorm(vsub(RGT[b], RGT[EBV[b]]))
            n = vsub(palm_n, tuple(dot(palm_n, d) * c for c in d))
            if vlen(n) < 0.2: n = (0.0, 0.0, -1.0)
            PARMAK[b] = (vnorm(cross(d, vnorm(n))), agirlik[i], s)

# ---------------------------------------------------------------- poz cozucu
AYAKLAR = ('foot_r', 'foot_l', 'ball_r', 'ball_l')
def _rest_min_z():
    return min(RGT[b][2] for b in AYAKLAR)
REST_MIN_Z = _rest_min_z()

def cozu(p):
    """p: parametre sozlugu -> {kemik: (konum, yerel_q)} ve dunya konumlari."""
    g = lambda k, d=0.0: p.get(k, d)
    egil, yan, don = g('egil'), g('yan'), g('don')
    world = {}
    for b, w in zip(('spine_01', 'spine_02', 'spine_03', 'spine_04', 'spine_05'), (.15, .2, .25, .2, .2)):
        world[b] = euler(-egil*w, -yan*w, don*w)
    for b, w in (('neck_01', .3), ('neck_02', .3), ('head', .4)):
        world[b] = euler(-g('bas_egil')*w, -g('bas_yan')*w, g('bas_don')*w)
    world['pelvis'] = euler(-g('pelvis_egil'), -g('pelvis_yan'), g('pelvis_don'))
    for s, sg in (('r', 1), ('l', -1)):
        world[f'clavicle_{s}'] = euler(0, sg*g(f'omuz_{s}'), 0)
    aims = {k: v for k, v in p.items() if isinstance(v, tuple) and len(v) == 3}
    aimbone = {'ua_r': 'upperarm_r', 'la_r': 'lowerarm_r', 'ua_l': 'upperarm_l', 'la_l': 'lowerarm_l',
               'th_r': 'thigh_r', 'ca_r': 'calf_r', 'th_l': 'thigh_l', 'ca_l': 'calf_l',
               'el_r': 'hand_r', 'el_l': 'hand_l'}
    aim = {aimbone[k]: vnorm(v) for k, v in aims.items() if k in aimbone}
    kilit_ayak = {'foot_r', 'foot_l'} if g('ayak_serbest') < 0.5 else set()

    pg = {}; gt = {}; ofs = (g('px'), g('py'), g('pz'))
    def yap(ofs_z):
        for b in SIRA:
            par = EBV[b]
            pgp = pg[par] if par else IDQ
            pg0 = mul(pgp, RQ[b])
            if b in kilit_ayak:
                pg[b] = RGQ[b]
            elif b in aim:
                c = AIM_COCUK[b]
                dir0 = vnorm(rot(pg0, RT[c]))
                pg[b] = mul(arc(dir0, aim[b]), pg0)
            elif b in PARMAK:
                eks, ag, s = PARMAK[b]
                A = mul(pgp, conj(RGQ[par])) if par else IDQ
                curl = g(f'tut_{s}')
                d = aa(rot(A, eks), ag * curl) if curl else IDQ
                pg[b] = mul(d, pg0)
            elif b in world:
                pg[b] = mul(world[b], pg0)
            else:
                pg[b] = pg0
            if par is None: gt[b] = (0.0, 0.0, 0.0)
            else:
                gt[b] = vadd(gt[par], rot(pgp, tuple(c * UNIT for c in RT[b])))
                if b == 'pelvis': gt[b] = vadd(gt[b], (ofs[0], ofs[1], ofs_z))
    yap(ofs[2])
    if g('zemin') > 0.5:
        mn = min(gt[b][2] for b in AYAKLAR)
        yap(REST_MIN_Z - mn + ofs[2] - 0.0)  # pz: zemine eklenen yukseklik
    sonuc = {}
    for b in SIRA:
        par = EBV[b]
        lq = norm(mul(conj(pg[par]), pg[b])) if par else IDQ
        lt = RT[b]
        if b == 'pelvis':
            # pelvis konumu KOK uzayina cevrilir (kok donuk/olcekli olabilir: Blender FBX), birim olcegine bolunur
            lt = rot(conj(pg[par]), tuple(c / UNIT for c in vsub(gt['pelvis'], gt[par])))
        sonuc[b] = (lt, lq)
    return sonuc, gt

# ---------------------------------------------------------------- anahtar kare + orneklem
def lerp(a, b, t):
    if isinstance(a, tuple): return tuple(x + (y-x)*t for x, y in zip(a, b))
    return a + (b-a)*t
def kolay(t, tip):
    if tip == 'L': return t
    if tip == 'I': return t*t
    if tip == 'O': return 1 - (1-t)*(1-t)
    if tip == 'H': return 1.0 if t >= 1.0 else 0.0
    return t*t*(3 - 2*t)

def param_zaman(keys, t):
    """keys: [(zaman, {param: deger}, kolay)]; eksik parametre onceki degeri tasir."""
    tam = []; cur = {}
    for z, d, k in keys:
        cur = {**cur, **d}; tam.append((z, dict(cur), k))
    if t <= tam[0][0]: return dict(tam[0][1])
    for i in range(1, len(tam)):
        z0, d0, _ = tam[i-1]; z1, d1, k1 = tam[i]
        if t <= z1:
            u = kolay((t - z0) / max(z1 - z0, 1e-6), k1)
            out = {}
            for k in set(d0) | set(d1):
                a = d0.get(k, d1.get(k)); b = d1.get(k, a)
                out[k] = lerp(a, b, u) if a is not None else b
            return out
    return dict(tam[-1][1])

def tit(p, t):
    a = p.get('tit', 0.0)
    if a:
        p['bas_don'] = p.get('bas_don', 0.0) + a*(math.sin(t*61) + .6*math.sin(t*37 + 1))
        p['bas_yan'] = p.get('bas_yan', 0.0) + a*.7*math.sin(t*53 + 2)
        p['don'] = p.get('don', 0.0) + a*.5*math.sin(t*47 + 3)
    return p

def klip_ornekle(klip):
    sure = klip['sure']; n = int(round(sure * FPS)) + 1
    kareler = []; dunyalar = []
    for i in range(n):
        t = i / FPS
        p = tit(param_zaman(klip['keys'], t), t)
        poz, gt = cozu(p)
        kareler.append(poz); dunyalar.append(gt)
    return kareler, dunyalar

# ---------------------------------------------------------------- yon yardimcilari
def AR(out, fwd, up): return vnorm((-out, fwd, up))     # sag taraf: disa = -X
def AL(out, fwd, up): return vnorm((out, fwd, up))
TEMEL = {k: REST_YON[v] for k, v in {
    'ua_r': 'upperarm_r', 'la_r': 'lowerarm_r', 'ua_l': 'upperarm_l', 'la_l': 'lowerarm_l',
    'th_r': 'thigh_r', 'ca_r': 'calf_r', 'th_l': 'thigh_l', 'ca_l': 'calf_l'}.items()}

# ---------------------------------------------------------------- klipler
# Ortak pozlar
C_TH = dict(th_r=AR(.12, .85, -.5), th_l=AL(.12, .85, -.5), ca_r=AR(0, -.25, -.97), ca_l=AL(0, -.25, -.97))
KOL_ARKA = dict(ua_r=AR(.25, -.65, -.7), la_r=AR(.2, -.75, -.6), ua_l=AL(.25, -.65, -.7), la_l=AL(.2, -.75, -.6))

KLIPLER = {}

# 0) HAZIRLIK: cömelir, kollar arkada, kafa kilitli bakar, titrer (dongu olarak da kullanilabilir)
KLIPLER['Bebek_Hazirla'] = dict(sure=0.8, keys=[
    (0.00, dict(zemin=1, **TEMEL), 'S'),
    (0.28, dict(zemin=1, egil=38, bas_egil=-34, tut_r=.5, tut_l=.5, **C_TH, **KOL_ARKA), 'S'),
    (0.34, dict(egil=42, bas_egil=-38, pz=-1.5), 'S'),
    (0.80, dict(tit=1.6, egil=40, bas_egil=-36, pz=0.0), 'S'),
])

# 1) SICRAMA: bacaklar fisek gibi acilir, govde ileri uzanir, eller ileri, saga fener
KLIPLER['Bebek_Sicra'] = dict(sure=0.5, keys=[
    (0.00, dict(zemin=1, egil=40, bas_egil=-38, tut_r=.5, tut_l=.5, **C_TH, **KOL_ARKA), 'S'),
    (0.07, dict(zemin=1, egil=52, bas_egil=-40, pz=0, ayak_serbest=0,
                th_r=AR(.1, .5, -.85), th_l=AL(.1, .5, -.85), ca_r=AR(0, -.3, -.95), ca_l=AL(0, -.3, -.95),
                ua_r=AR(.2, -.3, -.9), la_r=AR(.2, -.4, -.8), ua_l=AL(.2, -.3, -.9), la_l=AL(.2, -.4, -.8)), 'O'),
    (0.14, dict(zemin=0, ayak_serbest=1, egil=34, bas_egil=-34, tut_r=.15, tut_l=.2, pz=0,
                th_r=AR(.1, -.5, -.85), th_l=AL(.15, -.45, -.88), ca_r=AR(0, -.8, -.6), ca_l=AL(0, -.75, -.65),
                ua_r=AR(.2, .8, .55), la_r=AR(.1, .95, .3), ua_l=AL(.25, .75, .6), la_l=AL(.2, .9, .4)), 'O'),
    (0.34, dict(egil=26, bas_egil=-28, th_r=AR(.12, -.65, -.75), th_l=AL(.2, -.55, -.8),
                ca_r=AR(0, -.9, -.45), ca_l=AL(0, -.85, -.5),
                ua_r=AR(.1, .95, .25), la_r=AR(.05, 1, .1), ua_l=AL(.3, .85, .45), la_l=AL(.2, .95, .25)), 'S'),
    (0.50, dict(egil=22, bas_egil=-26, tut_r=.0, ua_r=AR(.05, 1, .12), la_r=AR(.03, 1, .05),
                ua_l=AL(.2, .95, .3), la_l=AL(.15, 1, .15)), 'S'),
])

# 2) TUTUNMA (0.9 sn): carpma, iki el feneri sikar (0.00-0.45 cekisme), 0.45'te sert cekis, kucaklayip sallanir
KLIPLER['Bebek_Tut'] = dict(sure=0.9, keys=[
    (0.00, dict(ayak_serbest=1, egil=22, bas_egil=-26, tut_r=.2, tut_l=.2,
                th_r=AR(.1, .15, -.97), th_l=AL(.1, .15, -.97), ca_r=AR(0, -.4, -.9), ca_l=AL(0, -.4, -.9),
                ua_r=AR(.05, 1, .12), la_r=AR(.03, 1, .05), ua_l=AL(.2, .95, .3), la_l=AL(.15, 1, .15)), 'S'),
    (0.08, dict(tut_r=1.0, tut_l=1.0, egil=14, ua_r=AR(.1, .85, .45), la_r=AR(.05, .98, .15),
                ua_l=AL(.2, .8, .5), la_l=AL(.1, .95, .25), th_r=AR(.1, .4, -.9), th_l=AL(.1, .4, -.9)), 'O'),
    (0.20, dict(egil=24, don=10, bas_don=-10, ua_r=AR(.2, .75, .6), la_r=AR(.15, .9, .35), ua_l=AL(.25, .7, .6)), 'S'),
    (0.32, dict(egil=12, don=-12, bas_don=12, ua_r=AR(.1, .9, .4), ua_l=AL(.15, .85, .45)), 'S'),
    (0.42, dict(egil=30, don=8, bas_egil=-20), 'I'),                         # gerilme: cekisin hemen oncesi
    (0.48, dict(egil=-18, don=0, bas_egil=-4, bas_don=0,                      # SERT CEKIS (0.45'te isik soner)
                ua_r=AR(.12, .05, -.95), la_r=AR(.05, .8, .55),
                ua_l=AL(.2, .15, -.9), la_l=AL(.1, .75, .6),
                th_r=AR(.15, .55, -.8), th_l=AL(.15, .5, -.85), ca_r=AR(0, -.5, -.85), ca_l=AL(0, -.45, -.9)), 'O'),
    (0.60, dict(egil=-4, bas_egil=6, bas_don=14, tut_l=.3,
                ua_r=AR(.1, .15, -.95), la_r=AR(.05, .85, .5), ua_l=AL(.4, .3, -.8), la_l=AL(.5, .45, -.7)), 'S'),
    (0.75, dict(egil=-2, bas_egil=2, bas_don=-14), 'S'),
    (0.90, dict(egil=0, bas_egil=-6, bas_don=0), 'S'),
])

# 3) GERI SICRAMA (0.4 sn): feneri gogsunde tutarak geriye ucar, inisle cömelir
KLIPLER['Bebek_Geri'] = dict(sure=0.4, keys=[
    (0.00, dict(ayak_serbest=1, egil=-10, bas_egil=-10, tut_r=1.0, tut_l=.3,
                ua_r=AR(.1, .15, -.95), la_r=AR(.05, .85, .5), ua_l=AL(.4, .3, -.8), la_l=AL(.5, .45, -.7),
                th_r=AR(.12, .6, -.8), th_l=AL(.12, .6, -.8), ca_r=AR(0, -.5, -.85), ca_l=AL(0, -.5, -.85)), 'S'),
    (0.10, dict(egil=-18, bas_egil=-14, ua_l=AL(.9, .2, .35), la_l=AL(1, .1, .25),
                th_r=AR(.1, .85, -.5), th_l=AL(.1, .85, -.5), ca_r=AR(0, -.3, -.95), ca_l=AL(0, -.3, -.95)), 'O'),
    (0.26, dict(egil=-8, bas_egil=-8, ua_l=AL(.75, .15, .55),
                th_r=AR(.1, .3, -.95), th_l=AL(.1, .3, -.95), ca_r=AR(0, -.6, -.8), ca_l=AL(0, -.6, -.8)), 'S'),
    (0.40, dict(ayak_serbest=0, zemin=1, egil=30, bas_egil=-30, ua_l=AL(.5, -.1, -.8), la_l=AL(.45, .1, -.8),
                th_r=AR(.12, .85, -.5), th_l=AL(.12, .85, -.5), ca_r=AR(0, -.25, -.97), ca_l=AL(0, -.25, -.97)), 'I'),
])

# 4) FIRLATMA (1.4 sn, birakma 0.70): kurulma, savurma, birakma, takip, bas cevirip oyuncuya bakma
KLIPLER['Bebek_Firlat'] = dict(sure=1.4, keys=[
    (0.00, dict(zemin=1, egil=30, bas_egil=-30, don=0, tut_r=1.0, tut_l=.3, pz=0,
                th_r=AR(.12, .85, -.5), th_l=AL(.12, .85, -.5), ca_r=AR(0, -.25, -.97), ca_l=AL(0, -.25, -.97),
                ua_r=AR(.1, .15, -.95), la_r=AR(.05, .85, .5), ua_l=AL(.4, .3, -.8), la_l=AL(.5, .45, -.7)), 'S'),
    (0.30, dict(egil=-14, don=40, bas_egil=-6, bas_don=-30, px=0, py=-3,                 # kurulma: gövde saga, kol arkada
                ua_r=AR(.55, -.65, .5), la_r=AR(.35, -.8, .75),
                ua_l=AL(.2, .95, .25), la_l=AL(.15, 1, .15), tut_l=.1,
                th_r=AR(.1, -.15, -.97), ca_r=AR(0, -.55, -.83), th_l=AL(.1, .75, -.65), ca_l=AL(0, -.3, -.95)), 'S'),
    (0.55, dict(egil=-20, don=48, bas_don=-34, py=-5,                                    # son gerilme
                ua_r=AR(.6, -.7, .4), la_r=AR(.4, -.85, .7), th_l=AL(.1, .8, -.6)), 'S'),
    (0.70, dict(egil=24, don=-28, bas_egil=-4, bas_don=22, py=4, tut_r=0.0,              # BIRAKMA: kol one firlar, parmaklar acilir
                ua_r=AR(.05, .92, .38), la_r=AR(.02, 1, .1),
                ua_l=AL(.5, -.1, -.85), la_l=AL(.45, -.2, -.8),
                th_r=AR(.1, .2, -.97), ca_r=AR(0, -.45, -.9), th_l=AL(.1, .8, -.55), ca_l=AL(0, -.15, -.98)), 'I'),
    (0.95, dict(egil=42, don=-42, bas_egil=-12, bas_don=30, py=8,                        # takip: kol govdeyi sararak iner
                ua_r=AR(-.35, .35, -.85), la_r=AR(-.4, .5, -.75)), 'O'),
    (1.15, dict(egil=36, don=-10, bas_egil=-34, bas_don=0, py=4, tut_r=.4,                # dogrulur, oyuncuya doner
                ua_r=AR(.2, -.4, -.88), la_r=AR(.15, -.5, -.85),
                ua_l=AL(.25, -.5, -.82), la_l=AL(.2, -.55, -.8)), 'S'),
    (1.40, dict(egil=44, don=0, bas_egil=-40, bas_don=0, py=0, tut_r=.6, tut_l=.6, tit=1.2,
                ua_r=AR(.25, -.65, -.7), la_r=AR(.2, -.75, -.6), ua_l=AL(.25, -.65, -.7), la_l=AL(.2, -.75, -.6),
                th_r=AR(.12, .85, -.5), th_l=AL(.12, .85, -.5), ca_r=AR(0, -.25, -.97), ca_l=AL(0, -.25, -.97)), 'S'),
])
