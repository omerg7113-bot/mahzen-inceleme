# Basit polis memuru (hayali; gercek arma yok). Birim: 1 = 10 cm, yuz -Y ye bakar, bas merkezi (0,0,0). blender -b -P memur_kit.py -- <cikti klasoru>
import bpy, bmesh, math, sys, random
from mathutils import Vector as V, Matrix
CIK=sys.argv[sys.argv.index('--')+1]; random.seed(4)
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene
def mat(ad,renk,puruz=.6,metal=0,kabart=0,olcek=20,sss=0,leke=0):
    m=bpy.data.materials.new(ad); m.use_nodes=True; N=m.node_tree.nodes; L=m.node_tree.links; b=next(n for n in N if n.type=='BSDF_PRINCIPLED')
    b.inputs['Base Color'].default_value=(*renk,1); b.inputs['Roughness'].default_value=puruz; b.inputs['Metallic'].default_value=metal
    if sss: b.inputs['Subsurface Weight'].default_value=sss; b.inputs['Subsurface Radius'].default_value=(.12,.05,.03)
    if kabart or leke:
        c=N.new('ShaderNodeTexCoord'); n=N.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value=olcek; n.inputs['Detail'].default_value=6; L.new(c.outputs['Object'],n.inputs['Vector'])
        if kabart: k=N.new('ShaderNodeBump'); k.inputs['Strength'].default_value=kabart; k.inputs['Distance'].default_value=.05; L.new(n.outputs[0],k.inputs['Height']); L.new(k.outputs[0],b.inputs['Normal'])
        if leke:
            n2=N.new('ShaderNodeTexNoise'); n2.inputs['Scale'].default_value=2.2; L.new(c.outputs['Object'],n2.inputs['Vector']); r=N.new('ShaderNodeValToRGB'); r.color_ramp.elements[0].position=.35; r.color_ramp.elements[1].position=.7
            r.color_ramp.elements[0].color=(*renk,1); r.color_ramp.elements[1].color=(renk[0]*(1-leke*.3),renk[1]*(1-leke),renk[2]*(1-leke),1); L.new(n2.outputs[0],r.inputs[0]); L.new(r.outputs[0],b.inputs['Base Color'])
    return m
TEN=mat('Ten',(.56,.335,.225),.52,kabart=.10,olcek=26,sss=.12,leke=.22); DUDAK=mat('Dudak',(.40,.17,.13),.5); KIL=mat('Kil',(.028,.019,.013),.75,kabart=.9,olcek=34); LACI=mat('Kumas',(.012,.019,.042),.85,kabart=.25,olcek=60)
SIYAH=mat('Deri',(.012,.012,.014),.35); BEYAZ=mat('GozAk',(.72,.68,.62),.25); IRIS=mat('Iris',(.07,.035,.015),.2); BEBEK=mat('Bebek',(.004,.004,.004),.1); PIRINC=mat('Pirinc',(.62,.43,.16),.32,1); GOMLEK=mat('Gomlek',(.42,.50,.60),.8,kabart=.1,olcek=60)
YARA=mat('Yara',(.80,.42,.36),.3); CELIK=mat('Celik',(.6,.6,.62),.3,1); KADRAN=mat('Kadran',(.8,.78,.7),.4); CAM=mat('Catlak',(.02,.02,.02),.3); IP=mat('Iplik',(.25,.27,.34),.9)
def top(k,r,rot=(0,0,0),seg=32):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=seg,ring_count=seg//2,location=k,rotation=rot); o=bpy.context.object; o.scale=r if hasattr(r,'__len__') else (r,)*3; return o
def boru(p,seg=20):   # [(x,y,z,yaricap)...] arasi yumusak kollar
    S=[]
    for a,b in zip(p,p[1:]):
        n=max(2,int((V(a[:3])-V(b[:3])).length/(min(a[3],b[3])*.35)))
        for i in range(n+1): t=i/n; S.append(top([a[j]+(b[j]-a[j])*t for j in range(3)],a[3]+(b[3]-a[3])*t,seg=seg))
    return S
