import json, random, math, traceback, unreal as u
B=__import__('os').environ.get('MZ_ARA','.') + chr(92)
try:
    L=json.load(open(B+'diziler.json')); env=json.load(open(B+'duvar_env.json'))
    W={w['l']:w for w in env['W']}
    DK=[(e[0],e[1]) for e in env['EX'] if e[3]=='bp_kapı_C' or (e[3]=='StaticMeshActor')]
    w_=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    B0=350.06; ST=292.94
    rnd=random.Random(1410)
    def free(px,py,pz,nx,ny):
        a=u.Vector(px+nx*5,py+ny*5,pz); b=u.Vector(px+nx*400,py+ny*400,pz)
        h=u.SystemLibrary.line_trace_single(w_,a,b,u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,[],u.DrawDebugTrace.NONE,True)
        return 400.0 if h is None else min(400.0,float(h.to_tuple()[3]))
    # tur: (ad, agirlik, zmin, zmax(wall-rel), boyut y, boyut z, roll)
    TUR={'catlak':(2.0,40,240,(9,15),(28,55),'dik'),'leke':(2.0,60,220,(25,60),(25,60),'rast'),'yosun':(1.0,20,80,(18,40),(14,30),'rast'),
         'tuz':(1.0,20,120,(14,30),(12,26),'rast'),'tamirat':(0.5,80,220,(18,35),(14,26),'dik'),'siva':(0.5,60,220,(20,45),(18,40),'rast'),'kazima':(0.67,110,160,(14,16),(14,16),'dik')}
    names=list(TUR); wts=[TUR[k][0] for k in names]
    cand=[]
    for s in L:
        pieces=[W[l] for l in s['m']]
        zb=min(p['o'][2]-p['e'][2] for p in pieces); zt=max(p['o'][2]+p['e'][2] for p in pieces)
        zr=min(zt-zb,ST)
        for a,b in s['seg']:
            ln=b-a
            if ln<150: continue
            sc=[]
            for sg in (-1,1):
                nx,ny=(sg,0) if s['ax']==0 else (0,sg)
                fr=[]
                for f in (0.25,0.5,0.75):
                    t=a+ln*f
                    px,py=(s['c']+sg*s['th']/2,t) if s['ax']==0 else (t,s['c']+sg*s['th']/2)
                    fr.append(free(px,py,zb+120,nx,ny))
                sc.append((min(fr),sg))
            sc.sort(reverse=True); sg=sc[0][1]
            nx,ny=(sg,0) if s['ax']==0 else (0,sg)
            face=s['c']+sg*s['th']/2
            yaw={(1,0):180,(-1,0):0,(0,1):270,(0,-1):90}[(nx,ny)]
            n=ln/1000.0*7.7
            k=int(n)+(1 if rnd.random()<n-int(n) else 0)
            for _ in range(k):
                tp=rnd.choices(names,wts)[0]
                _,z0,z1,sy,sz,rl=TUR[tp]
                t=rnd.uniform(a+60,b-60) if ln>130 else (a+b)/2
                x,y=(face,t) if s['ax']==0 else (t,face)
                if any(math.hypot(d[0]-x,d[1]-y)<100 for d in DK): continue
                z=zb+rnd.uniform(z0,min(z1,zr-20))
                roll=rnd.uniform(-12,12) if rl=='dik' else rnd.uniform(0,360)
                cand.append(dict(tp=tp,p=[x,y,z],yaw=yaw,roll=roll,sy=rnd.uniform(*sy),sz=rnd.uniform(*sz),fade=rnd.uniform(0.015,0.03)))
    rnd.shuffle(cand)
    sel=cand[:290]
    import collections
    json.dump(sel,open(B+'decal_plan.json','w'))
    print(len(cand),len(sel),collections.Counter(c['tp'] for c in sel))
except Exception:
    traceback.print_exc()
