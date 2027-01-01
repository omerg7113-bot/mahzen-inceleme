# python kiz_kare_titreme.py ek.. : 2 sn icinde iki kez ters yuz (>110 derece), duz zeminde, oyuncuya degmeden = gercek titreme
import sys,os,math; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kiz_kare_ozet import oku,fark
for ek in sys.argv[1:]:
    N=0; D=0; L=[]
    for h in ('Karakol','Mezbaha','YatiliOkul','Otel','Ev'):
        f='Saved/KizOlc/kare2_%s_%s.csv'%(h,ek)
        if not os.path.exists(f): continue
        S=[s for s in oku(h+'_'+ek) if s['t']>14]; D+=(S[-1]['t']-S[0]['t'])/60; ref=None; T=[]; son=-9
        for s in S:
            if s['isin']: ref=None; T=[]; continue
            v=math.hypot(s['vx'],s['vy'])
            if v<60: continue
            y=math.degrees(math.atan2(s['vy'],s['vx']))
            if ref is not None and s['t']-ref[1]<1.2 and abs(fark(y,ref[0]))>110: T=[q for q in T if s['t']-q['t']<2]+[s]
            ref=(y,s['t'])
            if len(T)>1 and s['t']-son>3 and abs(T[-1]['z']-T[0]['z'])<12 and min(math.dist((q['x'],q['y'],q['z']),q['p']) for q in T)>150: N+=1; son=s['t']; L.append((h,round(s['t'],1),s['b'],s['mod'],'T' if s['tetik'] else 'g',round(s['x']),round(s['y']))); T=[]
    print(ek,'gercek titreme',N,'/ %.1f dk ='%D,round(N/D*10,1),'/10dk',L)