def birles(S,ad,m,vox=0,yum=0,cikar=()):
    bpy.ops.object.select_all(action='DESELECT')
    for o in S: o.select_set(True)
    bpy.context.view_layer.objects.active=S[0]; bpy.ops.object.join(); o=bpy.context.object; o.name=ad; bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    def mod(t,**k):
        x=o.modifiers.new(t,t); [setattr(x,a,b) for a,b in k.items()]; bpy.ops.object.modifier_apply(modifier=x.name)
    if vox: mod('REMESH',mode='VOXEL',voxel_size=vox)
    for c in cikar: bpy.context.view_layer.objects.active=o; mod('BOOLEAN',operation='DIFFERENCE',object=c,solver='EXACT'); bpy.data.objects.remove(c)
    if cikar and vox: mod('REMESH',mode='VOXEL',voxel_size=vox)
    if yum: mod('SMOOTH',factor=.5,iterations=yum)
    o.data.materials.clear(); o.data.materials.append(m); [setattr(p,'use_smooth',True) for p in o.data.polygons]; return o
def yuzey(o,x,z,yon=1):   # onden (-Y) isinla yuzey noktasi
    h,k,n,_=o.ray_cast(V((x,-9*yon,z)),V((0,yon,0))); return (k,n) if h else (V((x,0,z)),V((0,-1,0)))
# --- kafa
K=[top((0,.12,.28),(.77,.93,.86)),top((0,-.08,-.38),(.615,.70,.68)),top((0,-.46,-.86),(.27,.23,.19)),top((0,-.66,.235),(.50,.15,.10))]
for s in (1,-1): K+=[top((s*.40,-.50,-.17),(.23,.22,.17)),*boru([(s*.45,-.02,-.62,.17),(s*.33,-.32,-.80,.17),(s*.12,-.50,-.90,.17)]),top((s*.105,-.84,-.27),(.085,.10,.075)),top((s*.20,-.55,-.52),(.27,.20,.25))]
K+=boru([(0,-.74,.20,.075),(0,-.88,-.02,.085),(0,-.985,-.235,.115)]); K+=boru([(0,.14,-.6,.45),(0,.20,-1.9,.47)])
oy=[top((s*.295,-.80,.055),(.185,.17,.115)) for s in (1,-1)]
kafa=birles(K,'Kafa',TEN,.026,26,oy)
for s in (1,-1):
    k=birles([top((s*.79,.10,-.06),(.055,.19,.28),(0,s*.15,s*.25)),top((s*.83,.16,.05),(.05,.17,.18),(0,s*.2,s*.4))],'Kulak',TEN,.02,3)
    c=V((s*.295,-.575,.05)); top(c,.165).data.materials.append(BEYAZ); bpy.ops.object.shade_smooth()
    top(c+V((0,-.098,-.004)),(.078,.074,.078)).data.materials.append(IRIS); bpy.ops.object.shade_smooth(); top(c+V((0,-.140,-.004)),(.036,.036,.036)).data.materials.append(BEBEK); bpy.ops.object.shade_smooth()
    g=top(c,.188,seg=128); bpy.ops.object.transform_apply(location=False,rotation=True,scale=True); bm=bmesh.new(); bm.from_mesh(g.data)   # goz kapaklari
    bmesh.ops.delete(bm,geom=[f for f in bm.faces if (lambda q:q.y<0 and abs(math.atan2(q.x,-q.y))<.98 and -.25<math.atan2(q.z,math.hypot(q.x,q.y))/math.sqrt(max(.001,1-(math.atan2(q.x,-q.y)/.98)**2))<.24)(f.calc_center_median())],context='FACES'); bm.to_mesh(g.data); g.data.materials.append(TEN); bpy.ops.object.shade_smooth(); x=g.modifiers.new('k','SOLIDIFY'); x.thickness=.018
    # goz alti torbasi
    birles(boru([(s*.17,-.735,-.125,.018),(s*.30,-.755,-.155,.026),(s*.43,-.68,-.125,.018)]),'Torba',TEN,.012,4)
    # kas: abinin SOL kasi (+x) yara yerinde kesik
    P=[]
    for i in range(46):
        t=i/45; x=.10+.42*t; z=.255+.075*math.sin(t*math.pi*.8)-.05*t
        if s>0 and .60<t<.72: continue
        p,n=yuzey(kafa,s*x,z); P.append(top(p+n*.012,(.045,.022,.034*(1-.45*t)),(0,s*(.5-.9*t),0),seg=12))
    birles(P,'Kas',KIL,0)
