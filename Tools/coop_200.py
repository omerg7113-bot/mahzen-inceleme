"""200 maddelik co-op testi. Kullanim: python Tools/coop_200.py <paket...>   Sonuclar: Saved/CoopTest/s200.jsonl
Durum: D() iki makinenin ekran+dunya durumunu okur. a=kuran (sunucu), b=katilan. Ka/Kb = kendi cantasi, Kab = sunucudaki katilan cantasi, Kba = katilanin gordugu kuran cantasi."""
import collections, os, re, sys, threading, time, traceback
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from coop_test import *
C = collections.Counter
SON = DIZ + '/s200.jsonl'


def t(no, ad, gecti, kanit=''):
    r = {'no': no, 'ad': ad, 'sonuc': 'BELIRSIZ' if gecti is None else 'GECTI' if gecti else 'KALDI', 'kanit': str(kanit)[:700]}
    open(SON, 'a', encoding='utf-8').write(json.dumps(r, ensure_ascii=False) + '\n')
    print('%-8s %3d %s%s' % (r['sonuc'], no, ad, '' if gecti else ' | ' + r['kanit'][:330]))


def ikili(f, g):
    s = [None, None]
    def c(i, h):
        try: s[i] = h()
        except Exception as e: s[i] = e
    T = [threading.Thread(target=c, args=(0, f)), threading.Thread(target=c, args=(1, g))]
    [x.start() for x in T]; [x.join() for x in T]
    for x in s:
        if isinstance(x, Exception): raise x
    return s


def ekran(rol):
    g = k(rol, 'ct.durum', ara=0.25); m = re.findall(r'CTEKRAN envanter=\{(.*)\} duraklat=(\d) son=(\d) fare=(\d) harita=(\d) saklan=(\d)', g)[-1]
    o = {}
    for y, f, p, c, r, q in re.findall(r'CTOYUNCU yerel=(\d) fener=(\d) pil=(\S+) can=(\S+) telsiz=(\d) basili=(\d)', g):
        o['ben' if y == '1' else 'diger'] = dict(fener=int(f), pil=float(p), can=float(c), telsiz=int(r), basili=int(q))
    return dict(env=m[0], duraklat=int(m[1]), son=int(m[2]), harita=int(m[4]), saklan=int(m[5]), **o)


class Durum: pass


def D(bek=0.0):
    time.sleep(bek); d = Durum(); d.a, d.b = ikili(lambda: dok('kuran'), lambda: dok('katilan'))
    bos = {'canta': [], 'konum': [0, 0, 0], 'gizli': None}
    f = lambda x, y: oyuncu(x, y) or bos
    d.Ka, d.Kab, d.Kb, d.Kba = [f(*q)['canta'] for q in ((d.a, True), (d.a, False), (d.b, True), (d.b, False))]
    d.Pa, d.Pab, d.Pb, d.Pba = [f(*q)['konum'] for q in ((d.a, True), (d.a, False), (d.b, True), (d.b, False))]
    return d


def S(x): return sorted(x)
def yerde(d, ad): return [e for e in d['esyalar'] if e['isim'] == ad and not e['gizli']]
def yakin(d, p, r=45): return [e for e in d['esyalar'] if not e['gizli'] and uzak(e['konum'], p) < r]
def kap(d, x): return next(q for q in d['kapilar'] if q['ad'] == x)
R = {'kuran': 'katilan', 'katilan': 'kuran'}


def al(rol, d, p, tus=False, arka=False):
    """p noktasindaki esyayi rol'un kendi gordugu aktorle alir."""
    w = d.a if rol == 'kuran' else d.b; e = min([q for q in w['esyalar'] if not q['gizli']], key=lambda q: uzak(q['konum'], p))
    x, y, z = e['konum']; isinla(rol, x + 60, y, z + 60)
    k(rol, 'ct.bak %f %f %f' % ((x + 500, y, z + 60) if arka else (x, y, z)), ara=.25)
    if tus: k(rol, 'ct.tus Q 0.15', ara=.9)
    else: k(rol, 'ct.kapi al ' + e['ad'], ara=.8)
    return e


def kpos(K, m=110): x, y, z = K['konum']; return x, y, 448 if z < 600 else 740


def kapi_on(rol, K):
    """Kapinin askiligi onunde (dis tarafta) durur ve kapiya bakar."""
    d = dok('kuran'); s = min(d['aski'], key=lambda q: uzak(q['konum'], K['konum']))
    p = [s['konum'][i] + s['sag'][i] * 1.1 for i in (0, 1)]; isinla(rol, p[0], p[1], 448 if K['konum'][2] < 600 else 740)
    k(rol, 'ct.bakad ' + K['ad'], ara=.2); return p


def kullan(rol, K, ara=1.3): k(rol, 'ct.bakad ' + K['ad'], 'ct.kapi kullan ' + K['ad'], ara=ara)


# ================================================================ 1: baglanti + on salon (1-16)
def p1():
    ayar = ['t.MaxFPS 30', 'mahzen.TekKisilik 0', 'mahzen.DusmanKapali 1', 'mahzen.ZorlukAtla 1']
    bekle('kuran', r'CTEST\[kuran\] HAZIR', 60); k('kuran', *ayar, 'mahzen.test.baslat'); ac('katilan')
    x = bekle('kuran', r'IpNetDriver listening on port \d+', 60); bekle('kuran', 'Load map complete /Game/FirstPerson', 60); time.sleep(3)
    a = dok('kuran'); t(1, 'Kuran oda aciyor (sunucu dinlemede)', bool(x) and a['sunucu'], x); t(2, 'Kuran on salon ekranini goruyor', 'LobiWidget' in a['widget'], a['widget'])
    bekle('katilan', r'CTEST\[katilan\] HAZIR', 60); k('katilan', *ayar, 'ct.katil 127.0.0.1'); y = bekle('kuran', 'Join succeeded', 45); time.sleep(4); d = D()
    t(3, 'Katilan odaya baglaniyor', bool(y) and d.b['dunya'] == 'FirstPersonMap', d.b['dunya']); t(4, 'Katilan on salon ekranini goruyor', 'LobiWidget' in d.b['widget'], d.b['widget'])
    t(5, 'Kuran dogus noktasinda beklerken katilanin karakteri doguyor', len(d.a['oyuncular']) == 2, [o['konum'] for o in d.a['oyuncular']])
    k('katilan', 'disconnect', ara=2); isinla('kuran', 1453, 2330, 448); n = len(log('kuran')); k('katilan', 'mahzen.TekKisilik 0', 'ct.katil 127.0.0.1'); bekle('kuran', 'Join succeeded', 45, n); time.sleep(4); d = D()
    t(6, 'Kuran kenara cekilince katilanin karakteri doguyor', len(d.a['oyuncular']) == 2, [o['konum'] for o in d.a['oyuncular']])
    t(7, 'Kuran katilani dogru yerde goruyor', uzak(d.Pab, d.Pb) < 30, [d.Pab, d.Pb]); t(8, 'Katilan kurani dogru yerde goruyor', uzak(d.Pa, d.Pba) < 30, [d.Pa, d.Pba])
    k('katilan', 'ct.tamam', ara=2); d = D(); t(9, 'Katilan TAMAM ile oyunu baslatamiyor (yetki kuranda)', 'LobiWidget' in d.a['widget'], d.a['widget'])
    k('kuran', 'ct.tamam', ara=5); d = D(); t(10, 'Kuran TAMAM deyince kendi on salonu kapaniyor', 'LobiWidget' not in d.a['widget'], d.a['widget']); t(11, 'Katilanin on salonu da kapaniyor', 'LobiWidget' not in d.b['widget'], d.b['widget'])
    e = D(1.5); t(12, 'Kuranda oyun zamani akiyor', e.a['t'] > d.a['t'] + 1 and e.a['dilation'] == 1, [d.a['t'], e.a['t']]); t(13, 'Katilanda oyun zamani akiyor', e.b['t'] > d.b['t'] + 1 and e.b['dilation'] == 1, [d.b['t'], e.b['t']])
    t(14, 'Kapi sayisi ayni', len(e.a['kapilar']) == len(e.b['kapilar']) > 0, [len(e.a['kapilar']), len(e.b['kapilar'])]); t(15, 'Esya sayisi ayni', len(e.a['esyalar']) == len(e.b['esyalar']) > 0, [len(e.a['esyalar']), len(e.b['esyalar'])])
    t(16, 'Kapi askiligi sayisi ayni', len(e.a['aski']) == len(e.b['aski']) > 0, [len(e.a['aski']), len(e.b['aski'])])


