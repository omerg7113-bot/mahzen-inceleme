import json,sys
d=json.load(open('Saved/isik_son_%s.json'%sys.argv[1])); s=d['ser']; ts=[x[0] for x in s]
print('kare',len(s),'ms',round(1000*ts[-1]/len(ts),1))
s=[x for x in s if x[0]>1]; ts=[x[0] for x in s]; o=[]
for i,ad in enumerate(d['ad']):
    v=[x[1][i] for x in s]; b=max(x for t,x in zip(ts,v) if 1<t<3); mx=max(v)
    if mx<=0: continue
    ref=v[0];yon=0;ex=[];hiz=0
    for k,(t,x) in enumerate(zip(ts,v)):
        x/=mx; r=ref/mx if k==0 else r
        if yon<=0 and x>r+.12: yon=1;r=x
        elif yon>=0 and x<r-.12: yon=-1;r=x;ex.append(t)
        elif (yon==1 and x>r) or (yon==-1 and x<r): r=x
    en=max([sum(1 for e in ex if t<=e<t+1) for t in ex] or [0])
    o.append((round(min(v)/mx,2),en,len(ex),round(v[-1]/b,2) if b else None,round(mx/b,2) if b else None,ad,d['p'][i]))
et=[x for x in o if x[0]<.7]; print('etkilenen',len(et),'sn basina en cok',max([x[1] for x in et] or [0]))
for x in sorted(et,key=lambda x:x[5]): print(*x)
