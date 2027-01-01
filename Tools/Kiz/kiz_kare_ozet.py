# python kiz_kare_ozet.py ad1 [ad2..] : kare2_<ad>.csv'den hareket kalitesi
import sys,os,math,collections
kok=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../Saved/KizOlc/kare2_')
fark=lambda a,b:(a-b+180)%360-180
def oku(ad):
    S=[]
    for l in list(open(kok+ad+'.csv',encoding='utf-8'))[1:]:
        c=l.rstrip('\n').split(';')
        if len(c)<22: continue
        S.append(dict(t=float(c[0]),x=float(c[1]),y=float(c[2]),z=float(c[3]),yaw=float(c[4]),vx=float(c[5]),vy=float(c[6]),az=float(c[8]),mod=c[9] or '-',T=tuple(map(float,c[10:13])),tetik=int(c[13]),gor=int(c[14]),dur=int(c[15]),p=tuple(map(float,c[16:19])),giz=int(c[19]),isin=int(c[20]),b=c[21]))
    return S
def ozet(ad,ayr=False):
    S=oku(ad); R=collections.OrderedDict(); dk=(S[-1]['t']-S[0]['t'])/60; O=[]
    yur=duz=don=yan=geri=sur=dura=0.; sek=dik=zik=ters=kalk=hed=0; yol=0.; onh=None; yon=[]; dt_top=0.; durbas=None; uz=0; olay=collections.defaultdict(list); sonters=sonzik=-9; durum=None
    for a,b in zip(S,S[1:]):
        dt=b['t']-a['t']
        if dt<=0 or dt>.5: continue
        dx,dy=b['x']-a['x'],b['y']-a['y']; d=math.hypot(dx,dy); hz=math.hypot(b['vx'],b['vy']); isin=a['isin'] or b['isin']; dt_top+=dt
        if isin: onh=None; yon=[]; durbas=None; continue
        if d>max(b['az'],hz,150)*dt*1.6+18: sek+=1; olay['sicrama'].append((round(b['t'],1),round(d),b['b'],b['mod'])); onh=None; yon=[]; continue
        if abs(b['z']-a['z'])>max(14,d*1.1+8): dik+=1; olay['dikey'].append((round(b['t'],1),round(b['z']-a['z']),b['b']))
        yol+=d
        if a['T']!=b['T'] and math.dist(a['T'][:2],b['T'][:2])>150 and not b['gor']: hed+=1
        ger=d/dt
        if ger>40:
            yur+=dt; h=math.degrees(math.atan2(b['vy'],b['vx'])) if hz>40 else math.degrees(math.atan2(dy,dx)); f=abs(fark(b['yaw'],h))
            if f>120: geri+=dt; olay['geri'].append((round(b['t'],1),round(f),b['b']))
            elif f>40: yan+=dt; olay['yan'].append((round(b['t'],1),round(f),b['b']))
            yon.append((b['t'],h)); yon=[q for q in yon if b['t']-q[0]<1.0]
            if onh is not None:
                hh=abs(fark(h,onh))/dt
                if hh<20: duz+=dt
                else: don+=dt
            onh=h
            if len(yon)>4:
                y4=[q[1] for q in yon if b['t']-q[0]<.45]
                if len(y4)>1 and abs(fark(y4[-1],y4[0]))>120 and b['t']-sonters>1: ters+=1; sonters=b['t']; olay['ters'].append((round(b['t'],1),b['b'],b['mod'],'gor' if b['gor'] else '',round(b['x']),round(b['y'])))
                # zikzak: 1 sn icinde hem +25 hem -25 derece
                bi=0; mx=mn=0; g1=g2=False
                for q,w in zip(yon,yon[1:]):
                    bi+=fark(w[1],q[1]); mx=max(mx,bi); mn=min(mn,bi)
                    if bi<mx-25 and mx>25: g1=True
                    if bi>mn+25 and mn<-25: g2=True
                if (g1 or g2) and b['t']-sonzik>1: zik+=1; sonzik=b['t']; olay['zikzak'].append((round(b['t'],1),b['b'],b['mod'],'gor' if b['gor'] else '',round(b['x']),round(b['y'])))
            if ger<.5*b['az'] and b['az']>80 and not b['dur']: sur+=dt
            if durbas is not None:
                if b['t']-durbas>.25: kalk+=1; olay['durus'].append((round(durbas,1),round(b['t']-durbas,1),b['b'],b['mod'],'durakli' if a['dur'] else ''))
                durbas=None
        elif ger<15:
            dura+=dt; durbas=a['t'] if durbas is None else durbas; onh=None
    # bosuna dolanma: 12 sn'lik pencerede 9 m+ yuruyup 1,5 m icinde kalma
    i=0; dol=0; j=0
    while i<len(S):
        j=i; L=0.
        while j+1<len(S) and S[j+1]['t']-S[i]['t']<12 and not S[j+1]['isin']: L+=math.hypot(S[j+1]['x']-S[j]['x'],S[j+1]['y']-S[j]['y']); j+=1
        if S[j]['t']-S[i]['t']>11 and L>900 and math.hypot(S[j]['x']-S[i]['x'],S[j]['y']-S[i]['y'])<150 and max(q['z'] for q in S[i:j+1])-min(q['z'] for q in S[i:j+1])<120 and not any(s['gor'] for s in S[i:j:10]): dol+=1; olay['dolanma'].append((round(S[i]['t'],1),S[i]['b'],S[i]['mod'],round(L))); i=j
        else:
            t=S[i]['t']+1
            while i<len(S) and S[i]['t']<t: i+=1
    y=max(yur,.01); f=lambda n:round(n/dk,1)
    R['sure dk (oyun)']=round(dk,1); R['kare/sn (oyun)']=round(len(S)/dk/60); R['yol m']=round(yol/100); R['yuruyor %']=round(100*yur/dt_top); R['duruyor %']=round(100*dura/dt_top)
    R['duz yuruyus % (yururken)']=round(100*duz/y); R['donerek %']=round(100*don/y); R['yan kayma %']=round(100*yan/y,1); R['geri kayma %']=round(100*geri/y,1); R['engele surtunme/yavas %']=round(100*sur/y,1)
    R['sicrama /dk']=f(sek); R['dikey ziplama /dk']=f(dik); R['ani geri donus /dk']=f(ters); R['zikzak /dk']=f(zik); R['dur-kalk /dk']=f(kalk); R['hedef degisimi /dk']=f(hed); R['bosuna dolanma /10dk']=round(dol/dk*10,1)
    return R,olay
if __name__=='__main__':
    A=[a for a in sys.argv[1:] if not a.startswith('-')]; Q=[ozet(a) for a in A]
    print('%-28s'%''+' '.join('%13s'%a[:13] for a in A))
    for k in Q[0][0]: print('%-28s'%k+' '.join('%13s'%q[0][k] for q in Q))
    if '-o' in sys.argv:
        for a,q in zip(A,Q):
            for k,v in q[1].items(): print(a,k,len(v),v[:10] if k not in('geri','yan') else v[::max(1,len(v)//8)][:9])