# ================================================================ 2: dunya esitligi + hareket (17-32)
def p2():
    d = D(); B = {e['ad']: e for e in d.b['esyalar']}; h = [e for e in d.a['esyalar'] if '_UAID_' in e['ad']]; s = [e for e in d.a['esyalar'] if '_UAID_' not in e['ad']]
    f = [e['isim'] for e in h if B.get(e['ad'], {}).get('isim') != e['isim']]; t(17, 'Haritadaki anahtar/lanet adlari ayni', h and not f, f[:5])
    f = [e['isim'] for e in h if uzak(B[e['ad']]['konum'], e['konum']) > 12]; t(18, 'Haritadaki anahtar/lanetler ayni yerde', h and not f, f[:5])
    f = [e['isim'] for e in s if not yakin(d.b, e['konum'], 12)]; t(19, 'Sarf esyalari (cakmak/gaz/pil/panzehir) ayni yerde', s and not f, f[:5])
    f = [e['isim'] for e in s if e['isim'] not in [q['isim'] for q in yakin(d.b, e['konum'], 12)]]; t(20, 'Sarf esyalarinin adi katilanda dolu', s and not f, '%d/%d esyanin adi katilanda bos' % (len(f), len(s)))
    q = lambda w, n: S(map(str, [x['konum'] for x in w['diger'].get(n, [])])); t(21, 'Telsizler ayni yerde', q(d.a, 'Radyo') == q(d.b, 'Radyo') != [], [q(d.a, 'Radyo'), q(d.b, 'Radyo')]); t(22, 'Asansor ayni yerde', q(d.a, 'Asansor') == q(d.b, 'Asansor') != [], q(d.b, 'Asansor'))
    isinla('kuran', 1453, 2330, 448); isinla('katilan', 1453, 2480, 448)
    def yuru(rol, tus, no, ad):
        o = D(); k(rol, 'ct.bak 1453 3600 440', ara=.1); k(rol, 'ct.tus %s 0.8' % tus, ara=1.6); y = D()
        p0, p1, u = (o.Pa, y.Pa, y.Pba) if rol == 'kuran' else (o.Pb, y.Pb, y.Pab); t(no, ad, uzak(p0, p1) > 40 and uzak(p1, u) < 30, ['once', p0, 'sonra', p1, 'karsi taraf', u])
    yuru('katilan', 'W', 23, 'Katilan ileri yuruyor, kuran dogru goruyor'); yuru('katilan', 'S', 24, 'Katilan geri yuruyor, kuran dogru goruyor'); yuru('katilan', 'D', 25, 'Katilan yana yuruyor, kuran dogru goruyor')
    yuru('kuran', 'S', 26, 'Kuran geri yuruyor, katilan dogru goruyor'); yuru('kuran', 'W', 27, 'Kuran ileri yuruyor, katilan dogru goruyor'); yuru('kuran', 'D', 28, 'Kuran yana yuruyor, katilan dogru goruyor')
    def yaw(rol, ben): return float(re.findall(r'YAW (\S+)', py(rol, BUL + "print('YAW',round(oyn(%s).get_actor_rotation().yaw,1))\n" % ben))[-1])
    k('katilan', 'ct.bak 3000 2480 448', ara=1); x, y = yaw('katilan', True), yaw('kuran', False); t(29, 'Katilanin baktigi yon kuranda ayni', abs((x - y + 180) % 360 - 180) < 12, [x, y])
    k('kuran', 'ct.bak 0 2330 448', ara=1); x, y = yaw('kuran', True), yaw('katilan', False); t(30, 'Kuranin baktigi yon katilanda ayni', abs((x - y + 180) % 360 - 180) < 12, [x, y])
    K = next(q for q in d.a['kapilar'] if q['ad'].endswith('1201582664')); s = min(d.a['aski'], key=lambda q: uzak(q['konum'], K['konum']))
    for no, rol in ((31, 'katilan'), (32, 'kuran')):
        kapi_on(rol, K); k(rol, 'ct.bak %f %f 448' % (s['konum'][0] - s['sag'][0] * 6, s['konum'][1] - s['sag'][1] * 6), 'ct.tus W 1.5', ara=2.2); y = D(); p = y.Pb if rol == 'katilan' else y.Pa
        ic = (p[0] - s['konum'][0]) * s['sag'][0] + (p[1] - s['konum'][1]) * s['sag'][1]; t(no, 'Kapali kapi %s durduruyor (icinden gecilmiyor)' % ('katilani' if rol == 'katilan' else 'kurani'), ic > 0, ['kapinin disinda kalan mesafe', round(ic / 100), p])
        isinla(rol, 1453, 2330 if rol == 'kuran' else 2480, 448)