# yara: kastan alna ve yanaga inen soluk cizgi
Y=[]
for i in range(30): t=i/29; p,n=yuzey(kafa,.435-.05*t+.012*math.sin(t*9),.47-.34*t); Y.append(top(p+n*.002,(.021,.013,.024),seg=10))
birles(Y,'Yara',YARA,0)
# agiz + biyik
for z,r in ((-.590,(.215,.05,.030)),(-.655,(.185,.055,.040))): p,n=yuzey(kafa,0,z); top(p+V((0,.012,0)),r).data.materials.append(DUDAK); bpy.ops.object.shade_smooth()
B=[]
for i in range(150):
    s=random.choice((1,-1)); t=random.random()**.8; x=s*(.015+.33*t); z=-.455-.10*t**1.6+random.uniform(-.055,.04)*(1-.45*t); p,n=yuzey(kafa,x,z); B.append(top(p+n*.03,(.022,.030,.085),(random.uniform(.15,.4),-s*(.25+.75*t),0),seg=8))
birles(B,'Biyik',KIL,0)
# sac (sapkanin altindan yanlar) + sapka
sac=top((0,.15,.27),(.81,.965,.89),seg=64); bpy.ops.object.transform_apply(location=True,rotation=True,scale=True); bm=bmesh.new(); bm.from_mesh(sac.data)
bmesh.ops.delete(bm,geom=[f for f in bm.faces if (lambda q:(q.y<-.18 and q.z<.62) or q.z<-.12-.5*max(0,q.y) or (q.y<.22 and q.z<.02))(f.calc_center_median())],context='FACES'); bm.to_mesh(sac.data); sac.data.materials.append(KIL); bpy.ops.object.shade_smooth()
def halka(P,m,ad,seg=64):   # P: (yaricap x, yaricap y, z, y kayma)
    me=bpy.data.meshes.new(ad); v=[]; f=[]
    for rx,ry,z,dy in P: v+=[(rx*math.cos(2*math.pi*i/seg),dy+ry*math.sin(2*math.pi*i/seg),z) for i in range(seg)]
    for a in range(len(P)-1): f+=[(a*seg+i,a*seg+(i+1)%seg,(a+1)*seg+(i+1)%seg,(a+1)*seg+i) for i in range(seg)]
    f.append(tuple(range((len(P)-1)*seg,len(P)*seg))); me.from_pydata(v,[],f); o=bpy.data.objects.new(ad,me); sc.collection.objects.link(o); me.materials.append(m); [setattr(p,'use_smooth',True) for p in me.polygons]; return o
halka([(.835,.985,.52,.13),(.85,1.0,.53,.13),(.85,1.0,.80,.13)],SIYAH,'SapkaBant'); halka([(.85,1.0,.79,.13),(1.0,1.14,.95,.11),(1.15,1.28,1.10,.08),(1.12,1.24,1.18,.08),(.8,.9,1.25,.10),(.2,.2,1.27,.12)],LACI,'Sapka')
me=bpy.data.meshes.new('Siper'); v=[]; f=[]; n=40
for j in range(7):
    for i in range(n+1): a=math.pi*(1.14+.72*i/n); u=j/6; d=math.sin((i/n)*math.pi)**.7*.42*u; v.append(((.845+d*.35)*math.cos(a),.13+(.995+d)*math.sin(a),.57-.20*u*math.sin((i/n)*math.pi)))
