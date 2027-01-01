# Kaset karelerini (mahzen.KasetKare no adet -> Saved/Karakol/video/kare) sesli videoya cevirir. kullanim: kaset_video.py klip 1 2 3 | birlestir CIKTI
import json,sys,os,subprocess,glob,shutil
V='Saved/Karakol/video'; FF=glob.glob(os.path.expandvars(r'%LOCALAPPDATA%\Microsoft\WinGet\Packages\Gyan*\*\bin\ffmpeg.exe'))[0]
d=json.load(open('Content/Kaset/kasetler.json',encoding='utf-8-sig')); K=d if isinstance(d,list) else next(v for v in d.values() if isinstance(v,list))
buyuk=lambda s:s.replace('i','İ').replace('ı','I').upper()
def klip(n):
    x=K[n-1]; S=x['sure']; ad=round(S*15); kl=f'{V}/s{n:02d}'; shutil.rmtree(kl,ignore_errors=True); os.makedirs(kl)
    for k in range(ad):
        y=(k+.5)/ad*S*100; f=next((q for q in (f'{V}/kare/k{n:02d}_{int(y+dz):04d}.jpg' for dz in (0,.5,1,-1)) if os.path.exists(q)),None)
        if not f: raise SystemExit(f'kare yok {n} {k} {y}')
        os.link(f,f'{kl}/{k:04d}.jpg')
    F=[]; W=lambda ad,s:(open(f'{kl}/{ad}.txt','w',encoding='utf-8').write(s),f'{kl}/{ad}.txt')[1]
    def yaz(dosya,font,boy,px,py,renk,ek=''): F.append(f"drawtext=fontfile={V}/{font}:textfile={dosya}:fontsize={boy}:x={px}:y={py}:fontcolor={renk}:shadowcolor=black@0.8:shadowx=2:shadowy=2{ek}")
    hh,mm=x['saat'].split(':')
    yaz(W('saat',f'12.11.1994  {hh}:{mm}:%{{eif:floor(t):d:2}}'),'mono.ttf',36,67,54,'0xE0F2E6@0.93'); yaz(W('oda',buyuk(x['oda'])),'mono.ttf',36,67,96,'0xE0F2E6@0.93')
    yaz(W('kay','● KAYIT'),'daktilo.ttf',32,'w-tw-67',54,'0xF2291F@0.95',":enable='lt(mod(t\\,1)\\,0.6)'")
    for i,(a,b,s) in enumerate(x.get('yazi',[])): yaz(W(f'y{i}',s),'daktilo.ttf',38,'(w-tw)/2','h*0.84','0xDBD1B8',f":enable='between(t\\,{a}\\,{b})'")
    vf='[0:v]fps=30,scale=1920:1080:flags=bicubic,rgbashift=rh=2:bh=-2,noise=alls=22:allf=t+u,noise=alls=90:allf=t+u:enable=\'lt(t\\,0.4)\'[g];[g][1:v]overlay=0:0:shortest=1,'+','.join(F)+f',format=yuv420p[v]'
    gir=['-framerate','15','-i',f'{kl}/%04d.jpg','-loop','1','-i',f'{V}/cizgi.png']; af=[]; no=2
    for s in [[0,'takil',.5]]+x['ses']:
        t,ad_,sd=s[:3]; bas=s[3] if len(s)>3 else 0; sr=s[4] if len(s)>4 else 0
        yol=f"{V}/{ad_.split('/')[-1]}.wav" if ad_.startswith('/') else f'Content/Kaset/{ad_}.wav'; gir+=['-i',yol]
        c=f'[{no}:a]atrim=start={bas}'+(f':duration={sr}' if sr else '')+',asetpts=PTS-STARTPTS,aresample=48000,pan=stereo|c0=c0|c1=c0'
        if not ad_.startswith('/'): c+=',afade=t=in:d=0.1'+(f',afade=t=out:st={max(0,sr-min(.68,sr/3)):.2f}:d={min(.68,sr/3):.2f}' if sr else '')
        af.append(c+f',volume={sd},adelay={int(t*1000)}:all=1[a{no}]'); no+=1
    m=''.join(f'[a{i}]' for i in range(2,no))+f'amix=inputs={no-2}:normalize=0:duration=longest,alimiter=limit=0.95,apad,atrim=duration={S},afade=t=out:st={S-.25}:d=0.25[a]'
    r=subprocess.run([FF,'-v','error','-y',*gir,'-filter_complex',';'.join([vf]+af+[m]),'-map','[v]','-map','[a]','-t',str(S),'-c:v','h264_nvenc','-preset','p5','-cq','23','-b:v','0','-c:a','aac','-b:a','192k',f'{V}/klip{n:02d}.mp4'],capture_output=True,text=True,encoding='utf-8',errors='replace')
    print(n,x['oda'],'TAMAM' if r.returncode==0 else r.stderr[:900]); shutil.rmtree(kl)
