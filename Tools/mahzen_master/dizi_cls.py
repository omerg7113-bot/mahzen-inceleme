import json,collections
L=json.load(open('diziler.json')); d=json.load(open('duvar_env.json'))
W={w['l']:w for w in d['W']}
for s in L:
    best=9999
    for t in L:
        if t is s or t['ax']!=s['ax'] or t['kat']!=s['kat']: continue
        ov=min(s['b'],t['b'])-max(s['a'],t['a'])
        if ov<200: continue
        g=abs(s['c']-t['c'])-(s['th']+t['th'])/2
        if g>20: best=min(best,g)
    s['gen']=best
    s['sinif']='koridor' if (best<=200 and s['len']>=750) else ('salon' if best>=600 else 'orta')
print(collections.Counter(s['sinif'] for s in L))
print('koridor>=1000:',sum(1 for s in L if s['sinif']=='koridor' and s['len']>=1000))
def h(x,y,z): return (int(x//800)*73856093 ^ int(y//800)*19349663 ^ int(z//350)*83492791)&0x7fffffff
TAB={'koridor':[('MI_Mahzen_Duvar_Tugla_A',45),('MI_Mahzen_Duvar_Tugla_B',25),('MI_Mahzen_Duvar_Tas_A',20),('MI_Mahzen_Duvar_Tas_B',10)],
     'salon':[('MI_Mahzen_Duvar_Tas_A',40),('MI_Mahzen_Duvar_Tas_B',25),('MI_Mahzen_Duvar_Tugla_A',20),('MI_Mahzen_Duvar_Tugla_B',15)],
     'orta':[('MI_Mahzen_Duvar_Tugla_A',30),('MI_Mahzen_Duvar_Tugla_B',20),('MI_Mahzen_Duvar_Tas_A',30),('MI_Mahzen_Duvar_Tas_B',20)]}
A={}; cnt=collections.Counter(); degisen=0; siva=0
for s in L:
    for l in s['m']:
        w=W[l]; o=w['o']; r=h(o[0],o[1],o[2])%100; acc=0
        for n,wt in TAB[s['sinif']]:
            acc+=wt
            if r<acc: break
        A[l]=n; cnt[(s['sinif'],n)]+=1
        if w['m']=='MI_Mahzen_Duvar_SivaTugla': siva+=1
        if w['m']!=n: degisen+=1
print('siva parca',siva,'degisen',degisen); print(sorted(cnt.items()))
json.dump(A,open('atama2.json','w')); json.dump(L,open('diziler.json','w'))
