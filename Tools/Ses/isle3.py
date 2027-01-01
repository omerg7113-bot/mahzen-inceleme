# 31.12 kapi sesleri: olculen harekete kurulu. Acilis 0-.85 sn doner; kapanis .65-1.48 sn doner, 1.48'de cerceveye deger.
import sys,os,numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); import isle as I
from isle import oku,rms,cer,solma,SR
KOK=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','SourceAssets','SesKutuphanesi','kapi_31_12'); I.H=os.path.join(KOK,'_hazir')
def suz(x,al=0,ust=0):
    F=np.fft.rfft(x); f=np.fft.rfftfreq(len(x),1/SR)
    if ust: F=F/np.sqrt(1+(f/ust)**4)
    if al: F=F*np.sqrt((f/al)**4/(1+(f/al)**4))
    return np.fft.irfft(F,len(x))
def al(ad,i,a,b): x=oku(os.path.join(KOK,ad,'%d.mp3'%i)); return x[int(a*SR):int(b*SR)]
def vur(ad,i,a,b,ust=9000):                       # carpma: penceredeki tepeden geriye baslangici bul
    x=suz(al(ad,i,a,b),35,ust); e=cer(x,240); k=int(np.argmax(e)); j=k
    while j>0 and e[j]>e[k]*.10: j-=1
    x=x[j*240:]; return solma(x/np.abs(x).max(),.001,min(.25,len(x)/SR*.5))
def gic(ad,i,a,b,sure,ust=5000,alt=180):          # gicirti: hafif hiz degisimiyle sureye otur, kapi hizi gibi kabarip sonsun
    x=suz(al(ad,i,a,b),alt,ust); n=int(sure*SR); h=np.clip(len(x)/n,.72,1.15); x=np.interp(np.arange(min(n,int(len(x)/h)-1))*h,np.arange(len(x)),x)
    lv=np.sqrt(np.convolve(x*x,np.ones(4800)/4800,'same'))+1e-6; x=x*(lv/lv.max()+.08)**-.45; x/=np.percentile(np.abs(x),99.5); return solma(x,.05,.16)
r=np.random.default_rng(7)
def oda(o,sn,g):                                  # kisa koridor yankisi
    n=int(sn*SR); t=np.arange(n)/SR; k=suz(r.normal(size=n)*np.exp(-t*6.9/sn),200,3200); k[:int(.012*SR)]=0; k/=np.sqrt((k*k).sum()); L=len(o)+n
    return np.fft.irfft(np.fft.rfft(o,L)*np.fft.rfft(k,L),L)[:len(o)]*g+o
def tok(hz,g): t=np.arange(int(.25*SR))/SR; return g*np.sin(2*np.pi*(hz*t+hz*.35*(1-np.exp(-t*40))/40))*np.exp(-t*22)
def kur(ad,sure,parca,sn,g,hedef):
    o=np.zeros(int(sure*SR))
    for z,k,x in parca:
        i=int(z*SR); m=min(len(x),len(o)-i); o[i:i+m]+=k*x[:m]
    o=solma(oda(o,sn,g),.0005,.05); return I.yaz(ad,o,hedef)
kolA=lambda: vur('Ka_Kol',214003,.05,.34); kolB=lambda: vur('Ka_Kol',440646,.15,.42); kolC=lambda: vur('Ka_Kol',214003,.58,.95)
# (kol, gicirti, carpma) : uc cesit
AG=[lambda s:gic('Ka_AhsapKapat',216879,.28,.86,s,5200),lambda s:gic('Ka_Gicirti',590950,.45,1.45,s,4200),lambda s:gic('Ka_AhsapAc',608653,2.3,3.4,s,4600)]
AV=[lambda:vur('Ka_AhsapKapat',216879,.80,1.2),lambda:vur('Ka_AhsapKapat',125958,1.85,2.85),lambda:vur('Ka_Gicirti',216877,2.4,3.0)]
def ton(x,k): return np.interp(np.arange(int(len(x)/k))*k,np.arange(len(x)),x)
MG=[lambda s:gic('Ka_MetalAc',529720,.0,1.15,s,4200),lambda s:solma(ton(gic('Ka_MetalAc',529720,.0,1.15,s*.8,4200),.8),.05,.16),lambda s:solma(ton(gic('Ka_MetalAc',529720,.1,1.2,s*.68,3800),.68)[::-1],.06,.16)]
MK=[lambda:vur('Ka_MetalAc',334681,.7,1.2),lambda:vur('Ka_MetalAc',334681,3.0,3.5),lambda:vur('Ka_MetalAc',583059,1.4,1.9)]
MV=[lambda:vur('Ka_MetalKapat',334683,.6,2.0,7000),lambda:vur('Ka_MetalKapat',432495,1.55,2.8,7000),lambda:vur('Ka_MetalAc',583059,4.9,6.0,7000)]
KO=[kolA,kolB,kolC]; C=[]
# 31.12 kullanici: "sesler cok uzun, kisa net bi kapi sesi yeterli" -> gicirti ve yanki kuyrugu yok. Acilis: kol + kisa tok. Kapanis: tek carpma (kod tam degme aninda calar).
def kes(x,sn): x=x[:int(sn*SR)]; t=np.arange(len(x))/SR; return x*np.exp(-np.maximum(t-sn*.35,0)*14/sn*.45)
# 31.12 ikinci istek: "cok kisa, tok bi ses" -> tek vurus, .2 sn civari, yankisiz
def tek(ad,x,ust,hz,g,sure): C.append(kur(ad,sure,[(0,.8,kes(suz(x,40,ust),sure*.9)),(0,g,tok(hz,1))],.05,0,-15))
for n in range(3):
    tek('Ka_Ahsap_Ac_%d'%n,KO[n](),4500,135,.45,.16)
    tek('Ka_Ahsap_Kapat_%d'%n,AV[n](),3000,92,.75,.22)
    tek('Ka_Metal_Ac_%d'%n,MK[n](),5000,115,.40,.17)
    tek('Ka_Metal_Kapat_%d'%n,MV[n](),3400,74,.75,.25)
import json; L=json.load(open(os.path.join(KOK,'Ka_Kilitli','aday.json'),encoding='utf-8'))
for n in range(2):
    x=oku(os.path.join(KOK,'Ka_Kilitli',L[(0,2)[n]]['dosya'])); e=cer(x,480); j=max(0,int(np.argmax(e>e.max()*.12))-1)*480; x=suz(x[j:j+int(.28*SR)],60,7000)
    C.append(kur('Ka_Kilitli_%d'%n,.30,[(0,.8,solma(x/np.abs(x).max(),.001,.08))],.05,0,-17))
print('\n'.join(C))
