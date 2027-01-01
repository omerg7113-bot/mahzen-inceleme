import unreal as u
_us=u.get_editor_subsystem(u.UnrealEditorSubsystem); _w=_us.get_game_world() or _us.get_editor_world(); _s=u.GameplayStatics.get_all_actors_of_class(_w,u.Actor); _k=[a.get_actor_location() for a in _s if a.get_class().get_name().startswith('bp_kap')]; _n=[]
for a in _s:
    if isinstance(a,u.TargetPoint):
        for t in a.tags:
            t=str(t)
            if t.startswith('AnahtarKatman|') and t[14:].split('|')[0].isdigit():
                g=int(t[14:].split('|')[0])
                if g==1 or 101<=g<=122: _n.append(a.get_actor_location())
_n=[p for p in _n if abs(p.z)<=10000]
_x=[p.x for p in _k+_n]; _y=[p.y for p in _k+_n]; _z=sorted(p.z for p in _k); AD=50.0
import math
IZGARA=(min(_x)-400,min(_y)-400,math.ceil((max(_x)-min(_x)+800)/AD)+1,math.ceil((max(_y)-min(_y)+800)/AD)+1)
_g=[[_z[0]]]
for a,b in zip(_z,_z[1:]):
    if b-a>150: _g.append([])
    _g[-1].append(b)
KATZ=[sum(v)/len(v) for v in _g]; PZ=KATZ[KATNO]+60.0
print(IZGARA,KATZ)
