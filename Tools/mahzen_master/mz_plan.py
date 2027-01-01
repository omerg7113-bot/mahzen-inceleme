# duvar detay yerlesim plani -> plan.json (editor icinde calisir)
import json, random, math, traceback, unreal as u
B=__import__('os').environ.get('MZ_ARA','.') + chr(92)
try:
    L=json.load(open(B+'diziler.json')); env=json.load(open(B+'duvar_env.json'))
    W={w['l']:w for w in env['W']}
    EX=[(e[0],e[1],e[2]) for e in env['EX'] if e[3] in ('bp_kapı_C','bm_key_C','TargetPoint','Bp_Kasa_C','neckale_C')]
    DK=[(e[0],e[1]) for e in env['EX'] if e[3]=='bp_kapı_C']
    LAMP=[]
    w_=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    for x in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
        if x.get_actor_label().startswith('DuvarLamba_Isik'):
            p=x.get_actor_location(); LAMP.append((p.x,p.y,p.z))
    B0=350.06; ST=292.94
    rnd=random.Random(1409)
    def kat(z): return max(0,int(round((z-B0)/ST)))
    def trace_free(px,py,pz,nx,ny,uz=0):
        a=u.Vector(px+nx*5,py+ny*5,pz); b=u.Vector(px+nx*400,py+ny*400,pz)
        h=u.SystemLibrary.line_trace_single(w_,a,b,u.TraceTypeQuery.TRACE_TYPE_QUERY1,True,[],u.DrawDebugTrace.NONE,True)
        if h is None: return 400
        return min(400.0,float(h.to_tuple()[3]))
    def yasak(x,y,z,r):
        for e in EX:
            if abs(e[2]-z)<260 and math.hypot(e[0]-x,e[1]-y)<r: return True
        return False
    def lamba_yakin(x,y,z,r):
        return any(abs(l[2]-z)<200 and math.hypot(l[0]-x,l[1]-y)<r for l in LAMP)
    plan=dict(silme=[],pilaster=[],sconce=[],holder=[],chain=[],shackle=[],hook=[],ozet={})
    sconceC=[];siteC=[];hookC=[]
    for s in L:
        ax=s['ax']; run_ax=1-ax
        pieces=[W[l] for l in s['m']]
        zb=min(p['o'][2]-p['e'][2] for p in pieces); zt=max(p['o'][2]+p['e'][2] for p in pieces)
        k0=kat(zb+20); 
        for seg in s['seg']:
            a,b=seg; ln=b-a
            if ln<150: continue
            mid=(a+b)/2
            # silme: duvar ust kenari (yuksek duvarlarda her kat tavani)
            tops=[zt-4] if (zt-zb)<=340 else [B0+ST*(kk+1)-4 for kk in range(k0,k0+4) if zb+150<B0+ST*(kk+1)<=zt+6]
            for tz in tops:
                if ax==0: c=[s['c'],mid,tz]; sz=[s['th']+6.4,ln,8]
                else: c=[mid,s['c'],tz]; sz=[ln,s['th']+6.4,8]
                plan['silme'].append(dict(c=c,s=sz))
            # yuz secimi
            sc=[]
            for sg in (-1,1):
                nx,ny=(sg,0) if ax==0 else (0,sg)
                fr=[]
                for f in (0.25,0.5,0.75):
                    t=a+ln*f
                    px,py=(s['c']+sg*s['th']/2,t) if ax==0 else (t,s['c']+sg*s['th']/2)
                    fr.append(trace_free(px,py,B0+ST*k0+120,nx,ny))
                sc.append((min(fr),sg))
            sc.sort(reverse=True); free,sg=sc[0]
            nx,ny=(sg,0) if ax==0 else (0,sg)
            face=s['c']+sg*s['th']/2
            yaw={(1,0):-90,(-1,0):90,(0,1):0,(0,-1):180}[(nx,ny)]
            def P(t,z): return (face,t,z) if ax==0 else (t,face,z)
            # pilaster
            if s['len']>=600 and ln>=400 and free>=140+18:
                n=int((ln-300)//700)
                for i in range(n+1):
                    t=a+(i+0.5)*ln/(n+1)+rnd.uniform(-1,1)*0.15*700*(0 if n==0 else 1)
                    if t-a<150 or b-t<150: continue
                    cx,cy,_=P(t,0)
                    # koridor: kalan >=120
                    if free-18<120: continue
                    if yasak(cx+nx*9,cy+ny*9,B0+ST*k0+100,150): continue
                    dd=min((math.hypot(d[0]-cx,d[1]-cy) for d in DK),default=999)
                    if dd<150: continue
                    h=min(ST-8,zt-zb-8)
                    pc=[cx+nx*9,cy+ny*9,zb+h/2]
                    sz=[18,30,h] if ax==0 else [30,18,h]
                    plan['pilaster'].append(dict(c=pc,s=sz))
            # kucuk nesneler adaylari
            def cand(step,off,store,rz,rad,lr):
                t=a+150+off
                while t<b-150:
                    cx,cy,_=P(t,0)
                    z=B0+ST*k0+rz
                    if not yasak(cx,cy,z,rad) and not lamba_yakin(cx,cy,z,lr):
                        store.append(dict(p=[cx,cy,z],yaw=yaw,n=[nx,ny],ax=ax))
                    t+=step*(1+rnd.uniform(-0.1,0.1))
            if free>=100:
                cand(500,rnd.uniform(0,150),sconceC,200,100,130)
                cand(800,rnd.uniform(0,250),siteC,190,100,80)
                cand(1200,rnd.uniform(0,300),hookC,130,100,80)
    rnd.shuffle(sconceC); rnd.shuffle(siteC); rnd.shuffle(hookC)
    sc_=sconceC[:45]; st_=siteC[:30]; hk_=hookC[:12]
    plan['sconce']=sc_
    for i,sx in enumerate(st_):
        if i%3==2: plan['shackle'].append(sx)
        else:
            plan['holder'].append(sx); plan['chain'].append(sx)
    plan['hook']=hk_
    plan['ozet']=dict(aday=[len(sconceC),len(siteC),len(hookC)],**{k:len(plan[k]) for k in ('silme','pilaster','sconce','holder','chain','shackle','hook')})
    json.dump(plan,open(B+'plan.json','w'))
    print(plan['ozet'])
except Exception:
    traceback.print_exc()
