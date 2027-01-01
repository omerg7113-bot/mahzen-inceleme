# Karakol kaset sahneleri -> Content/Kaset/kasetler.json (derleme gerekmez; oyunda liste her acildiginda yeniden okunur)
# Olculer cm. Oda icinde x,y oda kosesinden; yon: 0=+X 90=+Y. Durus alanlari: (one, saga, yukari)
#  k kalca, ke egim/don/yan, b bel, h bas, l/r el, lu/ru elin uzayi (0 zemin 1 gogus 2 bas), fl/fr ayak, bb/by/bu bebek, t sol/sag el temasi (2 yuz 3 kulak 4 yumruk 5 avuc 6 parmak ucu 7 yer 8 cizer 9 acik), dev devrilme, titre, hic, sal, bsal, vur, diz
import json,os
# bu=2: bebek yuzu kiza donuk, ona sarilir (by: kiza yaslanma acisi)
KUC=dict(bb=[18.5,-6,3],bu=2,by=6,l=[21,3,-18],lu=1,r=[22.5,-5,-4],ru=1,dir=.45)      # kucakta: sol kol altinda, sag el sirtinda
TEK=dict(KUC,bb=[17.5,-9,3],l=[21,-1,-18])                                        # tek kolla kucakta
YATIK=dict(KUC,bb=[18.5,-5,2],l=[21,4,-19],r=[22.5,-4,-5])
def v(*a,**k):
    d={}
    for x in a: d.update(x)
    d.update(k); return d
