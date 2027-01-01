"""Koridor bolgelerini (kilitli gecitlerle kesilmis parcalar + baglanti kumeleri) hesaplar.
Cikti: Tools/kroki/karakol.json (bolgeler + kumeler) ve Config/DefaultGame.ini [/Script/MyProject2.MahzenBolgeler] bolumu.
Kume 0 = baslangic kumesi (her zaman erisilebilir). Kume>0 = yalniz gecit anahtariyla acilan bolge."""
import json, os, re
KD = os.path.dirname(os.path.abspath(__file__)) + '/'
ROOT = KD + '../../'
k = json.load(open(KD + ('kroki_KARAKOL_son.json' if os.path.exists(KD + 'kroki_KARAKOL_son.json') else 'kroki_KARAKOL.json'), encoding='utf8'))


def kes(rect, gecitler):
    """Bir koridor dikdortgenini gecit cizgilerinde parcalar (parca, gecit yeri)."""
    x0, y0, x1, y1 = rect; parcalar = [rect]
    for g in gecitler:
        sr = g['segrect']
        if list(sr) != list(rect): continue
        gx, gy = g['konum']; yeni = []
        for p in parcalar:
            if g['eksen'] == 'x' and p[1] < gy < p[3]: yeni += [(p[0], p[1], p[2], gy), (p[0], gy, p[2], p[3])]
            elif g['eksen'] == 'y' and p[0] < gx < p[2]: yeni += [(p[0], p[1], gx, p[3]), (gx, p[1], p[2], p[3])]
            else: yeni.append(p)
        parcalar = yeni
    return parcalar


def temas(a, b):
    ox = min(a[2], b[2]) - max(a[0], b[0]); oy = min(a[3], b[3]) - max(a[1], b[1])
    return (ox > 0 and oy >= 0) or (oy > 0 and ox >= 0)


def main():
    cikti = {}; satirlar = []; kume_no = 0
    for f in ('1', '2'):
        kk = k['kat'][f]; ad = kk['koridor_adlari']; rect = kk['koridor_dikdortgen']
        parca = []
        for a, r in zip(ad, rect):
            for i, p in enumerate(kes(tuple(r), kk['gecitler'])):
                parca.append(dict(ad='KOR_K%s_%s%s' % (f, a, '' if i == 0 else '_%d' % i), rect=list(p), seg=a))
        # baglanti: gecit kesikleri hariclenerek (ayni segmentin kesik parcalari birbirine baglanmaz)
        n = len(parca); uf = list(range(n))
        def bul(i):
            while uf[i] != i: uf[i] = uf[uf[i]]; i = uf[i]
            return i
        for i in range(n):
            for j in range(i + 1, n):
                if parca[i]['seg'] == parca[j]['seg']: continue          # ayni segmentin iki yari: gecitle ayrik
                if temas(parca[i]['rect'], parca[j]['rect']): uf[bul(i)] = bul(j)
        # ayni segmentin kesik parcalari baska yoldan bagliysa ayni kumeye duser
        bas = [i for i, p in enumerate(parca) if p['ad'].endswith('_GKOL') or p['seg'] == 'GKOL'][0]
        kokler = {}
        for i, p in enumerate(parca):
            kok = bul(i)
            if kok == bul(bas): p['kume'] = 0
            else:
                if (f, kok) not in kokler: kume_no += 1; kokler[(f, kok)] = kume_no
                p['kume'] = kokler[(f, kok)]
        cikti[f] = parca
        for p in parca: satirlar.append('%s|%s|%d|%d|%d|%d|%d' % (p['ad'], f, p['rect'][0], p['rect'][1], p['rect'][2], p['rect'][3], p['kume']))
    json.dump(dict(bolgeler=cikti, kume_sayisi=kume_no), open(KD + 'karakol.json', 'w', encoding='utf8'), ensure_ascii=False, indent=1)
    ini = ROOT + 'Config/DefaultGame.ini'
    s = open(ini, encoding='utf8').read()
    s = re.sub(r'\n\[/Script/MyProject2\.MahzenBolgeler\][\s\S]*?(?=\n\[|\Z)', '', s)
    s = s.rstrip('\n') + '\n\n[/Script/MyProject2.MahzenBolgeler]\n; ad|kat|x0|y0|x1|y1|kume   (kume 0 = baslangic koridoru; >0 = yalniz gecit anahtariyla acilir). Uretici: Tools/kroki/karakol_bolge.py\n' + '\n'.join('+Bolgeler=%s' % x for x in satirlar) + '\n'
    # K8 kisiti (FirstPersonMap)
    s = re.sub(r'HaritaKisitlari=.*', 'HaritaKisitlari=(("FirstPersonMap","Kutuphane>Tapinak;Depo>Salon"))', s)
    open(ini, 'w', encoding='utf8').write(s)
    print('kume sayisi', kume_no); [print(p['ad'], p['kume']) for f in cikti for p in cikti[f] if p['kume']]


main()
