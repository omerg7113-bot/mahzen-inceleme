import json,collections
d=json.load(open('duvar_env.json'))
P=[]
for w in d['W']:
    o,e=w['o'],w['e']; sx,sy,sz=e[0]*2,e[1]*2,e[2]*2
    if sx<=sy: ax=0; run=(o[1]-e[1],o[1]+e[1]); c=o[0]; th=sx
    else: ax=1; run=(o[0]-e[0],o[0]+e[0]); c=o[1]; th=sy
    kat=0 if o[2]<480 else 1
    P.append(dict(l=w['l'],ax=ax,c=c,th=th,a=run[0],b=run[1],z=o[2],h=sz,kat=kat,m=w['m']))
G=collections.defaultdict(list)
for p in P:
    placed=False
    for k in list(G):
        if k[0]==p['ax'] and k[2]==p['kat'] and abs(k[1]-p['c'])<=40: G[k].append(p); placed=True; break
    if not placed: G[(p['ax'],p['c'],p['kat'])].append(p)
S=[]
for k,v in G.items():
    v.sort(key=lambda p:p['a'])
    cur=[v[0]]
    for p in v[1:]:
        if p['a']-max(q['b'] for q in cur)<=130: cur.append(p)
        else: S.append(cur); cur=[p]
    S.append(cur)
L=[]
for s in S:
    a=min(p['a'] for p in s); b=max(p['b'] for p in s)
    L.append(dict(ax=s[0]['ax'],c=sum(p['c'] for p in s)/len(s),kat=s[0]['kat'],a=a,b=b,len=b-a,th=max(p['th'] for p in s),n=len(s),m=[p['l'] for p in s]))
L.sort(key=lambda s:-s['len'])
print(len(P),'parca',len(L),'dizi; >=300:',sum(s['len']>=300 for s in L),'>=600:',sum(s['len']>=600 for s in L),'>=1000:',sum(s['len']>=1000 for s in L))
print([round(s['len']) for s in L][:30])
print('kat',collections.Counter(s['kat'] for s in L))
json.dump(L,open('diziler.json','w'))
