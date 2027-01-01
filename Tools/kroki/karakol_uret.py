"""KARAKOL yerlesim ureticisi (offline, `py -I`). Cikti: Tools/kroki/kroki_KARAKOL.json, Tools/kroki/karakol.json,
docs/KARAKOL/YERLESIM.md, docs/KARAKOL/PLAN_kat{1,2}.png (taslak).
Koridor dikdortgenleri istemden birebir. Oda boyutlari GERCEK (mevcut_kroki.json). Oda, koridora 20 cm duvar araligiyla yapisir."""
import json, math, os, sys
KD = os.path.dirname(os.path.abspath(__file__)) + '/'
DOC = KD + '../../docs/KARAKOL/'
GAP = 20.0
W = 160.0

K1 = {
 'HOL': (1300, 1900, 2500, 2460), 'GUNEY': (300, 1100, 3500, 1260), 'KUZEY': (300, 3300, 3500, 3460),
 'BATI': (300, 1100, 460, 3460), 'DOGU': (3340, 1100, 3500, 3460), 'GKOL': (1800, 1260, 1960, 1900),
 'KKOL': (1800, 2460, 1960, 3300), 'BKOL': (460, 2020, 1300, 2180), 'DKOL': (2500, 2020, 3340, 2180),
 'CIKMAZ': (1800, 3460, 1960, 4300)}
K2 = {
 'HOL': (1300, 1900, 2500, 2460), 'GUNEY': (300, 1100, 3500, 1260), 'BATI': (300, 1100, 460, 2700),
 'DOGU': (3340, 1100, 3500, 3460), 'KUZEY': (1200, 3300, 3500, 3460), 'GKOL': (1800, 1260, 1960, 1900),
 'KKOL': (1800, 2460, 1960, 3300), 'BKOL': (460, 2020, 1300, 2180), 'DKOL': (2500, 2020, 3340, 2180),
 'CIKMAZ': (3000, 3460, 3160, 4300)}
import os as _os
OLCEK = float(_os.environ.get('KAROLCEK', '1.0'))
CX, CY = 1900.0, 2300.0
def _ox(v): return CX + (v - CX) * OLCEK
def _oy(v): return CY + (v - CY) * OLCEK
def _xm(v):
    # halka koridor kenarlari: merkez cizgisi olceklenir, +-80 korunur
    if v in (300, 460): return _ox(380) + (-80 if v == 300 else 80)
    if v in (3340, 3500): return _ox(3420) + (-80 if v == 3340 else 80)
    return _ox(v)
def _ym(v):
    if v in (1100, 1260): return _oy(1180) + (-80 if v == 1100 else 80)
    if v in (3300, 3460): return _oy(3380) + (-80 if v == 3300 else 80)
    return _oy(v)
def _olc(r):
    if OLCEK == 1.0: return r
    x0, y0, x1, y1 = r
    if x1 - x0 > 400 and y1 - y0 > 400:   # hol
        return (_ox(x0), _oy(y0), _ox(x1), _oy(y1))
    if (x1 - x0) >= (y1 - y0):   # yatay: yatay uclar kenar uyumlu, y merkez
        ym = _oy((y0 + y1) / 2)
        return (_xm(x0), ym - 80, _xm(x1), ym + 80)
    xm = _ox((x0 + x1) / 2)
    return (xm - 80, _ym(y0), xm + 80, _ym(y1))
K1 = {k: _olc(v) for k, v in K1.items()}
K2 = {k: _olc(v) for k, v in K2.items()}
KOR_NO = {1: {'HOL': 'K1-1', 'GUNEY': 'K1-2', 'KUZEY': 'K1-3', 'BATI': 'K1-4', 'DOGU': 'K1-5', 'GKOL': 'K1-6', 'KKOL': 'K1-7', 'BKOL': 'K1-8', 'DKOL': 'K1-9', 'CIKMAZ': 'K1-10'},
          2: {'HOL': 'K2-1', 'GUNEY': 'K2-2', 'BATI': 'K2-3', 'DOGU': 'K2-4', 'KUZEY': 'K2-5', 'GKOL': 'K2-6', 'KKOL': 'K2-7', 'BKOL': 'K2-8', 'DKOL': 'K2-9', 'CIKMAZ': 'K2-10'}}
