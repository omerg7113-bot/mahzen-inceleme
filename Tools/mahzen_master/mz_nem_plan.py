import json, random, math, collections, traceback, unreal as u
B=__import__('os').environ.get('MZ_ARA','.') + chr(92)
try:
    L=json.load(open(B+'diziler.json')); env=json.load(open(B+'duvar_env.json'))
    W={w['l']:w for w in env['W']}
    sub=u.get_editor_subsystem(u.EditorActorSubsystem)
    acts=sub.get_all_level_actors()
    DK=[(e[0],e[1],e[2]) for e in env['EX'] if e[3] in ('bp_kapı_C','StaticMeshActor')]
    TP=[(e[0],e[1],e[2]) for e in env['EX'] if e[3]=='TargetPoint']
    LIGHTS=[(x.get_actor_location().x,x.get_actor_location().y,x.get_actor_location().z) for x in acts if x.get_class().get_name()=='PointLight']
    w_=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    rnd=random.Random(1411)
    def tr(a,b):
        return u.SystemLibrary.line_trace_single(w_,u.Vector(*a),u.Vector(*b),u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,[],u.DrawDebugTrace.NONE,True)
    def yasak(x,y,z,rd=100,rt=100):
        if any(math.hypot(d[0]-x,d[1]-y)<rd for d in DK): return True
        return any(math.dist((t[0],t[1],t[2]),(x,y,z))<rt for t in TP)
    YAW={(1,0):180,(-1,0):0,(0,1):270,(0,-1):90}
    segs=[]
    for s in L:
        pcs=[W[l] for l in s['m']]
        zb=min(p['o'][2]-p['e'][2] for p in pcs); zt=max(p['o'][2]+p['e'][2] for p in pcs)
        for a,b in s['seg']:
            if b-a<150: continue
            sc=[]
            for sg in (-1,1):
                nx,ny=(sg,0) if s['ax']==0 else (0,sg)
                fr=[]
                for f in (0.25,0.5,0.75):
                    t=a+(b-a)*f
                    px,py=(s['c']+sg*s['th']/2,t) if s['ax']==0 else (t,s['c']+sg*s['th']/2)
                    h=tr((px+nx*5,py+ny*5,zb+120),(px+nx*400,py+ny*400,zb+120))
                    fr.append(400.0 if h is None else float(h.to_tuple()[3]))
                sc.append((min(fr),sg))
            sc.sort(reverse=True); sg=sc[0][1]
            nx,ny=(sg,0) if s['ax']==0 else (0,sg)
            segs.append(dict(ax=s['ax'],a=a,b=b,face=s['c']+sg*s['th']/2,n=(nx,ny),yaw=YAW[(nx,ny)],zb=zb,zt=zt,len=b-a,kat=s['kat']))
    def pt(sg,t): return (sg['face'],t) if sg['ax']==0 else (t,sg['face'])
    out=[]
    # A) yukselen nem: segmentlerin ~%35'i, kumelenme icin rastgele puan; ust sinir 30 decal
    order=sorted(range(len(segs)),key=lambda i:-rnd.random()*(segs[i]['len']**0.5))
    cntA=0; wetseg=[]
    for i in order:
        sg=segs[i]
        if cntA>=30: break
        n=max(1,min(4,int(sg['len']//300)))
        k=0
        t=sg['a']+rnd.uniform(60,160)
        placed=False
        while t<sg['b']-100 and k<n and cntA<30:
            w=rnd.uniform(260,340); tc=min(t+w/2,sg['b']-w/2+40)
            x,y=pt(sg,tc)
            if not yasak(x,y,sg['zb']+50,120,60):
                out.append(dict(tp='A',mi='MI_Nem_YukselenNem',p=[x,y,sg['zb']+70],yaw=sg['yaw'],roll=0,sy=w/2,sz=70,w=w))
                cntA+=1; k+=1; placed=True
            t+=rnd.uniform(240,320)
        if placed: wetseg.append(sg)
    # B/E) boru kelepceleri
    bor=[x for x in acts if x.get_actor_label()=='DuvarBoru'][0]
    c=bor.get_components_by_class(u.InstancedStaticMeshComponent)[0]
    clamps=[]
    for i in range(c.get_instance_count()):
        t=c.get_instance_transform(i,True)
        if abs(t.scale3d.x-0.14)<0.02: clamps.append((t.translation.x,t.translation.y,t.translation.z))
    rnd.shuffle(clamps)
    def duvar_yuz(p):
        best=None
        for d in ((1,0),(-1,0),(0,1),(0,-1)):
            h=tr(p,(p[0]+d[0]*40,p[1]+d[1]*40,p[2]))
            if h is None: continue
            dist=float(h.to_tuple()[3])
            if best is None or dist<best[0]: best=(dist,d,h.to_tuple()[5])
        return best
    nB=0; nE=0
    for p in clamps:
        if nB>=20 and nE>=8: break
        r=duvar_yuz(p)
        if r is None: continue
        d=(-r[1][0],-r[1][1])  # yuzeyin dis normali = vurus yonunun tersi
        ip=r[2]
        if yasak(ip.x,ip.y,p[2],100,80): continue
        yaw=YAW[d]
        if nB<20:
            out.append(dict(tp='B',mi='MI_Nem_Akinti_Boru',p=[ip.x,ip.y,p[2]-98],yaw=yaw,roll=0,sy=10,sz=100)); nB+=1
        elif nE<8:
            out.append(dict(tp='E',mi='MI_Nem_Yogusma',p=[ip.x,ip.y,p[2]+rnd.uniform(-15,25)],yaw=yaw,roll=0,sy=25,sz=25)); nE+=1
    # C) pas: aplik braketlerinin %40'i
    plan=json.load(open(B+'plan.json'))
    br=plan['sconce'][:]; rnd.shuffle(br)
    for b in br[:12]:
        p=b['p']; d=tuple(b['n'])
        out.append(dict(tp='C',mi='MI_Nem_Pas',p=[p[0],p[1],p[2]-42],yaw=YAW[d],roll=0,sy=9,sz=40))
    # D) catlak akintisi: DuvMz_catlak decal'larindan 12
    cr=[x for x in acts if x.get_actor_label().startswith('DuvMz_catlak_')]
    rnd.shuffle(cr); nD=0
    for x in cr:
        if nD>=12: break
        p=x.get_actor_location(); yw=x.get_actor_rotation().yaw
        if p.z<80: continue
        out.append(dict(tp='D',mi='MI_Nem_Akinti_Catlak',p=[p.x,p.y,p.z-60],yaw=yw,roll=0,sy=25,sz=75)); nD+=1
    # F) kuf: segment uclari (ic kose), en az isikli
    def isik(x,y,z): return sum(1 for l in LIGHTS if math.dist(l,(x,y,z))<700)
    cF=[]
    for sg in segs:
        for t in (sg['a']+45,sg['b']-45):
            x,y=pt(sg,t)
            if yasak(x,y,sg['zb']+40,100,60): continue
            cF.append((isik(x,y,sg['zb']+40),rnd.random(),sg,t))
    cF.sort(key=lambda z:(z[0],z[1]))
    for _,_,sg,t in cF[:14]:
        x,y=pt(sg,t)
        out.append(dict(tp='F',mi='MI_Nem_Kuf',p=[x,y,sg['zb']+40],yaw=sg['yaw'],roll=rnd.uniform(0,360),sy=40,sz=35))
    # G) kabarma: yukselen nem kusaginin hemen ustu
    A=[o for o in out if o['tp']=='A']; rnd.shuffle(A)
    for o in A[:6]:
        out.append(dict(tp='G',mi='MI_Nem_Kabarma',p=[o['p'][0]+rnd.uniform(-80,80)*(0 if False else 0),o['p'][1],o['p'][2]-70+100],yaw=o['yaw'],roll=0,sy=40,sz=40))
    for i,o in enumerate(out):
        o['fade']=rnd.uniform(0.015,0.03)
    # kapsam
    wallarea=sum(sg['len']*293 for sg in segs)  # secilen yuz
    wetarea=sum(o['w']*140*0.65 for o in out if o['tp']=='A')
    print('decal',len(out),dict(collections.Counter(o['tp'] for o in out)))
    print('secilen yuz alani m2 %.0f  islak m2 %.1f  oran %.1f%% (iki yuz: %.1f%%)'%(wallarea/1e4,wetarea/1e4,100*wetarea/wallarea,50*wetarea/wallarea))
    json.dump(dict(out=out,wallarea=wallarea,wetarea=wetarea),open(B+'nem_plan.json','w'))
except Exception:
    traceback.print_exc()
