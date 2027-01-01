"""Iki surecli co-op testi yoneticisi. Kullanici kayitlarina dokunmaz (surecler ayri Saved_Coop* klasoru kullanir).
import coop_test as t; t.ac('kuran'); t.ac('katilan'); t.k('kuran', 'komut...'); d = t.dok('kuran')
"""
import json, os, re, subprocess, time
KOK = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace('\\', '/')
DIZ = KOK + '/Saved/CoopTest'
EXE = 'C:/Program Files/Epic Games/UE_5.6/Engine/Binaries/Win64/UnrealEditor.exe'


def log_yolu(rol): return '%s/%s.log' % (DIZ, rol)


def ac(rol, goruntu=False, ek=()):
    """Sureci acar; pid doner. goruntu=False: ekran karti kullanilmaz (-nullrhi)."""
    open('%s/%s.txt' % (DIZ, rol), 'w').close()
    if os.path.exists(log_yolu(rol)): os.remove(log_yolu(rol))
    a = [EXE, KOK + '/MyProject2.uproject', '-game', '-MahzenCoopTest=' + rol, '-MahzenCoopDizin=' + DIZ,
         '-saveddirsuffix=_Coop_' + rol, '-abslog=' + log_yolu(rol), '-nosound', '-nosplash', '-unattended', '-NoVerifyGC', '-windowed', '-ResX=640', '-ResY=360']
    a += [] if goruntu else ['-nullrhi']
    p = subprocess.Popen(a + list(ek), creationflags=0x00000008 | 0x00000200)
    json.dump(p.pid, open('%s/%s.pid' % (DIZ, rol), 'w'))
    return p.pid


def log(rol):
    try: return open(log_yolu(rol), encoding='utf-8', errors='replace').read()
    except OSError: return ''


def bekle(rol, desen, sn=60, bas=0):
    """Logda desen gorunene kadar bekler; eslesen satiri ya da None doner."""
    son = time.time() + sn
    while time.time() < son:
        m = re.search(desen, log(rol)[bas:])
        if m: return m.group(0)
        time.sleep(0.2)
    return None


def k(rol, *komutlar, ara=0.0):
    """Komutlari yazar ve sonuncusu islenene kadar bekler. Bu komutlarla birlikte uretilen log parcasini doner."""
    bas = len(log(rol))
    with open('%s/%s.txt' % (DIZ, rol), 'a', encoding='utf-8') as f:
        for c in komutlar: f.write(c + '\n')
    n = sum(1 for x in open('%s/%s.txt' % (DIZ, rol), encoding='utf-8') if x.strip())
    bekle(rol, r'CTEST\[%s\] #%d >' % (rol, n), 20, bas)
    time.sleep(ara or 0.15)
    return log(rol)[bas:]


_no = [int(time.time()) % 100000]


def dok(rol, sn=20):
    _no[0] += 1
    y = '%s/dok_%s_%d.json' % (DIZ, rol, _no[0])
    k(rol, 'py "%s/Tools/coop_ic.py" "%s"' % (KOK, y))
    son = time.time() + sn
    while time.time() < son:
        try:
            d = json.load(open(y, encoding='utf-8')); os.remove(y); return d
        except (OSError, ValueError): time.sleep(0.1)
        if os.path.exists(y + '.hata'): raise RuntimeError(open(y + '.hata', encoding='utf-8').read())
    raise RuntimeError('dok gelmedi: ' + rol)


def py(rol, kod):
    """Surecin icinde Python calistirir (yalniz yerel okuma/isinlama icin; RPC'ler betikten gitmez)."""
    _no[0] += 1
    y = '%s/kod_%d.py' % (DIZ, _no[0])
    open(y, 'w', encoding='utf-8').write(kod)
    g = k(rol, 'py "%s"' % y, ara=0.3)
    if 'LogPython: Error' in g: raise RuntimeError(g[-900:])
    return g


# ------------------------------------------------------------------ test kayit yardimcilari
def sonuc(no, ad, gecti, kanit=''):
    """gecti: True / False / None (belirsiz). Saved/CoopTest/sonuc.jsonl dosyasina da yazar."""
    r = {'no': no, 'ad': ad, 'sonuc': 'GECTI' if gecti else ('BELIRSIZ' if gecti is None else 'KALDI'), 'kanit': str(kanit)[:900]}
    open(DIZ + '/sonuc.jsonl', 'a', encoding='utf-8').write(json.dumps(r, ensure_ascii=False) + '\n')
    print('%-8s %s %s | %s' % (r['sonuc'], no, ad, r['kanit'][:420]))


def ikisi():
    return dok('kuran'), dok('katilan')


def oyuncu(d, yerel=True):
    for o in d['oyuncular']:
        if o['yerel'] == yerel: return o


def uzak(a, b): return sum((x - y) ** 2 for x, y in zip(a, b)) ** 0.5


def kapi(d, ad): return next(x for x in d['kapilar'] if x['ad'] == ad)


BUL = '''
import unreal as u
pcs=[p for p in u.ObjectIterator(u.PlayerController) if p.get_world() and not p.get_name().startswith('Default__')]
w=pcs[0].get_world()
def akt(ad):
    return next(a for a in u.GameplayStatics.get_all_actors_of_class(w,u.Actor) if a.get_name()==ad)
def oyn(yerel):
    return next(a for a in u.GameplayStatics.get_all_actors_of_class(w,u.Character) if a.get_class().get_name().startswith('BP_FirstPersonCharacter') and a.is_locally_controlled()==yerel)
'''


