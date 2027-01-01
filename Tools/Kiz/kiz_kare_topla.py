# python kiz_kare_topla.py ek1 ek2.. : 4 harita toplami. Merdivende (z degisiyor) ve oyuncuya degerken (<150 cm) olanlar ayri sayilir.
import sys,os,math; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kiz_kare_ozet import oku,ozet
H=('Karakol','Mezbaha','YatiliOkul','Otel')
def say(ad):
    S=oku(ad); R,O=ozet(ad); c={}
    for k in ('ters','zikzak','durus'):
        n=m=t=0; sn=0.
        for o in O[k]:
            Q=[s for s in S if o[0]-1.3<s['t']<o[0]+.8]; dz=max(s['z'] for s in Q)-min(s['z'] for s in Q); d=min(math.dist((s['x'],s['y'],s['z']),s['p']) for s in Q)
            if o[0]<14: continue                      # oyun basi isinma
            if dz>12: m+=1
            elif d<150: t+=1
            else: n+=1; sn+=o[1] if k=='durus' else 0
        c[k]=(n,m,t,sn)
    itme=sum(1 for a,b in zip(S,S[1:]) if 0<b['t']-a['t']<.2 and not(a['isin'] or b['isin']) and a['t']>14 and math.hypot(b['x']-a['x'],b['y']-a['y'])/(b['t']-a['t'])>1.6*max(120,math.hypot(a['vx'],a['vy']),math.hypot(b['vx'],b['vy'])))
    return c,itme,R,(S[-1]['t']-14)/60
if __name__=='__main__':
    print('%-22s %-30s %-30s %-22s itme'%('','ani donus /dk (merdiven,temas)','zikzak /dk (merdiven,temas)','bekleme sn/dk (adet)'))
    for ek in sys.argv[1:]:
        T=[0]*8; D=0
        for h in H:
            if not os.path.exists('Saved/KizOlc/kare2_%s_%s.csv'%(h,ek)): continue
            c,i,R,dk=say(h+'_'+ek); D+=dk
            print('%-22s %-30s %-30s %-22s %d'%(h+'_'+ek,'%.1f (%d,%d)'%(c['ters'][0]/dk,*c['ters'][1:3]),'%.1f (%d,%d)'%(c['zikzak'][0]/dk,*c['zikzak'][1:3]),'%.1f (%d)'%(c['durus'][3]/dk,c['durus'][0]),i))
            for j,v in enumerate((c['ters'][0],c['zikzak'][0],c['durus'][0],c['durus'][3],i)): T[j]+=v
        print('   TOPLAM %-11s ani donus %.1f/dk  zikzak %.1f/dk  durus %.1f/dk  bekleme %.1f sn/dk  itme %d  (%.1f dk)'%(ek,T[0]/D,T[1]/D,T[2]/D,T[3]/D,T[4],D))
