# cep_izgara + cep_bul'dan sonra: 5+ hucreli bolgeler (kutu) ve icindeki esyalar, kapi yanlari
def _ad(a):
    try: return str(a.get_editor_property('anahtarısmı'))
    except Exception: return ''
_r={}
for n,h in enumerate(boy):
    if len(h)>4: _r[n]=[len(h),[round(X0+min(a for a,b in h)*AD),round(Y0+min(b for a,b in h)*AD),round(X0+max(a for a,b in h)*AD),round(Y0+max(b for a,b in h)*AD)],[]]
for a in _s:
    c=a.get_class().get_name(); p=a.get_actor_location()
    if (c.startswith('bm_key') or 'uhur' in c or 'ühür' in c or 'lanet' in c.lower()) and hasattr(a,'get_editor_property') and _ad(a) and abs(p.z-KATZ[KATNO])<150:
        i0=round((p.x-X0)/AD); j0=round((p.y-Y0)/AD); e=None
        for i in range(i0-3,i0+4):
            for j in range(j0-3,j0+4):
                n=B.get((i,j))
                if n is not None:
                    d=(i-i0)**2+(j-j0)**2
                    if e is None or d<e[0]: e=(d,n)
        ad=_ad(a)
        if e and e[1] in _r: _r[e[1]][2].append(ad[:22]+' %d,%d'%(p.x,p.y))
        else: print('CEPTE/YOK',ad,len(boy[e[1]]) if e else None,round(p.x),round(p.y))
for v in _r.values(): print(v)
_c={}
for a in _s:
    if _ad(a): _c[a.get_class().get_name()]=_c.get(a.get_class().get_name(),0)+1
print('SINIF',_c)
if KATNO==1:   # merdiven bolunmesi: x 1206-1356 arasini kapatan
    for x in (1206,1256,1306,1356):
        for y in (604,654,704,754):
            t=tr(u.Vector(x,y,PZ),u.Vector(x+0.1,y,PZ),28.0); t2=tr(u.Vector(x,y,PZ),u.Vector(x+50,y,PZ),26.0)
            print(x,y,[h.to_tuple()[9].get_actor_label() if h else '-' for h in (t,t2)])
