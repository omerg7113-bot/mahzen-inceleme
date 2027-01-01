# 25.12: kizi butun koridor isiklarinin yanindan gecirir, her karede siddeti olcer. Oyun (PIE) icinde calistir. Sonuc: Saved/isik_olc.json
import unreal as u, json, math
G=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
GS=u.GameplayStatics; PC=GS.get_player_controller(G,0); P=PC.get_controlled_pawn()
KZ=[a for a in GS.get_all_actors_of_class(G,u.MyCharacter) if a!=P]
print('kiz',[k.get_name() for k in KZ],'gizli',[k.get_editor_property('hidden') if False else k.is_hidden() if hasattr(k,'is_hidden') else '?' for k in KZ])
L=[]
for a in GS.get_all_actors_of_class(G,u.PointLight)+GS.get_all_actors_of_class(G,u.SpotLight):
    c=a.get_component_by_class(u.LightComponent); L.append((a.get_actor_label(),c,c.get_world_location()))
# her isik SIRA ile: 0,9 sn dibinde; BUTUN isiklar her karede kaydedilir. ~50 sn.
P.set_actor_location(P.get_actor_location(),False,True)
TB=[c.get_editor_property('intensity') for _,c,_ in L]
S=dict(t=0.0,i=0,T=0.0,ser=[],n=0)
SURE=max(0.45,48.0/max(1,len(L)))
def tik(dt):
    try:
        S['T']+=dt; S['t']+=dt
        if S['i']<len(L):
            p=L[S['i']][2]; KZ[0].set_actor_location(u.Vector(p.x+60,p.y,p.z-140),False,True)
        else: KZ[0].set_actor_location(u.Vector(0,0,15000),False,True)
        S['ser'].append((round(S['T'],3),S['i'],[round(c.get_editor_property('intensity'),3) for _,c,_ in L]))
        if S['t']>SURE and S['i']<len(L): S['i']+=1; S['t']=0
        if S['i']>=len(L) and S['t']>9: bitir()
    except Exception as e:
        u.log_error('ISIKOLC '+repr(e)); bitir()
def bitir():
    u.unregister_slate_post_tick_callback(S['h'])
    json.dump(dict(ad=[l[0] for l in L],p=[[l[2].x,l[2].y,l[2].z] for l in L],tb=TB,ser=S['ser']),open(u.SystemLibrary.get_project_directory()+'Saved/isik_olc.json','w')); u.log('ISIKOLC bitti %d isik %d kare'%(len(L),len(S['ser'])))
S['h']=u.register_slate_post_tick_callback(tik)
print(len(L),SURE)
