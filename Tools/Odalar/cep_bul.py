"""MahzenHarita::Kur taramasinin editor kopyasi: oda icinde kapali kalan cepler ve cevresindeki esyalar. PARCA=(kat) ile kat kat calisir."""
import unreal as u, json, traceback, collections
try:
    w=_w; S=u.SystemLibrary; NO=u.DrawDebugTrace.NONE
    IC={'mutfak':(-173,3363,514,4320),'yatak':(1927,2264,2570,3010),'cocuk':(1927,3298,2570,3840),'ofis':(1938,1032,2570,1839),'lavabo':(2023,560,2570,1020),'depo':(67,560,542,1306),'guvenlik':(772,1032,1644,1839),'tapinak':(776,3471,1590,4080),'kutuphane':(772,2583,1590,3215),'salon':(67,1566,551,3107)}
    X0,Y0,NX,NY=IZGARA; z=PZ
    M=lambda i,j,d=0: u.Vector(X0+i*AD+d,Y0+j*AD,z)
    def tr(a,b,r):
        h=S.sphere_trace_single_by_profile(w,a,b,r,'Pawn',False,[],NO,True); return h
    bos=[[tr(M(i,j),M(i,j,0.1),28.0) is None for j in range(NY)] for i in range(NX)]
    B={}; boy=[]
    for i in range(NX):
        for j in range(NY):
            if not bos[i][j] or (i,j) in B: continue
            n=len(boy); B[(i,j)]=n; q=[(i,j)]; boy.append([])
            while q:
                a,b=q.pop(); boy[n].append((a,b))
                for c,d in ((a+1,b),(a-1,b),(a,b+1),(a,b-1)):
                    if 0<=c<NX and 0<=d<NY and bos[c][d] and (c,d) not in B and tr(M(a,b),M(c,d),26.0) is None: B[(c,d)]=n; q.append((c,d))
    R=[]
    for n,h in enumerate(boy):
        if len(h)>12: continue
        x=sum(X0+a*AD for a,b in h)/len(h); y=sum(Y0+b*AD for a,b in h)/len(h)
        od=[k for k,(x0,y0,x1,y1) in IC.items() if x0<x<x1 and y0<y<y1]; c=collections.Counter()
        for a,b in h:
            for e,f in ((a+1,b),(a-1,b),(a,b+1),(a,b-1)):
                if (e,f) in h: continue
                t=tr(M(a,b),M(e,f),26.0)
                if t: c[t.to_tuple()[9].get_actor_label() if t.to_tuple()[9] else '?']+=1
        R.append([od[0] if od else '-',len(h),round(x),round(y),list(c)[:7]])
    if not globals().get('SUS'): print(json.dumps({'bolge':len(boy),'cep':R},ensure_ascii=False))
except Exception: print(traceback.format_exc())
