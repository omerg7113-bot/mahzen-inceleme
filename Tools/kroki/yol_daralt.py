"""G=320 -> G=240 daraltma (editor icinde). yol_ac.py yardimcilarini kullanir."""
import traceback, json
import unreal as u
try:
    ns = {'ADIM': 'yok'}
    exec(open(u.SystemLibrary.get_project_directory() + 'Tools/kroki/yol_ac.py', encoding='utf-8-sig').read(), ns)
    G0, G = 320, 240
    ns['G'] = G
    hepsi = ns['hepsi']; klon = ns['klon']; duvar = ns['duvar']; by_label = ns['by_label']
    # 1) YolAc_ sil
    for a in hepsi():
        if a.get_actor_label().startswith('YolAc_'): a.destroy_actor()
    # 2) bolge kaydirma (mevcut konuma gore)
    OZEL = ('SM_Cube5', 'SM_Cube7', 'SM_Cube8', 'Zemin2_Sol', 'Zemin2_Ust', 'Zemin2_Sag', 'Boolean_00D0A256', 'Boolean_00D0A257')
    BOS = ('WorldDataLayers', 'WorldSettings', 'LevelBounds', 'DefaultPhysicsVolume', 'AbstractNavData', 'RecastNavMesh', 'NavigationData', 'Brush')
    def kural(x, y, ad, cn):
        if ad in OZEL or cn in BOS: return None
        if x <= 566 and 1318 + G0 <= y < 2874 + G0: return (0, G - G0)
        if x < 770 - G0 and 2874 + 2 * G0 <= y < 4700 + 2 * G0: return (G0 - G, 2 * (G - G0))
        if 770 <= x <= 1610 and 3225 + G0 <= y < 4700 + G0: return (0, G - G0)
        return None
    acts = hepsi(); snap = {}
    for a in acts:
        l = a.get_actor_location(); d = kural(l.x, l.y, a.get_actor_label(), a.get_class().get_name())
        if d: snap[a.get_path_name()] = (l.x, l.y, l.z, d[0], d[1])
    json.dump(snap, open(u.SystemLibrary.get_project_directory() + 'Saved/yol_daralt_snapshot.json', 'w'))
    n = 0
    for a in acts:
        s = snap.get(a.get_path_name())
        if not s: continue
        pa = a.get_attach_parent_actor()
        if pa is not None and pa.get_path_name() in snap: continue
        a.modify(); a.set_actor_location(u.Vector(s[0] + s[3], s[1] + s[4], s[2]), False, True); n += 1
    print('tasinan', n)
    # 3) ozel parcalar
    B = by_label()
    for ad in ('Boolean_00D0A256', 'Boolean_00D0A257'):
        for a in B.get(ad, []):
            t = a.get_actor_transform(); a.modify()
            a.set_actor_transform(u.Transform(u.Vector(t.translation.x, (1316 + G + 2877 + G) / 2.0, t.translation.z), t.rotation.rotator(), t.scale3d), False, True)
    c14 = B['Cube14'][0]; c16 = B['Cube16'][0]; sab = {1: c14, 2: c16}
    for c in (c14, c16):
        t = c.get_actor_transform(); sc = t.scale3d
        klon(c, u.Vector(1600, 3457.5 + G, t.translation.z), u.Vector(sc.x, 4.73, sc.z)).set_actor_label('YolAc_TapinakDogu_%d' % (1 if c is c14 else 2))
    ym = 2877 + 2 * G; top = 3890 + 2 * G + 50
    c5 = B['SM_Cube5'][0]; c7 = B['SM_Cube7'][0]
    t = c5.get_actor_transform(); sc = t.scale3d
    klon(c5, u.Vector(67 - G, ym, 0), u.Vector((top - ym) / 100.0, sc.y, sc.z)).set_actor_label('YolAc_BatiUst')
    c5.modify(); c5.set_actor_transform(u.Transform(t.translation, t.rotation.rotator(), u.Vector((ym - 461) / 100.0, sc.y, sc.z)), False, True)
    t = c7.get_actor_transform(); sc = t.scale3d
    klon(c7, u.Vector(1917, 3890 + G + 50, 0), u.Vector(11.47, sc.y, sc.z)).set_actor_label('YolAc_UstB')
    klon(c7, u.Vector(770, 3890 + 2 * G + 50, 0), u.Vector((770 + 33 + G) / 100.0, sc.y, sc.z)).set_actor_label('YolAc_UstA')
    liste = [('DepoUst', 57, 1316, 560, 1316), ('SalonAlt', 57, 1316 + G, 560, 1316 + G), ('SalonUst', 57, 2877 + G, 560, 2877 + G),
             ('SalonDoguYama', 557, 1270, 557, 1325), ('MutfakDogu', 764 - G, ym, 764 - G, top),
             ('KutuphaneBati', 764, 2878, 764, 3221), ('TapinakBati', 764, 3221 + G, 764, top),
             ('TapinakAlt', 764, 3221 + G, 1610, 3221 + G), ('Atlama1917', 1917, 3880, 1917, 3890 + G + 50)]
    for ad, x0, y0, x1, y1 in liste:
        for f in (1, 2): duvar(sab[f], x0, y0, x1, y1, f, 'YolAc_%s_%d' % (ad, f))
    ns['plakalar']()
    print('bitti', len([1 for a in hepsi() if a.get_actor_label().startswith('YolAc_')]))
except Exception:
    traceback.print_exc()
