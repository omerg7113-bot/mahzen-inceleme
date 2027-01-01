# Karakol oynanis plani (30.12): kilit + lanet odalari. Kural: lanetlenebilen iki oda komsu olamaz (kapida tek lanet adi var).
import json,os,itertools
K=os.path.dirname(os.path.abspath(__file__))+'/'
MUHURSUZ=('Karakol','Mezbaha','Yatılı okul','Otel')
def plan(ad):
    h=next(x for x in json.load(open(K+'planlar.json',encoding='utf-8')) if x['ad']==ad)
    kor=lambda o:o.startswith('K ')
    kapi=[(q[0],q[1],q[2]) for q in h['kapi_yerleri']]
    sira=h['sira']; kom={}
    for _,a,b in kapi:
        kom.setdefault(a,set()).add(b); kom.setdefault(b,set()).add(a)
    # kapi anahtari: oda-koridor -> oda; oda-oda -> sirasi buyuk olan; kilitli degilse serbest
    def anahtar(a,b):
        L=[o for o in (a,b) if o in sira and not o.startswith('Merdiven')]
        return max(L,key=lambda o:sira[o]) if L else ''
    A={(k,a,b):anahtar(a,b) for k,a,b in kapi}
    aday=[o for o in kom if not kor(o) and not o.startswith('Merdiven') and o not in (h['basla'],h['cikis'])]
    en=[]
    for m in range(1<<len(aday)):
        s=[aday[i] for i in range(len(aday)) if m>>i&1]
        if len(s)>len(en) and not any(b in kom[a] for a,b in itertools.combinations(s,2)): en=s
        elif len(s)==len(en) and en and not any(b in kom[a] for a,b in itertools.combinations(s,2)) and sum(o in sira for o in s)>sum(o in sira for o in en): en=s
    if ad in MUHURSUZ: en=[]   # 30.12 karari: muhurleme yalniz mahzene (eve) ait
    L={(k,a,b):next((o for o in (a,b) if o in en),'') for k,a,b in kapi}
    return h,A,L,en
if __name__=='__main__':
    h,A,L,en=plan('Karakol'); print('LANET',len(en),en)
    for q in A: print(q,'| anahtar:',A[q] or '-','| lanet:',L[q] or '-')
