import json,sys
R=json.load(open('Saved/isik_olc2_%s.json'%sys.argv[1])); o=[]
for r in R:
    g=[x for x in r['ser'] if x[2]]
    n=len(r['ser']); b=[x[1] for x in r['ser'][:n//3] if x[2]] ; s=[x[1] for x in r['ser'][-n//5:] if x[2]]
    o.append((r['ad'],r['p'],round(min(s)/max(b),2) if b and s and max(b)>0 else None))
print(len(R),'olculen',sum(x[2] is not None for x in o)); print(sorted([x[2] for x in o if x[2] is not None])); print('kapali',[(x[0],x[1]) for x in o if x[2] is None])
