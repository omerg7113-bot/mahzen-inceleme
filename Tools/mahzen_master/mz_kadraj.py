import unreal as u, json, traceback
ETIKET = ETIKET if 'ETIKET' in globals() else 'x'
LOG = r'C:\Users\KULLANICI\AppData\Local\Temp\claude\27959e4d5a2a810a\a8e681e9-144d-4066-bc2f-aec346ad33a8\scratchpad\kadraj_%s.json' % ETIKET
st = dict(adim=0, kare=0, sonuc=[], hata=None)
H = {}
def log(): open(LOG,'w').write(json.dumps(st))
try:
    ed = u.get_editor_subsystem(u.LevelEditorSubsystem)
    ed.editor_request_begin_play()
except Exception:
    st['hata']=__import__('traceback').format_exc(); log()

def tick(dt):
    try:
        w = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
        if not w: return
        st['kare'] += 1
        if st['adim'] == 0:
            if st['kare'] < 20: return
            u.GameplayStatics.set_global_time_dilation(w, 1.0)
            pawn = u.GameplayStatics.get_player_pawn(w, 0)
            if not pawn: return
            H['pawn']=pawn; H['w']=w
            H['fener']=[c for c in pawn.get_components_by_class(u.SpotLightComponent)]
            ps = [a for a in u.GameplayStatics.get_all_actors_of_class(w, u.PlayerStart)]
            H['ps']=ps[0] if ps else None
            H['lights']=[c for a in u.GameplayStatics.get_all_actors_of_class(w, u.PointLight) for c in [a.get_component_by_class(u.PointLightComponent)]]
            for c in H['fener']: c.set_visibility(False, False)
            st['adim']=1; st['kare']=0; st['poz']=0
            ps0=H['ps'].get_actor_location() if H['ps'] else pawn.get_actor_location()
            r0=H['ps'].get_actor_rotation() if H['ps'] else u.Rotator(0,0,0)
            H['poz']=POZ(ps0, r0)
            return
        if st['adim'] == 1:
            i = st['poz']
            if i >= len(H['poz']):
                st['adim']=9; log(); return
            ad, loc, rot, fener, isiklar = H['poz'][i]
            if st['kare'] == 1:
                H['pawn'].set_actor_location(loc, False, True)
                H['pawn'].get_controller().set_control_rotation(rot)
                for c in H['fener']: c.set_visibility(fener, False)
                for c in H['lights']:
                    if c: c.set_visibility(isiklar, False)
            if st['kare'] == 25:
                u.SystemLibrary.execute_console_command(H['w'], 'HighResShot 960x540')
            if st['kare'] == 40:
                st['sonuc'].append(ad); st['poz']+=1; st['kare']=0; log()
            return
        if st['adim'] == 9:
            for c in H['lights']:
                if c: c.set_visibility(True, False)
            u.get_editor_subsystem(u.LevelEditorSubsystem).editor_request_end_play()
            st['adim']=10; log()
            u.unregister_slate_post_tick_callback(H['h'])
    except Exception:
        st['hata']=__import__('traceback').format_exc(); log()

def POZ(ps0, r0):
    return [
      ('A', u.Vector(1177,3471,742), u.Rotator(0,-90,0), False, True),
      ('B', ps0+u.Vector(0,0,0), r0, False, True),
      ('C', ps0, r0, True, False),
      ('D', u.Vector(1177,3300,742), u.Rotator(0,-90,0), True, False),
      ('E', ps0, u.Rotator(-55,r0.yaw,0), True, False),
    ]
H['h'] = u.register_slate_post_tick_callback(tick)
print('baslatildi')