AY=dict(fl=[2,-9,0],fr=[-3,9,0])
OT=dict(k=[0,0,7.5],ke=[-6,0,0],b=[24],h=[22],fl=[50,-19,0],fr=[46,19,0],diz=[.35,1.3])
BN=dict(k=[0,0,60.8],ke=[-3,0,0],b=[14],h=[14],fl=[46,-8,.8],fr=[44,9,.8],diz=[0,.7])
DZ=dict(k=[0,0,47],ke=[6,0,0],b=[30],h=[26],fl=[-34,-9,6],fr=[-32,10,6],diz=[.1,-.9])
KUCAK=dict(bb=[19,0,-12],bu=2,by=4)     # kucagina oturmus, gogsune sarilmis; kizin elleri bos
YERDE=dict(bb=[30,-40,18],bu=0,by=-240)     # bebek yaninda yerde
POZ={
 'TEMEL':v(AY,KUC),
 'AYAKTA':v(AY,KUC,b=[7],h=[10],titre=.25),
 'CEKIN':v(AY,KUC,b=[16],h=[30],titre=.7),
 'BAKIN':v(AY,KUC,b=[6],h=[-4],titre=.5,bsal=[34,.32]),
 'HAYIR':v(AY,KUC,b=[14],h=[20],titre=.6,bsal=[30,1.15]),
 'YURU':v(AY,KUC,b=[6],h=[14],titre=.3),
 'KOS':v(AY,KUC,b=[12],h=[4],titre=.4),
 'BANK':v(BN,YATIK,titre=.25,sal=[4,.3]),
 'BANK_IRKIL':v(BN,KUC,b=[4],h=[-6,38,0],titre=1),
 'BANK_HAYIR':v(BN,KUC,b=[20],h=[24],titre=.8,bsal=[34,1.2]),
 'BANK_KULAK':v(BN,KUCAK,b=[36],h=[34],l=[2,-13,7],r=[2,13,7],lu=2,ru=2,titre=1,sal=[3,.35],t=[3, 3]),
 'OTUR':v(OT,YATIK,titre=.3,sal=[5,.32]),
 'OTUR_BAK':v(OT,YATIK,b=[14],h=[-16],titre=.5),
 'AGLA':v(OT,KUCAK,b=[34],h=[36],l=[13,-5,3],r=[13,5,3],lu=2,ru=2,titre=.5,hic=.45,sal=[3,.4],t=[2, 2]),
 'KULAK':v(OT,KUCAK,b=[40],h=[38],l=[2,-13,7],r=[2,13,7],lu=2,ru=2,titre=1.1,sal=[3,.35],t=[3, 3]),
 'COMEL':v(KUC,k=[0,0,34],ke=[14,0,0],b=[34],h=[24],fl=[14,-11,0],fr=[2,11,0],diz=[.1,.6],titre=.9),
 'COMEL_KULAK':v(KUCAK,k=[0,0,32],ke=[12,0,0],b=[44],h=[36],fl=[16,-11,0],fr=[8,11,0],diz=[.1,.8],l=[2,-13,7],r=[2,13,7],lu=2,ru=2,titre=1.2,sal=[2,.3],t=[3, 3]),
 'DIZ':v(DZ,KUC,titre=.5),
 'VUR':v(AY,TEK,b=[9],h=[-6],r=[44,8,17],ru=1,vur=[17,1.5],titre=.6,t=[1, 4]),
 'VUR_IKI':v(AY,YERDE,b=[12],h=[-4],l=[44,-13,16],r=[44,13,16],lu=1,ru=1,vur=[38,1.7],titre=.7,t=[4, 4]),
 'YASLAN':v(AY,TEK,k=[6,0,82],b=[16],h=[26],r=[36,10,10],ru=1,titre=.6,hic=.6,t=[1, 5]),
 'UZAN':v(AY,TEK,b=[6],h=[-12],r=[50,7,20],ru=1,titre=.5,t=[1, 6]),
 'UZAN_OT':v(OT,TEK,b=[14],h=[-8],r=[50,8,14],ru=1,titre=.7,hic=.4,t=[1, 6]),
 'EL_SALLA':v(AY,TEK,b=[2],h=[-22],r=[20,30,34],ru=1,titre=.4,t=[1, 9]),
 'CIZ':v(DZ,YERDE,b=[44],h=[30],k=[0,0,43],l=[34,-14,2],lu=0,r=[46,8,3],ru=0,titre=.2,t=[7, 8]),
 'COK':v(DZ,YATIK,k=[0,0,37],b=[36],h=[40],titre=.6),
 'BIRAK':v(k=[0,0,36],ke=[16,0,0],b=[44],h=[20],fl=[14,-11,0],fr=[0,11,0],diz=[.1,.6],bb=[36,-26,18],bu=0,by=-240,l=[35,-36,21],lu=0,r=[37,-16,21],ru=0,titre=.6),
 'BAYIL':v(OT,KUC,k=[0,0,15],b=[40],h=[30],fl=[38,-8,0],fr=[30,10,8],dev=80),
 'BANK_UZAN':v(BN,TEK,b=[4],h=[-6,38,0],titre=1,t=[1,6]),'AYAKTA_UZAN':v(AY,TEK,b=[7],h=[10],titre=.25,t=[1,6]),
 'DONUK':v(AY,KUC,b=[2],h=[4]),
 'KOY':v(k=[0,0,36],ke=[16,0,0],b=[44],h=[20],fl=[14,-11,0],fr=[0,11,0],diz=[.1,.6],l=[33,-10,20],lu=0,r=[35,10,20],ru=0,titre=.1),   # bebegi yere birakir / yerden alir
}
O={ # oda koseleri ve zemin
 'Giriş':(800,0,648),'Müracaat':(1900,0,648),'Bekleme':(200,0,648),'Çay ocağı':(3760,0,648),'Memur odası':(2700,0,648),'Sorgu odası':(1540,1140,648),'Gözlem':(1200,1140,648),
 'Soyunma':(2040,1980,648),'Silah odası':(3020,800,648),'Kanıt deposu':(2720,1980,648),'Tuvalet':(260,2120,648),'Temizlik':(1200,1940,648),'Nezarethane':(540,2720,648),'Garaj':(3560,1980,648),'Kamera odası':(2450,800,648),
 'Kazan dairesi':(860,390,356),'Jeneratör':(1860,390,356),'Depo':(2900,390,356),'Eski hücreler':(640,1840,356),'Arşiv':(1640,2580,356),'Kapatılan dosya':(2440,2580,356)}
