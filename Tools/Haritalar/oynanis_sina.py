# PIE acikken: esya yerleri oda icinden yurunur mu + kizi 60 sn (3x hizda = 3 dk) izle. Bitis: 'IZ BITTI'
import unreal as u, collections, time, re
def sina(hiz=3.):
    g=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); S=u.SystemLibrary; N=u.NavigationSystemV1
    S.execute_console_command(g,'mahzen.HaritaTuru 0'); oda=collections.defaultdict(list); yer=[]
    for a in u.GameplayStatics.get_all_actors_of_class(g,u.TargetPoint):
        for t in map(str,a.tags):
            if t.startswith('YHOda|'): oda[t[6:]].append(a.get_actor_location())
        m=re.match(r'OY_(?:Yer|Kanit)_(.+)_\d+$',a.get_actor_label())
        if m: yer.append((m[1],a.get_actor_location()))
    kotu=[]
    for o,p in yer:
        q=N.project_point_to_navigation(g,p,None,None,u.Vector(130,130,160)); ok=False
        for v in oda[o] if q else ():
            y=N.find_path_to_location_synchronously(g,v,q)
            if y and y.is_valid() and not y.is_partial(): ok=True; break
        if not ok: kotu.append((o,round(p.x),round(p.y),round(p.z)))
    print('YER',len(yer),'yurunmeyen',kotu)
    z=next(c for c in u.GameplayStatics.get_all_actors_of_class(g,u.Character) if 'yurume' in c.get_class().get_name())
    u.GameplayStatics.set_global_time_dilation(g,hiz); I=[]; O=collections.Counter(); st=[time.time(),0]
    def iz(dt):
        if time.time()-st[0]<st[1]: return
        try:
            p=z.get_actor_location(); kat=p.z>560; e=min(((v-p).length(),o) for o,L in oda.items() for v in L if (v.z>560)==kat); O[(('ust ' if kat else 'bodrum ')+(e[1] if e[0]<330 else 'koridor'))]+=1; I.append((round(p.x),round(p.y),round(p.z)))
        except Exception as x: st[1]=99; print('IZ HATA',str(x)[:90])
        st[1]+=1
        if st[1]>60: u.unregister_slate_post_tick_callback(globals()['_ih']); print('IZ BITTI',O.most_common(),'yol m',round(sum(((a[0]-b[0])**2+(a[1]-b[1])**2)**.5 for a,b in zip(I,I[1:]))/100),'durdugu',sum(abs(a[0]-b[0])+abs(a[1]-b[1])<15 for a,b in zip(I,I[1:])),I[::6])
    globals()['_ih']=u.register_slate_post_tick_callback(iz)
