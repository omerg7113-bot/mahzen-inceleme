# Adim (10'ar cesit), fon donguleri (~50 sn) ve tek parca jumpscare sesleri -> SourceAssets/SesKutuphanesi/ses2_30_12/_hazir
import sys,os,json,numpy as np,concurrent.futures as cf
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import isle as I
from isle import oku,rms,cer,solma,SR
KOK=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','SourceAssets','SesKutuphanesi','ses2_30_12'); I.H=os.path.join(KOK,'_hazir')
R=lambda s:np.random.default_rng(s)
def suz(x,al=0,ust=0):
    F=np.fft.rfft(x); f=np.fft.rfftfreq(len(x),1/SR)
    if ust: F=F/np.sqrt(1+(f/ust)**6)
    if al: F=F*np.sqrt((f/al)**6/(1+(f/al)**6))
    return np.fft.irfft(F,len(x))
def al(ad,i): return oku(os.path.join(KOK,ad,str(i)+'.mp3'))
# --- adim: kaynak listesi, topuk tok sesi (Hz, oran), ust kesim
AD=dict(Ad_Ahsap=((505832,426620),88,.55,6500),Ad_Beton=((545543,813622),72,.45,7500),Ad_Karo=((655367,555868),80,.35,7500),Ad_Kiz=((635054,338106),60,.30,5200))
def adim(ad):
    kay,hz,oran,ust=AD[ad]; P=[]
    for i in kay:
        x=al(ad,i); x=x-x.mean(); e=cer(x,480); med=np.median(e); q=[]
        for k in np.argsort(-e):
            if e[k]<med*3: break
            if all(abs(k-j)>30 for j in q) and 6<k<len(e)-45: q.append(int(k))
            if len(q)==16: break
        for k in q:
            b=max(k-7,int(k-np.argmax(e[k-7:k+1][::-1]<e[k]*.12)) if (e[k-7:k+1]<e[k]*.12).any() else k-3)*480; y=x[b:b+int(.42*SR)]
            if len(y)==int(.42*SR): P.append((abs(np.log(e[k]/np.median(e[q]))),y))
        if len(P)>=12: break
    P=[y for _,y in sorted(P,key=lambda p:p[0])[:10]]; o=[]; t=np.arange(int(.42*SR))/SR; g=R(3)
    for n,y in enumerate(P):
        y=suz(y,45,ust); y/=np.abs(y).max(); k=int(np.argmax(np.abs(y))); d=np.maximum(t-k/SR+.008,0)
        y=y+oran*np.sin(2*np.pi*hz*g.uniform(.9,1.1)*d)*np.exp(-d*26)*(d>0); y=solma(y,.003,.16); o.append(I.yaz('%s_%d'%(ad,n),y,-21))
    return o
# --- fon: gercek kayit + kendi alcak tonu, dikissiz
FO=dict(Fo_Ev=(43.65,.10),Fo_Karakol=(49.,.12),Fo_Mezbaha=(41.2,.16),Fo_Okul=(46.25,.09),Fo_Otel=(38.9,.10)); FSEC=dict(Fo_Okul=2,Fo_Otel=1)
def fon(ad):
    L=json.load(open(os.path.join(KOK,ad,'aday.json'),encoding='utf-8')); x=oku(os.path.join(KOK,ad,L[FSEC.get(ad,0)]['dosya'])); x=suz(x[:SR*150]-x[:SR*150].mean(),35,3800); x=x/rms(x)
    c=5*SR; n=min(50*SR,len(x)-c); e=cer(x); k=(n+c)//960; i=min(range(0,max(1,len(e)-k),25),key=lambda i:np.log(e[i:i+k]).std())*960; y=x[i:i+n+c]; n=len(y)-c
    cs=np.cumsum(np.pad(y**2,(SR+1,SR),'edge')); lv=np.sqrt(np.maximum(cs[2*SR+1:]-cs[:-2*SR-1],0)/(2*SR+1)); y=y*(lv+.12)**-.55                     # ani yukselmeleri yumusat
    f=np.linspace(0,np.pi/2,c); o=y[:n].copy(); o[:c]=y[:c]*np.sin(f)+y[n:n+c]*np.cos(f); o/=rms(o); t=np.arange(n)/SR; T=n/SR; f0,g=FO[ad]; q=lambda h:round(h*T)/T
    o=o+g*6*(np.sin(2*np.pi*q(f0)*t)*(.6+.4*np.sin(2*np.pi*2*t/T))+.5*np.sin(2*np.pi*q(f0*1.498)*t)*(.5+.5*np.sin(2*np.pi*3*t/T+1)))
    return [I.yaz(ad,o,-26)]
# --- jumpscare: her sey ILK KAREDE, tek dosya
def bas(x,ust): 
    e=cer(x,240); i=max(0,int(np.argmax(e>e.max()*.35))-1)*240; x=x[i:i+int(ust*SR)]; return x/np.abs(x).max()
def bam(n):
    cig=(844114,673427,850699)[n]; can=(847651,807383,725210)[n]; vur=(860420,671375,222517)[n]; N=int(3.1*SR); t=np.arange(N)/SR; r=R(n+5); o=np.zeros(N)
    def ek(x,g): m=min(N,len(x)); o[:m]+=x[:m]*g
    ek(bas(suz(al('Js_Vurus',vur),30),3.),.95); ek(bas(suz(al('Js_Ciglik',cig),250),3.),.95)
    y=bas(al('Js_Canavar',can),3.); h=.80; ek(np.interp(np.arange(int(len(y)/h))*h,np.arange(len(y)),y),.55)                 # 4 yarim ses kalin
    ek(np.sin(2*np.pi*(28*t+48*(1-np.exp(-t*6))/6))*np.exp(-t*1.7),1.0)                                                      # alcalan bas
    s=sum(np.sign(np.sin(2*np.pi*(f*t*(1-.02*t)+.0018*f*np.sin(2*np.pi*(6+k*.7)*t)/6))) for k,f in enumerate((1244.5,1318.5,1396.9,1864.7,1975.5))); ek(suz(s,900,6000)*np.exp(-t*1.3)*(1-np.exp(-t*300)),.085)  # keman kumesi
    ek(r.normal(size=N)*np.exp(-t*70),.5)                                                                                     # ilk catirti
    z=np.exp(-np.maximum(t-1.9,0)*2.2); o=np.tanh(o*1.5)*z; o=solma(o,.0004,.12); o=np.tanh(o/rms(o[:int(.8*SR)])*.42)/np.tanh(2.); o*=.96/np.abs(o).max()
    ad='JS_Bam_%d'%(n+1); import wave; os.makedirs(I.H,exist_ok=True); w=wave.open(os.path.join(I.H,ad+'.wav'),'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((o*32767).astype('<i2').tobytes()); w.close()
    ilk=np.argmax(np.abs(o)>.5)/SR*1000; return ['%s ilk0.8sn rms %.1f dB, yarim seviyeye %.1f ms'%(ad,20*np.log10(rms(o[:int(.8*SR)])),ilk)]
if __name__=='__main__':
    ne=sys.argv[1:] or ['a','f','j']; G=[]
    if 'a' in ne: G+=[(adim,a) for a in AD]
    if 'f' in ne: G+=[(fon,a) for a in FO]
    if 'j' in ne: G+=[(bam,n) for n in range(3)]
    with cf.ThreadPoolExecutor(4) as p:
        for (q,a),f in [((q,a),p.submit(q,a)) for q,a in G]:
            try: print('\n'.join(f.result()))
            except Exception as e: print('HATA',a,repr(e)[:200])