KP='/Game/Audio/Uretilen/Kapi_Vurma_1'; MK='/Game/Audio/Harita/Ort_MetalKapiKapat'; UV='/Game/Audio/Harita/Ort_UzakVurus'
SARI=(1,.86,.62); SOGUK=(.75,.88,1); ATES=(1,.5,.2)
def a(t,p,x=None,y=None,yon=None,d=.8,**k):
    r=dict(t=t,p=p,d=d,**k)
    if x is not None: r.update(x=x,y=y)
    if yon is not None: r['yon']=yon
    return r
def yer(x,y,yon,**k): return dict(bb=[x,y,18],bu=3,by=yon,**k)          # bebek: odadaki yeri ve baktigi yon; ay=1 ayakta
K=[]
def kaset(oda,saat,sure,kam,bak,anahtar,isik,ses,fov=62,ir=26,**k): K.append(dict(oda=oda,saat=saat,sure=sure,zemin=list(O[oda]),kam=kam,bak=bak,anahtar=anahtar,isik=[list(i) for i in isik],ses=[['hiss',.55]and[0,'hiss',.18],[8.5,'hiss',.18],[17,'hiss',.18]]+ses,fov=fov,ir=ir,**k))
G=70   # lamba gucu
# --- 1. umut: getirildiler
kaset('Giriş','21:40',17,[830,730,225],[560,330,85],[a(0,'YURU',550,60,90),a(.3,'YURU',550,400,90,d=5),a(5.4,'BAKIN',yon=80),a(10,'CEKIN',yon=60),a(13,'BAKIN',yon=30)],[(550,380,235,G,*SARI)],[[5,'irkil',.7,0,2.2],[9,'bebek2',.35]],kucuk=7)
kaset('Müracaat','21:52',17,[640,560,215],[310,262,85],[a(0,'CEKIN',430,262,180),a(3,'HAYIR'),a(5.5,'YURU',500,330,60,d=1.6),a(7.3,'CEKIN',yon=200),a(10,'YURU',430,262,180,d=1.6),a(12,'HAYIR')],[(330,260,235,G,*SARI)],[[3,'kiz_inle',.8,2,12]],kucuk=5)
kaset('Bekleme','22:05',18,[520,700,195],[330,430,70],[a(0,'BANK',342,410,90),a(5,'BANK_IRKIL',d=.45),a(7.5,'BANK'),a(11,'BANK_IRKIL',d=.45,h=[-6,-42,0]),a(13.5,'BANK_KULAK')],[(330,420,235,G,*SARI,.15)],[[4.9,MK,.5],[5,'irkil',.8,0,2.2],[10.9,UV,.7],[13.5,'kiz_inle',.8,10,5]],kucuk=3)
kaset('Çay ocağı','22:20',17,[440,960,215],[70,770,40],[a(0,'OTUR',70,770,0),a(4,'OTUR_BAK',yon=20),a(6,'AYAKTA',105,772,0,d=1.2),a(7.4,'YURU',230,792,10,d=1.7),a(9.3,'CEKIN',yon=35),a(11.3,'YURU',100,772,180,d=1.6),a(13.2,'OTUR',70,770,0,d=1.2)],[(230,800,235,G,*SARI)],[[1,'bebek',.45,3,4.5],[8,'bebek',.3,9,6]],kucuk=3)
kaset('Memur odası','22:35',18,[1000,90,205],[660,300,60],[a(0,'KOS',820,330,180),a(.2,'KOS',650,240,180,d=1.6),a(2,'COMEL',yon=90,d=.6),a(6,'COMEL',h=[-12,30,0]),a(8.5,'COMEL',h=[34,0,0],b=[44],d=.4),a(13,'COMEL',h=[-10,-25,0])],[(560,380,235,G,*SARI)],[[2,'irkil',.8,3.3,5],[15,'bebek2',.25]],kucuk=9)
kaset('Sorgu odası','22:50',20,[520,330,215],[180,215,75],[a(0,'BANK',120,230,0,k=[0,0,56]),a(3,'BANK_HAYIR',k=[0,0,56]),a(9,'BANK_IRKIL',k=[0,0,56],d=.3),a(11,'BANK_UZAN',k=[0,0,56],h=[2,0,0],r=[44,6,-8]),a(13,'BANK_HAYIR',k=[0,0,56]),a(15,'BANK_KULAK',k=[0,0,56],bb=[19,0,-12])],[(256,230,225,G,*SARI,.55)],[[2.5,'kiz_agla',.8,3.3,9],[9,UV,.7],[14.5,'kiz_agla2',.7,0,5]],kucuk=5)
kaset('Gözlem','23:05',16,[50,420,215],[285,190,85],[a(0,'AYAKTA',240,330,-60),a(1,'YURU',290,205,0,d=2),a(3.2,'UZAN',r=[36,6,16]),a(8,'YASLAN',r=[34,8,12]),a(12.5,'BAKIN',yon=120)],[(160,230,235,G*.8,*SOGUK)],[[4,'kiz_inle',.8,14,8]],kucuk=6)
kaset('Soyunma','23:15',21.5,[590,170,225],[345,425,72],[a(0,'YURU',120,440,0),a(.3,'YURU',205,440,90,d=1.6),a(2.2,'VUR',vur=[10,1.8]),a(5,'KOS',345,440,0,d=1.4),a(6.6,'BAKIN',yon=-60),a(9.5,'COMEL',345,488,-75),
 a(10.8,'KOY',yon=-45,d=.9,**yer(368,465,-45)),a(12.3,'COMEL_KULAK',hic=.4,d=1.5,**yer(440,402,-60,ay=1)),a(17.6,'KOY',d=1.6,**yer(368,465,-140,ay=1)),a(19.5,'COMEL',b=[38],h=[34],d=.9)],[(330,250,235,G,*SOGUK,.2),(520,300,190,G*.4,*SOGUK)],[[2.3,KP,.6],[3.6,KP,.6],[9,'irkil',.8,5.4,8]],fov=78,kucuk=15)
