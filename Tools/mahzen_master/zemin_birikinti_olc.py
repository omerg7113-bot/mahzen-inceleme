import json,numpy as np
from PIL import Image
T=np.asarray(Image.open('tex/noise.png').convert('L'),float)/255
print(T.shape, 'std',T.std().round(3))
def samp(u,v):
    x=u*64-0.5; y=v*64-0.5
    x0=np.floor(x).astype(int); y0=np.floor(y).astype(int); fx=x-x0; fy=y-y0
    g=lambda a,b:T[b%64,a%64]
    return (g(x0,y0)*(1-fx)*(1-fy)+g(x0+1,y0)*fx*(1-fy)+g(x0,y0+1)*(1-fx)*fy+g(x0+1,y0+1)*fx*fy)
fl=json.load(open('zemin_env.json'))
import sys
isl={'MI_Mahzen_Zemin_TasPlaka_A':float(sys.argv[1]),'MI_Mahzen_Zemin_TasPlaka_B':0.55,'MI_Mahzen_Zemin_Kaldirim':0.35,'MI_Mahzen_Zemin_Cakil':0.45}
def cov(I,act=None):
    tot=0;pw=0;ww=0
    for k,(x,y,z,sx,sy,sz,m) in fl.items():
        if sz>80 or max(sx,sy)<150: continue
        n=max(2,int(sx/20)); mm=max(2,int(sy/20))
        X,Y=np.meshgrid(np.linspace(x-sx/2,x+sx/2,n),np.linspace(y-sy/2,y+sy/2,mm))
        pm0=X+Y*0.73; pm1=z+X*0.21
        M1=samp(pm0/25600,pm1/25600); M2=samp(pm0/3200,pm1/3200)
        i=I if act is None else isl[m]
        wet=np.clip((M1*0.75+M2*0.25-(0.85-i*0.35))*10,0,1); pud=np.clip((wet-0.7)*3.3,0,1)
        a=sx*sy; tot+=a; pw+=pud.mean()*a; ww+=wet.mean()*a
    return pw/tot*100, ww/tot*100
print('mevcut: birikinti %.1f%% islak %.1f%%'%cov(0,True))
for I in (0.0,0.1,0.2,0.3,0.4,0.5): print(I,'%.1f %.1f'%cov(I))
