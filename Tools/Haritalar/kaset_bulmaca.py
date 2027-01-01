# Karakol kaset bulmacasi: uretici + cozucu (oyuna baglanmadi, tasarim kaniti).
# Cozucu yalniz oyuncunun gordugunu bilir: kayittaki izler, okunan saatler, adamin gorundugu kasetler, arsivdeki nobet kagitlari.
import random,itertools,collections,time,sys
ODA=['Sorgu odası','Soyunma','Arşiv','Memur odası','Müracaat','Nezarethane','Silah odası','Kanıt deposu','Çay ocağı','Bekleme','Eski hücreler','Kazan dairesi']
IZ=['bebeği yok','tek ayakkabılı','eli sargılı','üstü ıslak','saçı çözük','elinde fener var']
POLIS=['Nuri','Selim','Halit','Remzi']
SAAT=['23:10','23:40','00:15','00:50','01:20','01:55','02:30','03:10']
def uret(r,n=8,iz=5,okunan=3,adam=3):
    oda=r.sample(ODA,n); izler=r.sample(IZ,iz); yer=sorted(r.sample(range(1,n),iz))
    durum=[frozenset(izler[i] for i in range(iz) if yer[i]<=t) for t in range(n)]
    acik=set(r.sample(range(n),okunan)); gor=set(r.sample(range(n),adam)); suclu=r.randrange(4)
    # her masumun, adamin gorundugu saatlerden birinde BASKA odada imzali kaydi var; suclununki gorunmedigi bir saatte
    kagit=[]
    for p in range(4):
        t=r.choice(sorted(gor) if p!=suclu else [x for x in range(n) if x not in gor])
        kagit.append((p,t,r.choice([o for o in ODA if o!=oda[t]])))
    k=[dict(oda=oda[t],iz=durum[t],saat=t if t in acik else None,adam=t in gor) for t in range(n)]
    r.shuffle(k); return k,kagit,suclu,n
def sirala(k,n,izli=True,saatli=True):
    # t anina konabilecek kasetler; izler yalniz artar
    out=[]
    def git(t,kalan,onceki,yol):
        if len(out)>400: return
        if t==n: out.append(tuple(yol)); return
        for i in kalan:
            x=k[i]
            if saatli and x['saat'] is not None and x['saat']!=t: continue
            if saatli and x['saat'] is None and any(k[j]['saat']==t for j in kalan): continue
            if izli and not onceki<=x['iz']: continue
            git(t+1,kalan-{i},x['iz'] if izli else onceki,yol+[i])
    git(0,frozenset(range(n)),frozenset(),[]); return out
def suclular(k,kagit,S):
    return {frozenset(p for p,t,o in kagit if not k[s[t]]['adam']) for s in S}
def tek(k,kagit,n):
    S=sirala(k,n)
    if len(S)!=1: return False
    c=suclular(k,kagit,S); return len(c)==1 and len(next(iter(c)))==1
if __name__=='__main__':
    t0=time.time()
    for ad,kw in (('1 kisi',dict(n=6,iz=4,okunan=2)),('2 kisi',dict(n=7,iz=5,okunan=2)),('3-4 kisi',dict(n=8,iz=5,okunan=3))):
        den=0; ok=[]; r=random.Random(7); dogru=0; saatsiz=izsiz=0
        while len(ok)<1500:
            den+=1; k,g,s,n=uret(r,**kw)
            if not tek(k,g,n): continue
            ok.append((k,g,s,n)); dogru+=next(iter(suclular(k,g,sirala(k,n))))=={s}
            if len(ok)<=300:
                saatsiz+=len(suclular(k,g,sirala(k,n,saatli=False)))>1 or len(sirala(k,n,saatli=False))>1
                izsiz+=len(suclular(k,g,sirala(k,n,izli=False)))>1
        ayri=len({(tuple(sorted((x['oda'],tuple(sorted(x['iz'])),x['saat'] or -1,x['adam']) for x in k)),s) for k,g,s,n in ok})
        suc=collections.Counter(s for _,_,s,_ in ok)
        print(f"{ad}: {len(ok)} bulmaca, tek cozumlu {len(ok)}/{len(ok)}, cozucu dogru suclu {dogru}, farkli {ayri}, deneme/bulmaca {den/len(ok):.1f}, yalniz izle yetmez %{saatsiz/3:.0f}, yalniz saatle yetmez %{izsiz/3:.0f}, suclu dagilim {dict(suc)}")
    print('sure %.1f'%(time.time()-t0))
    r=random.Random(21)
    while True:
        k,g,s,n=uret(r,n=6,iz=4,okunan=2)
        if tek(k,g,n): break
    print('ORNEK suclu',POLIS[s])
    for i,x in enumerate(k): print(' kaset',i+1,x['oda'],'|',SAAT[x['saat']] if x['saat'] is not None else '--:--','|',', '.join(sorted(x['iz'])) or 'iz yok','| ADAM' if x['adam'] else '')
    for p,t,o in g: print(' kagit',POLIS[p],SAAT[t],o)
    print(' sira',[i+1 for i in sirala(k,n)[0]])