# ================================================================ 3: kapilar (33-56)
def p3():
    canta('kuran'); canta('katilan'); d = D(); bul = lambda s: next(q for q in d.a['kapilar'] if q['ad'].endswith(s))
    O1, O2, L, MZ = bul('1509542719'), bul('1690680483'), bul('1201582664'), bul('1634644215'); q = lambda w, x: (kap(w, x['ad'])['acik'], kap(w, x['ad'])['kilitsiz'])
    kapi_on('katilan', O1); kullan('katilan', O1); d = D(); t(33, 'Katilan anahtarsiz kilitli kapiyi acamiyor', not q(d.a, O1)[0], q(d.a, O1))
    isinla('katilan', 1453, 2480, 448); kapi_on('kuran', O1); kullan('kuran', O1); d = D(); t(34, 'Kuran anahtarsiz kilitli kapiyi acamiyor', not q(d.a, O1)[0], q(d.a, O1))
    canta('kuran', L['anahtar']); kullan('kuran', O1); d = D(); t(35, 'Kuran yanlis anahtarla acamiyor', not q(d.a, O1)[0], q(d.a, O1)); canta('kuran')
    isinla('kuran', 1453, 2330, 448); canta('katilan', L['anahtar']); kapi_on('katilan', O1); kullan('katilan', O1); d = D(); t(36, 'Katilan yanlis anahtarla acamiyor', not q(d.a, O1)[0], q(d.a, O1))
    canta('katilan', O1['anahtar']); kullan('katilan', O1); d = D(); t(37, 'Katilan dogru anahtarla aciyor (sunucuda acik)', q(d.a, O1)[0], q(d.a, O1)); t(38, 'Katilanin actigi kapi kendi ekraninda acik', q(d.b, O1)[0], q(d.b, O1))
    t(39, 'Kilit durumu iki makinede ayni', q(d.a, O1) == q(d.b, O1) == (True, True), [q(d.a, O1), q(d.b, O1)]); t(40, 'Kapi acinca anahtar iki makinede ayni durumda (cantada kaliyor)', d.Kab == d.Kb == [O1['anahtar']], [d.Kab, d.Kb])
    t(45, 'Ayni odanin diger kapisi iki makinede ayni durumda', q(d.a, O2) == q(d.b, O2), [q(d.a, O2), q(d.b, O2)])
    kullan('katilan', O1); d = D(); t(41, 'Katilan kapiyi kapatiyor, iki makinede kapali', q(d.a, O1)[0] == q(d.b, O1)[0] == False, [q(d.a, O1), q(d.b, O1)])
    isinla('katilan', 1453, 2480, 448); kapi_on('kuran', O1); kullan('kuran', O1); d = D(); t(42, 'Kilidi acilmis kapiyi kuran anahtarsiz aciyor, iki makinede', q(d.a, O1)[0] and q(d.b, O1)[0], [q(d.a, O1), q(d.b, O1)])
    kullan('kuran', O1); d = D(); t(43, 'Kuran kapatiyor, iki makinede kapali', not q(d.a, O1)[0] and not q(d.b, O1)[0], [q(d.a, O1), q(d.b, O1)])
    isinla('kuran', 1453, 2330, 448); canta('katilan'); kapi_on('katilan', O1); kullan('katilan', O1); d = D(); t(44, 'Katilan anahtarini kaybetse de kilidi acik kapiyi acabiliyor', q(d.a, O1)[0] and q(d.b, O1)[0], [q(d.a, O1), q(d.b, O1)])
    kapi_on('katilan', L); kullan('katilan', L); d = D(); t(46, 'Bir oda acilinca baska odanin kapisi kilitli kaliyor', not q(d.a, L)[0], q(d.a, L))
    isinla('katilan', 1453, 2480, 448); canta('kuran', L['anahtar']); p = kapi_on('kuran', L); kullan('kuran', L); d = D(); t(47, 'Kuran dogru anahtarla aciyor', q(d.a, L)[0], q(d.a, L)); t(48, 'Kuranin actigi kapi katilanda acik', q(d.b, L)[0], q(d.b, L))
    s = min(d.a['aski'], key=lambda r: uzak(r['konum'], L['konum'])); isinla('kuran', 1453, 2330, 448); isinla('katilan', L['konum'][0] + s['sag'][0] * 1.5, L['konum'][1] + 49, 448)
    k('katilan', 'ct.bak %f %f 448' % (L['konum'][0] - s['sag'][0] * 6, L['konum'][1] + 49), 'ct.tus W 1.6', ara=2.4); d = D(); ic = (d.Pb[0] - s['konum'][0]) * s['sag'][0]; t(49, 'Katilan, kuranin actigi kapidan iceri girebiliyor', ic < -3000, ['kapidan ic tarafa cm', round(-ic / 100), d.Pb, d.Pab])
    isinla('katilan', 1453, 2480, 448); x, y, z = MZ['konum']; isinla('katilan', x + 50, y + 110, 740); g0 = q(D().a, MZ); kullan('katilan', MZ); d = D(); t(50, 'Kilitsiz kapiyi katilan aciyor, iki makinede ayni', q(d.a, MZ)[0] != g0[0] and q(d.a, MZ)[0] == q(d.b, MZ)[0], [g0, q(d.a, MZ), q(d.b, MZ)])
    isinla('katilan', 1453, 2480, 448); isinla('kuran', x + 50, y + 110, 740); g0 = q(D().a, MZ); kullan('kuran', MZ); d = D(); t(51, 'Kilitsiz kapiyi kuran kullaniyor, iki makinede ayni', q(d.a, MZ)[0] != g0[0] and q(d.a, MZ)[0] == q(d.b, MZ)[0], [g0, q(d.a, MZ), q(d.b, MZ)])
    isinla('kuran', 1453, 2330, 448); isinla('katilan', 1453, 3600, 448); g0 = q(D().a, L); kullan('katilan', L); d = D(); t(52, 'Katilan uzaktan (8 m+) kapi kullanamiyor', q(d.a, L) == g0, [g0, q(d.a, L)])
    kapi_on('katilan', O1); g0 = q(D().a, O1); k('katilan', 'ct.bak %f %f 448' % (d.a['aski'][0]['konum'][0], 9000), 'ct.kapi kullan ' + O1['ad'], ara=1.2); d = D(); t(53, 'Katilan sirti donukken kapi kullanamiyor', q(d.a, O1) == g0, [g0, q(d.a, O1)])
    p = kapi_on('katilan', O1); isinla('kuran', p[0] + 60, p[1] + 40, 448); k('kuran', 'ct.bakad ' + O1['ad']); g0 = q(D().a, O1); ikili(lambda: k('kuran', 'ct.kapi kullan ' + O1['ad']), lambda: k('katilan', 'ct.kapi kullan ' + O1['ad'])); d = D(1.8); t(54, 'Iki oyuncu ayni anda kapiya basinca iki makine ayni sonucta', q(d.a, O1) == q(d.b, O1), [g0, q(d.a, O1), q(d.b, O1)])
    isinla('kuran', 1453, 2330, 448); k('katilan', *['ct.kapi kullan ' + O1['ad']] * 5); d = D(2); t(55, 'Art arda 5 hizli basista iki makine ayni sonucta', q(d.a, O1) == q(d.b, O1), [q(d.a, O1), q(d.b, O1)])
    g0 = q(d.a, O1); k('katilan', 'ct.bakad ' + O1['ad'], ara=.8); k('katilan', 'ct.tus F 0.15', ara=1.6); d = D(); t(56, 'Katilan F tusuyla (gercek tus) kapi kullaniyor, iki makinede', q(d.a, O1)[0] != g0[0] and q(d.a, O1) == q(d.b, O1), [g0, q(d.a, O1), q(d.b, O1)])


# ================================================================ 4: esya alma / birakma (57-100)
YER = {'kuran': (1453, 2330, 448), 'katilan': (1453, 2480, 448)}
CO = lambda r: 'Katilan' if r == 'katilan' else 'Kuran'


def eve(*roller): [isinla(r, *YER[r]) for r in (roller or ('kuran', 'katilan'))]
def ben_gor(d, rol): return (d.Kb, d.Kab) if rol == 'katilan' else (d.Ka, d.Kba)


def birak(rol, ad):
    """Esyayi cantadan atar; (durum, sunucuda beliren esyalar) doner."""
    eski = {e['ad'] for e in dok('kuran')['esyalar']}
    k(rol, 'ct.bak %d %d 380' % ((2000, 2480) if rol == 'katilan' else (900, 2330)), 'ct.birak ' + ad, ara=2.2); d = D()
    return d, [e for e in d.a['esyalar'] if e['ad'] not in eski and not e['gizli']]


def turler():
    K = next(q for q in dok('kuran')['kapilar'] if q['ad'].endswith('1579604505'))
    return [('kapi anahtarini', K['anahtar']), ('laneti', K['muhurAdi']), ('cakmagi', 'Çakmak'), ('cakmak gazini', 'Çakmak Gazı'), ('fener pilini', 'Fener Pili'), ('panzehiri', 'Panzehir')]


def esya(rol, taban, ilk, son):
    canta('kuran'); canta('katilan'); eve()
    for i, (tur, ad) in list(enumerate(turler()))[ilk:son]:
        canta(rol, ad); d, y = birak(rol, ad); b, g = ben_gor(d, rol)
        t(taban + i, '%s %s birakinca envanterden siliniyor (iki makinede)' % (CO(rol), tur), ad not in b and ad not in g, ['kendi', b, 'karsi taraf', g])
        yb = yakin(d.b, y[0]['konum'], 60) if y else []
        t(taban + 12 + i, '%s %s birakinca iki makinede yerde ve adi dogru' % (CO(rol), tur), bool(y and yb) and y[0]['isim'] == yb[0]['isim'] == ad, ['kuranda', [(e['isim'], e['konum']) for e in y], 'katilanda', [(e['isim'], e['konum']) for e in yb]])
        ms = '%s %s yerden alinca iki makinede cantasinda, yerden kalkiyor' % (CO(rol), tur)
        if not y: t(taban + 6 + i, ms, None, 'birakilan esya yerde bulunamadi'); continue
        p = y[0]['konum']; al(rol, d, p); d = D(.4); b, g = ben_gor(d, rol)
        t(taban + 6 + i, ms, b == g == [ad] and not yakin(d.a, p) and not yakin(d.b, p), ['kendi', b, 'karsi taraf', g, 'yerde kalan', len(yakin(d.a, p)), len(yakin(d.b, p))])
        canta(rol); eve(rol)


def p4a(): esya('katilan', 57, 0, 3)
def p4b(): esya('katilan', 57, 3, 6)
def p4c(): esya('kuran', 75, 0, 3)
def p4d(): esya('kuran', 75, 3, 6)


def p4e():
    canta('kuran'); canta('katilan'); eve(); (_, A), (_, M) = turler()[:2]; P = 'Panzehir'
    canta('katilan', A); d, y = birak('katilan', A); p = y[0]['konum']; al('kuran', d, p); d = D(.4); t(93, 'Katilanin biraktigi anahtari kuran aliyor (el degistirme)', d.Ka == d.Kba == [A] and not d.Kab and not d.Kb, [d.Ka, d.Kba, d.Kab, d.Kb])
    eve(); canta('kuran', M); d, y = birak('kuran', M); p = y[0]['konum']; al('katilan', d, p); d = D(.4); t(94, 'Kuranin biraktigi laneti katilan aliyor (el degistirme)', d.Kb == d.Kab == [M] and not d.Ka, [d.Kb, d.Kab, d.Ka])
    eve(); canta('katilan'); canta('kuran', A); d, y = birak('kuran', A); p = y[0]['konum']; eb = yakin(d.b, p, 60)[0]['ad']
    isinla('katilan', p[0] + 300, p[1], 448); k('katilan', 'ct.bak %f %f %f' % (p[0] + 900, p[1], 448)); isinla('katilan', p[0] + 900, p[1] + 600, 448); k('katilan', 'ct.kapi al ' + eb, ara=.8); d = D(); t(96, 'Katilan uzaktan esya alamiyor', bool(yakin(d.a, p)) and not d.Kab, [d.Kab, len(yakin(d.a, p))])
    al('katilan', d, p, arka=True); d = D(.3); t(97, 'Katilan sirti donukken esya alamiyor', bool(yakin(d.a, p)) and not d.Kab, [d.Kab, len(yakin(d.a, p))])
    isinla('kuran', p[0] - 60, p[1], p[2] + 60); isinla('katilan', p[0] + 60, p[1], p[2] + 60); [k(r, 'ct.bak %f %f %f' % tuple(p), ara=.2) for r in YER]
    ikili(lambda: k('kuran', 'ct.kapi al ' + y[0]['ad']), lambda: k('katilan', 'ct.kapi al ' + eb)); d = D(1); n = [d.Ka.count(A) + d.Kab.count(A), d.Kba.count(A) + d.Kb.count(A)]; t(95, 'Ikisi ayni anda alinca esya yalniz birine gidiyor', n == [1, 1], [n, d.Ka, d.Kab])


