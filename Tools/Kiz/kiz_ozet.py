# kiz_olc.py ciktisini ozetler:  python kiz_ozet.py a.csv [b.csv ...]
import sys, math, collections
def oku(p):
    S=[];Y=[]
    for l in open(p,encoding='utf-8'):
        l=l.rstrip('\n')
        if l.startswith('#YAK'): Y.append(l.split(';')); continue
        if l.startswith('#') or l.startswith('t;'): continue
        c=l.split(';'); 
        if len(c)<23: continue
        S.append((float(c[0]),c[1] or '(baslangic)')+tuple(float(x) for x in c[2:19])+(c[19],c[20],c[21],int(c[22])))
    return S,Y
def ozet(p):
    S,Y=oku(p); R=collections.OrderedDict(); T=S[-1][0]-S[0][0]; dk=T/60
    dt=[min(1.5,b[0]-a[0]) for a,b in zip(S,S[1:])]+[0.25]
    top=sum(dt); f=lambda k:sum(d for s,d in zip(S,dt) if k(s))
    R['sure dk']=round(dk,1)
    for m in ('Hayalet','Takip\u00e7i','Agresif'): R['mod %s %%'%m]=round(100*f(lambda s:s[1]==m)/top)
    gor=lambda s:s[11]==0 and s[12]==1 and s[13]==1 and s[10]<2500
    R['ekranda gorunen sn/dk']=round(f(gor)/dk,1)
    n=0;son=-99
    for s in S:
        if gor(s):
            if s[0]-son>5: n+=1
            son=s[0]
    R['karsilasma /10dk']=round(n/dk*10,1)
    # iki karsilasma arasi en uzun bosluk
    g=[S[0][0]]+[s[0] for s in S if gor(s)]+[S[-1][0]]; R['en uzun gorunmeme sn']=round(max(b-a for a,b in zip(g,g[1:])))
    R['oyuncuya medyan mesafe m']=round(sorted(s[10] for s in S)[len(S)//2]/100,1)
    ka=lambda z:0 if z<530 else 1
    R['ayni katta %']=round(100*f(lambda s:ka(s[4])==ka(s[9]))/top)
    R['kiz 2. katta %']=round(100*f(lambda s:ka(s[4])==1)/top)
    # kovalama
    K=[];bas=None;songor=None
    for s in S:
        kov=s[1] in('Takip\u00e7i','Agresif') and s[15]==1
        if kov:
            if bas is None: bas=s
            songor=s
        elif bas and s[0]-songor[0]>4:
            K.append((bas,songor)); bas=None
    if bas: K.append((bas,songor))
    K=[k for k in K if k[1][0]-k[0][0]>=1]
    R['kovalama /10dk']=round(len(K)/dk*10,1)
    if K:
        R['kovalama ort sn']=round(sum(b[0]-a[0] for a,b in K)/len(K),1)
        ys=[float(y[1]) for y in Y]; yk=sum(any(a[0]-1<=t<=b[0]+3 for t in ys) for a,b in K)
        R['yakalamayla biten kovalama %']=round(100*yk/len(K))
    R['yakalama /10dk']=round(len(Y)/dk*10,1); R['yakalama (kacarken/ararken/yururken)']='%d/%d/%d'%tuple(sum(y[2]==x for y in Y) for x in('kac','ara','yuru'))
    for m in ('Hayalet','Takip\u00e7i','Agresif'):
        h=[s[5] for s in S if s[1]==m and s[5]>30]
        if h: R['yurume hizi %s'%m]=round(sum(h)/len(h))
    h=[s[5] for s in S if s[15]==1 and s[1]!='Hayalet' and s[5]>30]
    if h: R['gorurken hiz']=round(sum(h)/len(h))
    R['duruyor %']=round(100*f(lambda s:s[5]<15)/top)
    # uzun duruslar
    D=[];b=None
    for s in S:
        if b and math.hypot(s[2]-b[2],s[3]-b[3])<45: son2=s
        else:
            if b and son2[0]-b[0]>=6: D.append((round(son2[0]-b[0]),round(b[2]),round(b[3]),ka(b[4])+1,b[1]))
            b=s; son2=s
    R['6 sn+ durus sayisi']=len(D); R['en uzun durus sn']=max([d[0] for d in D] or [0])
    hu=collections.Counter()
    for s,d in zip(S,dt): hu[(int(s[2]//400),int(s[3]//400),ka(s[4]))]+=d
    R['gezilen 4x4 m hucre']=len(hu); R['en cok kalinan 5 hucrede sure %']=round(100*sum(v for _,v in hu.most_common(5))/top)
    R['kat degistirme /10dk']=round(sum(ka(a[4])!=ka(b[4]) for a,b in zip(S,S[1:]))/dk*10,1)
    R['carpisma kapali %']=round(100*f(lambda s:s[-1]==0)/top)
    return R,D,S,dt
if __name__=='__main__':
    O=[ozet(p) for p in sys.argv[1:]]; ks=[]
    for o in O:
        for k in o[0]:
            if k not in ks: ks.append(k)
    print('%-40s'%''+' '.join('%14s'%p.replace('\\','/').split('/')[-1][:14] for p in sys.argv[1:]))
    for k in ks: print('%-40s'%k+' '.join('%14s'%o[0].get(k,'-') for o in O))
    for p,o in zip(sys.argv[1:],O):
        print(p.split('/')[-1],'uzun duruslar',sorted(o[1],reverse=True)[:8])
        b=collections.Counter()
        for s,d in zip(o[2],o[3]): b[s[19]]+=d
        t=sum(b.values()); print('  bolge',', '.join('%s %%%d'%(k,round(100*v/t)) for k,v in b.most_common(26)))
