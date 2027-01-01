for a in _s:
    if a.get_class().get_name().startswith('neckale'):
        p=a.get_actor_location()
        if abs(p.z-KATZ[KATNO])>150: continue
        i0=round((p.x-X0)/AD); j0=round((p.y-Y0)/AD); e=None; g=None
        for i in range(i0-3,i0+4):
            for j in range(j0-3,j0+4):
                n=B.get((i,j))
                if n is None: continue
                d=(i-i0)**2+(j-j0)**2
                if e is None or d<e[0]: e=(d,n)
                if len(boy[n])>4 and (g is None or d<g[0]): g=(d,n)
        f=lambda q:None if q is None else (len(boy[q[1]]),q[0])
        print(_ad(a),round(p.x),round(p.y),round(p.z),'bolge',f(e),'cepsiz',f(g),'<<<' if e and len(boy[e[1]])<=4 else '')
