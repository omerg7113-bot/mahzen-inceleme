# -*- coding: utf-8 -*-
"""Kullanma animasyonu sesleri (saf python sentez). Cikti: SourceAssets/SesKutuphanesi/eylem/*.wav ; eylem_ses_import.py ile /Game/Audio/Eylem'e alinir."""
import math, os, random, struct, wave
SR=44100; rnd=random.Random(2412)
KOK=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','SourceAssets','SesKutuphanesi','eylem'); os.makedirs(KOK,exist_ok=True)
def lp(x,f):
    a=math.exp(-2*math.pi*f/SR); y=0; o=[]
    for v in x: y=(1-a)*v+a*y; o.append(y)
    return o
def hp(x,f): return [p-q for p,q in zip(x,lp(x,f))]
def g(s): return [rnd.uniform(-1,1) for _ in range(int(SR*s))]
def zarf(x,a,d): n=len(x); return [v*min(1,i/SR/a)*math.exp(-i/SR/d)*min(1,(n-i)/SR/.01) for i,v in enumerate(x)]
def bos(s): return [0.0]*int(SR*s)
def kat(x,y,t):
    i0=int(t*SR); x=x+[0.0]*max(0,i0+len(y)-len(x))
    for i,v in enumerate(y): x[i0+i]+=v
    return x
def cin(fs,s,d): return [sum(math.sin(2*math.pi*f*i/SR)*math.exp(-i/SR/(d/(1+.3*k))) for k,f in enumerate(fs))*min(1,i/20) for i in range(int(SR*s))]
def tik(f,d=.012,s=.05): return zarf(hp(lp(g(s),f*1.6),f*.6),.0005,d)
def yaz(ad,x,tepe):
    m=max(map(abs,x)); w=wave.open(os.path.join(KOK,ad+'.wav'),'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
    w.writeframes(b''.join(struct.pack('<h',int(v/m*tepe*32767)) for v in x)); w.close(); print(ad,round(len(x)/SR,2))
yaz('Siringa_Batir',kat(zarf(lp(g(.18),900),.004,.04),tik(3000,.006),.01),.45)
yaz('Siringa_Bas',[v*math.sin(math.pi*i/(.5*SR)) for i,v in enumerate(hp(lp(g(.5),2600),700))],.35)
yaz('Gaz_Fis',[v*min(1,i/SR/.012)*min(1,(.3*SR-i)/SR/.06) for i,v in enumerate(hp(g(.3),3500))],.5)
yaz('Pil_Tak',kat(kat([v*.4 for v in zarf(lp(hp(g(.22),500),2500),.03,.15)],tik(2200,.012),.20),cin([1900,3100],.12,.02),.205),.6)
yaz('Cakmak_Cak',kat(zarf(hp(g(.09),2500),.002,.022),tik(4200,.005),.0),.6)
yaz('Cakmak_Yan',kat(kat(zarf(hp(g(.08),2500),.002,.02),zarf(lp(g(.6),600),.03,.16),.03),tik(4200,.005),.0),.65)
x=bos(.1)
for i in range(9): x=kat(x,[v*rnd.uniform(.3,1) for v in cin([rnd.uniform(2200,5200) for _ in range(3)],.25,.045)],rnd.uniform(0,.55))
yaz('Zincir',x,.5)
x=kat(bos(.1),tik(2600,.01),0)
for i in range(4): x=kat(x,[.5*v for v in tik(3400,.006)],.06+.035*i)
x=kat(x,cin([420,980,2100],.2,.03),.24); x=kat(x,tik(1500,.02,.08),.24); yaz('Anahtar_Don',x,.75)