# --- 2. panik
kaset('Silah odası','23:25',17,[440,120,215],[60,310,85],[a(0,'DONUK',48,300,180),a(3.5,'UZAN',r=[30,5,14],titre=0,d=1.6),a(8,'DONUK',d=1.2),a(11,'DONUK',yon=215,d=2.5,h=[2,-40,0]),a(14,'DONUK',h=[-14,-62,0],d=.2)],[(260,380,235,G*.8,*SOGUK,.35)],[[10.5,'fisilti',.8,.6,5]],karart=[[8,8.35],[8.5,8.62],[13.85,14.05]],kucuk=15)
kaset('Kanıt deposu','23:35',17,[440,230,215],[110,95,85],[a(0,'AYAKTA',100,112,-90),a(1.5,'UZAN'),a(4,'UZAN',yon=-75,r=[46,10,2]),a(6.5,'UZAN',yon=-105,r=[47,2,17]),a(9,'BAKIN',yon=20,d=.4),a(13,'COMEL',yon=30)],[(259,260,235,G,*SARI,.15)],[[8.8,UV,.8],[9,'irkil',.8,0,2.2],[12,'bebek',.4,9,5]],kucuk=5)
kaset('Tuvalet','23:45',17,[500,300,215],[200,490,85],[a(0,'AYAKTA',200,485,90),a(2,'AYAKTA_UZAN',b=[26],h=[24],r=[27,2,8]),a(7,'AYAKTA',h=[-8]),a(10,'HAYIR'),a(12.6,'YURU',285,405,-50,d=1.5),a(14.4,'BAKIN',yon=20)],[(300,400,235,G,*SOGUK,.3)],[[1,'bebek',.4,16,5],[8,'kiz_inle',.8,20,9]],karart=[[9.6,9.8]],kucuk=4)
kaset('Temizlik','23:55',16,[90,320,215],[430,85,40],[a(0,'COMEL',435,75,140),a(4,'COMEL_KULAK'),a(8.5,'COMEL',h=[-16,-30,0]),a(10.8,'COMEL_KULAK',d=.6),a(13.5,'COMEL',h=[-12,0,0])],[(249,220,235,G*.7,*SARI,.6),(300,140,170,G*.35,*SARI)],[[3,KP,.8],[4.2,KP,.9],[5,'kiz_agla2',.7,14.2,8]],kucuk=7)
# --- 3. cokus
kaset('Nezarethane','00:10',24,[396,150,222],[494,560,50],[a(0,'AGLA',495,560,-98),a(7,'OTUR_BAK'),a(10,'UZAN_OT'),a(14,'AGLA'),a(19.5,'OTUR'),a(22,'OTUR_BAK',titre=0)],[(560,250,240,G*1.1,*SARI,.12)],[[.3,'kiz_agla',1,3.3,10],[10.5,'yardim',.55,0,4.5],[14.5,'hickir',.9,4.4,8]],fov=44,yazi=[[10.6,14,'"Yardım edin! Kimse yok mu?"']],kucuk=4)
kaset('Kazan dairesi','00:35',17,[660,300,215],[395,575,42],[a(0,'OTUR',395,585,-80),a(3.5,'OTUR_BAK',yon=-50),a(6,'OTUR_BAK',yon=-105),a(9.5,'OTUR'),a(13,'KULAK')],[(395,560,60,G*.8,*ATES,.45),(500,420,235,G*.35,*SARI)],[[0,'bebek',.35,3,4.4],[12.5,UV,.8],[13,'kiz_inle',.8,24,5]],kucuk=3)
kaset('Jeneratör','00:45',20,[860,720,215],[575,430,55],[a(0,'YURU',760,330,180),a(.3,'YURU',590,420,200,d=3),a(3.5,'BAKIN'),a(6,'CEKIN',yon=230),a(8.5,'COK',yon=60,d=.7),a(9.6,'BAYIL',d=.8)],[(560,420,235,G,*SOGUK,.55)],[[3,UV,.8],[6,'irkil',.8,5.4,3],[10.6,'bebek',.55,8.3,9]],karart=[[4,4.2],[7.4,7.9]],kucuk=12)
kaset('Depo','00:55',18,[430,660,215],[80,430,80],[a(0,'KOS',420,300,150),a(.2,'KOS',54,425,162,d=1.9),a(2.2,'VUR',yon=180),a(8,'VUR',vur=[12,.8]),a(13,'YASLAN')],[(200,430,235,G*.8,*SARI,.3)],[[3.4,KP,.9],[4.8,KP,.9],[5,'yardim',.55,6.4,5],[13,'hickir',.8,12.6,4]],yazi=[[5,9,'"Yardım edin!"']],kucuk=5)
kaset('Garaj','01:05',18,[600,870,215],[325,1055,80],[a(0,'KOS',240,900,90),a(.2,'KOS',313,1068,90,d=1.4),a(1.6,'BIRAK',d=1.1),a(2.9,'VUR_IKI',d=.5),a(8.4,'BIRAK',d=1),a(9.8,'YASLAN',d=1.2),a(12.5,'BAKIN',yon=-40)],[(400,960,240,G,*SOGUK,.25)],[[3.5,KP,1],[4.9,KP,1],[6.3,KP,1],[3.4,'ciglik',.5,.8,1.7],[9,'hickir',.9,17.9,8]],kucuk=5)
kaset('Eski hücreler','01:20',20,[505,120,215],[560,450,68],[a(0,'CIZ',520,620,-90,**yer(566,596,-90)),a(3.6,'CIZ',r=[40,18,3],**yer(566,596,-90)),a(4.8,'CIZ',r=[50,4,3],d=.9,**yer(566,596,-90,ay=1)),a(6,'CIZ',r=[42,14,3],d=2.2,**yer(592,428,-85,ay=1)),
 a(9.6,'CIZ',r=[48,2,3],**yer(592,428,-85,ay=1)),a(12,'DIZ',h=[6],d=2.1,l=[34,-10,-14],r=[36,10,-14],titre=.2,**yer(538,586,90,ay=1)),a(14.6,'DIZ',k=[0,0,43.8],h=[-24],b=[8],d=1.2)],[(500,480,235,G*.8,*SOGUK,.2)],[],fov=78,kucuk=10)
