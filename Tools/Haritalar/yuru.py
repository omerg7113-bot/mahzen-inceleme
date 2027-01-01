# Oyuncu kapsuluyle yurume taramasi; kapilar acik sayilir. yuru(KK,.12) -> odalarin ulasilan orani
# Her karede birkac yukseklikten asagi bakar: ust uste binen merdiven kollari da gorulur.
import unreal as u, collections, time
def yuru(KK,adim=.12,R=34.,H=88.):
    t0=time.time(); W=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world(); SL=u.SystemLibrary; T=u.TraceTypeQuery.TRACE_TYPE_QUERY1; D=u.DrawDebugTrace.NONE
    yok=[a for a in KK.akt if a.get_actor_label().startswith('KK_Kapi_')]; N={}
    for a,r in KK.O.items():
        z=Z[KK.K[a]]; bas=(185,90,20) if a.startswith('Merdiven') else (185,)
        for i in range(int(r[0]/adim),int(r[2]/adim)+1):
            for j in range(int(r[1]/adim),int(r[3]/adim)+1):
                x,y=(i+.5)*adim,(j+.5)*adim
                if not (r[0]<=x<=r[2] and r[1]<=y<=r[3]): continue
                for b in bas:
                    h=SL.line_trace_single(W,KK.p(x,y,z+b),KK.p(x,y,z-300),T,False,yok,D,True)
                    if not h: continue
                    q=h.to_tuple(); g=q[4].z
                    if q[1] or g>z+b-2 or (len(bas)==1 and g>z+60): continue
                    L=N.setdefault((i,j),{})
                    if any(abs(g-v)<5 for v in L): continue
                    c=SL.capsule_trace_single(W,KK.p(x,y,g+H+17),KK.p(x,y,g+H+18),R,H-2,T,False,yok,D,True)
                    if c is None: L[g]=a
    B=KK.h['basla']; r=KK.O[B]; bas=min(((k,g) for k,L in N.items() for g,a in L.items() if a==B),key=lambda n:abs((n[0][0]+.5)*adim-(r[0]+r[2])/2)+abs((n[0][1]+.5)*adim-r[1]-1.6))
    G={bas}; q=collections.deque([bas])
    while q:
        (i,j),g=q.popleft()
        for di,dj in ((1,0),(-1,0),(0,1),(0,-1)):
            k=(i+di,j+dj)
            for v in N.get(k,()):
                if abs(v-g)<45 and (k,v) not in G: G.add((k,v)); q.append((k,v))
    top=collections.Counter(a for L in N.values() for a in L.values()); ul=collections.Counter(N[k][g] for k,g in G)
    print('hucre',sum(top.values()),'ulasilan',len(G),'sn',round(time.time()-t0,1)); print(' | '.join('%s %d/%d'%(a,ul[a],top[a]) for a in KK.O)); return N,G