for j in range(6): f+=[(j*(n+1)+i,j*(n+1)+i+1,(j+1)*(n+1)+i+1,(j+1)*(n+1)+i) for i in range(n)]
me.from_pydata(v,[],f); me.materials.append(SIYAH); o=bpy.data.objects.new('Siper',me); sc.collection.objects.link(o); [setattr(p,'use_smooth',True) for p in me.polygons]; o.modifiers.new('k','SOLIDIFY').thickness=.03
top((0,-1.03,.93),(.13,.03,.13),(-.7,0,0)).data.materials.append(PIRINC)   # duz yuvarlak rozet: gercek arma degil
# --- govde
for o in list(sc.objects): o.location.z-=.42; o.location.y+=.04
bpy.context.view_layer.update()
G=[top((0,.12,-3.5),(1.72,1.02,1.75)),top((0,-.02,-5.4),(1.50,1.02,1.7)),top((0,.10,-7.0),(1.52,1.02,1.15))]+boru([(-1.5,.12,-2.65,.60),(-.5,.15,-2.1,.50),(.5,.15,-2.1,.50),(1.5,.12,-2.65,.60)])
for s in (1,-1): G+=boru([(s*1.80,.12,-2.85,.60),(s*2.28,.18,-5.2,.47),(s*2.36,-.12,-7.25,.37)])
ceket=birles(G,'Ceket',LACI,.06,8)
for s in (1,-1):
    birles(boru([(s*.72,.1,-7.4,.76),(s*.78,.02,-11,.56),(s*.80,.12,-14.9,.44)]),'Pantolon',LACI,.07,6); birles([top((s*.82,-.35,-15.35),(.42,.95,.28)),top((s*.82,.15,-15.2),(.40,.48,.42))],'Ayakkabi',SIYAH,.05,5)
    E=[top((s*2.38,-.22,-7.95),(.17,.34,.40))]+[x for i in range(4) for x in boru([(s*2.38,-.47+.165*i,-8.2,.095),(s*2.36,-.50+.165*i,-8.62,.085),(s*2.28,-.50+.165*i,-8.95,.072)],12)]+boru([(s*2.34,-.45,-7.75,.11),(s*2.22,-.68,-8.15,.095),(s*2.18,-.70,-8.42,.08)],12)
    birles(E,'El',TEN,.03,4)
halka([(.60,.60,-1.93,.12),(.56,.56,-1.52,.10),(.53,.53,-1.50,.10)],GOMLEK,'GomlekYaka')
def serit(P,gen,m,ad,kal=.05,yer=.03):   # ceket yuzeyine oturan duz parca; P: [(x,z)...]
    v=[]; f=[]
    for i,(x,z) in enumerate(P):
        d=(V(P[min(i+1,len(P)-1)])-V(P[max(i-1,0)])).normalized(); q=V((-d.y,d.x)); w=gen[i] if hasattr(gen,'__len__') else gen
        for a in (-1,-.33,.33,1): p,n=yuzey(ceket,x+q.x*w*a,z+q.y*w*a); v.append(p+V((0,-yer,0)))
    f=[(i*4+j,i*4+j+1,i*4+j+5,i*4+j+4) for i in range(len(P)-1) for j in range(3)]; me=bpy.data.meshes.new(ad); me.from_pydata(v,[],f); me.materials.append(m); o=bpy.data.objects.new(ad,me); sc.collection.objects.link(o); o.modifiers.new('k','SOLIDIFY').thickness=kal; o.modifiers.new('s','SUBSURF').render_levels=1; [setattr(p,'use_smooth',True) for p in me.polygons]
ucg=lambda n:[i/n for i in range(n+1)]
serit([(0,-1.98-1.5*t) for t in ucg(12)],[.40*(1-t)+.03 for t in ucg(12)],GOMLEK,'GomlekOn',.02,.02); serit([(0,-1.95-1.55*t) for t in ucg(12)],[.10+.07*t for t in ucg(12)],SIYAH,'Kravat',.06,.06)
for s in (1,-1):
    serit([(s*(.50-.46*t),-1.92-1.75*t) for t in ucg(14)],[.05+.24*math.sin(math.pi*min(1,t*1.15+.12))**.8 for t in ucg(14)],LACI,'Klapa',.05,.07)
    serit([(s*(.62+.72*t),-3.95) for t in ucg(6)],.09,LACI,'CepKapak',.04,.05); birles([top((s*1.55,.12,-2.10),(.42,.24,.05),(0,s*.42,0))],'Apolet',SIYAH); top((s*1.66,.10,-2.09),.06).data.materials.append(PIRINC)
