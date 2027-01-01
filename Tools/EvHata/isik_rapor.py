import json,bisect
d=json.load(open('Saved/isik_olc.json')); N=len(d['ad']); s=d['ser']
print('isik',N,'kare',len(s),'sure',s[-1][0],'ort ms',1000*s[-1][0]/len(s))
ts=[x[0] for x in s]; so=[];az=0;ust=[];don=[];kir=[];hizm=0
for i in range(N):
    v=[x[2][i] for x in s]; t=max(max(v),1e-6); m=min(v)/t; son=v[-1]/t
    # kisilma sayisi: 1 sn pencerede 0.15'ten buyuk inis
    ex=[];yon=0;ref=v[0]/t
    for T,x in zip(ts,v):
        x/=t
        if yon<=0 and x>ref+0.12: yon=1;ref=x
        elif yon>=0 and x<ref-0.12: yon=-1;ref=x;ex.append(T)
        elif (yon==1 and x>ref) or (yon==-1 and x<ref): ref=x
    en=max([bisect.bisect_right(ex,T+1)-k for k,T in enumerate(ex)] or [0])
    so.append((en,round(m,2),round(son,2),d['ad'][i],[round(q) for q in d['p'][i]],round(max(v)/max(d['tb'][i],1e-6),2)))
et=[x for x in so if x[1]<0.7]
print('kararan',len(et),'saniyede en cok kisilma dagilimi',{k:sum(1 for x in et if x[0]==k) for k in sorted({x[0] for x in et})})
print('geri donmeyen',[x for x in et if x[2]<0.6][:12])
print('tabani asan',[x for x in et if x[5]>1.45][:8])
print('cok kisilan',sorted(et,reverse=True)[:6])
print('etkilenmeyen',[(x[3],x[4]) for x in so if x[1]>=0.7][:70])