def p4f():
    canta('kuran'); canta('katilan'); eve(); A = turler()[0][1]
    for no, rol in ((98, 'katilan'), (99, 'kuran')):
        canta(rol, A); d, y = birak(rol, A); p = y[0]['konum']; al(rol, d, p, tus=True); d = D(.4); b, g = ben_gor(d, rol); t(no, '%s gercek Q tusuyla esya aliyor' % CO(rol), b == g == [A], [b, g, 'konum', p]); canta(rol); eve(rol)
    d, y = birak('katilan', A); t(100, 'Katilan cantasinda olmayan esyayi yere atamiyor (kopyalama yok)', not y and not d.Kab, [len(y), d.Kab])


# ================================================================ 5: envanter ekrani (101-118)
def ac_env(rol): k(rol, 'ct.tus I 0.1', ara=.7)
def sekme(rol, s):
    """Acik envanterde istenen sekmeye gecer: 4 odalar, 0 canta."""
    for _ in range(3):
        e = ekran(rol)['env']
        if 'sayfa=%d' % s in e or e == 'kapali': return e
        k(rol, 'ct.tus Right 0.05', ara=.35)
    return e
def sec(rol, ad):
    """Canta sekmesinde bu esyayi secer; ekran dokumunu doner."""
    e = sekme(rol, 0)
    for _ in range(12):
        if '<%s*' % ad in e and re.search(r'<%s\*\d+>!' % re.escape(ad), e): break
        k(rol, 'ct.tus Down 0.05', ara=.3); e = ekran(rol)['env']
    return e
def kapa_env(rol):
    if ekran(rol)['env'] != 'kapali': k(rol, 'ct.tus I 0.1', ara=.7)
def odalar(rol):
    ac_env(rol); time.sleep(.4); e = sekme(rol, 4); kapa_env(rol); return {o: (int(a), int(l)) for o, a, l in re.findall(r'<(\d\. Kat .*?):A(\d):L(\d)>', e)}


def p5a():
    canta('kuran'); canta('katilan'); eve(); A, M = [x[1] for x in turler()[:2]]
    ac_env('katilan'); x, y = ekran('katilan'), ekran('kuran'); t(101, 'Katilan I ile envanteri aciyor', x['env'] != 'kapali', x['env'][:200]); t(102, 'Katilanin envanteri kuranin ekraninda acilmiyor', y['env'] == 'kapali', y['env'][:100])
    d0 = D(); d1 = D(1); t(117, 'Katilanin envanteri acikken oyun iki makinede akiyor', d1.a['t'] > d0.a['t'] + .7 and d1.b['t'] > d0.b['t'] + .7, [d0.a['t'], d1.a['t'], d0.b['t'], d1.b['t'], d1.a['dilation'], d1.b['dilation']])
    k('katilan', 'ct.tus I 0.1', ara=.7); x = ekran('katilan'); t(103, 'Katilan I ile envanteri kapatiyor', x['env'] == 'kapali', x['env'][:100])
    ac_env('kuran'); x = ekran('kuran'); k('kuran', 'ct.tus I 0.1', ara=.7); y = ekran('kuran'); t(104, 'Kuran I ile envanteri aciyor', x['env'] != 'kapali', x['env'][:200]); t(105, 'Kuran I ile envanteri kapatiyor', y['env'] == 'kapali', y['env'][:100])
    canta('katilan', A, M, 'Panzehir', 'Panzehir'); ac_env('katilan'); x = sekme('katilan', 0); t(106, 'Alinan anahtar CANTA sekmesinde gorunuyor', '<%s*1>' % A in x, x[:250])
    t(107, 'Alinan lanet CANTA sekmesinde gorunuyor', '<%s*1>' % M in x, x[:250]); x = sec('katilan', 'Panzehir'); t(108, 'Iki panzehir CANTA sekmesinde x2 gorunuyor', '<Panzehir*2>' in x, x[:250])
    k('katilan', 'ct.tus G 0.1', ara=1.3); x = ekran('katilan')['env']; d = D(); t(111, 'Envanterde G: iki panzehirden yalniz biri atiliyor', '<Panzehir*1>' in x and d.Kab.count('Panzehir') == 1, [x[:150], d.Kab])
    sec('katilan', A); k('katilan', 'ct.tus G 0.1', ara=1.3); x = ekran('katilan')['env']; d = D(); t(109, 'Envanterde G ile atilan anahtar listeden siliniyor', A not in x and A not in d.Kab + d.Kb, [x[:150], d.Kab])
    sec('katilan', M); k('katilan', 'ct.tus G 0.1', ara=1.3); x = ekran('katilan')['env']; d = D(); t(110, 'Envanterde G ile atilan lanet listeden siliniyor', M not in x and M not in d.Kab + d.Kb, [x[:150], d.Kab]); kapa_env('katilan')


def p5b():
    canta('kuran'); canta('katilan'); eve(); A = turler()[0][1]
    canta('kuran', A); ac_env('kuran'); sec('kuran', A); k('kuran', 'ct.tus G 0.1', ara=1.3); x = ekran('kuran')['env']; d = D(); t(112, 'Kuran envanterde G ile anahtari atiyor, iki makinede siliniyor', A not in x and A not in d.Ka + d.Kba, [x[:150], d.Ka, d.Kba]); kapa_env('kuran')
    canta('katilan'); ac_env('katilan'); sekme('katilan', 0); canta('katilan', A); time.sleep(.5); x = ekran('katilan')['env']; t(118, 'Envanter acikken gelen anahtar listeye aninda dusuyor', '<%s*' % A in x, x[:200]); kapa_env('katilan')
    x, y = odalar('kuran'), odalar('katilan'); t(113, 'ODALAR sekmesi iki ekranda ayni odalari listeliyor', len(x) == len(y) == 22 and set(x) == set(y), [len(x), len(y), sorted(set(x) ^ set(y))]); o = [q for q in y if y[q][0] == 1]
    t(115, 'ODALAR: katilandaki anahtar kendinde "sende", kuranda degil', len(o) == 1 and x[o[0]][0] != 1, [o, x.get(o[0]) if o else None]); d = dok('kuran'); K = next(q for q in d['kapilar'] if q['ad'].endswith('1579604505'))
    kapi_on('katilan', K); kullan('katilan', K); x, y = odalar('kuran'), odalar('katilan'); t(114, 'ODALAR: katilanin actigi oda iki ekranda "acildi"', o and x[o[0]][0] == y[o[0]][0] == 2, [o, x.get(o[0]) if o else None, y.get(o[0]) if o else None, 'kapi acik', q_(dok('kuran'), K)])
    eve('katilan'); canta('katilan', 'Çakmak (1)', 'Çakmak Gazı'); ac_env('katilan'); e = sec('katilan', 'Çakmak Gazı')
    k('katilan', 'ct.tus E 0.1', ara=1.2); d = D(); t(116, 'Envanterde secili gaz E ile kullaniliyor (cakmak doluyor, gaz siliniyor)', S(d.Kab) == S(d.Kb) == ['Çakmak'], [e[:150], d.Kab, d.Kb]); kapa_env('katilan')


def q_(w, x): return kap(w, x['ad'])['acik'], kap(w, x['ad'])['kilitsiz'], kap(w, x['ad'])['muhurlu']