serit([(-.02,-3.6-3.9*t) for t in ucg(16)],.012,SIYAH,'Dikis',.01,.012)
for i in range(4):   # 2. dugme KOPUK: yalniz iplik kaldi
    p,n=yuzey(ceket,.10,-3.95-.78*i)
    if i==1:
        for a in range(5): birles(boru([(p.x+random.uniform(-.02,.02),p.y-.01,p.z,.007),(p.x+random.uniform(-.10,.10),p.y-.07,p.z-random.uniform(.04,.20),.006)],8),'Iplik',IP)
        top(p+V((0,.0,0)),(.05,.012,.05)).data.materials.append(SIYAH)
    else: top(p+V((0,-.02,0)),(.115,.045,.115)).data.materials.append(PIRINC); bpy.ops.object.shade_smooth()
k=halka([(1.50,1.02,-6.55,.02),(1.56,1.09,-6.54,.02),(1.56,1.09,-6.24,.02),(1.50,1.02,-6.23,.02)],SIYAH,'Kemer'); bpy.ops.mesh.primitive_cube_add(size=1,location=(0,-1.09,-6.39)); bpy.context.object.scale=(.42,.06,.34); bpy.context.object.data.materials.append(PIRINC)
# yaka numarasi 417
p,n=yuzey(ceket,-.98,-3.35); bpy.ops.mesh.primitive_cube_add(size=1,location=p+V((0,-.03,0)),rotation=(math.atan2(-n.z,-n.y)*-1,0,0)); q=bpy.context.object; q.rotation_euler=n.to_track_quat('-Y','Z').to_euler(); q.scale=(.62,.05,.25); q.data.materials.append(PIRINC)
bpy.ops.object.text_add(location=p+n*.075); t=bpy.context.object; t.data.body='417'; t.data.size=.24; t.data.align_x='CENTER'; t.data.align_y='CENTER'; t.data.extrude=.008; t.data.font=bpy.data.fonts.load('C:/Windows/Fonts/arialbd.ttf'); t.rotation_euler=(n.to_track_quat('-Y','Z')@Matrix.Rotation(math.pi/2,3,'X').to_quaternion()).to_euler(); t.data.materials.append(SIYAH)
# sol bilek: cami catlak kol saati (disa bakar)
b=V((2.37,-.16,-7.42)); o=halka([(.37,.37,-.10,0),(.40,.40,-.09,0),(.40,.40,.09,0),(.37,.37,.10,0)],SIYAH,'SaatKayis'); o.location=b
yon=V((.75,-.66,0)).normalized(); R=yon.to_track_quat('Z','Y')
def disk(r,d,m,uz): bpy.ops.mesh.primitive_cylinder_add(radius=r,depth=d,vertices=40,location=b+yon*uz); x=bpy.context.object; x.rotation_euler=R.to_euler(); x.data.materials.append(m)
disk(.235,.10,CELIK,.40); disk(.195,.02,KADRAN,.455)
def cizgi(a,c,w,m): a=R@V((*a,.47-.0))+b; c=R@V((*c,.47))+b; birles(boru([(*a,w),(*c,w)],8),'Cizgi',m)
cizgi((0,0),(.10,.06),.010,SIYAH); cizgi((0,0),(-.05,.14),.008,SIYAH)
for a,c in (((-.17,.07),(.02,-.02)),((.02,-.02),(.16,.09)),((.02,-.02),(.05,-.18)),((.02,-.02),(-.10,-.14)),((-.08,.03),(-.05,.17))): cizgi(a,c,.0045,CAM)
# --- dokular
def agac(m): N=m.node_tree.nodes; return N,m.node_tree.links,next(n for n in N if n.type=='BSDF_PRINCIPLED')
def dugum(N,L,tur,gir=None,**k):
    n=N.new(tur)
    for a,b in k.items():
        if a in n.inputs: n.inputs[a].default_value=b
        else: setattr(n,a,b)
    if gir: L.new(gir,n.inputs[0])
    return n