kaset('Arşiv','01:40',20,[470,20,220],[402,480,78],[a(0,'YURU',400,120,90),a(.3,'YURU',400,400,90,d=4.5),a(5,'CEKIN'),a(7.5,'CEKIN',400,365,90,d=1.2),a(9.3,'COK',yon=-60,d=.6),a(10.3,'BAYIL',d=.9)],[(400,330,235,G,*SOGUK,.5),(400,760,220,G*.5,*SOGUK,.6)],[[4.5,UV,.8],[5,'irkil',.9,0,2.2],[12,'bebek',.6,8.3,8]],
 fov=84,golge=dict(yer=[400,700,0],yer2=[400,600,0],yon=-90,t0=4.9,t1=18.2),karart=[[4.6,4.9],[9,9.15],[18,18.4]],kucuk=8)
# --- 4. sessizlik ve kacis
kaset('Kapatılan dosya','02:00',17,[520,540,215],[300,820,95],[a(0,'AYAKTA',300,838,90),a(2,'UZAN',r=[34,6,20]),a(6,'HAYIR'),a(10,'YASLAN',hic=1),a(14,'DONUK',yon=-55,h=[-18],d=1)],[(300,700,235,G,*SARI,.2)],[[6,'kiz_agla',.8,19,9]],kucuk=4)
kaset('Kamera odası','02:30',17,[90,690,215],[440,420,85],[a(0,'DONUK',425,425,0),a(8,'UZAN',r=[36,4,12]),a(11.5,'DONUK',yon=135,h=[-16],d=.35),a(14,'EL_SALLA')],[(480,420,150,G*.5,.5,.8,1,.3),(285,420,235,G*.35,*SOGUK)],[[11,'fisilti',.8,.7,5]],kucuk=13)
import sys,math
if '--test' in sys.argv:   # kucaklama kontrolu: 22+ numarali yakin plan kasetler
    X,Y=TESTYER=(560,370)
    for ad,ac,z,d in [('VUR_IKI',-60,120,170) if x[0]=='VUR' else ('CIZ',40,60,170) if x[:2]==('AYAKTA',150) else ('COMEL_KULAK',45,70,170) if x[0]=='COMEL' else x for x in [('AYAKTA',0,120,170),('AYAKTA',75,120,170),('AYAKTA',-75,120,170),('AYAKTA',150,125,170),('YASLAN',60,120,170),('VUR',-60,120,170),('BANK',35,95,170),('BANK_KULAK',35,95,170),('AGLA',30,65,170),('OTUR',-40,65,170),('COMEL',45,70,170),('BAYIL',60,60,190)]]:
        r=math.radians(ac); hz={'BANK':92,'BANK_KULAK':88,'AGLA':50,'OTUR':50,'COMEL':50,'COMEL_KULAK':50,'CIZ':35,'BAYIL':20}.get(ad,118)
        kaset('Giriş','00:00',10,[X+d*math.cos(r),Y+d*math.sin(r),z+25],[X,Y,hz],[a(0,ad,X,Y,0)],[(X+140*math.cos(r+.6),Y+140*math.sin(r+.6),200,G*.7,1,.95,.85)],[],fov=62)