# ================================================================ 6: lanet (119-146)
def odaK(son): return Oda(next(q for q in dok('kuran')['kapilar'] if q['ad'].endswith(son))['muhurAdi'].rsplit(' ', 1)[0], son)
def hep(o, w): return all(x[1] for x in o.dr(w))
def hic(o, w): return not any(x[1] for x in o.dr(w))
def satir(o, s): return next((v for q, v in s.items() if q.lower() == o.M.rsplit(' ', 1)[0].lower()), None)


def p6a():
    o = odaK('1509542719'); globals()['O6'] = o; canta('kuran', o.K['anahtar']); canta('katilan', 'Çakmak'); isinla('kuran', *o.dis(300)); isinla('katilan', *o.dis())
    o.e('katilan'); d = D(); t(119, 'Katilan laneti yokken askiya bir sey asamiyor', not o.bh(d.a) and not o.bh(d.b), [o.bh(d.a), o.bh(d.b)])
    y = odaK('1945071476'); canta('katilan', y.M); o.e('katilan'); d = D(); t(143, 'Baska odanin laneti bu kapiya asilamiyor', not o.bh(d.a) and not o.bh(d.b) and d.Kab == [y.M], [o.bh(d.b), d.Kab])
    canta('katilan', o.M); g = o.e('katilan'); d = D(); t(121, 'Katilan laneti asinca kendi ekraninda askida', len(o.bh(d.b)) >= 1, [g, o.bh(d.b)]); t(122, 'Katilanin astigi laneti kuran askida goruyor', len(o.bh(d.a)) >= 1, [o.bh(d.a), o.bh(d.b)])
    t(120, 'Katilan laneti asinca canta iki makinede ayni', d.Kab == d.Kb, ['sunucu', d.Kab, 'kendi', d.Kb]); o.e('katilan', 2); d = D(); t(123, 'Cakmagi olmayan katilan laneti yakamiyor', hic(o, d.a), o.dr(d.a))
    canta('katilan', *([] if o.M not in d.Kab else [o.M]), 'Çakmak'); g = o.e('katilan', 4); d = D(); t(124, 'Katilan cakmakla yakinca oda iki makinede muhurleniyor', hep(o, d.a) and hep(o, d.b), [g, o.dr(d.a), o.dr(d.b)])
    t(125, 'Yanan lanet odanin iki kapisinda, iki makinede', o.bh(d.a) == o.bh(d.b) == ['YANIK'] * 2, [o.bh(d.a), o.bh(d.b)]); t(128, 'Cakmagin gazi iki makinede bir azaliyor', 'Çakmak (3)' in d.Kab and 'Çakmak (3)' in d.Kb, [d.Kab, d.Kb])
    f = lambda w: {x: len(y) for x, y in w['diger'].items() if x in ('YesilDuman', 'LanetBuhurdan')}; t(130, 'Yesil duman iki makinede ayni sayida', bool(f(d.a)) and f(d.a) == f(d.b), [f(d.a), f(d.b)])


def p6b():
    o = odaK('1509542719'); d = D(); assert hep(o, d.a), 'oda muhurlu degil'
    x, y = odalar('katilan'), odalar('kuran'); t(126, 'Katilan lanetleyince ODALAR kendi ekraninda "lanetlendi"', satir(o, x) and satir(o, x)[1] == 2, satir(o, x)); t(127, 'Katilan lanetleyince ODALAR kuranin ekraninda da "lanetlendi"', satir(o, y) and satir(o, y)[1] == 2, satir(o, y))
    canta('katilan'); isinla('katilan', *o.dis()); kullan('katilan', o.K); d = D(); t(129, 'Lanetli kapi anahtarsiz acilmiyor', not any(x[2] for x in o.dr(d.a)), o.dr(d.a))
    isinla('katilan', *o.dis(300)); canta('kuran', o.K['anahtar']); isinla('kuran', *o.dis()); g = o.e('kuran', 3); d = D(); t(131, 'Katilanin yaktigi laneti anahtarli kuran alabiliyor, iki makinede', not kap(d.a, o.K['ad'])['muhurlu'] and not kap(d.b, o.K['ad'])['muhurlu'], [g, o.dr(d.a), o.dr(d.b)])
    t(132, 'Lanet alininca buhurdan iki makinede kalkiyor', not o.bh(d.a) and not o.bh(d.b), [o.bh(d.a), o.bh(d.b)]); t(133, 'Alinan lanet kuranin cantasinda, iki makinede', o.M in d.Ka and o.M in d.Kba, [d.Ka, d.Kba])
    t(135, 'Iki kapili odada lanet alininca iki kapinin da muhru kalkiyor', hic(o, d.a), o.dr(d.a)); x, y = odalar('katilan'), odalar('kuran'); t(134, 'Lanet alininca ODALAR iki ekranda "lanetlendi" olmaktan cikiyor', satir(o, x)[1] != 2 and satir(o, y)[1] != 2, [satir(o, x), satir(o, y)])


def p6c():
    o = odaK('1579977520'); canta('kuran', o.M, 'Çakmak'); canta('katilan', o.K['anahtar']); isinla('katilan', *o.dis(300)); isinla('kuran', *o.dis())
    g = o.e('kuran'); d = D(); t(136, 'Kuran laneti asinca canta iki makinede ayni', d.Ka == d.Kba, [d.Ka, d.Kba]); t(137, 'Kuranin astigi laneti katilan askida goruyor', len(o.bh(d.b)) >= 1, [g, o.bh(d.a), o.bh(d.b)])
    g = o.e('kuran', 4); d = D(); t(138, 'Kuran yakinca oda iki makinede muhurleniyor', hep(o, d.a) and hep(o, d.b), [g, o.dr(d.a), o.dr(d.b)]); x, y = odalar('katilan'), odalar('kuran'); t(139, 'Kuran lanetleyince ODALAR iki ekranda "lanetlendi"', satir(o, x)[1] == satir(o, y)[1] == 2, [satir(o, x), satir(o, y)])
    canta('katilan'); isinla('kuran', *o.dis(300, 60)); isinla('katilan', *o.dis()); b0 = o.bh(D().b); g = o.e('katilan', 3); d = D(); t(142, 'Anahtarsiz katilan yanan laneti alamiyor, gorseli de yerinde kaliyor', hep(o, d.a) and o.bh(d.b) == b0 != [], [g, b0, o.bh(d.b), o.dr(d.a)])
    canta('katilan', o.K['anahtar']); g = o.e('katilan', 3); d = D(); t(140, 'Kuranin yaktigi laneti anahtarli katilan alabiliyor, iki makinede', not kap(d.a, o.K['ad'])['muhurlu'] and not kap(d.b, o.K['ad'])['muhurlu'], [g, o.dr(d.a), o.dr(d.b)]); t(141, 'Alinan lanet katilanin cantasinda, iki makinede', o.M in d.Kab and o.M in d.Kb, ['sunucu', d.Kab, 'kendi', d.Kb, 'kuran', d.Ka])


def p6d():
    o = odaK('1580214530'); canta('katilan'); canta('kuran', o.M, 'Çakmak'); isinla('katilan', *o.dis(-200)); isinla('kuran', *o.dis()); o.e('kuran'); g = o.e('kuran', 3); d = D(); t(144, 'Katilan odanin icindeyken kuran odayi yakamiyor', hic(o, d.a), [g, d.Pab, o.dr(d.a)])
    o = odaK('1580453540'); canta('kuran', o.K['anahtar']); canta('katilan', o.M, 'Çakmak'); isinla('kuran', *o.dis(-200)); isinla('katilan', *o.dis()); o.e('katilan'); g = o.e('katilan', 3); d = D(); t(145, 'Kuran odanin icindeyken katilan odayi yakamiyor', hic(o, d.a), [g, d.Pa, o.dr(d.a)])
    eve('kuran'); o = odaK('2047896484'); canta('kuran'); canta('katilan', o.M, 'Çakmak'); isinla('katilan', *o.dis()); o.e('katilan'); g = o.e('katilan', 4); d = D(); t(146, 'Uc kapili guvenlik odasinin uc kapisi da iki makinede muhurleniyor', len(o.dr(d.a)) == 3 and hep(o, d.a) and hep(o, d.b), [g, o.dr(d.a), o.dr(d.b)])


# ================================================================ 7: fener, sarf, telsiz (147-164)
def fen(rol): e = ekran(R[rol]); f = ekran(rol); return f['ben'], e['diger']