def rampa(N,L,gir,a,b,ka=(0,0,0,1),kb=(1,1,1,1)): x=dugum(N,L,'ShaderNodeValToRGB',gir); e=x.color_ramp.elements; e[0].position=a; e[1].position=b; e[0].color=ka; e[1].color=kb; return x.outputs[0]
def karis(N,L,fak,a,b,tur='MIX'):
    x=N.new('ShaderNodeMix'); x.data_type='RGBA'; x.blend_type=tur; S=[i for i in x.inputs if i.type=='RGBA']
    (L.new(fak,x.inputs[0]) if hasattr(fak,'links') else setattr(x.inputs[0],'default_value',fak))
    for i,v in zip(S,(a,b)): L.new(v,i) if hasattr(v,'links') else setattr(i,'default_value',v)
    return next(o for o in x.outputs if o.type=='RGBA')
def gurultu(N,L,k,olcek,det=5,germe=(1,1,1)): h=N.new('ShaderNodeMapping'); h.inputs['Scale'].default_value=germe; L.new(k,h.inputs[0]); n=N.new('ShaderNodeTexNoise'); n.inputs['Scale'].default_value=olcek; n.inputs['Detail'].default_value=det; L.new(h.outputs[0],n.inputs['Vector']); return n.outputs[0]
def kabart(N,L,b,liste):
    on=None
    for y,g,d in liste:
        k=N.new('ShaderNodeBump'); k.inputs['Strength'].default_value=g; k.inputs['Distance'].default_value=d; L.new(y,k.inputs['Height']); on and L.new(on,k.inputs['Normal']); on=k.outputs[0]
    for l in list(b.inputs['Normal'].links): L.remove(l)
    L.new(on,b.inputs['Normal'])
def bos(b):
    for l in list(b.inputs['Base Color'].links): b.id_data.links.remove(l)
# ten: kose renkleri (kizariklik, goz cevresi, sakal golgesi maskesi) + gozenek + sakal noktalari
g=lambda q,m,y: math.exp(-sum(((q[i]-m[i])/y[i])**2 for i in range(3)))
for o in [o for o in sc.objects if o.type=='MESH' and TEN.name in o.data.materials]:
    bpy.context.view_layer.update(); a=o.data.color_attributes.new('TenRenk','FLOAT_COLOR','POINT'); el='El' in o.name
    for i,v in enumerate(o.data.vertices):
        q=o.matrix_world@v.co+(V((0,0,0)) if el else V((0,-.04,.42))); c=V((.53,.315,.205)); X=abs(q.x)
        if el: kz=.5*max(0,min(1,(-8.1-q.z)/.8)); mor=0; sk=0
        else:
            kz=min(1,.95*g((X,q.y,q.z),(0,-1.0,-.26),(.17,.25,.17))+.60*g((X,q.y,q.z),(.42,-.65,-.20),(.22,.40,.17))+.8*g((X,q.y,q.z),(.85,.1,-.02),(.12,.4,.4))+.25*g((X,q.y,q.z),(0,-.7,-.95),(.3,.4,.2)))
            mor=min(1,.75*g((X,q.y,q.z),(.29,-.72,-.09),(.19,.3,.08))+.40*g((X,q.y,q.z),(.12,-.70,.08),(.07,.3,.12)))
            sk=max(0,min(1,(-.30-q.z+.42*max(0,X-.30))/.20))*max(0,min(1,(.30-q.y)/.45))*max(0,min(1,(q.z+1.30)/.35)); sk*=1-.8*g((X,q.y,q.z),(0,-.8,-.62),(.20,.4,.07))
        c=c.lerp(V((.53,.17,.115)),kz*.62).lerp(V((.27,.135,.125)),mor*.6).lerp(V((.245,.185,.165)),sk*.42); a.data[i].color=(*c,sk)