# ipuclu 8 kaset: kritik esyanin yeri (oda ici), kim: 1 kiz bakar 2 kiz eliyle gosterir 3 bebek gosterir; an: saniye araliklari. Oyun basina bunlardan 2 + digerlerinden 2 secilir.
IPUCU={'Bekleme':dict(yer=[395,416,49],yon=40,kim=2,an=[[5.6,9.6]]),'Sorgu odası':dict(yer=[235,268,78],yon=30,kim=2,an=[[10.8,14]]),'Kanıt deposu':dict(yer=[118,57,92],yon=100,kim=2,an=[[2.2,8.2]]),
 'Temizlik':dict(yer=[383,76,43],yon=70,kim=2,an=[[1.2,3.4],[9,10.3],[14,15.8]]),'Nezarethane':dict(yer=[572,555,0],yon=60,kim=2,an=[[10.4,13.6]]),'Kazan dairesi':dict(yer=[410,490,0],yon=20,kim=3,an=[[3.6,9]]),
 'Soyunma':dict(yer=[385,363,54],yon=-50,kim=3,an=[[14,17.2]]),'Eski hücreler':dict(yer=[600,338,0],yon=-60,kim=3,an=[[8.4,11.6]])}
for k in K:
    if k['oda'] in IPUCU: k['ipucu']=IPUCU[k['oda']]
