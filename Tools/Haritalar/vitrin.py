# vitrin(['ad',...],'dosya',sutun,hucre_cm): bos (kaydedilmeyen) sahnede modelleri dizip on (-Y) yuzden ceker
import unreal as u, json, math
S=u.get_editor_subsystem(u.EditorActorSubsystem)
def _tablo():
    R=u.AssetRegistryHelpers.get_asset_registry(); return {str(x.asset_name):str(x.package_name) for x in R.get_assets(u.ARFilter(package_paths=['/Game'],recursive_paths=True,class_paths=[u.TopLevelAssetPath('/Script/Engine','StaticMesh')])) if 'FirstPerson/Maps' not in str(x.package_name)}
def takim_meshleri(ad):
    # /Game/PolyHaven altindaki <ad> klasorunun butun parcalari
    R=u.AssetRegistryHelpers.get_asset_registry(); o=[]
    for k in ('Harita','Ev','Tapinak','Mutfak'):
        o=[str(x.package_name) for x in R.get_assets(u.ARFilter(package_paths=['/Game/PolyHaven/%s/%s'%(k,ad)],recursive_paths=True,class_paths=[u.TopLevelAssetPath('/Script/Engine','StaticMesh')]))]
        if o: return sorted(o)
    return o
def vitrin(L,dosya,sut=8,h=200.,boy=150.,temiz=True):
    if temiz: u.EditorLoadingAndSavingUtils.new_blank_map(False)
    T=_tablo(); sat=math.ceil(len(L)/sut); yok=[]
    for i,ad in enumerate(L):
        if ad.startswith('T:'):
            P=[S.spawn_actor_from_object(u.load_asset(q),u.Vector(0,0,0)) for q in takim_meshleri(ad[2:])]
            if not P: yok.append(ad); continue
            def sinir():
                lo=[1e9]*3; hi=[-1e9]*3
                for a in P:
                    o,e=a.get_actor_bounds(False)
                    for j,(c,d) in enumerate(((o.x,e.x),(o.y,e.y),(o.z,e.z))): lo[j]=min(lo[j],c-d); hi[j]=max(hi[j],c+d)
                return lo,hi
            lo,hi=sinir(); print(ad,len(P),[round(hi[j]-lo[j]) for j in range(3)]); k=boy/max(hi[j]-lo[j] for j in range(3)); x=(i%sut)*h; z=(sat-1-i//sut)*h
            for a in P: a.set_actor_scale3d(u.Vector(k,k,k)); a.set_actor_location(u.Vector(0,0,0),False,False)
            lo,hi=sinir()
            for a in P: a.add_actor_world_offset(u.Vector(x-(lo[0]+hi[0])/2,-(lo[1]+hi[1])/2,z-lo[2]),False,False)
            t=S.spawn_actor_from_class(u.TextRenderActor,u.Vector(x,-80,z-22),u.Rotator(0,0,-90)); c=t.text_render; c.set_text('%d %s'%(i,ad[2:21])); c.set_world_size(14); c.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
            continue
        y=ad if ad.startswith('/') else T.get(ad)
        me=u.load_asset(y) if y else None
        if not me: yok.append(ad); continue
        a=S.spawn_actor_from_object(me,u.Vector(0,0,0)); o,e=a.get_actor_bounds(False); k=boy/max(e.x*2,e.y*2,e.z*2,.1); a.set_actor_scale3d(u.Vector(k,k,k)); o,e=a.get_actor_bounds(False)
        x=(i%sut)*h; z=(sat-1-i//sut)*h; a.set_actor_location(u.Vector(x-o.x,-o.y,z-(o.z-e.z)),False,False); a.add_actor_world_rotation(u.Rotator(0,0,0),False,False)
        t=S.spawn_actor_from_class(u.TextRenderActor,u.Vector(x,-80,z-22),u.Rotator(0,0,-90)); c=t.text_render; c.set_text('%d %s'%(i,ad[:19])); c.set_world_size(14); c.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER); c.set_text_render_color(u.Color(255,255,255,255))
    W=(sut-1)*h; H=(sat-1)*h
    for dx,dy,g in ((-.3,-900,5.),(.4,-700,3.)):
        d=S.spawn_actor_from_class(u.DirectionalLight,u.Vector(0,0,0),u.Rotator(0,-35,90+dx*90)); d.light_component.set_mobility(u.ComponentMobility.MOVABLE); d.light_component.set_intensity(g); d.light_component.set_cast_shadows(False)
    mx=max(W+h,(H+h)*16/9); D=mx/2/math.tan(math.radians(15)); cek(dosya,u.Vector(W/2,-D,H/2+60+D*.12),u.Vector(W/2,0,H/2+60),None,30,1600,900,None); print('vitrin',len(L),'yok',yok)
def yeniden(dosya,L,sut=8,h=200.):
    sat=math.ceil(len(L)/sut); W=(sut-1)*h; H=(sat-1)*h; mx=max(W+h,(H+h)*16/9); D=mx/2/math.tan(math.radians(15)); cek(dosya,u.Vector(W/2,-D,H/2+60+D*.12),u.Vector(W/2,0,H/2+60),None,30,1600,900,None)

def dortyon(L,dosya,sut=16,h=170.,boy=130.):
    """her model 0/90/180/270 donuk; -Y'den bakilir (yan yana sira: sagdan sola)"""
    u.EditorLoadingAndSavingUtils.new_blank_map(False); T=_tablo(); T['ph']=0; sat=math.ceil(len(L)*4/sut); W=(sut-1)*h; H=(sat-1)*h; yok=[]
    for n,ad in enumerate(L):
        ms=takim_meshleri(ad[2:]) if ad.startswith('T:') else [T.get(ad)]
        if not ms or not ms[0]: yok.append(ad); continue
        me=[u.load_asset(q) for q in ms]; lo=[1e9]*3; hi=[-1e9]*3
        for m in me:
            b=m.get_bounding_box()
            for j,(c,d) in enumerate(((b.min.x,b.max.x),(b.min.y,b.max.y),(b.min.z,b.max.z))): lo[j]=min(lo[j],c); hi[j]=max(hi[j],d)
        k=boy/max(hi[j]-lo[j] for j in range(3)); print(ad,[round(hi[j]-lo[j]) for j in range(3)])
        for r in range(4):
            i=n*4+r; x=W-(i%sut)*h; z=(sat-1-i//sut)*h; R=u.Rotator(0,0,r*90); c=u.MathLibrary.greater_greater_vector_rotator(u.Vector((lo[0]+hi[0])/2*k,(lo[1]+hi[1])/2*k,lo[2]*k),R)
            for m in me: a=S.spawn_actor_from_object(m,u.Vector(x-c.x,-c.y,z-c.z),R); a.set_actor_scale3d(u.Vector(k,k,k))
            if r==0: t=S.spawn_actor_from_class(u.TextRenderActor,u.Vector(x,-80,z-20),u.Rotator(0,0,-90)); q=t.text_render; q.set_text('%d %s'%(n,ad.replace('T:','')[:22])); q.set_world_size(15)
    for dx,g in ((-.3,5.),(.4,3.)):
        d=S.spawn_actor_from_class(u.DirectionalLight,u.Vector(0,0,0),u.Rotator(0,-35,90+dx*90)); d.light_component.set_mobility(u.ComponentMobility.MOVABLE); d.light_component.set_intensity(g); d.light_component.set_cast_shadows(False)
    globals()['_dy']=(W,H,h); print('dortyon yok',yok)
def dortcek(dosya):
    W,H,h=_dy; w=1920; hh=int(w*(H+h)/(W+h)); D=(W+h)/2/math.tan(math.radians(10)); cek(dosya,u.Vector(W/2,-D,H/2+50+D*.08),u.Vector(W/2,0,H/2+50),None,20,w,hh,None)