N,L,b=agac(TEN); bos(b); k=dugum(N,L,'ShaderNodeTexCoord').outputs['Object']; at=N.new('ShaderNodeVertexColor'); at.layer_name='TenRenk'
leke=rampa(N,L,gurultu(N,L,k,3.2),.30,.72,(.86,.80,.78,1),(1.08,1.04,1.02,1)); c=karis(N,L,1.0,at.outputs[0],leke,'MULTIPLY')
vo=N.new('ShaderNodeTexVoronoi'); vo.inputs['Scale'].default_value=62; L.new(k,vo.inputs['Vector']); nokta=rampa(N,L,vo.outputs['Distance'],.12,.42,(.6,.6,.6,1),(0,0,0,1))
ca=N.new('ShaderNodeMath'); ca.operation='MULTIPLY'; L.new(nokta,ca.inputs[0]); L.new(at.outputs[1],ca.inputs[1]); c=karis(N,L,ca.outputs[0],c,(.11,.075,.065,1))
cil=rampa(N,L,gurultu(N,L,k,9,3),.66,.74); cc=N.new('ShaderNodeMath'); cc.operation='MULTIPLY'; cc.inputs[1].default_value=.30; L.new(cil,cc.inputs[0]); c=karis(N,L,cc.outputs[0],c,(.27,.13,.08,1)); L.new(c,b.inputs['Base Color'])
vp=N.new('ShaderNodeTexVoronoi'); vp.inputs['Scale'].default_value=44; L.new(k,vp.inputs['Vector']); kabart(N,L,b,[(gurultu(N,L,k,7,8),.16,.05),(vp.outputs['Distance'],.12,.02)]); L.new(rampa(N,L,gurultu(N,L,k,5),.3,.7,(.40,)*3+(1,),(.62,)*3+(1,)),b.inputs['Roughness'])
# kumas: capraz dokuma + kirisik + asinma/toz
for m,r0,r1,ol in ((LACI,(.006,.010,.024,1),(.017,.025,.050,1),1),(GOMLEK,(.40,.47,.56,1),(.49,.56,.64,1),1)):
    N,L,b=agac(m); bos(b); k=dugum(N,L,'ShaderNodeTexCoord').outputs['Object']; d=[]
    d=[gurultu(N,L,k,26,2,(1,1,.22)),gurultu(N,L,k,26,2,(.22,.22,1))]   # ince iplik: dikey + yatay
    or_=karis(N,L,.5,d[0],d[1]); c=karis(N,L,or_,r0,r1); eski=rampa(N,L,gurultu(N,L,k,1.1,7),.50,.80); e2=N.new('ShaderNodeMath'); e2.operation='MULTIPLY'; e2.inputs[1].default_value=.22; L.new(eski,e2.inputs[0]); c=karis(N,L,e2.outputs[0],c,(.050,.052,.058,1) if m==LACI else (.42,.40,.34,1)); L.new(c,b.inputs['Base Color'])
    kabart(N,L,b,[(gurultu(N,L,k,.95,2,(1,1,2.6)),.55,.32),(gurultu(N,L,k,2.6,3,(1,1,.7)),.28,.12),(or_,.30,.02)]); b.inputs['Roughness'].default_value=.92; b.inputs['Sheen Weight'].default_value=.04
# deri + pirinc: cizik ve asinma
for m,a,c1 in ((SIYAH,(.010,.010,.011,1),(.028,.026,.024,1)),(PIRINC,(.60,.41,.15,1),(.40,.26,.10,1))):
    N,L,b=agac(m); bos(b); k=dugum(N,L,'ShaderNodeTexCoord').outputs['Object']; y=rampa(N,L,gurultu(N,L,k,4.5,9),.55,.80); L.new(karis(N,L,y,a,c1),b.inputs['Base Color']); L.new(rampa(N,L,gurultu(N,L,k,6,8),.3,.7,(.24,)*3+(1,),(.60,)*3+(1,)),b.inputs['Roughness']); kabart(N,L,b,[(gurultu(N,L,k,24,6),.15,.02)])
