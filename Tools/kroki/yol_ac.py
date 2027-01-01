"""Bitisik odalarin arasina koridor acma (EDITOR Python). Parametre: ADIM = 'tasi' | 'duvar' | 'plaka' | 'kapi'
Plan (kuzey = +y, cm, orijinal harita):
  Salon  (x<=566, 1318<=y<2874)  -> (0,+140)        Depo-Salon koridoru  y 1316..1456
  Mutfak (x<770,  y>=2874)       -> (-140,+280)     Salon-Mutfak koridoru y 3017..3157, Mutfak-Tapinak koridoru x 624..764
  Tapinak(770<=x<=1610, y>=3225) -> (0,+140)        Kutuphane-Tapinak koridoru y 3221..3361
Geri alma: Saved/yol_ac_snapshot.json (aktor yolu -> eski konum)."""
import json, traceback
import unreal as u

P = u.SystemLibrary.get_project_directory().replace('\\', '/')
EAS = u.get_editor_subsystem(u.EditorActorSubsystem)
DUVAR_ONLAR = ('SM_Cube5', 'SM_Cube7', 'SM_Cube8', 'Zemin2_Sol', 'Zemin2_Ust', 'Zemin2_Sag')
G = 320   # koridor ekseni araligi (duvar ortasindan duvar ortasina); temiz genislik ~ G-20


def hepsi():
    return EAS.get_all_level_actors()


def kural(x, y, ad, cn):
    if ad in DUVAR_ONLAR: return None
    if cn in ('WorldDataLayers', 'WorldSettings', 'LevelBounds', 'DefaultPhysicsVolume', 'AbstractNavData', 'RecastNavMesh', 'NavigationData', 'Brush'): return None
    if x <= 566 and 1318 <= y < 2874: return (0, G)
    if x < 770 and y >= 2874 and y < 4700: return (-G, 2 * G)
    if 770 <= x <= 1610 and 3225 <= y < 4700: return (0, G)
    return None


def tasi():
    kilit = P + 'Saved/yol_ac_tasi.lock'
    import os
    if os.path.exists(kilit): print('TASI ZATEN YAPILDI'); return
    open(kilit, 'w').write('x')
    acts = hepsi()
    snap = {}; n = 0
    for a in acts:
        l = a.get_actor_location()
        d = kural(l.x, l.y, a.get_actor_label(), a.get_class().get_name())
        if d: snap[a.get_path_name()] = (l.x, l.y, l.z, d[0], d[1])
    json.dump(snap, open(P + 'Saved/yol_ac_snapshot.json', 'w'))
    for a in acts:
        s = snap.get(a.get_path_name())
        if not s: continue
        pa = a.get_attach_parent_actor()
        if pa is not None and pa.get_path_name() in snap: continue   # ebeveynle birlikte gider
        a.modify(); a.set_actor_location(u.Vector(s[0] + s[3], s[1] + s[4], s[2]), False, True); n += 1
    print('tasinan', n)


def by_label():
    d = {}
    for a in hepsi(): d.setdefault(a.get_actor_label(), []).append(a)
    return d


def klon(a, loc, sc=None, rot=None):
    n = EAS.duplicate_actor(a, u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world(), u.Vector(0, 0, 0))
    t = n.get_actor_transform()
    n.set_actor_transform(u.Transform(loc, rot if rot is not None else t.rotation.rotator(), sc if sc else t.scale3d), False, True)
    return n


def duvar(sab, x0, y0, x1, y1, f, ad):
    """Eksen hizali 20 cm kalinlikta duvar (sablon: Cube14 / Cube16)."""
    dz = 0 if f == 1 else 295
    c = u.Vector((x0 + x1) / 2, (y0 + y1) / 2, 479 + dz)
    if abs(x1 - x0) <= 40: n = klon(sab, c, u.Vector(0.2, (y1 - y0) / 100.0, 2.7), u.Rotator(0, 0, 0))
    else: n = klon(sab, c, u.Vector(0.2, (x1 - x0) / 100.0, 2.7), u.Rotator(0, 0, 90))
    n.set_actor_label(ad); n.modify(); return n


