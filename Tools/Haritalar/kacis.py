# Kacis sinavi: lanetli (kapali) odalar cikinca kalan yerlerde kizdan donerek kacilabiliyor mu.
# Koridorlar lanetlenmez. Guvenli yer = bir dongunun uzerinde olan yer (iki ayri cikis). Cikmaz = dongude olmayan yer.
import json,os,itertools,sys
kok=os.path.dirname(os.path.abspath(__file__))
def graf(h):
    O={};K={}
    for k,v in h['katlar'].items():
        for a,r in v.items(): O[a]=r;K[a]=k
    G={a:set() for a in O}
    def bag(a,b): G[a].add(b);G[b].add(a)
    for a,b in h['kapilar']: bag(a,b)
    for a,b in h['dikey']: bag(a,b)
    kr=[a for a in O if a.startswith('K ')]
    for a,b in itertools.combinations(kr,2):
        if K[a]!=K[b]: continue
        r,s=O[a],O[b]; x=min(r[2],s[2])-max(r[0],s[0]); y=min(r[3],s[3])-max(r[1],s[1])
        if (abs(x)<.01 and y>.5) or (abs(y)<.01 and x>.5): bag(a,b)
    return O,K,G
def dongude(G,yok=()):
    """2-kenar-bagli olmayan (yaprak) dugumleri budar; kalanlar dongude"""
    D={a:set(b for b in G[a] if b not in yok) for a in G if a not in yok}
    q=[a for a in D if len(D[a])<2]
    while q:
        a=q.pop()
        if a not in D: continue
        for b in D.pop(a):
            if b in D: D[b].discard(a); len(D[b])<2 and q.append(b)
    return set(D)
def parca(G,yok,bas):
    g={bas};q=[bas]
    while q:
        for b in G[q.pop()]:
            if b not in g and b not in yok: g.add(b);q.append(b)
    return g
if __name__=='__main__':
    for h in json.load(open(kok+'/planlar.json',encoding='utf-8')):
        if len(sys.argv)>1 and h['ad']!=sys.argv[1]: continue
        O,K,G=graf(h); oda=[a for a in O if not a.startswith(('K ','Merdiven','Asans'))]; bas=next((k for k in ('K Kuzey',) if k in O),h['basla'])
        print('==',h['ad'],'cikmaz (lanetsiz):',sorted(set(O)-dongude(G)))
        d=dongude(G,oda); e=sum(1 for x in d for y in G[x] if y in d)//2; q=set(d); pc=0
        while q: pc+=1; q-=parca({x:[y for y in G[x] if y in d] for x in d},(),next(iter(q)))
        print('  HEPSI lanetli: acik',len(O)-len(oda),'dongude',len(d),'bagimsiz halka',e-len(d)+pc,'cikmaz',sorted(set(O)-set(oda)-d))
        for k in h['katlar']:
            g=[x for x in d if K[x]==k and x.startswith('K ')]; dg=dongude({x:[y for y in G[x] if y in g] for x in g}); print('   ',k,'kendi icinde halkada koridor',len(dg),'/',len([x for x in O if K[x]==k and x.startswith('K ')]))
        for n in (1,2,3,5,8):
            L=list(itertools.combinations(oda,n)); 
            if len(L)>4000: import random; random.seed(1); L=random.sample(L,4000)
            kop=0;cik=0;enk=(9e9,None);kr=0
            for y in L:
                P=parca(G,y,bas); hep=set(O)-set(y); d=dongude(G,y); kop+=len(hep-P); kor=[a for a in hep if a.startswith('K ') and a not in d]; kr+=len(kor)
                cik+=sum(1 for a in hep if a not in d); enk=min(enk,(len(d),y))
            print(f'  {n} lanetli: ort cikmaz yer {cik/len(L):.1f}, cikmaz koridor {kr/len(L):.1f}, ulasilamayan {kop/len(L):.2f}, en kotu dongude {enk[0]} yer {enk[1]}')
