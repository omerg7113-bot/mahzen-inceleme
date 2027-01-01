"""Tek kapili odalara ikinci kapi (EDITOR Python). YolAc_ kup duvarlarina kapi acar + bp_kapi/cerceve kopyalar."""
import traceback, json
import unreal as u
try:
    ns = {'ADIM': 'yok'}
    exec(open(u.SystemLibrary.get_project_directory() + 'Tools/kroki/yol_ac.py', encoding='utf-8-sig').read(), ns)
    hepsi = ns['hepsi']; duvar = ns['duvar']
    EAS = u.get_editor_subsystem(u.EditorActorSubsystem)
    W = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    HW = 56.0
    OZ = ['gerekenanahtar', 'OdaID', 'GerekliMuhurAdi', 'OdaMerkez', 'OdaYariBoyut', 'AnahtarOdadaMi', 'OdaAdi']
    B = {}
    for a in hepsi(): B.setdefault(a.get_actor_label(), a)
    # (duvar etiketi tabani, eksen ('x' = duvar x boyunca uzanir), konum, oda kapisi f1, oda kapisi f2)
    PLAN = [('DepoUst', 'x', 310, 'bp_kapı7', 'bp_kapı27'),
            ('SalonAlt', 'x', 310, 'bp_kapı22', 'bp_kapı33'),
            ('MutfakDogu', 'y', 3750, 'bp_kapı17', 'bp_kapı25'),
            ('KutuphaneBati', 'y', 3049, 'bp_kapı10', 'bp_kapı32'),
            ('TapinakBati', 'y', 3800, 'bp_kapı9', 'bp_kapı38')]
    SAB = {'x': {1: ('bp_kapı17', 'SM_DoorFrame17'), 2: ('bp_kapı25', 'SM_DoorFrame25')},
           'y': {1: ('bp_kapı22', 'SM_DoorFrame22'), 2: ('bp_kapı33', 'SM_DoorFrame33')}}
    for base, ex, p, k1, k2 in PLAN:
        for f, kad in ((1, k1), (2, k2)):
            dz = 0 if f == 1 else 295
            wl = B['YolAc_%s_%d' % (base, f)]
            o, e = wl.get_actor_bounds(False)
            if ex == 'x': s, en, c = o.x - e.x, o.x + e.x, o.y
            else: s, en, c = o.y - e.y, o.y + e.y, o.x
            def seg(a0, a1, ad, lin=False):
                if ex == 'x': n = duvar(wl, a0, c, a1, c, f, ad)
                else: n = duvar(wl, c, a0, c, a1, f, ad)
                if lin:
                    t = n.get_actor_transform(); sc = t.scale3d
                    n.set_actor_transform(u.Transform(u.Vector(t.translation.x, t.translation.y, 587.5 + dz), t.rotation.rotator(), u.Vector(sc.x, sc.y, 0.53)), False, True)
                return n
            seg(s, p - HW, 'YolAc_%s_a_%d' % (base, f)); seg(p + HW, en, 'YolAc_%s_b_%d' % (base, f)); seg(p - HW, p + HW, 'YolAc_%s_lento_%d' % (base, f), True)
            wl.destroy_actor()
            dk, fk = SAB[ex][f]
            dt, ft, kk = B[dk], B[fk], B[kad]
            fl = ft.get_actor_location(); dl = dt.get_actor_location()
            off = u.Vector(dl.x - fl.x, dl.y - fl.y, dl.z - fl.z)
            nf = EAS.duplicate_actor(ft, W, u.Vector(0, 0, 0))
            nd = EAS.duplicate_actor(dt, W, u.Vector(0, 0, 0))
            nd.detach_from_actor(u.DetachmentRule.KEEP_WORLD, u.DetachmentRule.KEEP_WORLD, u.DetachmentRule.KEEP_WORLD)
            nf.detach_from_actor(u.DetachmentRule.KEEP_WORLD, u.DetachmentRule.KEEP_WORLD, u.DetachmentRule.KEEP_WORLD)
            pos = u.Vector(c if ex == 'y' else p, p if ex == 'y' else c, fl.z)
            sc = ft.get_actor_scale3d(); nf.set_actor_transform(u.Transform(pos, ft.get_actor_rotation(), u.Vector(sc.x * 1.67, sc.y, sc.z)), False, True)
            nd.set_actor_location(u.Vector(pos.x + off.x, pos.y + off.y, pos.z + off.z), False, True)
            for pr in OZ:
                try: nd.set_editor_property(pr, kk.get_editor_property(pr))
                except Exception as ee: print('prop atlandi', pr)
            for pr, v in (('EslesenKapi', None), ('TestModu_KilitsizAc', True), ('bKilidiAcildi', True)):
                try: nd.set_editor_property(pr, v)
                except Exception: print('prop atlandi', pr)
            nd.attach_to_actor(nf, '', u.AttachmentRule.KEEP_WORLD, u.AttachmentRule.KEEP_WORLD, u.AttachmentRule.KEEP_WORLD, False)
            nf.set_actor_label('YolAc_Cerceve_%s_%d' % (base, f)); nd.set_actor_label('YolAc_Kapi_%s_%d' % (base, f))
            nf.modify(); nd.modify()
    print('tamam')
except Exception:
    traceback.print_exc()