KORS = {1: K1, 2: K2}
GECIT = {1: [('G1-A', 'KKOL', 1880, 2900), ('G1-B', 'DKOL', 2900, 2100), ('G1-C', 'CIKMAZ', 1880, 3800)],
         2: [('G2-A', 'KKOL', 1880, 2900), ('G2-B', 'DKOL', 2900, 2100), ('G2-C', 'CIKMAZ', 3080, 3900)]}
GECIT_ESKI = {1: ['bp_kapı8', 'bp_kapı6', 'bp_kapı20'], 2: ['bp_kapı40', 'bp_kapı23', 'bp_kapı35']}
BASLANGIC = (1900, 1550)
G_BASLANGIC_KAT = {1: BASLANGIC, 2: BASLANGIC}

# oda: (kat) -> (segment, taraf, t); taraf: S/N (yatay koridor) W/E (dikey koridor)
HEDEF = {
 1: {'Merdiven': ('GUNEY', 'S', 1850), 'Lavabo': ('HOL', 'N', 1600), 'Ofis': ('BKOL', 'S', 960), 'Kütüphane': ('BKOL', 'N', 910),
     'Mutfak': ('DKOL', 'S', 2750), 'Salon': ('DKOL', 'N', 2850), 'Yatak Odası': ('KKOL', 'E', 2710), 'Çocuk Odası': ('KUZEY', 'S', 1500),
     'Depo': ('DOGU', 'W', 3090), 'Tapınak': ('CIKMAZ', 'W', 4160), 'Güvenlik Odası': ('GKOL', 'W', 1620)},
 2: {'Merdiven': ('GUNEY', 'S', 1850), 'Lavabo': ('HOL', 'N', 2300), 'Depo': ('GKOL', 'E', 1550), 'Mutfak': ('BKOL', 'S', 960),
     'Salon': ('BKOL', 'N', 860), 'Ofis': ('DKOL', 'S', 2950), 'Kütüphane': ('DKOL', 'N', 2850), 'Yatak Odası': ('KUZEY', 'S', 1450),
     'Çocuk Odası': ('KUZEY', 'S', 2250), 'Tapınak': ('CIKMAZ', 'W', 4160), 'Güvenlik Odası': ('GKOL', 'W', 1620)}}
BOLGE = {1: {'Lavabo': ['HOL', 'GKOL'], 'Ofis': ['BKOL'], 'Kütüphane': ['BKOL'], 'Salon': ['DKOL'], 'Mutfak': ['DKOL'], 'Depo': ['DOGU', 'DKOL'],
             'Yatak Odası': ['KKOL', 'KUZEY'], 'Çocuk Odası': ['KKOL', 'KUZEY'], 'Tapınak': ['CIKMAZ'], 'Güvenlik Odası': ['GKOL', 'BKOL', 'DKOL', 'HOL'], 'Merdiven': ['GUNEY']},
         2: {'Lavabo': ['HOL', 'GKOL'], 'Ofis': ['DKOL'], 'Kütüphane': ['DKOL'], 'Salon': ['BKOL'], 'Mutfak': ['BKOL'], 'Depo': ['GKOL', 'DOGU'],
             'Yatak Odası': ['KUZEY', 'KKOL'], 'Çocuk Odası': ['KUZEY', 'KKOL'], 'Tapınak': ['CIKMAZ'], 'Güvenlik Odası': ['GKOL', 'BKOL', 'DKOL', 'HOL'], 'Merdiven': ['GUNEY']}}
