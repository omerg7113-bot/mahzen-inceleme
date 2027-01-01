# Her yakalanmanin son 8 saniyesi: ilk goruldugu mesafe, uyari suresi, mod
import sys
for f in sys.argv[1:]:
    S=[]; print(f)
    for l in open(f,encoding='utf-8'):
        a=l.strip().split(';')
        if a[0]=='#YAKALANDI':
            t=float(a[1]); son=[r for r in S if t-r[0]<=20]
            ilk=None
            for r in reversed(son):
                if r[2] and r[1]<1600: ilk=r
                elif ilk and ilk[0]-r[0]>2: break
            print('  %5.0f sn %s | ilk gorus hatti %4d cm, uyari %4.1f sn | 5 sn once mesafe %s'%(t,a[2],ilk[1] if ilk else -1,t-ilk[0] if ilk else 0,[r[1] for r in son if t-r[0]>=5][-1:]), S[-1][3] if S else '')
        elif a[0][0].isdigit() and len(a)>15: S.append((float(a[0]),int(a[10]),a[12]=='1' and a[11]=='0',a[1]))
