# python fps_suz.py bekle_sn dosya.. : yalniz ayni noktada 'bekle' sn'den uzun kalinan kareler (gecis haric) GPU/isik/golge/oyun ms
import sys,csv,os
kok=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../Saved/Profiling/CSV/Profile(%s).csv'); bek=float(sys.argv[1])
for p in sys.argv[2:]:
    R=list(csv.reader(open(kok%p,encoding='utf-8',errors='replace'))); B={b:i for i,b in enumerate(R[0])}; S=[]; t=0; son=None; nok=set()
    for r in R[1:]:
        try: x=tuple(round(float(r[B['View/Pos'+c]])/60) for c in 'XY'); f=float(r[B['FrameTime']])
        except Exception: continue
        if x!=son: son=x; t=0
        t+=f/1000
        if t>bek and t<bek+1.2: S.append([float(r[B[k]] or 0) for k in ('FrameTime','GPUTime','GPU/Lights','GPU/ShadowDepths','GameThreadTime')]); nok.add(x)
    n=len(S); o=[sum(s[i] for s in S)/n for i in range(5)]; g=sorted(s[1] for s in S)
    print('%s nokta %d kare %d | kare %.1f  GPU %.1f (kotu5 %.1f)  isik %.1f golge %.1f  oyun-is %.1f | GPU siniri %.0f fps'%(p,len(nok),n,o[0],o[1],g[int(n*.95)],o[2],o[3],o[4],1000/o[1]))
