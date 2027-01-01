import json,math,sys; sys.path.insert(0,'Tools/Odalar'); from mobilya_plan import *
K=json.load(open('Saved/Zemin24/katalog.json',encoding='utf-8')); A=json.load(open('Saved/Zemin24/yerlesim.json',encoding='utf-8')); N=json.load(open('Saved/Zemin24/nokta_tum.json',encoding='utf-8'))
def boy(m,o):
    l=[[float(v) for v in b.split('x')] for n,b,t in K if b and n.startswith('/Game/PolyHaven/'+m+'/')]
    return [max(q[i] for q in l)*o for i in range(3)] if l else None
for od,p in PLAN2.items():
    z=351 if od[0]=='1' else 643; Q=[]
    for x in p['koy']:
        b=boy(x['model'],x['olcek'])
        if not b: print(od,x['ad'],'MODEL YOK',x['model']); continue
        if x['dev']: b=[b[0],b[2],b[1]]
        c,s=abs(math.cos(math.radians(x['yaw']))),abs(math.sin(math.radians(x['yaw']))); w,h=b[0]*c+b[1]*s,b[0]*s+b[1]*c
        r=(x['x']-w/2,x['x']+w/2,x['y']-h/2,x['y']+h/2); zz=(x['z']+z+3,x['z']+z+b[2]-3); u=[]
        if x['carp']:
            for l,_,q in N:
                if l.startswith(('AnahtarNok','KasaNok')) and abs(q[2]-z)<60:
                    d=math.hypot(max(r[0]-q[0],0,q[0]-r[1]),max(r[2]-q[1],0,q[1]-r[3]))
                    if d<30: u.append('%s %d'%(l[-6:],d))
        for l,m,_,_,_,c2,b2,hid,_ in A:
            if hid or not m or l in p['gizle'] or 'SM_Oda' in m or l.startswith(('Oda','PN_','KapiAlti','Hali','Dekor_Hali')) or b2[2]<6 or max(b2)>600: continue
            if any(l.startswith(g) for g in p['gizle']): continue
            ox=min(r[1],c2[0]+b2[0]/2)-max(r[0],c2[0]-b2[0]/2); oy=min(r[3],c2[1]+b2[1]/2)-max(r[2],c2[1]-b2[1]/2); oz=min(zz[1],c2[2]+b2[2]/2)-max(zz[0],c2[2]-b2[2]/2)
            if min(ox,oy,oz)>4: u.append('%s(%d,%d,%d)'%(l[:26],ox,oy,oz))
        for y,r2,z2 in Q:
            if min(r[1],r2[1])-max(r[0],r2[0])>4 and min(r[3],r2[3])-max(r[2],r2[2])>4 and min(zz[1],z2[1])-max(zz[0],z2[0])>4: u.append('>'+y)
        Q.append((x['ad'],r,zz))
        if u: print(od,x['ad'],[round(v) for v in r],u[:7])
