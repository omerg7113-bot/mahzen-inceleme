"""Navmesh testleri (EDITOR Python; once 'RebuildNavigation' ile navmesh kurulmus olmali). Parametre: KROKI.
- kat 1: baslangictan her kapinin koridor tarafina yol
- kat 2: baslangictan (merdivenle) her kapinin koridor tarafina yol
- oda-oda: kapilar KAPALI (NavArea_Null) iken oda merkezleri arasi yol var mi (olmamali)
Sonuc docs/KARAKOL/DOGRULAMA_<KROKI>.md dosyasina eklenir.
"""
import json, itertools, traceback
import unreal as u

REPO = u.SystemLibrary.get_project_directory().replace('\\', '/')


def calistir():
    krok = json.load(open(REPO + 'Tools/kroki/kroki_%s_son.json' % KROKI, encoding='utf8'))
    w = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    acts = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    ps = [x for x in acts if x.get_class().get_name() == 'PlayerStart'][0].get_actor_location()

    def yol(a, b):
        p = u.NavigationSystemV1.find_path_to_location_synchronously(w, a, b)
        return bool(p and p.is_valid() and not p.is_partial())
    z = {'1': 358.0, '2': 651.0}
    ok = {'1': [], '2': []}; yok = {'1': [], '2': []}
    for f in ('1', '2'):
        for o in krok['kat'][f]['odalar']:
            for kp in o['kapilar']:
                kx, ky = kp['konum']; dx, dy = {'sol': (-1, 0), 'sag': (1, 0), 'alt': (0, -1), 'ust': (0, 1)}[kp['kenar']]
                pt = u.Vector(kx + dx * 70, ky + dy * 70, z[f])
                bas = ps if f == '1' else u.Vector(krok['kat']['2']['baslangic'][0], krok['kat']['2']['baslangic'][1], z['2'])
                (ok if yol(bas, pt) else yok)[f].append(o['ad'])
    bul = []
    for f in ('1', '2'):
        odalar = krok['kat'][f]['odalar']
        for a, b in itertools.combinations(odalar, 2):
            if yol(u.Vector(a['merkez'][0], a['merkez'][1], z[f]), u.Vector(b['merkez'][0], b['merkez'][1], z[f])):
                bul.append('%s <-> %s (kat %s)' % (a['ad'], b['ad'], f))
    # kat gecisi: kapilar kapali varsayildigindan merdiven ODASININ icinden: kat 1 merdiven odasi merkezi -> kat 2 merdiven odasi merkezi
    m = [o for o in krok['kat']['1']['odalar'] if o['ad'] == 'Merdiven'][0]
    kat_gecis = yol(u.Vector(m['merkez'][0], m['merkez'][1], z['1']), u.Vector(m['merkez'][0], m['merkez'][1], z['2']))
    satirlar = [
        '| Navmesh: kat 1 baslangictan her kapi onune yol | %s | %d/%d (yolsuz: %s) |' % ('GEÇTİ' if not yok['1'] else 'KALDI', len(ok['1']), len(ok['1']) + len(yok['1']), yok['1']),
        '| Navmesh: merdiven rampasi (kat 1 <-> kat 2 merdiven odalari) ve kat 2 koridorundan kapi onlerine yol | %s | rampa yolu: %s; kat 2 kapi onu %d/%d (yolsuz: %s) |' % ('GEÇTİ' if (kat_gecis and not yok['2']) else 'KALDI', kat_gecis, len(ok['2']), len(ok['2']) + len(yok['2']), yok['2']),
        '| Oda-oda gecis (navmesh, kapilar kapali): yol bulunmamali | %s | %d cift: %s |' % ('GEÇTİ' if not bul else 'KALDI', len(bul), bul[:6]),
    ]
    yol_md = REPO + 'docs/KARAKOL/DOGRULAMA_%s.md' % KROKI
    md = open(yol_md, encoding='utf8').read().splitlines()
    md = [l for l in md if not l.startswith('| Navmesh') and not l.startswith('| Oda-oda gecis (navmesh')]
    open(yol_md, 'w', encoding='utf8').write('\n'.join(md + satirlar) + '\n')
    for l in satirlar: print(l)


try:
    calistir()
except Exception:
    traceback.print_exc()
