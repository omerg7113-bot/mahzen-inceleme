import json
for ad,ks,S in (('bebek',range(0,270,15),.19),('kiz',range(80,175,6),.9)):
    V=json.load(open(f'Saved/Karakol/kaset/{ad}_nokta.json')); print(ad,'z | x min max | y min max | |x|<sinir y min max   (dunya cm)')
    sx=30 if ad=='bebek' else 12
    for z in ks:
        d=ks.step; P=[p for p in V if z<=p[2]<z+d]
        if not P: continue
        Q=[p for p in P if abs(p[0])<sx] or P
        print(round(z*S),[round(f(p[i] for p in P)*S,1) for i in (0,1) for f in (min,max)],[round(f(p[1] for p in Q)*S,1) for f in (min,max)])