# goz aki damarlari + iris cizgileri
N,L,b=agac(BEYAZ); k=dugum(N,L,'ShaderNodeTexCoord').outputs['Object']; L.new(karis(N,L,rampa(N,L,gurultu(N,L,k,16,9),.56,.66),(.66,.61,.54,1),(.50,.22,.17,1)),b.inputs['Base Color'])
N,L,b=agac(IRIS); k=dugum(N,L,'ShaderNodeTexCoord').outputs['Object']; L.new(karis(N,L,gurultu(N,L,k,9,4,(1,.1,1)),(.030,.014,.006,1),(.22,.11,.04,1)),b.inputs['Base Color'])
for m,c in ((TEN,(.56,.335,.225)),(DUDAK,(.40,.17,.13)),(KIL,(.03,.02,.014)),(LACI,(.02,.03,.065)),(SIYAH,(.015,.015,.017)),(BEYAZ,(.72,.68,.62)),(IRIS,(.07,.035,.015)),(BEBEK,(0,0,0)),(PIRINC,(.62,.43,.16)),(GOMLEK,(.42,.5,.6)),(YARA,(.74,.47,.4)),(CELIK,(.6,.6,.62)),(KADRAN,(.8,.78,.7))): m.diffuse_color=(*c,1)
# --- isik, kamera
def isik(k,h,g,b,renk=(1,1,1)): d=bpy.data.lights.new('I','AREA'); d.energy=g; d.size=b; d.color=renk; o=bpy.data.objects.new('Isik',d); sc.collection.objects.link(o); o.location=k; o.rotation_euler=(V(h)-V(k)).to_track_quat('-Z','Y').to_euler()
isik((-6,-9,4),(0,0,-1),1500,4,(1,.95,.88)); isik((7,-7,1),(0,0,-2),420,6,(.85,.92,1)); isik((3,6,5),(0,0,-1),700,3); isik((-3,-14,-6),(0,0,-10),1500,6)
bpy.ops.mesh.primitive_plane_add(size=60,location=(0,3.2,-5),rotation=(math.pi/2,0,0)); bpy.context.object.data.materials.append(mat('Duvar',(.30,.32,.30),.9,leke=.15)); bpy.ops.mesh.primitive_plane_add(size=60,location=(0,0,-15.62)); bpy.context.object.data.materials.append(mat('Zemin',(.12,.12,.11),.8))
sc.world=bpy.data.worlds.new('W'); sc.world.use_nodes=True; sc.world.node_tree.nodes['Background'].inputs[0].default_value=(.10,.11,.12,1)
sc.render.engine='BLENDER_EEVEE'; sc.eevee.taa_render_samples=48; sc.view_settings.view_transform='AgX'; sc.render.image_settings.file_format='PNG'
def cek(ad,yer,hedef,mm,w,h):
    c=bpy.data.cameras.new(ad); c.lens=mm; o=bpy.data.objects.new(ad,c); sc.collection.objects.link(o); o.location=yer; o.rotation_euler=(V(hedef)-V(yer)).to_track_quat('-Z','Y').to_euler(); sc.camera=o; sc.render.resolution_x=w; sc.render.resolution_y=h; sc.render.filepath=CIK+'/'+ad+'.png'; bpy.ops.render.render(write_still=True)
cek('boy',(0,-52,-6.5),(0,0,-7.3),85,620,1240); cek('saat',(6.5,-7.5,-6.6),(2.45,-.3,-7.5),70,600,600); cek('dugme',(1.2,-9,-4.2),(.1,-1,-4.7),85,600,600); cek('vesika',(0,-17,-1.0),(0,0,-1.25),100,900,1125)
n=0
for e in bpy.data.screens:   # dosya renkli gorunumde ve yuze bakarak acilsin
    for a in e.areas:
        for y in a.spaces:
            if y.type=='VIEW_3D': y.shading.type='MATERIAL'; y.shading.color_type='MATERIAL'; y.shading.use_scene_lights=True; y.shading.use_scene_world=False; y.overlay.show_overlays=False; y.region_3d.view_perspective='CAMERA'; n+=1
print('RENKLI GORUNUM',n); bpy.ops.wm.save_as_mainfile(filepath=CIK+'/memur_selim_renkli.blend'); print('MEMUR TAMAM')
