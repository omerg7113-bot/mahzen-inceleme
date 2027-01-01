# kare2_kacis_*.csv: kovalama sayisi, suresi, kovalarken kiz hizi, bitince mesafe
import csv,sys,math
for f in sys.argv[1:]:
    R=[r for r in csv.DictReader(open(f,encoding='utf-8'),delimiter=';')]; T=float(R[-1]['t'])-float(R[0]['t']); g=0; bas=0; K=[]; hiz=[]; yak=0; son=None
    for r in R:
        t=float(r['t']); d=math.dist([float(r[k]) for k in 'xyz'],[float(r[k]) for k in ('px','py','pz')]); yak+=d<450
        if r['goruyor']=='1':
            if not g: bas=t; g=1
            son=t; hiz.append(float(r['azami']))
        elif g and t-son>2: K.append(son-bas); g=0
    hiz.sort(); print(f.split('_kacis_')[-1],'sure %.0f'%T,'kovalama',len(K),'ort sure %.1f'%(sum(K)/max(1,len(K))),'en uzun %.1f'%max(K or [0]),'gorerek gecen %%%.0f'%(100*len(hiz)/len(R)),'kiz azami hiz %.0f'%(hiz[-1] if hiz else 0),'4,5 m icinde %%%.0f'%(100*yak/len(R)))
