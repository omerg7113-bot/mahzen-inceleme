"""KARAKOL anahtar cozulebilirlik simulasyonu (motor gerekmez). Kullanim: py -I Tools/kroki/cozulebilirlik_sim.py [tohum=5000]
Model AnahtarDagitici.cpp + KapiGrafi.cpp ile ayni:
 - dugumler: kat koridoru (baslangic), 10 oda x 2 kat, kilitli koridor kumeleri (kat basina 1: cikmaz ucu, gecit C)
 - kenar: oda kapisi = oda <-> (kapinin koridor kumesi), anahtar = (kat, oda). Gecit C: kume <-> koridor, anahtari Mutfak (kat).
   Tapinak kapisi kilitli kumenin icinde. 2. kat koridoru: iki Merdiven anahtari + 1. kat Merdiven odasi.
 - her adimda rastgele bir anahtar, o an ulasilabilen rastgele bir bolgeye konur (1. kat Merdiven anahtari 1. katta).
 - K8: Kutuphane anahtari yalniz Tapinak, Depo anahtari yalniz Salon (ayni kat).
Sonuc: tum 20 anahtar yerlestirilebilen tohum orani + K8 uyumu."""
import random, sys, json, os
ODA = ['Depo', 'Kütüphane', 'Lavabo', 'Merdiven', 'Mutfak', 'Ofis', 'Salon', 'Tapınak', 'Yatak Odası', 'Çocuk Odası']
GECIT_ANAHTAR = 'Mutfak'
K8 = {'Kütüphane': 'Tapınak', 'Depo': 'Salon'}


def erisim(anahtar):
    """anahtar: set((kat, oda)). Donus: ulasilabilen dugumler."""
    ok = {('K', 0)}
    degisti = True
    while degisti:
        degisti = False
        if ('K', 1) not in ok and (0, 'Merdiven') in anahtar and (1, 'Merdiven') in anahtar and ('O', 0, 'Merdiven') in ok:
            ok.add(('K', 1)); degisti = True
        for f in (0, 1):
            for o in ODA:
                if (f, o) not in anahtar: continue
                # oda kapisi: oda <-> koridor kumesi (Tapinak: kilitli kume)
                kor = ('C', f) if o == 'Tapınak' else ('K', f)
                a, b = ('O', f, o), kor
                if a in ok and b not in ok: ok.add(b); degisti = True
                elif b in ok and a not in ok: ok.add(a); degisti = True
            if (f, GECIT_ANAHTAR) in anahtar and ('K', f) in ok and ('C', f) not in ok: ok.add(('C', f)); degisti = True
            if (f, GECIT_ANAHTAR) in anahtar and ('C', f) in ok and ('K', f) not in ok: ok.add(('K', f)); degisti = True
    return ok


def dene(rng, k8=True):
    tum = [(f, o) for f in (0, 1) for o in ODA]
    kalan = tum[:]; anahtar = set(); yer = {}
    while kalan:
        ok = erisim(anahtar)
        havuz = [('K', 0)] + [d for d in ok if d[0] in ('O', 'C') or (d[0] == 'K' and d[1] == 1)]
        havuz = [h for h in havuz if h in ok]
        rng.shuffle(kalan)
        secildi = None
        for (f, o) in kalan:
            uygun = list(havuz)
            if (f, o) == (0, 'Merdiven'): uygun = [h for h in uygun if (h[1] == 0)]
            if k8 and o in K8: uygun = [h for h in uygun if h == ('O', f, K8[o])]
            if uygun:
                secildi = ((f, o), rng.choice(uygun)); break
        if not secildi: return False, None
        kalan.remove(secildi[0]); anahtar.add(secildi[0]); yer[secildi[0]] = secildi[1]
    return True, yer


def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 5000
    rng = random.Random(15)
    ok_say = 0; k8_ihlal = 0
    for i in range(n):
        ok, yer = dene(rng)
        if ok:
            ok_say += 1
            for (f, o), h in yer.items():
                if o in K8 and h != ('O', f, K8[o]): k8_ihlal += 1
    oran = 100.0 * ok_say / n
    sonuc = dict(tohum=n, cozulebilir=ok_say, oran=oran, k8_ihlal=k8_ihlal)
    json.dump(sonuc, open(os.path.dirname(os.path.abspath(__file__)) + '/sim_sonuc.json', 'w'), ensure_ascii=False)
    print(sonuc)


main()
