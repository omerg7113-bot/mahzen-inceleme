# python fps_csv.py [n] : son n CSV profilinin ortalama ms sutunlari (en pahali 22)
import sys,glob,os,csv
kok=os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../Saved/Profiling/CSV')
for p in sorted(glob.glob(kok+'/*.csv'),key=os.path.getmtime)[-int(sys.argv[1] if len(sys.argv)>1 else 1):]:
    R=list(csv.reader(open(p,encoding='utf-8',errors='replace'))); B=R[0]; S={}
    for r in R[1:]:
        if len(r)<len(B)-2 or r[0].startswith('['): continue
        for b,v in zip(B,r):
            try: S.setdefault(b,[]).append(float(v))
            except ValueError: pass
    ort={b:sum(v)/len(v) for b,v in S.items() if v}
    print('==',os.path.basename(p),'kare',max(map(len,S.values())))
    for k in ('FrameTime','GameThreadTime','RenderThreadTime','RHIThreadTime','GPUTime','RHI/DrawCalls','RHI/PrimitivesDrawn'): print('  ',k,round(ort.get(k,-1),2))
    print('   GPU:',', '.join('%s %.2f'%(k[4:],v) for k,v in sorted(((k,v) for k,v in ort.items() if k.startswith('GPU/')),key=lambda q:-q[1])[:22]))
    print('   CPU:',', '.join('%s %.2f'%(k,v) for k,v in sorted(((k,v) for k,v in ort.items() if k.startswith('Exclusive/')),key=lambda q:-q[1])[:22]))
