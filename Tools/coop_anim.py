"""Kullanma animasyonlarinin iki oyunculu islev testi. Oturum aciksa: python Tools/coop_anim.py a1 a2 a3
Olculen: etki tus aninda degil temas aninda olur; canta/kapi iki makinede ayni; reddedilen esyada animasyon yok; kesilirse harcanmaz."""
import coop_200 as c
from coop_200 import *
c.SON = DIZ + '/anim.jsonl'; t = c.t
def suru(rol): return "True" in re.findall(r'ANIM (\w+)', py(rol, BUL + "print('ANIM', any(x.is_visible() for x in oyn(True).get_components_by_class(u.StaticMeshComponent) if x.get_name() in ('KullanmaProp0','KullanmaProp1')))\n"))
def can(rol, *x): canta(rol, *x)

def a1():
    canta('kuran'); canta('katilan'); eve(); n = 1
    for rol in ('kuran', 'katilan'):
        canta(rol, 'Çakmak (1)', 'Çakmak Gazı', 'Çakmak Gazı'); k(rol, 'ct.kullan Çakmak Gazı', ara=.3); s = suru(rol); k(rol, 'ct.kullan Çakmak Gazı'); once = ben_gor(D(), rol)[0]
        time.sleep(3); d = D(); b, g = ben_gor(d, rol)
        t(n, '%s gaz doldururken el gorunuyor, iki kez basinca tek gaz harcaniyor (iki makinede)' % CO(rol), s and b == g and sorted(b) == ['Çakmak', 'Çakmak Gazı'], [s, once, b, g])
        t(n + 1, '%s animasyon bitince eller kayboluyor' % CO(rol), not suru(rol)); n += 2
        canta(rol, 'Çakmak', 'Çakmak Gazı'); k(rol, 'ct.kullan Çakmak Gazı', ara=.3); s = suru(rol); time.sleep(2.5); b = ben_gor(D(), rol)[0]; t(n, '%s cakmak doluyken animasyon yok, gaz duruyor' % CO(rol), not s and 'Çakmak Gazı' in b, [s, b]); n += 1
        canta(rol, 'Panzehir'); k(rol, 'ct.kullan Panzehir', ara=.3); s = suru(rol); time.sleep(2.5); b = ben_gor(D(), rol)[0]; t(n, '%s can doluyken animasyon yok, panzehir duruyor' % CO(rol), not s and 'Panzehir' in b, [s, b]); n += 1
        canta(rol, 'Çakmak (1)', 'Çakmak Gazı'); k(rol, 'ct.kullan Çakmak Gazı', ara=.3); s = suru(rol)
        py(rol, BUL + "oyn(True).set_actor_hidden_in_game(True)\n"); time.sleep(2.8); py(rol, BUL + "oyn(True).set_actor_hidden_in_game(False)\n"); b = ben_gor(D(), rol)[0]; t(n, '%s animasyon yarida kesilince gaz harcanmiyor' % CO(rol), s and sorted(b) == ['Çakmak (1)', 'Çakmak Gazı'], [s, b]); n += 1
        canta(rol)

def a2():
    eve(); n = 11
    for rol in ('kuran', 'katilan'):
        k(rol, 'mahzen.Can.Ayarla 40') if rol == 'kuran' else None
        if fen(rol)[0]['fener'] == 0: k(rol, 'ct.tus K 0.1')
        time.sleep(9); p0 = fen(rol)[0]['pil']; canta(rol, 'Fener Pili'); k(rol, 'ct.kullan Fener Pili', ara=.4); s = suru(rol); time.sleep(3); a, b = fen(rol); c1, g = ben_gor(D(), rol)
        t(n, '%s pili elle takiyor, fener doluyor, pil siliniyor (iki makinede)' % CO(rol), s and p0 < .97 and a['pil'] > p0 + .02 and not c1 and not g, [s, p0, a['pil'], b['pil'], c1, g]); n += 1
        k(rol, 'ct.tus K 0.1')
    e = ekran('kuran')['ben']['can']; canta('kuran', 'Panzehir'); k('kuran', 'ct.kullan Panzehir', ara=.3); s = suru('kuran'); time.sleep(.5); m = ekran('kuran')['ben']['can']; time.sleep(2.2); y = ekran('kuran')['ben']['can']; b, g = ben_gor(D(), 'kuran')
    t(13, 'Kuran siringayi basinca can artiyor (batmadan once degil), panzehir siliniyor', s and m <= e + 6 and y > m + 20 and not b and not g, [s, e, m, y, b, g]); k('kuran', 'mahzen.Can.Ayarla 100')

def a3():
    o = odaK('1201582664'); n = 14
    for rol, obur in (('kuran', 'katilan'), ('katilan', 'kuran')):
        canta(obur); eve(obur); canta(rol, o.K['anahtar']); isinla(rol, *o.dis(85)); c0 = o.dr(dok('kuran'))
        if rol == 'katilan': o = odaK('1509542719'); canta(rol, o.K['anahtar']); isinla(rol, *o.dis(85)); c0 = o.dr(dok('kuran'))
        k(rol, 'ct.bakad ' + o.K['ad'], 'ct.kapi kullan ' + o.K['ad'], ara=.2); s = suru(rol); time.sleep(1.8); d = D(); x, y = kap(d.a, o.K['ad']), kap(d.b, o.K['ad'])
        t(n, '%s kilidi anahtarla ceviriyor, kapi iki makinede aciliyor' % CO(rol), s and x['acik'] and y['acik'], [s, c0, o.dr(d.a), o.dr(d.b)]); n += 1
        k(rol, 'ct.kapi kullan ' + o.K['ad'], ara=.3); s = suru(rol); time.sleep(1.2); d = D(); t(n, '%s kilidi acilmis kapiyi animasyonsuz kapatiyor' % CO(rol), not s and not kap(d.a, o.K['ad'])['acik'], [s, o.dr(d.a)]); n += 1
        canta(rol, o.M, o.K['anahtar'], 'Çakmak'); E = lambda: (o.e(rol, 0), suru(rol))[1]
        for ad, bekle_, f in (('asiyor', 1.6, lambda d: o.bh(d.a) and o.bh(d.b) and hic(o, d.a)), ('cakmakla yakiyor', 2.8, lambda d: hep(o, d.a) and hep(o, d.b) and 'YANIK' in o.bh(d.a) and 'YANIK' in o.bh(d.b)), ('eliyle aliyor', 1.8, lambda d: hic(o, d.a) and hic(o, d.b) and not o.bh(d.a) and not o.bh(d.b) and o.M in ben_gor(d, rol)[0] and o.M in ben_gor(d, rol)[1])):
            s = E(); time.sleep(bekle_); d = D(); t(n, '%s laneti %s (iki makinede)' % (CO(rol), ad), bool(f(d)), [s, o.bh(d.a), o.bh(d.b), o.dr(d.a), d.Ka, d.Kab]); n += 1
        canta(rol); eve(rol)

if __name__ == '__main__':
    for p in sys.argv[1:]:
        try: globals()[p]()
        except Exception: traceback.print_exc()