def sesli(eski,cikti):   # goruntu ayni, ses bastan
    for n,x in enumerate(K,1):
        S=x['sure']; gir=[]; af=[]
        for no,s in enumerate([[0,'takil',.25]]+x['ses']):
            t,a_,sd=s[:3]; bas=s[3] if len(s)>3 else 0; sr=s[4] if len(s)>4 else 0; o=a_.startswith('/'); gir+=['-i',f"{V}/{a_.split('/')[-1]}.wav" if o else f'Content/Kaset/{a_}.wav']
            c=f'[{no}:a]atrim=start={bas}'+(f':duration={sr}' if sr else '')+',asetpts=PTS-STARTPTS,aresample=48000,pan=stereo|c0=c0|c1=c0'
            if not o: c+=',afade=t=in:d=0.1'+(f',afade=t=out:st={max(0,sr-min(.68,sr/3)):.2f}:d={min(.68,sr/3):.2f}' if sr else '')
            af.append(c+f',volume={sd},adelay={int(t*1000)}:all=1[a{no}]')
        m=''.join(f'[a{i}]' for i in range(no+1))+f'amix=inputs={no+1}:normalize=0:duration=longest,alimiter=limit=0.95:level=0,apad,atrim=duration={S},afade=t=out:st={S-.25}:d=0.25[a]'
        r=subprocess.run([FF,'-v','error','-y',*gir,'-filter_complex',';'.join(af+[m]),'-map','[a]',f'{V}/ses{n:02d}.wav'],capture_output=True,text=True,encoding='utf-8',errors='replace')
        if r.returncode: raise SystemExit(f'{n} '+r.stderr[:600])
    open(f'{V}/sesliste.txt','w').write(''.join(f"file 'ses{i:02d}.wav'\n" for i in range(1,len(K)+1)))
    r=subprocess.run([FF,'-v','error','-y','-i',eski,'-f','concat','-i',f'{V}/sesliste.txt','-map','0:v','-map','1:a','-c:v','copy','-c:a','aac','-b:a','192k','-shortest','-movflags','+faststart',cikti],capture_output=True,text=True); print(cikti,r.stderr or 'TAMAM')
if not os.path.exists(f'{V}/cizgi.png'): subprocess.run([FF,'-v','error','-y','-f','lavfi','-i','color=black@0:s=1920x1080,format=rgba','-vf',"drawgrid=w=1920:h=4:t=2:c=black@0.26:replace=1",'-frames:v','1',f'{V}/cizgi.png'])
if sys.argv[1]=='klip':
    for a in sys.argv[2:]: klip(int(a))
elif sys.argv[1]=='ses': sesli(sys.argv[2],sys.argv[3])
else:
    open(f'{V}/liste.txt','w').write(''.join(f"file 'klip{i:02d}.mp4'\n" for i in range(1,len(K)+1)))
    print(subprocess.run([FF,'-v','error','-y','-f','concat','-i',f'{V}/liste.txt','-c','copy','-movflags','+faststart',sys.argv[2]],capture_output=True,text=True).stderr or 'BIRLESTI')