def p7a():
    canta('kuran', 'Fener Pili'); canta('katilan'); eve(); k('kuran', 'ct.kullan Fener Pili', ara=1); no = 147
    for rol in ('katilan', 'kuran'):
        a0, b0 = fen(rol)
        if a0['fener']: k(rol, 'ct.tus K 0.1', ara=1)
        k(rol, 'ct.tus K 0.1', ara=1); a1, b1 = fen(rol); t(no, '%s K ile feneri aciyor, karsi taraf goruyor' % CO(rol), a1['fener'] == b1['fener'] == 1, [a1, b1])
        if rol == 'katilan':
            time.sleep(5); a2, b2 = fen(rol); t(151, 'Fener yanarken katilanin pili iki makinede ayni azaliyor', a2['pil'] < a1['pil'] and abs(a2['pil'] - b2['pil']) < .03, [a1['pil'], a2['pil'], b2['pil']])
        k(rol, 'ct.tus K 0.1', ara=1); a1, b1 = fen(rol); t(no + 1, '%s K ile feneri kapatiyor, karsi taraf goruyor' % CO(rol), a1['fener'] == b1['fener'] == 0, [a1, b1]); no += 2
    x = fen('katilan')[1]['pil']; time.sleep(4); y = fen('katilan')[1]['pil']; t(152, 'Fener kapaliyken pil azalmiyor', abs(x - y) < .002, [x, y])
    # Pil gercek suresinde (120 sn) bitirilir: p7a yakar, araya p7b girer, p7c olcer. (Sunucuda bilesen ayarini betikle degistirmek karakteri bozuyor.)
    k('katilan', 'ct.tus K 0.1', ara=.5); print('fener acik birakildi', fen('katilan')[1])


def p7c():
    son = time.time() + 100
    while time.time() < son and fen('katilan')[1]['pil'] > 0: time.sleep(3)
    time.sleep(1); a, b = fen('katilan'); t(154, 'Pil bitince katilanin feneri iki makinede sonuyor', a['fener'] == b['fener'] == 0 and b['pil'] < .02, [a, b])
    canta('katilan', 'Fener Pili'); k('katilan', 'ct.kullan Fener Pili', ara=1.2); a, b = fen('katilan'); d = D(); t(153, 'Pil takinca fener doluyor, pil cantadan siliniyor (iki makinede)', a['pil'] > .3 and b['pil'] > .3 and not d.Kab and not d.Kb, [a['pil'], b['pil'], d.Kab, d.Kb])


def p7b():
    eve()
    for no, rol in ((155, 'katilan'), (156, 'kuran')):
        canta(rol, 'Çakmak (1)', 'Çakmak Gazı'); k(rol, 'ct.kullan Çakmak Gazı', ara=1); d = D(); b, g = ben_gor(d, rol); t(no, '%s gazla cakmagi dolduruyor, gaz siliniyor (iki makinede)' % CO(rol), b == g == ['Çakmak'], [b, g])
    canta('kuran'); canta('katilan', 'Çakmak', 'Çakmak Gazı'); k('katilan', 'ct.kullan Çakmak Gazı', ara=1); d = D(); t(157, 'Cakmak doluyken gaz bosa harcanmiyor', 'Çakmak Gazı' in d.Kab, d.Kab)
    canta('katilan', 'Panzehir'); k('katilan', 'ct.kullan Panzehir', ara=1); d = D(); t(158, 'Can doluyken panzehir bosa harcanmiyor', 'Panzehir' in d.Kab, [d.Kab, ekran('kuran')['diger']])
    canta('katilan'); ra = d.a['diger']['Radyo']; r = ra[0]['konum']; isinla('katilan', r[0], r[1] + 80, 740); k('katilan', 'ct.bak %f %f %f' % tuple(r), 'ct.tus Q 0.3', ara=1.2); d = D(); e, f = ekran('kuran'), ekran('katilan')
    t(159, 'Katilan telsizi Q ile aliyor (iki makinede onda)', e['diger']['telsiz'] == f['ben']['telsiz'] == 1, [e['diger'], f['ben']]); n = [len(w['diger'].get('Radyo', [])) for w in (d.a, d.b)]; t(160, 'Alinan telsiz iki makinede raftan kalkiyor', n == [len(ra) - 1] * 2, [len(ra), n])
    k('katilan', 'ct.tus T 2.5', ara=.8); x = ekran('kuran')['diger']; t(161, 'Katilan T basili tutunca kuran konustugunu biliyor', x['basili'] == 1, x); time.sleep(2.5); x = ekran('kuran')['diger']; t(162, 'T birakilinca konusma bitiyor', x['basili'] == 0, x)
    k('katilan', 'ct.tus Q 0.3', ara=1); d = D(); t(163, 'Telsizi olan katilan ikinci telsizi alamiyor', len(d.a['diger']['Radyo']) == len(ra) - 1, len(d.a['diger']['Radyo']))
    r = d.a['diger']['Radyo'][0]['konum']; eve('katilan'); isinla('kuran', r[0], r[1] + 80, 740); k('kuran', 'ct.bak %f %f %f' % tuple(r), 'ct.tus Q 0.3', ara=1.2); k('kuran', 'ct.tus T 2', ara=.8); x = ekran('katilan')['diger']; t(164, 'Kuran telsiz alip konusunca katilan bunu biliyor', x['telsiz'] == x['basili'] == 1, x)


# ================================================================ 8: mobilya, asansor, ekranlar, saklanma (165-179)
def poz(rol):
    y = '%s/poz_%s.json' % (DIZ, rol)
    py(rol, BUL + "import json\nd={}\nfor x in u.GameplayStatics.get_all_actors_of_class(w,u.StaticMeshActor):\n    if '_UAID_' in x.get_name():\n        c=x.static_mesh_component; q=c.get_world_location(); r=c.get_world_rotation(); d[x.get_name()]=[round(z,1) for z in (q.x,q.y,q.z,r.yaw,r.pitch,r.roll)]\njson.dump(d,open(%r,'w'))\n" % y); time.sleep(.3); return json.load(open(y))
def fark(p, q): return {n for n in p if n in q and uzak(p[n], q[n]) > 2}


def p8a():
    eve(); s0 = ikili(lambda: poz('kuran'), lambda: poz('katilan')); k('kuran', 'ct.mobilya 3', ara=2); s1 = ikili(lambda: poz('kuran'), lambda: poz('katilan')); f = fark(s0[0], s1[0])
    if not f: print('mobilya 3 oynamadi'); return
    p = s1[0][next(iter(f))]; print('mobilya 3 yeri', p, len(f)); t(167, 'Kuranin actigi cekmece iki makinede ayni acik', f == fark(s0[1], s1[1]), [len(f), len(fark(s0[1], s1[1]))])
    k('kuran', 'ct.mobilya 3', ara=2); s2 = ikili(lambda: poz('kuran'), lambda: poz('katilan')); t(168, 'Kuranin kapattigi cekmece iki makinede kapali', not fark(s0[0], s2[0]) and not fark(s0[1], s2[1]), [len(fark(s0[0], s2[0])), len(fark(s0[1], s2[1]))])
    isinla('katilan', p[0] + 90, p[1] + 40, 448 if p[2] < 640 else 740); k('katilan', 'ct.bak %f %f %f' % tuple(p[:3]), 'ct.mobilya 3', ara=2); s3 = ikili(lambda: poz('kuran'), lambda: poz('katilan')); t(165, 'Yanindaki katilanin actigi cekmece iki makinede ayni acik', bool(fark(s2[0], s3[0])) and fark(s2[0], s3[0]) == fark(s2[1], s3[1]), [len(fark(s2[0], s3[0])), len(fark(s2[1], s3[1]))])
    k('katilan', 'ct.mobilya 3', ara=2); s4 = ikili(lambda: poz('kuran'), lambda: poz('katilan')); t(166, 'Katilanin kapattigi cekmece iki makinede kapali', not fark(s2[0], s4[0]) and not fark(s2[1], s4[1]), [len(fark(s2[0], s4[0])), len(fark(s2[1], s4[1]))])
    isinla('katilan', p[0] + (2500 if p[0] < 1500 else -2500), p[1], 448); k('katilan', 'ct.mobilya 3', ara=2); s5 = poz('kuran'); m = fark(s4[0], s5); t(169, 'Katilan uzaktaki (20 m+) cekmeceyi acamiyor', not m, ['acilan parca', len(m)])
    if m: k('kuran', 'ct.mobilya 3', ara=1)


def yuk(): return [float(re.findall(r'KabinYuk = (\S+)', k(r, 'getall Asansor KabinYuk', ara=.3))[-1]) for r in YER]