LAMBA,IRG,YAKIN=900,480,.74   # hepsine birden: lamba gucu, kamera isigi, bakis acisi carpani
for k in K:
    k["ir"]*=IRG; k["fov"]=round(k["fov"]*YAKIN,1)
    for i in k["isik"]: i[3]*=LAMBA
# --- bebek aglamasi (01.01.2027: en az 15 kayitta). [t, ses, siddet, dosyada baslangic, sure]; Muracaat, Gozlem, Silah odasi, Kamera odasi bilerek sessiz
B1,B2='bebek','bebek2'
BEBEK={'Giriş':[[9,B2,.7],[13.2,B1,.55,9.5,3.8]],'Bekleme':[[6.5,B1,.65,3,4.4],[11.2,B2,.5]],'Çay ocağı':[[1,B1,.75,3,4.5],[8,B1,.6,9.5,8]],'Memur odası':[[3,B1,.55,18,6],[12.5,B2,.6]],
 'Sorgu odası':[[9.3,B1,.65,23,5.5],[16,B1,.5,3,4]],'Soyunma':[[4.2,B1,.65,3,4.4],[11,B1,.5,18,6]],'Kanıt deposu':[[9.2,B2,.7],[12.5,B1,.7,9.5,4.4]],'Tuvalet':[[1,B1,.7,16,5.5],[7.5,B1,.55,23,8]],
 'Temizlik':[[4.6,B1,.65,3,4.4],[10.5,B1,.5,18,5]],'Nezarethane':[[2,B1,.6,9.5,8],[14.2,B1,.7,23,8.5]],'Kazan dairesi':[[.2,B1,.7,3,4.4],[6,B1,.55,16,5],[13.2,B1,.6,23,3.7]],'Jeneratör':[[3.3,B2,.55],[10.6,B1,.9,14,9]],
 'Depo':[[9.6,B1,.65,9.5,8]],'Garaj':[[6.8,B1,.75,23,8.5]],'Eski hücreler':[[.8,B1,.45,16,5.5],[12.2,B1,.65,3,4.4]],'Arşiv':[[5.2,B2,.6],[12,B1,.9,23,7.9]],'Kapatılan dosya':[[1,B1,.55,18,5],[11,B1,.6,9.5,5.5]]}
for _k in K:
    if _k['oda'] in BEBEK: _k['ses']=[q for q in _k['ses'] if q[1] not in (B1,B2)]+BEBEK[_k['oda']]
json.dump(dict(pozlar=POZ,kasetler=K),open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../Content/Kaset/kasetler.json'),'w',encoding='utf-8'),ensure_ascii=False,indent=0)
print(len(K),'kaset')
