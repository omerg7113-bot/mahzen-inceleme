# Secilen adaylari oyuna hazirlar: SourceAssets/SesKutuphanesi/harita_30_12/_hazir/*.wav (48k mono 16 bit)
import sys,os,json,subprocess,wave,numpy as np,concurrent.futures as cf
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from liste import SES
KOK=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','SourceAssets','SesKutuphanesi','harita_30_12'); H=os.path.join(KOK,'_hazir'); SR=48000
SEC=dict(Kar_Havalandirma=2,Kar_KanitAl=1,Kar_KanitAs=1,Kar_SucluYanlis=2,Kar_KameraSon=1,Mez_Sogutucu=1,Mez_MakineDur=1,Mez_ZincirSalla=2,Mez_DomuzNefes=1,Mez_ToynakKos=1,Mez_Testere=1,Mez_DomuzCiglik=1,Oku_Zil=2,Oku_Fisilti=1,Oku_CocukGulme=1,Oku_Ruzgar=1,Kar_Floresan=1,Kar_ArabaMars=2,Kar_GarajKapi=1,Kar_Kazan=1,Ote_Gramofon=2,Kar_ArabaKapi=1,Ote_Dus=1)
UZUN=dict(Kar_KanitAl=1.6,Kar_KanitAs=1.2,Kar_ArabaKapi=2.,Mez_KancaRay=4,Mez_ZincirSalla=7,Mez_DomuzNefes=7,Oku_Tebesir=6,Oku_Fisilti=9,Oku_KosanAdim=5,Ote_UstKatAdim=8,Ote_Hat=9,Ort_SuDamla=8,Oku_Zil=9,Kar_ArabaMars=9,Kar_Telsiz=20)   # sn ust siniri (varsayilan 8)
SENTEZ=('Ort_Kovalama','Ort_Kazandin','Ort_Kaybettin'); ADIM=('Ort_AdimBeton','Ort_AdimFayans')
def oku(y): return np.frombuffer(subprocess.run(['ffmpeg','-loglevel','error','-i',y,'-ac','1','-ar',str(SR),'-af','highpass=f=30','-f','f32le','-'],capture_output=True,check=True).stdout,np.float32).astype(np.float64)
def rms(x): return float(np.sqrt(np.mean(x*x))+1e-9)
def cer(x,n=960): m=len(x)//n; return np.sqrt((x[:m*n].reshape(m,n)**2).mean(1))+1e-9    # 20 ms
def solma(x,a,b):
    x=x.copy(); i,j=int(a*SR),int(b*SR)
    if i: x[:i]*=np.linspace(0,1,i)
    if j: x[-j:]*=np.linspace(1,0,j)**1.5
    return x
