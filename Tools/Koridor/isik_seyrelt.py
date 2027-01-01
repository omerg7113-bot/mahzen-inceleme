"""Gereksiz isik kaynaklarini seyreltir (EDITORDE calisir). DRY=True iken yalniz sayar.
  DRY = True/False ayarlayip exec et. Silinen orijinal isiklarin ayrintisi Saved/IsikSilKayit.json'a yazilir (geri kurmak icin).
Mantik: oncelik sirasiyla (orijinal golgeli > orijinal golgesiz > Dk_Koridor > Dk_Mahzen tavan > Dk_Yesil) isiklar gezilir;
ayni katta, mesafe < R olan baska bir KALAN isik varsa silinir. Golgeli orijinaller, ekran/CCTV (Gv_) ve ozel isiklar silinmez.
Dk_Yesil icin isik + mesh grubu birlikte silinir; Dk_Koridor/Dk_Mahzen icin yalniz isik silinir (lamba govdesi sonuk kalir)."""
import json, math, traceback
import unreal as u

try: DRY
except NameError: DRY = True
R = {'orijinal': 140.0, 'koridor': 260.0, 'tavan': 260.0, 'yesil': 330.0}   # kalan komsu mesafesi (cm)
CAPRAZ = 150.0                                                                 # baska kategoriden kalan isige bu kadar yakinsa sil

EAS = u.get_editor_subsystem(u.EditorActorSubsystem)
PROJE = u.SystemLibrary.get_project_directory().replace(chr(92), '/')


def kategori(a):
    l = a.get_actor_label()
    if l.startswith('Dk_Yesil_'): return 'yesil'
    if l.startswith('Dk_Koridor_'): return 'koridor'
    if l.startswith('Dk_Mahzen_'): return 'tavan'
    return 'orijinal'


def kat(z): return 1 if z < 620 else 2


def calis():
    isiklar = []
    for a in EAS.get_all_level_actors():
        cn = a.get_class().get_name()
        if cn not in ('PointLight', 'SpotLight', 'RectLight'): continue
        c = a.get_component_by_class(u.LightComponent)
        if c is None or not c.get_editor_property('visible'): continue
        l = a.get_actor_location(); kt = kategori(a)
        gol = bool(c.get_editor_property('cast_shadows'))
        korumali = (kt == 'orijinal' and (gol or a.get_actor_label().startswith(('Gv_', 'GVN', 'Kasa', 'Cctv', 'CCTV')) or cn != 'PointLight'))
        oncelik = {'orijinal': 0 if gol else 1, 'koridor': 2, 'tavan': 3, 'yesil': 4}[kt]
        isiklar.append(dict(a=a, kt=kt, gol=gol, korumali=korumali, oncelik=oncelik, x=l.x, y=l.y, z=l.z, kat=kat(l.z)))
    isiklar.sort(key=lambda d: (d['oncelik'], d['x'], d['y']))
    kalan = []; silinecek = []
    for d in isiklar:
        if d['korumali']: kalan.append(d); continue
        yakin = any(k['kat'] == d['kat'] and (k['x'] - d['x']) ** 2 + (k['y'] - d['y']) ** 2 < (R[d['kt']] if k['kt'] == d['kt'] else CAPRAZ) ** 2 and abs(k['z'] - d['z']) < 200 for k in kalan)
        if yakin: silinecek.append(d)
        else: kalan.append(d)
    onc = {}; son = {}
    for d in isiklar: onc[d['kt']] = onc.get(d['kt'], 0) + 1
    for d in kalan: son[d['kt']] = son.get(d['kt'], 0) + 1
    print('ONCE', len(isiklar), onc); print('SONRA', len(kalan), son, 'silinecek', len(silinecek))
    if DRY: print('DRY: silinmedi'); return
    kayit = []
    for d in silinecek:
        a = d['a']
        if d['kt'] == 'orijinal':
            c = a.get_component_by_class(u.LightComponent)
            rc = c.get_editor_property('light_color'); l = a.get_actor_location(); ro = a.get_actor_rotation()
            kayit.append(dict(ad=a.get_actor_label(), sinif=a.get_class().get_name(), konum=[l.x, l.y, l.z], donus=[ro.roll, ro.pitch, ro.yaw],
                              siddet=c.get_editor_property('intensity'), renk=[rc.r, rc.g, rc.b], yaricap=c.get_editor_property('attenuation_radius'), golge=d['gol']))
        if d['kt'] == 'yesil':                                          # grubun mesh'ini de sil (ayni Grp_n etiketi)
            g = [str(t) for t in a.get_editor_property('tags') if str(t).startswith('Grp_')]
            if g:
                for b in EAS.get_all_level_actors():
                    if b is not a and b.get_actor_label().startswith('Dk_Yesil_') and u.Name(g[0]) in b.get_editor_property('tags'): b.destroy_actor()
        a.destroy_actor()
    json.dump(kayit, open(PROJE + 'Saved/IsikSilKayit.json', 'w'), ensure_ascii=False)
    print('silindi', len(silinecek), 'orijinal kayit', len(kayit))


try:
    calis()
except Exception:
    traceback.print_exc()
