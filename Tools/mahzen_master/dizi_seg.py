import json
L=json.load(open('diziler.json')); d=json.load(open('duvar_env.json'))
W={w['l']:w for w in d['W']}
segs=0; tot=0
for s in L:
    ps=sorted(({'a':W[l]['o'][1-s['ax']]-W[l]['e'][1-s['ax']],'b':W[l]['o'][1-s['ax']]+W[l]['e'][1-s['ax']]} for l in s['m']),key=lambda p:p['a'])
    cur=[ps[0]['a'],ps[0]['b']]; out=[]
    for p in ps[1:]:
        if p['a']-cur[1]<=25: cur[1]=max(cur[1],p['b'])
        else: out.append(cur); cur=[p['a'],p['b']]
    out.append(cur); s['seg']=out; segs+=len(out); tot+=sum(1 for o in out if o[1]-o[0]>=150)
print('segment',segs,'>=150',tot)
json.dump(L,open('diziler.json','w'))
