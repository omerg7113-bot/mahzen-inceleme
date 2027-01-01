# tum_cek(KK,onek,a,b): her odaya kapidan girince gorunen kare (sirali numara). harita_yap'tan sonra exec edilir
def tum_cek(K,onek,a=0,b=99,w=640,h=360):
    O=[o for o in K.O if not o.startswith(('K ','Merdiven'))]; ad=[]
    for n,o in enumerate(O):
        if not a<=n<b: continue
        r=K.O[o]; z=Z[K.K[o]]; mx,my=(r[0]+r[2])/2,(r[1]+r[3])/2; en=None
        for kz,x0,y0,x1,y1,k in K.kn:
            if kz!=z or o not in k.split('/'): continue
            cx,cy=(x0+x1)/2,(y0+y1)/2; i=x1-x0<y1-y0
            p=(cx,cy+(.45 if abs(cy-r[1])<.02 else -.45)) if i else (cx+(.45 if abs(cx-r[0])<.02 else -.45),cy); u_=math.hypot(p[0]-mx,p[1]-my)
            if en is None or u_>en[0]: en=(u_,p)
        p=en[1]; t=(mx+(mx-p[0])*.4,my+(my-p[1])*.4); cek('%s%02d'%(onek,n),K.p(p[0],p[1],z+165),K.p(t[0],t[1],z+95),fov=95,w=w,h=h); ad.append('%d=%s'%(n,o))
    print('TUMCEK',' '.join(ad))
