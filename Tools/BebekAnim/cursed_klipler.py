"""Cursed Doll (oturur kukla, buyuk kafa, kisa kollar) icin klipler. Kullanim: BEBEK_ISK=<cursed_iskelet.json> ve ANIM_MODUL=cursed_klipler
Eksenler: ileri +Y, sag -X, yukari +Z (cm). Bacaklar dinlenmede one dogru (oturur), etek pelvise rijit baglidir."""
import math, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bebek_anim_lib as L
from bebek_anim_lib import AR, AL, TEMEL, vnorm

KLIPLER = {}
BACAK0 = dict(th_r=TEMEL['th_r'], th_l=TEMEL['th_l'], ca_r=TEMEL['ca_r'], ca_l=TEMEL['ca_l'])
KOL0 = dict(ua_r=TEMEL['ua_r'], la_r=TEMEL['la_r'], ua_l=TEMEL['ua_l'], la_l=TEMEL['la_l'])
KOL_ARKA = dict(ua_r=AR(.35, -.6, -.7), la_r=AR(.3, -.7, -.6), ua_l=AL(.35, -.6, -.7), la_l=AL(.3, -.7, -.6))
SALLAN = dict(th_r=AR(.1, .25, -.96), th_l=AL(.1, .25, -.96), ca_r=AR(0, -.3, -.95), ca_l=AL(0, -.3, -.95))   # bacaklar havada sarkar
HAVADA = dict(th_r=AR(.1, -.5, -.85), th_l=AL(.15, -.45, -.88), ca_r=AR(0, -.8, -.6), ca_l=AL(0, -.75, -.65))   # sicrarken geride suruklenir

# --- 0) HAZIRLIK: one egilip kisilir, kafa kilitli bakar, titrer
KLIPLER['Bebek_Hazirla'] = dict(sure=0.8, keys=[
    (0.00, dict(**KOL0, **BACAK0), 'S'),
    (0.30, dict(egil=30, bas_egil=-24, tut_r=.5, pz=-3, **KOL_ARKA, **BACAK0), 'S'),
    (0.36, dict(egil=34, bas_egil=-26, pz=-4), 'S'),
    (0.80, dict(tit=1.4, egil=33, bas_egil=-25, pz=-3.5), 'S'),
])

# --- 1) SICRAMA: yaydan firlamis gibi acilir, kollar one, bacaklar geride
KLIPLER['Bebek_Sicra'] = dict(sure=0.5, keys=[
    (0.00, dict(egil=33, bas_egil=-25, pz=-3.5, **KOL_ARKA, **BACAK0), 'S'),
    (0.07, dict(egil=46, bas_egil=-30, pz=-6, ayak_serbest=0, **KOL_ARKA, **BACAK0), 'O'),
    (0.14, dict(egil=30, bas_egil=-28, pz=0, ayak_serbest=1,
                ua_r=AR(.25, .8, .55), la_r=AR(.1, .95, .3), ua_l=AL(.3, .75, .6), la_l=AL(.2, .9, .4), **HAVADA), 'O'),
    (0.34, dict(egil=22, bas_egil=-24, ua_r=AR(.1, .95, .25), la_r=AR(.05, 1, .1), ua_l=AL(.3, .85, .45), la_l=AL(.2, .95, .25)), 'S'),
    (0.50, dict(egil=14, bas_egil=-16, ua_r=AR(.4, .25, -.85), la_r=AR(.3, .4, -.8), ua_l=AL(.4, .25, -.85), la_l=AL(.3, .4, -.8)), 'S'),
])

