import re
p = 'cursed_klipler.py'
s = open(p, encoding='utf-8').read()
bas = s.index("# --- 2) TUTUNMA")
son = s.index("# --- 3) GERI SICRAMA")
yeni = '''# --- 2) TUTUNMA (3.0 sn): elini yavasca uzatir (0-1.1), 1.2'de feneri tutar (temas), iki elle cekisir, 2.0'da sert cekis, gogsune alip sallanir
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

'''
s = s[:bas] + yeni + s[son:]
# sicrayis sonu: kollar yanda hazir (Tut'un yavas uzanisi buradan baslar)
s = s.replace("(0.50, dict(egil=18, bas_egil=-22, ua_r=AR(.05, 1, .12), la_r=AR(.03, 1, .05), ua_l=AL(.2, .95, .3), la_l=AL(.15, 1, .15)), 'S'),",
              "(0.50, dict(egil=14, bas_egil=-16, ua_r=AR(.4, .25, -.85), la_r=AR(.3, .4, -.8), ua_l=AL(.4, .25, -.85), la_l=AL(.3, .4, -.8)), 'S'),")
open(p, 'w', encoding='utf-8').write(s)
print('YAMA TAMAM', 'AR(.4, .25, -.85)' in s, 'sure=3.0' in s)
