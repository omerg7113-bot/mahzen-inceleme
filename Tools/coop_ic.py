"""Oyun surecinin ICINDE calisir (konsol: py "Tools/coop_ic.py" <cikti.json>): dunyanin durumunu JSON'a yazar. Hicbir seyi degistirmez."""
import json
import sys
import traceback
import unreal as u


def oz(o, ad, vars_=None):
    try:
        return o.get_editor_property(ad)
    except Exception:
        return vars_


def v(k):
    return [round(k.x, 1), round(k.y, 1), round(k.z, 1)]


def dok(yol):
    pcs = [p for p in u.ObjectIterator(u.PlayerController) if p.get_world() and not p.get_name().startswith('Default__')]
    if not pcs:
        json.dump({'hata': 'PlayerController yok'}, open(yol, 'w'))
        return
    w = pcs[0].get_world()
    s = {'dunya': w.get_name(), 'sunucu': u.SystemLibrary.is_server(w), 't': round(u.GameplayStatics.get_time_seconds(w), 2),
         'dilation': u.GameplayStatics.get_global_time_dilation(w), 'oyuncular': [], 'kapilar': [], 'esyalar': [], 'kasalar': [],
         'buhurdan': [], 'aski': [], 'kiz': [], 'diger': {}, 'widget': []}
    for a in u.GameplayStatics.get_all_actors_of_class(w, u.Actor):
        c, ad = a.get_class().get_name(), a.get_name()
        kon = v(a.get_actor_location())
        gizli = bool(oz(a, 'hidden', oz(a, 'bHidden', False)))
        if c.startswith('BP_FirstPersonCharacter'):
            s['oyuncular'].append({'ad': ad, 'yerel': a.is_locally_controlled(), 'konum': kon, 'gizli': gizli,
                                   'canta': [str(x) for x in (oz(a, 'anahtarcantası', []) or [])],
                                   'muhur': oz(a, 'ToplananMuhurSayisi')})
        elif c.startswith('bp_kap'):
            s['kapilar'].append({'ad': ad, 'muhurAdi': str(oz(a, 'GerekliMuhurAdi', '')), 'anahtar': str(oz(a, 'gerekenanahtar', '')),
                                 'acik': oz(a, 'bAcik'), 'kilitsiz': oz(a, 'bKilidiAcildi'), 'muhurlu': oz(a, 'bMuhurlenmis'), 'konum': kon,
                                 'yaw': round(a.get_actor_rotation().yaw, 1)})
        elif c.startswith(('bm_key', 'neckale', 'kasaanahtar')):
            s['esyalar'].append({'ad': ad, 'sinif': c, 'isim': str(oz(a, 'anahtarısmı', '')), 'konum': kon, 'gizli': gizli})
        elif c.startswith('Bp_Kasa'):
            s['kasalar'].append({'ad': ad, 'acildi': oz(a, 'bAcildiMi'), 'anahtar': str(oz(a, 'gerekenanahtar', oz(a, 'GerekliAnahtar', ''))), 'konum': kon, 'gizli': gizli})
        elif isinstance(a, u.MyCharacter):
            s['kiz'].append({'ad': ad, 'sinif': c, 'konum': kon, 'gizli': gizli, 'mod': str(oz(a, 'GuncelModAdi', '')), 'bitti': oz(a, 'OyunBittiMi')})
        elif isinstance(a, u.StaticMeshActor):
            et = [str(t) for t in a.tags]
            if any(t.startswith('Lanet') for t in et):
                (s['aski'] if 'LanetAskilik' in et else s['buhurdan']).append(
                    {'ad': ad, 'etiket': et, 'konum': kon, 'sag': v(a.get_actor_right_vector() * 100)})
        elif c in ('LobiDurumu', 'Radyo', 'Asansor', 'RahatsizBebek', 'EsyaEsitleyici', 'MobilyaYoneticisi', 'GorevYoneticisi', 'YesilDuman', 'LanetBuhurdan', 'ModAtmosferi'):
            d = s['diger'].setdefault(c, [])
            d.append({'ad': ad, 'konum': kon, 'gizli': gizli})
    try:
        s['widget'] = sorted(set(x.get_class().get_name() for x in u.WidgetLibrary.get_all_widgets_of_class(w, u.UserWidget, True)))
    except Exception as e:
        s['widget'] = [str(e)]
    json.dump(s, open(yol, 'w', encoding='utf-8'), ensure_ascii=False)


try:
    dok(sys.argv[1])
    print('CTEST dok yazildi ' + sys.argv[1])
except Exception:
    traceback.print_exc()
    open(sys.argv[1] + '.hata', 'w', encoding='utf-8').write(traceback.format_exc())
