# cep_izgara + cep_bul'dan sonra: kucuk ceplere dusen esyalar, ve cepler yok sayilinca dustukleri bolge
def _yakin(p,r,at):
    i0=round((p.x-X0)/AD); j0=round((p.y-Y0)/AD); en=None
    for i in range(i0-r,i0+r+1):
        for j in range(j0-r,j0+r+1):
            n=B.get((i,j))
            if n is None or (at and len(boy[n])<=4): continue
            d=(X0+i*AD-p.x)**2+(Y0+j*AD-p.y)**2
            if en is None or d<en[0]: en=(d,n)
    return en[1] if en else None
_o=[]
for a in _s:
    if a.get_class().get_name().startswith('bm_key'):
        p=a.get_actor_location()
        if abs(p.z-KATZ[KATNO])>150: continue
        n=_yakin(p,3,False); m=_yakin(p,3,True)
        if n is None or len(boy[n])<=4:
            try: ad=str(a.get_editor_property('anahtarısmı'))
            except Exception as e: ad=a.get_name()
            _o.append([ad,round(p.x),round(p.y),'cep' if n is not None else 'yok','-> %s hucrelik bolge'%(len(boy[m]) if m is not None else None)])
print('SONUC',_o)
