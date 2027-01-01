# freesound CC0 adaylari: her ses icin en cok 3 aday. SourceAssets/SesKutuphanesi/harita_30_12/<ad>/ + LISANS.txt
import sys,os,re,html,json,urllib.request,urllib.parse,concurrent.futures as cf,time
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from liste import SES
KOK=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','SourceAssets','SesKutuphanesi','harita_30_12')
UA={'User-Agent':'Mozilla/5.0'}
def al(x):
    for d in (0,2,5):
        time.sleep(d)
        try: return urllib.request.urlopen(urllib.request.Request(x,headers=UA),timeout=20).read()
        except Exception as e: h=e
    raise h
def tek(ad):
    q,a,b,_,soz=SES[ad]; K=os.path.join(KOK,ad); m=os.path.join(K,'aday.json')
    if os.path.exists(m) and json.load(open(m,encoding='utf-8')): return ad,-1
    os.makedirs(K,exist_ok=True); L=[]; q0=q.split(); n=len(q0)
    while n>=1 and len(L)<3:                                      # sonuc azsa sorgudan sondan soz at
        h=al('https://freesound.org/search/?'+urllib.parse.urlencode({'q':' '.join(q0[:n]),'f':'license:"Creative Commons 0"','s':'downloads desc'})).decode('utf-8','ignore')
        for k in h.split('bw-search__result')[1:]:
            g=lambda p:(re.search(p,k) or [None,''])[1]
            i,us,t,d,mp=g(r'data-sound-id="(\d+)"'),g(r'data-username="([^"]+)"'),html.unescape(g(r'data-title="([^"]*)"')),g(r'data-duration="([\d.]+)"'),g(r'data-mp3="([^"]+)"')
            if i and mp and d and a<=float(d)<=b and i not in [x['id'] for x in L]: L.append(dict(id=i,kul=us,baslik=t,sn=float(d),mp3=mp.replace('-lq.mp3','-hq.mp3'),puan=sum(s in t.lower() for s in soz.split())*3-len(L)*.25-(len(q0)-n)))
        n-=1
    L=sorted(L,key=lambda x:-x['puan'])[:3]
    for x in L: x['dosya']=x['id']+'.mp3'; open(os.path.join(K,x['dosya']),'wb').write(al(x['mp3']))
    json.dump(L,open(m,'w',encoding='utf-8'),ensure_ascii=False,indent=1); return ad,len(L)
if __name__=='__main__':
    os.makedirs(KOK,exist_ok=True); t=time.time()
    with cf.ThreadPoolExecutor(5) as p:
        F={p.submit(tek,a):a for a in SES}
        for f in cf.as_completed(F):
            try:
                if f.result()[1]==0: print('BOS',F[f])
            except Exception as e: print('HATA',F[f],str(e)[:80])
    with open(os.path.join(KOK,'LISANS.txt'),'w',encoding='utf-8') as o:
        o.write('Hepsi Creative Commons 0 (freesound lisans filtresiyle arandi, 30.12.2026)\n')
        for a in SES:
            m=os.path.join(KOK,a,'aday.json'); L=json.load(open(m,encoding='utf-8')) if os.path.exists(m) else []
            for x in L: o.write(f"{a}\t{x['id']}\t{x['kul']}\t{x['baslik']}\thttps://freesound.org/s/{x['id']}/\n")
            print(a,'|',' || '.join(f"{x['baslik'][:42]} {x['sn']:.0f}s" for x in L))
    print('sure',round(time.time()-t))