def isinla(kim, x, y, z):
    """kim: 'kuran'/'katilan'. Katilan icin iki makinede birden isinlar (yalniz sunucuda yapilinca bosta duran istemciye gitmiyor)."""
    kod = 'oyn(%%s).set_actor_location(u.Vector(%f,%f,%f),False,True)\n' % (x, y, z)
    for _ in range(4):
        py('kuran', BUL + kod % (kim == 'kuran'))
        if kim == 'kuran': return
        py('katilan', BUL + kod % True); time.sleep(0.5)
        a, b = ikisi()
        if uzak(oyuncu(a, False)['konum'][:2], (x, y)) < 60 and uzak(oyuncu(b)['konum'][:2], (x, y)) < 60: return
    print('UYARI isinlama tutmadi', kim, (x, y, z), oyuncu(a, False)['konum'], oyuncu(b)['konum'])


def canta(kim, *esyalar):
    """Sunucuda cantayi tam bu listeye cevirir (mahzen.test.envanter: 0=kuran, 1=katilan); yansitici istemciye tasir."""
    n = 0 if kim == 'kuran' else 1
    var = oyuncu(dok('kuran'), kim == 'kuran')['canta']
    k('kuran', *(['mahzen.test.envanter %d sil %s' % (n, e) for e in var] + ['mahzen.test.envanter %d ekle %s' % (n, e) for e in esyalar] or ['mahzen.test.durum']), ara=0.8)
    son = oyuncu(dok('kuran'), kim == 'kuran')['canta']
    if sorted(son) != sorted(esyalar): raise RuntimeError('canta kurulamadi: %s' % son)


def oturum(dusman=0, uzaklas=True):
    """Iki sureci acar, oda kurar, katilir, on salonu baslatir. ~2 dk."""
    t0 = time.time()
    ac('kuran'); bekle('kuran', r'CTEST\[kuran\] HAZIR', 90)
    ayar = ['t.MaxFPS 30', 'mahzen.TekKisilik 0', 'mahzen.DusmanKapali %d' % (0 if dusman else 1), 'mahzen.ZorlukAtla 1']
    k('kuran', *ayar, 'mahzen.test.baslat')
    ac('katilan'); bekle('kuran', r'Load map complete /Game/FirstPerson', 100); bekle('katilan', r'CTEST\[katilan\] HAZIR', 100)
    time.sleep(3)
    if uzaklas: isinla('kuran', 1453, 2330, 448.1)
    k('katilan', *ayar, 'ct.katil 127.0.0.1')
    if not bekle('kuran', r'Join succeeded', 60): raise RuntimeError('katilma olmadi')
    time.sleep(3); k('kuran', 'ct.tamam'); time.sleep(5)
    a, b = ikisi(); print('oturum hazir %.0f sn' % (time.time() - t0), [o['konum'] for o in a['oyuncular']], len(b['oyuncular']), a['dilation'], b['dilation'])


def tum_canta(kim, *ek, cikar=()):
    """Butun anahtar + lanet adlari cantada: oyun hep bitirilebilir kalir, cikmaz ekrani testi bolmez."""
    ks = dok('kuran')['kapilar']
    canta(kim, *[e for e in sorted({x[t] for x in ks for t in ('anahtar', 'muhurAdi') if x[t]}) if e not in cikar], *ek)


class Oda:
    """Bir odanin askiligi/kapilari icin yardimci."""
    def __init__(s, oda, kapi_son):
        s.M, s.ET = oda + ' mührü', 'LanetOda:' + oda
        a = dok('kuran'); s.K = next(x for x in a['kapilar'] if x['ad'].endswith(kapi_son)); kx, ky, _ = s.K['konum']
        s.A = min([t for t in a['aski'] if 'LanetAski:' + s.M in t['etiket']], key=lambda t: uzak(t['konum'][:2], (kx, ky)))
        s.sx, s.sy = s.A['sag'][0] / 100, s.A['sag'][1] / 100
        s.z = 448 if s.A['konum'][2] < 640 else 740
    def dis(s, m=120, yan=0): return (s.A['konum'][0] + s.sx * m + s.sy * yan, s.A['konum'][1] + s.sy * m - s.sx * yan, s.z)
    def bh(s, d): return ['YANIK' if 'LanetYanik' in t['etiket'] else 'asili' for t in d['buhurdan'] if s.ET in t['etiket'] and 'LanetAsiliBuhurdan' in t['etiket']]
    def dr(s, d): return [(x['ad'][-4:], x['muhurlu'], x['acik']) for x in d['kapilar'] if x['muhurAdi'] == s.M]
    def e(s, kim, sn=1.2):
        c = s.A['konum']
        g = k(kim, 'ct.bak %f %f %f' % (c[0] + s.sx * 10, c[1] + s.sy * 10, c[2]), ara=.2) + k(kim, 'ct.tus E', ara=sn)
        return [x[30:220] for x in g.splitlines() if 'LanetSistemi' in x or 'EtkilesimSunucu' in x or 'OyunSonu' in x]