def p8b():
    k("kuran", "mahzen.AsansorKilitsiz 0"); canta("kuran"); canta("katilan")
    s = dok('kuran')['diger']['Asansor'][0]['konum']; eve(); isinla('katilan', s[0], s[1], 448); y0 = yuk(); k('katilan', 'ct.asansor 0', ara=1.5); y1 = yuk(); t(170, 'Anahtarsiz asansor calismiyor', y0 == y1, [y0, y1]); k('kuran', 'mahzen.AsansorKilitsiz 1')
    z0 = D().Pab[2]; k('katilan', 'ct.asansor 0', ara=11); y2 = yuk(); d = D(); t(171, 'Katilan asansorle cikiyor, iki makinede ayni yukseklikte', abs(y2[0] - y0[0]) > 200 and abs(y2[0] - y2[1]) < 5 and abs(d.Pab[2] - z0) > 200 and uzak(d.Pab, d.Pb) < 25, [y0, y2, z0, d.Pab, d.Pb])
    isinla('kuran', s[0] + 40, s[1], d.Pab[2]); z1 = D().Pa[2]; k('kuran', 'ct.asansor 0', ara=11); y3 = yuk(); d = D(); t(172, 'Kuran asansoru indiriyor, iki makinede ayni yukseklikte', abs(y3[0] - y2[0]) > 200 and abs(y3[0] - y3[1]) < 5, [y2, y3]); t(173, 'Iki oyuncu ayni kabinde birlikte tasiniyor', abs(d.Pa[2] - z1) > 200 and abs(d.Pab[2] - z1) > 200 and uzak(d.Pab, d.Pb) < 25, [z1, d.Pa, d.Pab, d.Pb]); k('kuran', 'mahzen.AsansorKilitsiz 0')


def p8c():
    eve()
    for no, rol in ((174, 'katilan'), (175, 'kuran')):
        k(rol, 'ct.tus H 0.1', ara=1); x, y = ekran(rol), ekran(R[rol]); k(rol, 'ct.tus H 0.1', ara=1); z = ekran(rol); t(no, '%s H ile haritayi acip kapatiyor, karsi tarafta acilmiyor' % CO(rol), x['harita'] == 1 and y['harita'] == 0 and z['harita'] == 0, [x['harita'], y['harita'], z['harita']])
    for no, rol in ((176, 'katilan'), (177, 'kuran')):
        w0 = dok(rol)['widget']; k(rol, 'ct.tus P 0.1', ara=1); x = ekran(rol); d0 = D(); d1 = D(1); w = d1.b if rol == 'katilan' else d1.a; ac = x['duraklat'] or set(w['widget']) - set(w0); i = 'b' if R[rol] == 'katilan' else 'a'
        t(no, '%s duraklatma menusunu acinca karsi tarafin oyunu durmuyor' % CO(rol), None if not ac else getattr(d1, i)['t'] > getattr(d0, i)['t'] + .7, ['menu acik', x['duraklat'], w['widget'], getattr(d0, i)['t'], getattr(d1, i)['t']]); k(rol, 'ct.tus P 0.1', ara=1)
        if ekran(rol)['duraklat']: k(rol, 'ct.vtus Escape', ara=1)
        print('duraklat kapandi mi', rol, ekran(rol)['duraklat'], D().a['dilation'])
    for no, rol in ((178, 'kuran'), (179, 'katilan')):
        r = None
        for dx, dy in ((90, 0), (-90, 0), (0, 90), (0, -90)):
            isinla(rol, 1180 + dx, 4027 + dy, 448); k(rol, 'ct.bak 1180 4027 470', ara=.4); k(rol, 'ct.vtus V', ara=1.2); x = ekran(rol)
            if x['saklan']: r = (dx, dy); break
        d = D(.5); g = [oyuncu(d.a, rol == 'kuran')['gizli'], oyuncu(d.b, rol == 'katilan')['gizli'], d.Pa, d.Pab]
        t(no, '%s V ile dolaba saklanabiliyor' % CO(rol), r is not None, [r, g]); 
        if r: k(rol, 'ct.vtus V', ara=1)
        eve(rol)


# ================================================================ 9: can / olum (180-188)
def p9a():
    o = odaK('1201582664'); d = D(); A = turler()[0][1]; eve()
    if not hep(o, d.a): canta('kuran', o.M, 'Çakmak'); isinla('kuran', *o.dis()); o.e('kuran'); o.e('kuran', 3); eve('kuran')
    k('kuran', 'mahzen.Can.Hasar 6'); no = 0; print('oda', o.dr(dok('kuran'))); isinla('katilan', *o.dis(70)); x = ekran('kuran')['diger']['can']; time.sleep(6); e, f = ekran('kuran'), ekran('katilan'); y = e['diger']['can']
    t(180, 'Lanetli kapinin onunde katilanin cani azaliyor', y < x, [x, y]); k('kuran', 'mahzen.Can.Hasar 0'); time.sleep(.5); e, f = ekran('kuran'), ekran('katilan'); t(181, 'Katilanin can degeri iki makinede ayni', abs(e['diger']['can'] - f['ben']['can']) < 3, [e['diger']['can'], f['ben']['can']])
    c0 = e['diger']['can']; canta('katilan', 'Panzehir', A); k('katilan', 'ct.kullan Panzehir', ara=1); c1 = ekran('kuran')['diger']['can']; d = D(); t(183, 'Panzehir katilanin canini artiriyor ve cantadan siliniyor', c1 > c0 and 'Panzehir' not in d.Kab + d.Kb, [c0, c1, d.Kab, d.Kb])
    eve('katilan'); k('kuran', 'mahzen.Can.Ayarla 55', ara=1); e, f = ekran('kuran'), ekran('katilan'); t(182, 'Kuranin can degeri iki makinede ayni', abs(e['ben']['can'] - f['diger']['can']) < 3 and e['ben']['can'] < 70, [e['ben']['can'], f['diger']['can']]); k('kuran', 'mahzen.Can.Ayarla 100')


def p9b():
    o = odaK('1201582664'); A = turler()[0][1]; canta('katilan', A); eve('kuran'); isinla('katilan', *o.dis(70)); once = {e['ad'] for e in dok('kuran')['esyalar']}; na = len(log('kuran')); k('kuran', 'mahzen.Can.Hasar 400'); g = bekle('kuran', r'ilk canini yitirdi', 28, na); time.sleep(1.5); k('kuran', 'mahzen.Can.Hasar 0'); time.sleep(1); d = D()
    t(184, 'Ilk olumde katilan dogus noktasina donuyor', None if not g else uzak(d.Pab[:2], (1453, 2090)) < 200 and uzak(d.Pab, d.Pb) < 60, [g, d.Pab, d.Pb, 'hedef 1453,2090']); t(185, 'Ilk olumde canta korunuyor (iki makinede)', None if not g else d.Kab == d.Kb == [A], [d.Kab, d.Kb])
    isinla('katilan', *o.dis(70)); na = len(log('kuran')); k('kuran', 'mahzen.Can.Hasar 400'); g = bekle('kuran', r'envanteri olum yerine birakildi', 28, na); k('kuran', 'mahzen.Can.Hasar 3'); time.sleep(2.5); d = D(); t(186, 'Ikinci olumde katilan izleyici oluyor, kuran icin oyun suruyor', None if not g else oyuncu(d.a, False)['gizli'] and d.a['dilation'] == 1, [g, oyuncu(d.a, False), d.a['widget']])
    y = [e for e in d.a['esyalar'] if e['ad'] not in once and not e['gizli']]; t(187, 'Olen katilanin esyasi iki makinede yerde kaliyor', bool(y) and y[0]['isim'] == A and bool(yakin(d.b, y[0]['konum'], 60)) and not d.Kab, [y, d.Kab])
    if y: canta('kuran'); al('kuran', d, y[0]['konum']); d = D(.4); t(188, 'Kuran, olen katilanin dusen esyasini aliyor', d.Ka == [A], [d.Ka, d.Kba])
    else: t(188, 'Kuran, olen katilanin dusen esyasini aliyor', None, 'dusen esya yok')


