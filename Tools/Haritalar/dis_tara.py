# Dis alani oyuncu kapsuluyle tarar (EDITOR dunyasi): yabanci gorunmez engel + on kapi -> yan kapi baglantisi. dis.py'den sonra: dis_tara('Otel')
import collections
def dis_tara(ad,ad_=.4):
    W=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world(); D=DIS[ad]; G_=D['G']; z=D['z']; ox,oy=D['ox'],D['oy']; C=collections.Counter(); OR={}; bos=set(); top=0
    T=[u.ObjectTypeQuery.OBJECT_TYPE_QUERY1,u.ObjectTypeQuery.OBJECT_TYPE_QUERY2]
    for i in range(int(min(r[0] for r in G_)/ad_),int(max(r[2] for r in G_)/ad_)+1):
        for j in range(int(min(r[1] for r in G_)/ad_),int(max(r[3] for r in G_)/ad_)+1):
            x,y=i*ad_,j*ad_
            if not any(r[0]-1e-6<=x<=r[2]+1e-6 and r[1]-1e-6<=y<=r[3]+1e-6 for r in G_): continue
            top+=1; P=u.Vector(x*100+ox,y*100+oy,z+95); h=u.SystemLibrary.capsule_trace_multi_by_profile(W,P,P+u.Vector(0,0,1),34,88,'Pawn',False,[],u.DrawDebugTrace.NONE,True) or []; eng=False
            for q in h:
                t=q.to_tuple()
                if not t[0]: continue
                l=t[9].get_actor_label() if t[9] else '?'; eng=True
                if not l.startswith('DIS_') and 'Kapi_Dis' not in l and 'Cerceve_Dis' not in l: C[l]+=1; OR.setdefault(l,(round(x,1),round(y,1)))
            if not eng: bos.add((i,j))
    (e0,c0,m0),(e1,c1,m1)=D['K']; yak=lambda x,y: min(bos,key=lambda p:(p[0]*ad_-x)**2+(p[1]*ad_-y)**2); a,b=yak(m0,c0-1.2),yak(c1-1.2,m1); gor={a}; yg=[a]
    while yg:
        i,j=yg.pop()
        for p in ((i+1,j),(i-1,j),(i,j+1),(i,j-1)):
            if p in bos and p not in gor: gor.add(p); yg.append(p)
    KM=[(round(i*ad_,1),round(j*ad_,1)) for i,j in bos-gor]; D['kapali']=KM; D['bos']=bos; D['gor']=gor
    if KM: print('ulasilamayan kutu',min(k[0] for k in KM),min(k[1] for k in KM),max(k[0] for k in KM),max(k[1] for k in KM))
    print('TARA',ad,'nokta',top,'bos',len(bos),'kapidan ulasilan',len(gor),'yan kapiya','VAR' if b in gor else 'YOK','| yabanci engel',[(l,n,OR[l]) for l,n in C.most_common(12)])
