# KAT=1/2: oyuncu isiktan 5-11 m uzakta, kiz isigin dibinde. ~45 sn. MOD: kizin mod metni.
import unreal as u, json, math
G=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
GS=u.GameplayStatics; P=GS.get_player_controller(G,0).get_controlled_pawn()
KZ=[a for a in GS.get_all_actors_of_class(G,u.MyCharacter) if a!=P][0]
MODP=[p for p in ('guncelmodadi','GuncelModAdi','ModAdi','modadi') if True]
L=[]
for a in GS.get_all_actors_of_class(G,u.PointLight):
    ad=a.get_actor_label(); c=a.get_component_by_class(u.LightComponent); p=c.get_world_location()
    if (ad.startswith('Ates_Mesale')) and (400<p.z<600 if KAT==1 else 700<p.z<900): L.append((ad,c,p))
S=dict(i=0,t=0.0,ser=[],R=[]); SURE=min(1.1,27.0/len(L))
def yer(i):
    p=L[i][2]; ad=[q[2] for q in L if 500<math.hypot(q[2].x-p.x,q[2].y-p.y)<1300]
    return min(ad,key=lambda q:abs(math.hypot(q.x-p.x,q.y-p.y)-700)) if ad else p
def bit():
    u.unregister_slate_post_tick_callback(S['h']); json.dump(S['R'],open(u.SystemLibrary.get_project_directory()+'Saved/isik_olc2_%d.json'%KAT,'w')); u.log('ISIKOLC2 bitti kat %d %d'%(KAT,len(S['R'])))
def tik(dt):
    try:
        if S['i']>=len(L): return bit()
        ad,c,p=L[S['i']]
        if S['t']==0:
            q=yer(S['i']); P.set_actor_location(u.Vector(q.x,q.y,p.z-60),False,True); S['ser']=[]
        S['t']+=dt
        if S['t']<SURE*0.35: KZ.set_actor_location(u.Vector(0,0,15000),False,True)
        else: KZ.set_actor_location(u.Vector(p.x,p.y,p.z-60),False,True)
        S['ser'].append((round(S['t'],3),round(c.get_editor_property('intensity'),3),bool(c.is_visible())))
        if S['t']>SURE: S['R'].append(dict(ad=ad,p=[round(p.x),round(p.y),round(p.z)],ser=S['ser'])); S['i']+=1; S['t']=0
    except Exception as e: u.log_error('ISIKOLC2 '+repr(e)); bit()
S['h']=u.register_slate_post_tick_callback(tik); print(len(L),SURE)
