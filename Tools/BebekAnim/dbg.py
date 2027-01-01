import bebek_anim_lib as L
from bebek_anim_lib import AR, AL
SAL = dict(th_r=AR(.1,.25,-.96), th_l=AL(.1,.25,-.96), ca_r=AR(0,-.3,-.95), ca_l=AL(0,-.3,-.95), ayak_serbest=1)
def goster(ad, p):
    poz, gt = L.cozu(dict(SAL, **p))
    h = gt['head']; 
    print(ad, 'hand_r', [round(c) for c in gt['hand_r']], 'hand_l', [round(c) for c in gt['hand_l']], 'head', [round(c) for c in h], 'elb_r', [round(c) for c in gt['lowerarm_r']])
print('HEDEF: eller (0, +26, 99) (kafa merkezi ~ (0,0,190))')
goster('rest', {})
for ad, p in {
 'A': dict(egil=20, bas_egil=-12, ua_r=AR(-.2,.6,-.75), la_r=AR(-.5,.7,-.5), ua_l=AL(-.2,.6,-.75), la_l=AL(-.5,.7,-.5)),
 'B': dict(egil=20, bas_egil=-12, ua_r=AR(-.1,.7,-.7), la_r=AR(-.6,.75,-.3), ua_l=AL(-.1,.7,-.7), la_l=AL(-.6,.75,-.3)),
 'C': dict(egil=26, bas_egil=-14, ua_r=AR(-.05,.8,-.6), la_r=AR(-.7,.7,-.2), ua_l=AL(-.05,.8,-.6), la_l=AL(-.7,.7,-.2)),
}.items(): goster(ad, p)
