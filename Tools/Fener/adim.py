# ortak olcum noktalari: duvar mesafesi (hol bati duvari x=563, y=2050) + gercek sahneler
ADIM=[('d%d'%d,(563+d,2050,448),(563,2050,489),True) for d in (36,60,100,160,260,450,900)]
ADIM+=[('kutuphane',(1480,3110,448),(840,2660,400),True),('yatak',(2440,2900,448),(2030,2690,400),True),('tapinak',(850,3850,448),(1330,3500,400),True),('kor_dogu',(1780,2300,448),(1780,4050,430),True),('salon',(430,2500,448),(200,2950,390),True),('yer',(1500,2050,448),(1380,2050,352),True)]
# supurme: kapi kenarindan gecerken siddet sicramasi (karesiz)
import math
ADIM+=[('s%03d'%a,(1780,2300,448) if a==0 else None,(1780+900*math.cos(math.radians(a)),2300+900*math.sin(math.radians(a)),470),False) for a in range(0,181,3)]
