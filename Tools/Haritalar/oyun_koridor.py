# PIE: her koridoru 3 seritte oyuncu govdesiyle boydan boya tarar; carpan nesneyi yazar (kapi/duvar haric)
import unreal as u
def koridor_tara(K):
    W=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(); P=u.GameplayStatics.get_player_pawn(W,0); c=P.capsule_component; R,H=c.get_scaled_capsule_radius(),c.get_scaled_capsule_half_height(); kotu=[]; n=0
    for a,r in K.O.items():
        if not a.startswith('K '): continue
        w,h=r[2]-r[0],r[3]-r[1]; X=w>=h; z=K.KATZ[K.K[a]]+H+6; en=min(w,h); ic=en/2-.07-R/100-.06
        for s in (-ic,0,ic):
            m=(r[1]+r[3])/2+s if X else (r[0]+r[2])/2+s; p,q=((r[0]+.5,m),(r[2]-.5,m)) if X else ((m,r[1]+.5),(m,r[3]-.5)); n+=1
            h_=u.SystemLibrary.capsule_trace_single(W,K.p(p[0],p[1],z),K.p(q[0],q[1],z),R,H-4,u.TraceTypeQuery.TRACE_TYPE_QUERY1,False,[P],u.DrawDebugTrace.NONE,True)
            if h_ is None: continue
            t=h_.to_tuple()
            if t[0]: g=t[9]; mm=g.get_component_by_class(u.StaticMeshComponent) if g else None; kotu.append((a,round(s,2),g.get_name() if g else None,mm.static_mesh.get_name() if mm and mm.static_mesh else '',[round(v) for v in t[4].to_tuple()]))
    print('KORIDOR serit',n,'takilan',len(kotu),'govde',round(R),round(H)); [print('  ',k) for k in kotu]