def yaz(ad,x,hedef):
    x=x*(10**(hedef/20)/rms(x)); t=np.abs(x).max(); x=np.tanh(x/.9)*.9 if t>.9 else x      # tepeleri yumusak bastir
    os.makedirs(H,exist_ok=True); w=wave.open(os.path.join(H,ad+'.wav'),'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x*32767).astype('<i2').tobytes()); w.close()
    return '%-20s %5.1f sn  rms %5.1f  tepe %5.1f'%(ad,len(x)/SR,20*np.log10(rms(x)),20*np.log10(np.abs(x).max()))
def dongu(x):
    L=min(26.,len(x)/SR*.92); n=int(L*SR); c=int(min(1.5,L*.2)*SR); e=cer(x); k=(n+c)//960
    if len(x)<=n+c: i=0; n=len(x)-c
    else: i=min(range(0,len(e)-k,10),key=lambda i:np.log(e[i:i+k]).std())*960                 # en duzgun bolum: dongu belli olmasin
    y=x[i:i+n+c]; f=np.linspace(0,np.pi/2,c); o=y[:n].copy(); o[:c]=y[:c]*np.sin(f)+y[n:n+c]*np.cos(f); return o
def vurus(x,ust):
    e=cer(x); es=e.max()*.03; i=max(0,int(np.argmax(e>es))-1)*960; x=x[i:]; e=cer(x); j=len(e)-int(np.argmax(e[::-1]>e.max()*.012)); x=x[:min(j*960+4800,int(ust*SR))]; return solma(x,.004,min(.4,len(x)/SR*.25))
def adimlar(ad,x):
    e=cer(x,480); R=[]; o=0
    for i in np.argsort(-e):
        if all(abs(i-q)>28 for q in R) and 4<i<len(e)-32: R.append(i)
        if len(R)==9: break
    R=sorted(R,key=lambda i:abs(np.log(e[i]/np.median(e[R]))))[:5]
    return [yaz('%s_%d'%(ad,k),solma(x[(i-3)*480:(i+26)*480],.004,.12),-20) for k,i in enumerate(sorted(R))]
def sentez(ad):
    r=np.random.default_rng(12); lp=lambda x,f:np.fft.irfft(np.fft.rfft(x)/(1+(np.fft.rfftfreq(len(x),1/SR)/f)**4),len(x))
    if ad=='Ort_Kovalama':                                                                     # 140 vurus, 8 olcu, dikissiz
        b=60/140; n=int(32*b*SR); t=np.arange(n)/SR; o=np.zeros(n)
        def ek(s,y,g):
            i=int(s*SR)%n; k=np.arange(i,i+len(y))%n; o[k]+=y*g
        tt=np.arange(int(.5*SR))/SR; dav=np.sin(2*np.pi*(46*tt+22*(1-np.exp(-tt*28))/28*3))*np.exp(-tt*9)+lp(r.normal(size=len(tt)),900)*np.exp(-tt*45)*1.4
        tk=lp(r.normal(size=int(.09*SR)),5200)*np.exp(-np.arange(int(.09*SR))/SR*60)
        for v in range(32):
            ek(v*b,dav,1. if v%4==0 else .55)
            if v%8 in (3,6,7): ek((v+.5)*b,dav,.7)
            for q in range(4): ek((v+q/4)*b,tk,.16 if q else .3)
        for f0,g in ((55,.20),(58.27,.16),(82.4,.10),(110.4,.07)):
            f=round(f0*n/SR)*SR/n; o+=g*np.sign(np.sin(2*np.pi*f*t))*(.55+.45*np.sin(2*np.pi*t*4/(n/SR)))*.5
        z=r.normal(size=n); o=lp(o,2600)+.05*lp(z,1500); return o,-19
    if ad=='Ort_Kazandin':
        n=int(9*SR); t=np.arange(n)/SR; o=sum(np.sin(2*np.pi*f*t+p)*np.clip((t-d)/1.6,0,1)*g for f,d,g,p in ((110,0,.5,0),(164.8,.4,.4,1),(220,.9,.35,2),(277.2,1.8,.3,.5),(329.6,2.6,.25,1.5),(440.6,3.2,.12,2.2)))
        return solma(o+.04*lp(r.normal(size=n),900),.3,4.),-21
    n=int(6*SR); t=np.arange(n)/SR; o=np.sin(2*np.pi*(30*t+42*(1-np.exp(-t*7))/7))*np.exp(-t*1.1)*1.3+lp(r.normal(size=n),500)*np.exp(-t*3)*2+sum(np.sin(2*np.pi*f*(1-.004*t)*t)*g for f,g in ((92.5,.18),(98,.18),(138.6,.10)))*np.exp(-t*.55); return solma(o,.002,2.),-17
HED={'Kar_KanitAl':-22,'Kar_KanitAs':-20,'Kar_SucluYanlis':-15,'Kar_SucluDogru':-17,'Kar_KameraSon':-21,'Mez_DomuzCiglik':-15,'Oku_Zil':-15,'Ote_Telefon':-17,'Kar_GarajKapi':-18}
def tek(ad):
    if ad in SENTEZ: x,h=sentez(ad); return [yaz(ad,x,h)]
    L=json.load(open(os.path.join(KOK,ad,'aday.json'),encoding='utf-8')); x=oku(os.path.join(KOK,ad,L[SEC.get(ad,0)]['dosya'])); x-=x.mean()
    if ad in ADIM: return adimlar(ad,x)
    if SES[ad][3]=='D': return [yaz(ad,dongu(x),-24)]
    return [yaz(ad,vurus(x,UZUN.get(ad,8.)),HED.get(ad,-19))]
if __name__=='__main__':
    with cf.ThreadPoolExecutor(5) as p:
        F={a:p.submit(tek,a) for a in SES}
        for a,f in F.items():
            try: print('\n'.join(f.result()))
            except Exception as e: print('HATA',a,repr(e)[:160])
