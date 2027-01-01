# python kiz_kare_sebep.py ad.. : ani donus ve duruslarin sebebi (hedef durumu olaydan 0,6 sn once / sonra)
import sys,math,collections; sys.argv0=sys.argv; import os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kiz_kare_ozet import ozet,oku
for ad in sys.argv[1:]:
    S=oku(ad); R,O=ozet(ad)
    def an(t): return min(S,key=lambda s:abs(s['t']-t))
    def et(t0,t1):
        a,b=an(t0),an(t1); c=math.dist(a['T'][:2],b['T'][:2])>60
        if a['mod']!=b['mod']: return 'mod degisti'
        if b['gor'] or a['gor']: return 'oyuncuyu goruyor'
        return {(0,0):'gezinti',(0,1):'gezinti->olay',(1,0):'olay birakildi (kalan %s)'%('uzak' if math.dist(a['T'][:2],(a['x'],a['y']))>200 else 'yakin'),(1,1):'olay->yeni olay' if c else 'ayni olay'}[(a['tetik'],b['tetik'])]
    print(ad,'TERS',dict(collections.Counter(et(o[0]-.7,o[0]) for o in O['ters']))); print('   DURUS',{k:(len(v),round(sum(v),1)) for k,v in (lambda D:D)( (lambda Q:[Q.setdefault(et(o[0]-.3,o[0]+o[1]),[]).append(o[1]) for o in O['durus']] and Q)({}) ).items()})