SIRA = ['Merdiven', 'Tapınak', 'Salon', 'Güvenlik Odası', 'Depo', 'Mutfak', 'Kütüphane', 'Ofis', 'Yatak Odası', 'Çocuk Odası', 'Lavabo']
PROMPT_MESAFE = {1: {'Merdiven': 4.8, 'Lavabo': 11.8, 'Ofis': 14.5, 'Kütüphane': 16.0, 'Mutfak': 13.5, 'Salon': 15.5, 'Yatak Odası': 11.8, 'Çocuk Odası': 21.8, 'Depo': 30.0, 'Tapınak': 26.8},
                  2: {'Merdiven': 4.8, 'Lavabo': 12.8, 'Depo': 0.0, 'Mutfak': 14.5, 'Salon': 16.5, 'Ofis': 15.5, 'Kütüphane': 15.5, 'Yatak Odası': 22.2, 'Çocuk Odası': 21.2, 'Tapınak': 37.2}}

if OLCEK != 1.0:   # HEDEF_OLC
    for _f in (1, 2):
        for _a, (_sg, _tr, _t) in list(HEDEF[_f].items()):
            HEDEF[_f][_a] = (_sg, _tr, _ox(_t) if _tr in ('S', 'N') else _oy(_t))
        GECIT[_f] = [(g[0], g[1], _ox(g[2]), _oy(g[3])) for g in GECIT[_f]]
    BASLANGIC = (_ox(BASLANGIC[0]), _oy(BASLANGIC[1]))
MER_ESKI = ([1351, 690], [617, 131])
GV_ESKI = ([1202, 1445], [460, 420])


def yukle_eski():
    d = json.load(open(KD + 'mevcut_kroki.json', encoding='utf8'))
    out = {}
    for f in (1, 2):
        kk = d['kat'][str(f)]
        odalar = {}
        for o in kk['odalar']:
            m, y = (MER_ESKI if o['ad'] == 'Merdiven' else (o['merkez'], o['yari']))
            odalar[o['ad']] = dict(merkez=list(m), yari=list(y))
        odalar['Güvenlik Odası'] = dict(merkez=list(GV_ESKI[0]), yari=list(GV_ESKI[1]))
        kap = {}
        for k in kk['kapilar']:
            yw = math.radians(k['yon']); c = (k['konum'][0] + math.cos(yw) * 52, k['konum'][1] + math.sin(yw) * 52)
            kap[k['ad']] = dict(ad=k['ad'], merkez=c, oda=k['oda_adi'], tur=k['tur'], anahtar=k['anahtar'])
        out[f] = (odalar, kap)
    return out


def oda_kapisi(f, ad, odalar, kap):
    o = odalar[ad]
    if ad == 'Güvenlik Odası':
        cand = [kap['bp_kapı15' if f == 1 else 'bp_kapı24']]
    else:
        cand = [k for k in kap.values() if k['oda'] == ad and k['tur'] == 'oda-koridor'] or [k for k in kap.values() if k['oda'] == ad]
    if ad == 'Merdiven': cand = [k for k in cand]
    k = cand[0]
    dx, dy = k['merkez'][0] - o['merkez'][0], k['merkez'][1] - o['merkez'][1]
    hx, hy = o['yari']
    if abs(dx) / hx >= abs(dy) / hy: n = (1 if dx > 0 else -1, 0)
    else: n = (0, 1 if dy > 0 else -1)
    return k, (dx, dy), n


def rot(v, th):
    c = round(math.cos(math.radians(th))); s = round(math.sin(math.radians(th)))
    return (v[0] * c - v[1] * s, v[0] * s + v[1] * c)


YON = {'S': (0, 1), 'N': (0, -1), 'W': (1, 0), 'E': (-1, 0)}   # oda duvarinin disa (koridora) bakan normali


def th_bul(n_eski, n_yeni):
    for th in (0, 90, 180, 270):
        r = rot(n_eski, th)
        if r == n_yeni: return th
    raise ValueError


