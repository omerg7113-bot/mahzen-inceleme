# python isik_puan.py klasor referans.png harita.. : elemeli/elemesiz kare ciftleri icin PSNR (320 px, RGB). Editor kareleri referansa benzerlikle ayiklanir.
import sys,glob,os,subprocess,math,collections
from concurrent.futures import ThreadPoolExecutor as TP
FF=glob.glob(os.path.expanduser('~')+'/AppData/Local/Microsoft/WinGet/Packages/Gyan*/*/bin/ffmpeg.exe')[0]
def ham(f): return subprocess.run([FF,'-loglevel','error','-i',f,'-vf','scale=320:180:flags=area','-f','rawvideo','-pix_fmt','rgb24','-'],capture_output=True).stdout
K2=[i*i for i in range(256)]
def psnr(a,b):
    if len(a)!=len(b) or not a: return 0.
    m=sum(K2[abs(x-y)] for x,y in zip(a[::2],b[::2]))/(len(a)/2); return 99. if m==0 else 10*math.log10(65025/m)
kl=sys.argv[1]; ref=ham(sys.argv[2])
for h in sys.argv[3:]:
    F=sorted(glob.glob('%s/%s_*.png'%(kl,h)))
    with TP(4) as p: D=dict(zip(F,p.map(ham,F)))
    G=collections.defaultdict(lambda:([],[],[]))
    for f in F:
        n=os.path.basename(f).split('_'); k=n[2]; r=psnr(D[f],ref)
        if r>28 or sum(D[f])<len(D[f]): G[n[1]][2].append(f); continue
        G[n[1]][0 if k.islower() else 1].append(f)
    for n in sorted(G):
        A,B,E=G[n]; C=[(psnr(D[a],D[b]),a,b) for a in A for b in B]; ic=[psnr(D[a],D[b]) for i,a in enumerate(B) for b in B[i+1:]]
        t=lambda f:sum(D[f])/len(D[f])
        if C: m=max(C); print(h,n,'kare %d/%d editor %d'%(len(A),len(B),len(E)),'en iyi %.1f'%m[0],'| elemesizlerin kendi arasi en iyi %.1f'%(max(ic) if ic else 0),'| parlaklik %.1f / %.1f'%(t(m[1]),t(m[2])),os.path.basename(m[1]),os.path.basename(m[2]),flush=True)
        else: print(h,n,'karsilastirilacak kare yok',len(A),len(B),len(E),flush=True)