# ================================================================ 10: kopma / yeniden katilma (193-196)
def p11a():
    canta('kuran'); d0 = D(); k('katilan', 'disconnect', ara=4); a0 = dok('kuran'); time.sleep(1); a = dok('kuran'); t(193, 'Katilan kopunca kuranin oyunu suruyor', len(a['oyuncular']) == 1 and a['t'] > a0['t'] and a['dilation'] == 1, [len(a['oyuncular']), a0['t'], a['t'], a['widget']])
    eve('kuran'); na = len(log('kuran')); k('katilan', 'mahzen.TekKisilik 0', 'ct.katil 127.0.0.1'); print(bekle('kuran', r'Join succeeded', 45, na)); time.sleep(5); d = D(); ks = [(x['ad'][-6:], q_(d.a, x), q_(d.b, x)) for x in d.a['kapilar'] if q_(d.a, x) != q_(d.b, x)]
    t(194, 'Yeniden katilan butun kapi ve muhurleri dogru goruyor', len(d.b['oyuncular']) == 2 and not ks, [len(d.b['oyuncular']), ks, 'acik/kilitsiz/muhurlu', [sum(bool(q_(d.a, x)[i]) for x in d.a['kapilar']) for i in range(3)]])
    es = lambda w: [e for e in w['esyalar'] if not e['gizli']]; ek = [e for e in es(d.a) if not yakin(d.b, e['konum'], 40)]; fz = [e for e in es(d.b) if not yakin(d.a, e['konum'], 40)]; t(195, 'Yeniden katilan yerdeki esyalari dogru goruyor', not ek and not fz, [len(es(d.a)), len(es(d.b)), ek[:3], fz[:3]])
    y = lambda w: S(next(z for z in x['etiket'] if z.startswith('LanetOda')) + ('/Y' if 'LanetYanik' in x['etiket'] else '/a') for x in w['buhurdan'] if 'LanetAsiliBuhurdan' in x['etiket']); t(196, 'Yeniden katilan yanan lanetleri dogru goruyor', y(d.a) == y(d.b) != [], [y(d.a), y(d.b)])


# ================================================================ 11: kayit, kiz, bitisler (189-192, 197-200)
def yeni(dusman=0):
    """Ayni sureclerde temiz oyun; TEKRAR DENE ile ayni yol. Dogus hatasina karsi katilan sonradan baglanir."""
    k('katilan', 'disconnect', ara=2); na = len(log('kuran')); k('kuran', 'mahzen.DusmanKapali %d' % (not dusman)); k('katilan', 'mahzen.DusmanKapali %d' % (not dusman)); py('kuran', BUL + 'u.GameplayStatics.set_game_paused(w,False)\n'); k('kuran', 'mahzen.test.baslat'); bekle('kuran', r'Load map complete /Game/FirstPerson', 60, na); time.sleep(4); eve('kuran')
    na = len(log('kuran')); k('katilan', 'mahzen.TekKisilik 0', 'ct.katil 127.0.0.1'); bekle('kuran', 'Join succeeded', 45, na); time.sleep(4); k('kuran', 'ct.tamam', ara=5); d = D(); print('yeni oyun', len(d.a['oyuncular']), len(d.b['oyuncular']), d.a['dilation'], d.a['kiz']); return d


def p10():
    d = yeni(1); r = []
    for _ in range(7): d = D(.8); r.append((d.a['kiz'][0], d.b['kiz'][0]) if d.a['kiz'] and d.b['kiz'] else None)
    r = [x for x in r if x]; m = [round(uzak(x['konum'], y['konum'])) for x, y in r]; yol = uzak(r[0][0]['konum'], r[-1][0]['konum']) if r else 0
    t(189, 'Kiz iki makinede ayni yerde (kayma cm)', None if not r or yol < 50 else max(m) < 150, [m, 'yol', round(yol)]); g = [(x['gizli'], y['gizli']) for x, y in r]; t(190, 'Kizin gorunurlugu iki makinede ayni', bool(g) and all(x == y for x, y in g), g)
    na = len(log('kuran')); k('kuran', 'mahzen.test.yakala 1', ara=1); w = bekle('kuran', r'ilk canini yitirdi|yakaland\S*|envanteri olum yerine', 25, na); time.sleep(3); d = D(); s = [x[30:200] for x in log('kuran')[na:].splitlines() if re.search('Can:|yakala|canini|OyunSonu', x)][:6]; t(191, 'Kiz katilani yakalayinca sunucu katilanin canini dusuyor', bool(w), s)
    t(192, 'Katilan yakalaninca kuran oynamaya devam ediyor', not oyuncu(d.a)['gizli'] and d.a['dilation'] == 1 and not ekran('kuran')['son'], [oyuncu(d.a)['gizli'], d.a['dilation'], d.a['widget']])


def p11b():
    """Takim kaybi: iki oyuncu da canini bitirir."""
    n = [len(log(r)) for r in ('kuran', 'katilan')]
    for i in range(6):
        for h in (1, 0):
            if ekran('kuran')['son']: break
            na = len(log('kuran')); k('kuran', 'mahzen.test.yakala %d' % h, ara=1); bekle('kuran', r'canini yitirdi|envanteri olum yerine|OyunSonu', 14, na); time.sleep(2)
        if ekran('kuran')['son']: break
    time.sleep(3); x, y = ekran('kuran')['son'], ekran('katilan')['son']; s = [re.findall('OyunSonu:.*', log(r)[m:])[-1:] for r, m in zip(('kuran', 'katilan'), n)]; t(197, 'Iki oyuncu da olunce kaybetme ekrani iki makinede cikiyor', x == y == 1, [x, y, s])
    d = yeni(0); t(199, 'Oyun bitip yeni oyun kurulunca cokme yok, iki oyuncu da oyunda', len(d.a['oyuncular']) == len(d.b['oyuncular']) == 2, [[o['konum'] for o in d.a['oyuncular']], 'Critical' in log('kuran')[n[0]:]])


def p11c():
    """Kayit: katilan anahtar atar, oda lanetlenir (otokayit), DEVAM ET."""
    canta('kuran'); canta('katilan'); eve(); A = turler()[0][1]; canta('katilan', A); d, y = birak('katilan', A); o = odaK('1201582664'); canta('kuran', o.M, 'Çakmak'); isinla('kuran', *o.dis()); na = len(log('kuran')); o.e('kuran'); o.e('kuran', 4); eve('kuran'); time.sleep(2); a = dok('kuran')
    print([s[:160] for s in re.findall(r'OtoKayit.*|OyunDurumu: kaydedildi.*', log('kuran')[na:])], hep(o, a)); say = lambda w: len(yerde(w, A)) + sum(q['canta'].count(A) for q in w['oyuncular']); n0 = say(a); k('katilan', 'disconnect', ara=2); na = len(log('kuran'))
    py('kuran', BUL + "u.new_object(u.MahzenArayuz,outer=w).call_method('KayittanDevam')\n"); g = bekle('kuran', r'kayit uygulandi.*|Critical error', 70, na); time.sleep(3); a = dok('kuran'); t(200, 'DEVAM ET: yere atilmis anahtar dunyada duruyor', None if not g else say(a) >= n0, [g, 'kayittan once', n0, 'sonra', say(a), 'oda muhurlu', hep(o, a)])


def p11d():
    """Zafer: butun odalar tek tek lanetlenir (son oda katilanin elinden)."""
    d = yeni(0); M = {}; [M.setdefault(x['muhurAdi'], x) for x in d.a['kapilar'] if x['muhurAdi']]; canta('kuran'); n = [len(log(r)) for r in ('kuran', 'katilan')]; L = list(M.values())
    for i in range(0, len(L), 1):
        x = L[i]; o = Oda(x['muhurAdi'].rsplit(' ', 1)[0], x['ad'][-10:]); canta('kuran', o.M, 'Çakmak'); isinla('kuran', *o.dis()); o.e('kuran', .8); o.e('kuran', 1.6)
        if ekran('kuran')['son']: break
    time.sleep(3); a = dok('kuran'); s = [re.findall('OyunSonu:.*', log(r)[m:])[-1:] for r, m in zip(('kuran', 'katilan'), n)]; x, y = ekran('kuran')['son'], ekran('katilan')['son']
    t(198, 'Butun odalar lanetlenince zafer ekrani iki makinede cikiyor', x == y == 1, [x, y, s, 'muhurlu oda', len({q['muhurAdi'] for q in a['kapilar'] if q['muhurlu'] and q['muhurAdi']}), 'toplam', len(M)])


if __name__ == '__main__':
    for p in sys.argv[1:]:
        s = time.time()
        try: globals()[p]()
        except Exception: traceback.print_exc()
        print('-- %s %.0f sn' % (p, time.time() - s))