def oda_kur(o, dxy, n_eski, seg_rect, taraf, t):
    """Odayi (segment, taraf, kapi merkezi = t) icin yerlestirir -> (rect, merkez, yari, th, kapi_konum, kenar) ya da None"""
    nn = YON[taraf]; th = th_bul(n_eski, nn)
    hx, hy = o['yari']
    if th % 180: hx, hy = hy, hx
    ddx, ddy = rot(dxy, th)
    x0, y0, x1, y1 = seg_rect
    if taraf == 'S': cy = y0 - GAP - hy; cx = t - ddx; konum = (t, y0 - GAP / 2); kenar = 'ust'
    elif taraf == 'N': cy = y1 + GAP + hy; cx = t - ddx; konum = (t, y1 + GAP / 2); kenar = 'alt'
    elif taraf == 'W': cx = x0 - GAP - hx; cy = t - ddy; konum = (x0 - GAP / 2, t); kenar = 'sag'
    else: cx = x1 + GAP + hx; cy = t - ddy; konum = (x1 + GAP / 2, t); kenar = 'sol'
    return (cx - hx, cy - hy, cx + hx, cy + hy), (cx, cy), (hx, hy), th, konum, kenar


def kesisir(a, b, pay=0.0):
    return a[0] - pay < b[2] and b[0] - pay < a[2] and a[1] - pay < b[3] and b[1] - pay < a[3]


def gecerli(rect, kors, yerlesik, host):
    ex = (rect[0] - (GAP - 1), rect[1] - (GAP - 1), rect[2] + (GAP - 1), rect[3] + (GAP - 1))
    for ad, r in kors.items():
        if kesisir(ex, r): return False
    for r2 in yerlesik:
        if kesisir((rect[0] - 10, rect[1] - 10, rect[2] + 10, rect[3] + 10), r2): return False
    return True


def adaylar(f, ad, hedef):
    kors = KORS[f]; sg, tr, t0 = hedef
    L = []
    def seg_taraflar(s):
        r = kors[s]; yatay = (r[2] - r[0]) >= (r[3] - r[1])
        return ('S', 'N') if yatay else ('W', 'E')
    def pozlar(s, tr_, t_hedef):
        r = kors[s]; yatay = (r[2] - r[0]) >= (r[3] - r[1])
        a0, a1 = (r[0] + 80, r[2] - 80) if yatay else (r[1] + 80, r[3] - 80)
        out = []; k = 0
        while True:
            c = [t_hedef + k * 50, t_hedef - k * 50] if k else [t_hedef]
            ok = False
            for t in c:
                if a0 <= t <= a1: out.append(t); ok = True
            if not ok and k * 50 > (a1 - a0) + 200: break
            k += 1
            if k > 200: break
        return out
    # kademe 0: hedef segment+taraf
    for t in pozlar(sg, tr, t0): L.append((0, abs(t - t0), sg, tr, t))
    # hedef kapi noktasi (dunya)
    rr = kors[sg]
    hp = (t0, rr[1] if tr == 'S' else rr[3]) if tr in ('S', 'N') else (rr[0] if tr == 'W' else rr[2], t0)
    bolge = BOLGE[f].get(ad, [])
    for s in kors:
        r = kors[s]; yatay = (r[2] - r[0]) >= (r[3] - r[1]); ort = (r[0] + r[2]) / 2 if yatay else (r[1] + r[3]) / 2
        for tr_ in seg_taraflar(s):
            for t in pozlar(s, tr_, ort):
                if (s, tr_) == (sg, tr) and abs(t - t0) % 50 == 0 and (0, abs(t - t0), s, tr_, t) in L: continue
                if yatay: pt = (t, r[1] if tr_ == 'S' else r[3])
                else: pt = (r[0] if tr_ == 'W' else r[2], t)
                d = math.hypot(pt[0] - hp[0], pt[1] - hp[1])
                L.append((1 if s in bolge else 2, d - (400 if s in bolge else 0), s, tr_, t))
    L.sort(key=lambda c: (c[0], c[1]))
    return L