# --- 2) TUTUNMA (3.0 sn): elini yavasca uzatir (0-1.1), 1.2'de feneri tutar (temas), iki elle cekisir, 2.0'da sert cekis, gogsune alip sallanir
HAZIR = dict(ua_r=AR(.4, .25, -.85), la_r=AR(.3, .4, -.8), ua_l=AL(.4, .25, -.85), la_l=AL(.3, .4, -.8))
UZAN = dict(ua_r=AR(-.05, .8, -.6), la_r=AR(-.7, .7, -.2), ua_l=AL(-.05, .8, -.6), la_l=AL(-.7, .7, -.2))   # eller one-asagi-ice: fenerin oldugu yer
KLIPLER['Bebek_Tut'] = dict(sure=3.0, keys=[
    (0.00, dict(ayak_serbest=1, egil=14, bas_egil=-16, **HAVADA, **HAZIR), 'S'),
    (0.25, dict(**SALLAN, egil=16), 'S'),
    (0.55, dict(egil=20, bas_egil=-12, ua_r=AR(.15, .5, -.8), la_r=AR(-.1, .6, -.55), ua_l=AL(.15, .5, -.8), la_l=AL(-.1, .6, -.55)), 'S'),   # kollar kalkmaya baslar
    (1.10, dict(egil=26, bas_egil=-14, **UZAN), 'S'),                                                                                         # el fenere ulasir
    (1.20, dict(tut_r=1.0, tut_l=1.0, egil=24), 'O'),                                                                                         # TEMAS
    (1.45, dict(egil=30, don=8, bas_don=-8), 'S'),                                                                                            # cekisme
    (1.70, dict(egil=20, don=-10, bas_don=10), 'S'),
    (1.92, dict(egil=32, don=6, bas_egil=-18), 'I'),                                                                                          # gerilme
    (2.06, dict(egil=-16, don=0, bas_egil=-2, bas_don=0,                                                                                      # SERT CEKIS (2.0)
                ua_r=AR(.2, .05, -.95), la_r=AR(.05, .8, .55), ua_l=AL(.25, .15, -.9), la_l=AL(.1, .75, .6),
                th_r=AR(.15, .55, -.8), th_l=AL(.15, .5, -.85), ca_r=AR(0, -.5, -.85), ca_l=AL(0, -.45, -.9)), 'O'),
    (2.40, dict(egil=-4, bas_egil=5, bas_don=12, tut_l=.3, ua_r=AR(.15, .15, -.95), la_r=AR(.05, .85, .5), ua_l=AL(.5, .3, -.8), la_l=AL(.55, .45, -.7), **SALLAN), 'S'),
    (2.70, dict(egil=-2, bas_egil=2, bas_don=-12), 'S'),
    (3.00, dict(egil=0, bas_egil=-6, bas_don=0), 'S'),
])

# --- 3) GERI SICRAMA (0.4 sn): feneri gogsunde tutarak geri ucar, otururken konar
KLIPLER['Bebek_Geri'] = dict(sure=0.4, keys=[
    (0.00, dict(ayak_serbest=1, egil=-8, bas_egil=-8, ua_r=AR(.2, .15, -.95), la_r=AR(.05, .85, .5),
                ua_l=AL(.5, .3, -.8), la_l=AL(.55, .45, -.7), th_r=AR(.12, .6, -.8), th_l=AL(.12, .6, -.8), ca_r=AR(0, -.5, -.85), ca_l=AL(0, -.5, -.85)), 'S'),
    (0.10, dict(egil=-16, bas_egil=-12, ua_l=AL(.9, .2, .35), la_l=AL(1, .1, .25), th_r=AR(.1, .8, -.5), th_l=AL(.1, .8, -.5)), 'O'),
    (0.26, dict(egil=-6, bas_egil=-6, ua_l=AL(.75, .15, .55), th_r=AR(.1, .4, -.9), th_l=AL(.1, .4, -.9)), 'S'),
    (0.40, dict(ayak_serbest=0, egil=22, bas_egil=-22, ua_l=AL(.5, -.1, -.8), la_l=AL(.45, .1, -.8), **BACAK0), 'I'),
])