def duvarlar():
    B = by_label()
    c14 = B['Cube14'][0]; c16 = B['Cube16'][0]
    sab = {1: c14, 2: c16}
    sil = []
    for a in hepsi():
        if a.get_class().get_name() != 'StaticMeshActor': continue
        l = a.get_actor_label(); o, e = a.get_actor_bounds(False)
        if l in ('Wall_West_DoorFrame13', 'Wall_West_DoorFrame14', 'Boolean5', 'Boolean29', 'Boolean21'): sil.append(a); continue
        # x=764 duvarinin tasinmis (Mutfak) parcalari: x~624, ince, y>3000
        if 764 - G - 6 <= o.x <= 764 - G + 8 and e.x < 8 and o.y > 3000 and l.startswith(('Boolean', 'Wall_', 'Cube')): sil.append(a); continue
        # Depo/Salon ayirici (y=1316, iki kat)
        if abs(o.y - 1316) < 5 and e.y < 10 and 0 < o.x < 570 and e.z > 60: sil.append(a)
    print('silinen', [(x.get_actor_label()) for x in sil])
    for a in sil: a.destroy_actor()
    for ad in ('Boolean_00D0A256', 'Boolean_00D0A257'):
        for a in B.get(ad, []):
            t = a.get_actor_transform(); sc = t.scale3d
            a.modify(); a.set_actor_transform(u.Transform(u.Vector(t.translation.x, 1972 + G, t.translation.z), t.rotation.rotator(), u.Vector(sc.x * 1561.0 / 1800.0, sc.y, sc.z)), False, True)
    # Salon dogu duvari: orijinalde 1072..2872 (merkez 1972, uzunluk 1800) -> Salon +G kaydi + alt/ust duvarlar arasi 1561 (merkez 2416.5 @G=320)
    for ad in ('Boolean_00D0A256', 'Boolean_00D0A257'):
        for a in B.get(ad, []):
            t = a.get_actor_transform()
            a.modify(); a.set_actor_transform(u.Transform(u.Vector(t.translation.x, (1316 + G + 2877 + G) / 2.0, t.translation.z), t.rotation.rotator(), t.scale3d), False, True)
    for f, c in ((1, c14), (2, c16)):
        t = c.get_actor_transform(); sc = t.scale3d
        klon(c, u.Vector(1600, 3457.5 + G, t.translation.z), u.Vector(sc.x, 4.73, sc.z)).set_actor_label('YolAc_TapinakDogu_%d' % f)
        c.modify(); c.set_actor_transform(u.Transform(u.Vector(1600, 2892.5, t.translation.z), t.rotation.rotator(), u.Vector(sc.x, 6.57, sc.z)), False, True)
    c5 = B['SM_Cube5'][0]; c7 = B['SM_Cube7'][0]
    ym = 2877 + 2 * G           # Mutfak alt duvari
    top = 3890 + 2 * G + 50   # kuzey dis duvarin dis yuzu (Mutfak/C4 uzerinde); Tapinak/Dogu uzerinde 3890+G+50
    t = c5.get_actor_transform(); sc = t.scale3d
    klon(c5, u.Vector(67 - G, ym, 0), u.Vector((top - ym) / 100.0, sc.y, sc.z)).set_actor_label('YolAc_BatiUst')
    c5.modify(); c5.set_actor_transform(u.Transform(t.translation, t.rotation.rotator(), u.Vector((ym - 461) / 100.0, sc.y, sc.z)), False, True)
    t = c7.get_actor_transform(); sc = t.scale3d
    klon(c7, u.Vector(1917, 3890 + G + 50, 0), u.Vector(11.47, sc.y, sc.z)).set_actor_label('YolAc_UstB')
    klon(c7, u.Vector(770, 3890 + 2 * G + 50, 0), u.Vector((770 + 33 + G) / 100.0, sc.y, sc.z)).set_actor_label('YolAc_UstA')
    c7.modify(); c7.set_actor_transform(u.Transform(t.translation, t.rotation.rotator(), u.Vector(7.65, sc.y, sc.z)), False, True)
    liste = [('DepoUst', 57, 1316, 560, 1316), ('SalonAlt', 57, 1316 + G, 560, 1316 + G), ('SalonUst', 57, 2877 + G, 560, 2877 + G),
             ('SalonDoguYama', 557, 1270, 557, 1325), ('MutfakDogu', 764 - G, ym, 764 - G, top),
             ('KutuphaneBati', 764, 2878, 764, 3221), ('TapinakBati', 764, 3221 + G, 764, top),
             ('TapinakAlt', 764, 3221 + G, 1610, 3221 + G), ('Atlama1917', 1917, 3880, 1917, 3890 + G + 50)]
    for ad, x0, y0, x1, y1 in liste:
        for f in (1, 2): duvar(sab[f], x0, y0, x1, y1, f, 'YolAc_%s_%d' % (ad, f))
    print('duvarlar tamam')


def plakalar():
    sab = by_label()['Zemin2_Sol'][0]
    r = []
    for z in (325, 618):
        y0 = 3863 if z == 325 else 3886
        r += [(-G - 33, y0, 770, 3890 + 2 * G + 50, z), (770, y0, 1917, 3890 + G + 50, z), (-G - 33, 2877 + 2 * G, -43 if z == 325 else -61, y0, z)]
    for i, (x0, y0, x1, y1, z) in enumerate(r):
        n = klon(sab, u.Vector((x0 + x1) / 2, (y0 + y1) / 2, z), u.Vector((x1 - x0) / 100.0, (y1 - y0) / 100.0, 0.5), u.Rotator(0, 0, 0))
        n.set_actor_label('YolAc_Plaka_%d' % i); n.modify()
    print('plakalar tamam', len(r))


def kapilar():
    B = by_label(); sil = []
    for ad in ('bp_kapı13', 'bp_kapı28', 'bp_kapı16', 'bp_kapı36'):
        for a in B.get(ad, []):
            l = a.get_actor_location()
            for b in hepsi():
                if b is a or not isinstance(b, u.StaticMeshActor): continue
                m = b.static_mesh_component.static_mesh
                bl = b.get_actor_location()
                if m and m.get_name() == 'SM_DoorFrame' and abs(bl.x - l.x) < 130 and abs(bl.y - l.y) < 130 and abs(bl.z - l.z) < 80: sil.append(b)
            sil.append(a)
    print('kapi silinen', [x.get_actor_label() for x in sil])
    for a in sil:
        try: a.destroy_actor()
        except Exception: pass


try:
    if ADIM == 'tasi': tasi()
    elif ADIM == 'duvar': duvarlar()
    elif ADIM == 'plaka': plakalar()
    elif ADIM == 'kapi': kapilar()
except Exception:
    traceback.print_exc()