def kat_yerlestir(f, eski):
    odalar, kap = eski[f]; kors = KORS[f]; yer = {}; rapor = {}
    mer = None
    for ad in SIRA:
        o = odalar[ad]; k, dxy, n_eski = oda_kapisi(f, ad, odalar, kap)
        sg, tr, t0 = HEDEF[f][ad]
        if ad == 'Merdiven' and f == 2: s = yer_mer
        sec = None
        for tier, c, s, tr_, t in adaylar(f, ad, HEDEF[f][ad]):
            if ad == 'Merdiven' and tier > 0: break
            if any(g[1] == s and abs((g[3] if kors[s][3] - kors[s][1] > kors[s][2] - kors[s][0] else g[2]) - t) < 160 for g in GECIT[f]): continue
            r = oda_kur(o, dxy, n_eski, kors[s], tr_, t)
            if r is None: continue
            if gecerli(r[0], kors, [v['rect'] for v in yer.values()], s):
                sec = (tier, s, tr_, t, r); break
        if sec is None:
            rapor[ad] = 'YERLESTIRILEMEDI'; continue
        tier, s, tr_, t, r = sec
        rect, merkez, yari, th, konum, kenar = r
        yer[ad] = dict(rect=rect, merkez=merkez, yari=yari, th=th, konum=konum, kenar=kenar, seg=s, taraf=tr_, t=t, kapi_eski=k['ad'], tier=tier, gercek=dict(w=2 * o['yari'][0], h=2 * o['yari'][1]))
        rapor[ad] = 'tier%d %s/%s kapi t=%d (hedef %s/%s %d, sapma %d cm)' % (tier, KOR_NO[f][s], tr_, t, KOR_NO[f][sg], tr, t0, abs(t - t0) if (s, tr_) == (sg, tr) else -1)
    return yer, rapor


yer_mer = None


