# planlar.py'yi sinar (cakisma, kapi, anahtar sirasi, cikmaz) ve Docs/Haritalar/planlar.html + planlar.json uretir.
import sys,os,json,html,heapq,math
kok=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,kok)
from planlar import HARITALAR
def duvar(a,b):
    if abs(a[2]-b[0])<.01 or abs(b[2]-a[0])<.01:
        x=a[2] if abs(a[2]-b[0])<.01 else a[0]; p,q=max(a[1],b[1]),min(a[3],b[3]); return ('d',x,(p+q)/2,q-p)
    if abs(a[3]-b[1])<.01 or abs(b[3]-a[1])<.01:
        y=a[3] if abs(a[3]-b[1])<.01 else a[1]; p,q=max(a[0],b[0]),min(a[2],b[2]); return ('y',(p+q)/2,y,q-p)
hata=0; cikti=[]; bol=[]
def H(m,s):
    global hata; hata+=1; print('HATA',m,s)
for h in HARITALAR:
    ad=h['ad']; O={}; K={}
    for k,v in h['katlar'].items():
        L=list(v.items())
        for i,(a,r) in enumerate(L):
            if a in O: H(ad,'ayni ad '+a)
            O[a]=r; K[a]=k
            for b,s in L[i+1:]:
                if min(r[2],s[2])-max(r[0],s[0])>.01 and min(r[3],s[3])-max(r[1],s[1])>.01: H(ad,f'cakisma {a}/{b}')
    G={a:set() for a in O}; D=[]
    kor=[a for a in O if a.startswith('K ')]
    kap=list(h['kapilar'])
    for i,a in enumerate(kor):          # koridor parcalari kapisiz birlesir
        for b in kor[i+1:]:
            if K[a]==K[b]:
                w=duvar(O[a],O[b])
                if w and w[3]>1: G[a].add(b);G[b].add(a)
    for a,b in kap:
        if a not in O or b not in O: H(ad,f'oda yok {a}/{b}'); continue
        w=duvar(O[a],O[b]) if K[a]==K[b] else None
        if not w or w[3]<1.2: H(ad,f'kapi sigmaz {a}/{b} {w}'); continue
        G[a].add(b);G[b].add(a);D.append((K[a],a,b)+w)
    for a,b in h['dikey']: G[a].add(b);G[b].add(a)
    kil=h['kilit']
    for a,y in kil.items():
        if a not in O or y not in O: H(ad,f'kilit adi {a}<-{y}')
    # cozulebilirlik + sira
    acik=lambda A:[a for a in A]; bulunan=[]; anah=set()
    while True:
        gor={h['basla']}; q=[h['basla']]
        while q:
            a=q.pop()
            for b in G[a]:
                if b not in gor and (b not in kil or b in anah): gor.add(b);q.append(b)
        yeni=[o for o,y in kil.items() if o not in anah and y in gor]
        if not yeni: break
        # ayni anda erisilebilenler tek adim
        bulunan.append(yeni); anah|=set(yeni)
    if set(O)-gor: H(ad,'erisilemeyen '+str(set(O)-gor))
    sira={o:i+1 for i,o in enumerate([x for y in bulunan for x in y])}
    if bulunan and h['cikis'] not in bulunan[-1]: H(ad,'son oda en sonda acilmiyor: '+str(bulunan[-1]))
    m=lambda a:((O[a][0]+O[a][2])/2,(O[a][1]+O[a][3])/2)
    def uz(a):
        d={a:0};q=[(0,a)]
        while q:
            x,c=heapq.heappop(q)
            if x>d[c]: continue
            for b in G[c]:
                y=x+(6 if K[b]!=K[c] else math.dist(m(b),m(c)))
                if y<d.get(b,1e9): d[b]=y;heapq.heappush(q,(y,b))
        return d
    oda=[a for a in O if not a.startswith('K ') and not a.startswith(('Merdiven','Asansör'))]
    tek=[a for a in oda if len(G[a])==1]; enuz=max(max(uz(a).values()) for a in oda)
    toplam=0; yer=h['basla']   # anahtar turunun en kisa yuruyusu (sirayla)
    for o in sorted(sira,key=sira.get): toplam+=uz(yer)[kil[o]]+uz(kil[o])[o]; yer=o
    print(f"{ad}: oda {len(oda)} kilit {len(kil)} adim {len(bulunan)} tek kapili {tek} en uzun {enuz:.0f} m anahtar turu {toplam:.0f} m = {toplam/3/60:.1f} dk yuruyus")
    h2={k:v for k,v in h.items()}; h2['sira']=sira; h2['kapi_yerleri']=D; cikti.append(h2)
    e=html.escape; svgs=''
    for k,v in h['katlar'].items():
        X0=min(r[0] for r in v.values())-1;Y0=min(r[1] for r in v.values())-1;X1=max(r[2] for r in v.values())+1;Y1=max(r[3] for r in v.values())+1
        s=f'<figure><figcaption>{e(k)}</figcaption><svg viewBox="{X0} {Y0} {X1-X0} {Y1-Y0}" style="max-width:{(X1-X0)*22:.0f}px" role="img" aria-label="{e(ad)} {e(k)} planı">'
        for a,r in v.items():
            c='kor' if a.startswith('K ') else 'mer' if a.startswith(('Merdiven','Asansör')) else 'bas' if a==h['basla'] else 'son' if a==h['cikis'] else 'oda'
            s+=f'<rect class="{c}" x="{r[0]}" y="{r[1]}" width="{r[2]-r[0]}" height="{r[3]-r[1]}"/>'
        for a in v:                       # koridor birlesimlerinde duvari sil
            for b in v:
                if a<b and a.startswith('K ') and b.startswith('K '):
                    w=duvar(O[a],O[b])
                    if w and w[3]>1:
                        t,x,y,g=w; g-=.2
                        s+=f'<line class="sil" x1="{x-(g/2 if t=="y" else 0)}" x2="{x+(g/2 if t=="y" else 0)}" y1="{y-(g/2 if t=="d" else 0)}" y2="{y+(g/2 if t=="d" else 0)}"/>'
        for kk,a,b,t,x,y,g in D:
            if kk==k: s+=f'<line class="kapi" x1="{x-(.6 if t=="y" else 0)}" x2="{x+(.6 if t=="y" else 0)}" y1="{y-(.6 if t=="d" else 0)}" y2="{y+(.6 if t=="d" else 0)}"/>'
        for a,r in v.items():
            if a.startswith('K '): continue
            gos=a
            if a.startswith(('Merdiven','Asansör')): gos=' '.join(a.split()[:2 if a.startswith('Merd') else 1])
            w=gos.split(); W=r[2]-r[0]; sat=[]
            for z in w:
                if sat and (len(sat[-1])+len(z)+1)*.5<W-.6: sat[-1]+=' '+z
                else: sat.append(z)
            cx,cy=m(a); yy=cy-(len(sat)-1)*.5+.1
            sinif='dar' if W<3.2 else 'ad'; kay=.95 if W<3.2 and gos=='Asansör' else 0
            for i,z in enumerate(sat): s+=f'<text class="{sinif}" x="{cx}" y="{yy+i*1.05+kay}">{e(z)}</text>'
            if a in sira: s+=f'<circle class="kil" cx="{r[0]+.95}" cy="{r[1]+.95}" r=".68"/><text class="no" x="{r[0]+.95}" y="{r[1]+1.22}">{sira[a]}</text>'
            an=sorted(sira[o] for o,y in kil.items() if y==a)
            for i,n in enumerate(an): s+=f'<rect class="ana" x="{r[2]-1.65-i*1.6}" y="{r[3]-1.55}" width="1.35" height="1.2" rx=".25"/><text class="no" x="{r[2]-.97-i*1.6}" y="{r[3]-.67}">{n}</text>'
            if a==h['kiz']: s+=f'<text class="kiz" x="{r[2]-.4}" y="{r[1]+1.3}">Kız</text>'
        svgs+=s+'</svg></figure>'
    zin=' → '.join(e(o) for o in sorted(sira,key=sira.get))
    bol.append(f'''<section id="{e(ad)}"><h2>{e(ad)}</h2><p class="slo">{e(h['slogan'])}</p>
<p class="say">{len(oda)} oda, {len(h['katlar'])} kat, {len(kil)} kilitli kapı. Anahtar turu en kısa yoldan {toplam:.0f} m.</p><div class="plan">{svgs}</div>
<dl><dt>Haritanın kuralı</dt><dd>{e(h['ozellik'])}</dd><dt>Unutulmaz an</dt><dd>{e(h['an'])}</dd><dt>Kızın dolaşması</dt><dd>{e(h['kizrota'])}</dd><dt>Saklanma yerleri</dt><dd>{e(', '.join(h['saklan']))}</dd><dt>Açılış sırası</dt><dd>{zin}</dd></dl></section>''')
css='''body{margin:0;background:#f4f3ef;color:#23272b;font:16px/1.55 "Segoe UI",sans-serif}main{max-width:1080px;margin:auto;padding:32px 20px 80px}h1{font-size:30px;margin:0 0 4px}h2{font-size:25px;margin:56px 0 2px;border-top:1px solid #c9c7be;padding-top:28px}
.slo{font-size:18px;margin:0}.say{color:#5b6066;margin:4px 0 14px}nav a{color:#1f5673;margin-right:18px}figure{margin:0 0 20px}figcaption{font-weight:600;margin-bottom:6px}svg{width:100%;display:block}
rect{stroke:#30363c;stroke-width:.18}.oda{fill:#fff}.kor{fill:#e3e1d8}.sil{stroke:#e3e1d8;stroke-width:.3}.mer{fill:#cfd8dc}.bas{fill:#cfe6d2}.son{fill:#f0cfc9}.kapi{stroke:#f4f3ef;stroke-width:.34}
text{font-size:.86px;text-anchor:middle;fill:#23272b}.dar{font-size:.7px}.kil{fill:#1f5673}.no{fill:#fff;font-size:.8px;font-weight:700}.ana{fill:#94630f;stroke:none}.kiz{fill:#a32a1c;font-weight:700;text-anchor:end}
dl{display:grid;grid-template-columns:170px 1fr;gap:8px 18px;margin:8px 0}dt{font-weight:600}dd{margin:0}.leg span{display:inline-block;margin-right:20px}.leg i{display:inline-block;width:16px;height:16px;border-radius:4px;vertical-align:-3px;margin-right:6px;border:1px solid #30363c}@media(max-width:640px){dl{grid-template-columns:1fr}}'''
leg='<p class="leg"><span><i style="background:#cfe6d2"></i>Başlangıç</span><span><i style="background:#f0cfc9"></i>Son oda</span><span><i style="background:#1f5673;border-radius:50%"></i>Kapının açılma sırası</span><span><i style="background:#94630f"></i>O kapının anahtarı burada</span><span><b style="color:#a32a1c">Kız</b> hikâyesinin geçtiği oda (oyuna koridorda başlar)</span></p>'
os.makedirs(kok+'/../../Docs/Haritalar',exist_ok=True)
open(kok+'/../../Docs/Haritalar/planlar.html','w',encoding='utf-8').write(f'<!DOCTYPE html><html lang="tr"><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>Yeni harita planları</title><style>{css}</style><main><h1>Yeni harita planları</h1><p>Aynı numaralı kahverengi kutu, mavi dairedeki kapının anahtarıdır.</p>{leg}<nav>'+''.join(f'<a href="#{html.escape(h["ad"])}">{html.escape(h["ad"])}</a>' for h in HARITALAR)+'</nav>'+''.join(bol)+'</main></html>')
json.dump(cikti,open(kok+'/planlar.json','w',encoding='utf-8'),ensure_ascii=False,indent=1)
print('hata',hata)