# --- 4) FIRLATMA (1.4 sn, birakma 0.70): oturarak kurulur, savurur, biraktiktan sonra oyuncuya doner
KLIPLER['Bebek_Firlat'] = dict(sure=1.4, keys=[
    (0.00, dict(egil=22, bas_egil=-24, tut_r=1.0, tut_l=.3, ua_r=AR(.2, .15, -.95), la_r=AR(.05, .85, .5),
                ua_l=AL(.5, .3, -.8), la_l=AL(.55, .45, -.7), **BACAK0), 'S'),
    (0.30, dict(egil=-10, don=38, bas_egil=-6, bas_don=-26, py=-2, ua_r=AR(.6, -.65, .45), la_r=AR(.4, -.8, .7),
                ua_l=AL(.2, .95, .25), la_l=AL(.15, 1, .15), tut_l=.1), 'S'),
    (0.55, dict(egil=-16, don=46, bas_don=-32, py=-3, ua_r=AR(.65, -.7, .35), la_r=AR(.45, -.85, .65)), 'S'),
    (0.70, dict(egil=22, don=-26, bas_egil=-4, bas_don=20, py=3, tut_r=0.0,                       # BIRAKMA
                ua_r=AR(.05, .92, .38), la_r=AR(.02, 1, .1), ua_l=AL(.5, -.1, -.85), la_l=AL(.45, -.2, -.8)), 'I'),
    (0.95, dict(egil=38, don=-40, bas_egil=-10, bas_don=28, py=6, ua_r=AR(-.35, .35, -.85), la_r=AR(-.4, .5, -.75)), 'O'),
    (1.15, dict(egil=32, don=-10, bas_egil=-30, bas_don=0, py=3, tut_r=.4, ua_r=AR(.25, -.4, -.88), la_r=AR(.2, -.5, -.85),
                ua_l=AL(.3, -.5, -.82), la_l=AL(.25, -.55, -.8)), 'S'),
    (1.40, dict(egil=36, don=0, bas_egil=-34, py=0, tut_r=.6, tut_l=.6, tit=1.0, **KOL_ARKA), 'S'),
])

# --- dongulu hareket klipleri (son kare = ilk kare)
def donguklip(sure, fn, adim=0.05):
    n = int(round(sure / adim)); keys = []
    for i in range(n + 1):
        t = i * adim; ph = (t / sure) % 1.0 if i < n else 0.0
        keys.append((t, fn(ph), 'L'))
    return dict(sure=sure, keys=keys)

def bekle(ph):
    s = math.sin(2 * math.pi * ph); c = math.cos(2 * math.pi * ph)
    return dict(pz=0.8 * s, egil=4 + 1.5 * s, bas_egil=-4 + 2 * c, bas_yan=5 * s, bas_don=8 * c,
                ua_r=vnorm((TEMEL['ua_r'][0], TEMEL['ua_r'][1] + .06 * s, TEMEL['ua_r'][2])),
                ua_l=vnorm((TEMEL['ua_l'][0], TEMEL['ua_l'][1] + .06 * s, TEMEL['ua_l'][2])),
                la_r=TEMEL['la_r'], la_l=TEMEL['la_l'], **BACAK0)

def yuru(ph):   # surunerek ilerleyen kukla: kucuk sicramalar, govde yana sallanir, bacaklar makas
    s = math.sin(2 * math.pi * ph); c = math.cos(2 * math.pi * ph); h = abs(math.sin(2 * math.pi * ph))
    return dict(pz=5 * h, py=0, egil=10, yan=6 * s, don=5 * s, bas_egil=-12, bas_yan=-5 * s, bas_don=4 * c,
                th_r=AR(.1, .5 + .45 * s, -.75), th_l=AL(.1, .5 - .45 * s, -.75), ca_r=AR(0, -.3 + .2 * s, -.95), ca_l=AL(0, -.3 - .2 * s, -.95),
                ua_r=AR(.4, -.2 * s, -.85), la_r=AR(.35, .15 - .1 * s, -.88), ua_l=AL(.4, .2 * s, -.85), la_l=AL(.35, .15 + .1 * s, -.88),
                ayak_serbest=1)

def kos(ph):    # hizli kosu: buyuk sicrama, one egik, kollar savrulur
    s = math.sin(2 * math.pi * ph); c = math.cos(2 * math.pi * ph); h = abs(math.sin(2 * math.pi * ph))
    return dict(pz=11 * h, egil=22, yan=5 * s, don=7 * s, bas_egil=-22, bas_yan=-4 * s,
                th_r=AR(.1, .3 + .8 * s, -.55), th_l=AL(.1, .3 - .8 * s, -.55), ca_r=AR(0, -.6 + .3 * s, -.8), ca_l=AL(0, -.6 - .3 * s, -.8),
                ua_r=AR(.35, -.5 - .5 * s, -.6), la_r=AR(.3, -.6 - .3 * s, -.5), ua_l=AL(.35, -.5 + .5 * s, -.6), la_l=AL(.3, -.6 + .3 * s, -.5),
                ayak_serbest=1)

KLIPLER['Bebek_Bekle'] = donguklip(2.0, bekle)
KLIPLER['Bebek_Yuru'] = donguklip(0.8, yuru, 0.04)
KLIPLER['Bebek_Kos'] = donguklip(0.5, kos, 0.025)