def main():
    eski = yukle_eski()
    sonuc = {}; raporlar = {}
    # Merdiven: kat 1'de yerlestir; kat 2'de ayni
    y1, r1 = kat_yerlestir(1, eski)
    global yer_mer
    yer_mer = y1.get('Merdiven')
    y2, r2 = kat_yerlestir(2, eski)
    # merdiven kat 2 = kat 1 ayni?
    if y1.get('Merdiven') and y2.get('Merdiven'):
        a = y1['Merdiven']['rect']; b = y2['Merdiven']['rect']
        r2['Merdiven'] += ' | kat1 ile ayni: %s' % (all(abs(p - q) < 1 for p, q in zip(a, b)))
    kat = {}
    for f, yer in ((1, y1), (2, y2)):
        kors = KORS[f]
        odalar = []
        for ad in SIRA:
            if ad not in yer: continue
            v = yer[ad]
            odalar.append(dict(ad=ad, dikdortgen=[round(x, 1) for x in v['rect']], merkez=[round(v['merkez'][0], 1), round(v['merkez'][1], 1)],
                               yari=[round(v['yari'][0], 1), round(v['yari'][1], 1)], th=v['th'], kapilar=[dict(kenar=v['kenar'], konum=[round(v['konum'][0], 1), round(v['konum'][1], 1)], hedef=KOR_NO[f][v['seg']], eski=v['kapi_eski'])],
                               segment=v['seg'], taraf=v['taraf']))
        yollar = []
        for s, r in kors.items():
            yatay = (r[2] - r[0]) >= (r[3] - r[1])
            if s == 'HOL':
                yollar.append(dict(noktalar=[[r[0], 2100], [r[2], 2100]], genislik=W)); yollar.append(dict(noktalar=[[1880, r[1]], [1880, r[3]]], genislik=W)); continue
            if yatay: yollar.append(dict(noktalar=[[r[0], (r[1] + r[3]) / 2], [r[2], (r[1] + r[3]) / 2]], genislik=W))
            else: yollar.append(dict(noktalar=[[(r[0] + r[2]) / 2, r[1]], [(r[0] + r[2]) / 2, r[3]]], genislik=W))
        gec = []
        for (gad, s, gx, gy), eskiad in zip(GECIT[f], GECIT_ESKI[f]):
            r = kors[s]; yatay = (r[2] - r[0]) >= (r[3] - r[1])
            gec.append(dict(ad=gad, segment=s, konum=[gx, gy], eksen='y' if yatay else 'x', kenar='sol' if yatay else 'ust', segrect=list(r), eski=eskiad))
        kat[str(f)] = dict(odalar=odalar, koridor_dikdortgen=[list(r) for r in kors.values()], koridor_adlari=list(kors.keys()), koridor_yollar=yollar, baslangic=list(BASLANGIC), gecitler=gec)
        # not: gecit 'eksen' = kapinin gecit yonu degil, koridor ekseni (yatay koridor => kapi Y sabit => cubuk X boyunca)
    json.dump(dict(birim='cm', ad='KARAKOL', koridor_genislik=W, duvar_araligi=GAP, kat=kat), open(KD + 'kroki_KARAKOL.json', 'w', encoding='utf8'), ensure_ascii=False)
    # karakol.json (bolgeler)
    kar = {}
    for f in (1, 2):
        kar[str(f)] = {'KOR_K%d_%s' % (f, s): list(r) for s, r in KORS[f].items()}
    json.dump(dict(bolgeler=kar, gecitler={str(f): [dict(ad=g[0], segment=g[1], konum=[g[2], g[3]]) for g in GECIT[f]] for f in (1, 2)}), open(KD + 'karakol.json', 'w', encoding='utf8'), ensure_ascii=False, indent=1)
    L = ['# KARAKOL yerlesimi (uretici raporu)', '', 'Koridor genisligi 160 cm, oda-koridor duvar araligi %d cm. Kapi t = kapi merkezinin koridor boyunca konumu.' % GAP, '']
    for f, r in ((1, r1), (2, r2)):
        L += ['## Kat %d' % f]
        for ad in SIRA: L.append('- %s: %s' % (ad, r.get(ad)))
        L.append('')
    open(DOC + 'YERLESIM.md', 'w', encoding='utf8').write('\n'.join(L))
    print('\n'.join(L))
    plan_ciz(kat)


def plan_ciz(kat):
    try:
        from PIL import Image, ImageDraw
    except Exception:
        print('PIL yok'); return
    S = 0.25; ox, oy = 600, 600
    for f in ('1', '2'):
        im = Image.new('RGB', (int((4200 + 1000) * S) + 20, int((5000 + 1000) * S) + 20), (20, 20, 20)); d = ImageDraw.Draw(im)
        def P(x, y): return ((x + ox) * S, ((5200 - (y + oy)) * S))
        k = kat[f]
        for r in k['koridor_dikdortgen']:
            a = P(r[0], r[3]); b = P(r[2], r[1]); d.rectangle([a, b], fill=(90, 90, 60))
        for o in k['odalar']:
            r = o['dikdortgen']; a = P(r[0], r[3]); b = P(r[2], r[1]); d.rectangle([a, b], fill=(60, 90, 120), outline=(255, 255, 255)); d.text((a[0] + 3, a[1] + 3), o['ad'], fill=(255, 255, 255))
            q = o['kapilar'][0]['konum']; p = P(q[0], q[1]); d.ellipse([p[0] - 3, p[1] - 3, p[0] + 3, p[1] + 3], fill=(255, 80, 80))
        for g in k['gecitler']:
            p = P(*g['konum']); d.rectangle([p[0] - 4, p[1] - 4, p[0] + 4, p[1] + 4], fill=(255, 160, 0)); d.text((p[0] + 6, p[1] - 5), g['ad'], fill=(255, 200, 0))
        p = P(*k['baslangic']); d.ellipse([p[0] - 4, p[1] - 4, p[0] + 4, p[1] + 4], fill=(0, 255, 0))
        im.save(DOC + 'TASLAK_kat%s.png' % f)


main()
