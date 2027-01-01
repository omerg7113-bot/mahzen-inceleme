# -*- coding: utf-8 -*-
"""Gorev zincirini IZLENEBILIR sekilde oynar: her nesnenin onune gider, bakar, bekler, kullanir. PIE acikken.
gorev_canli.basla(bekle=2.0, sonra=1.2)  /  gorev_canli.dur()  /  gorev_canli.durum()"""
import unreal as u, re, os, time, math, traceback

_S = {}

# (tur, kimlik, arg)  tur: 'k' kullan, 'c' kod gir (arg = kod adi)
ZINCIR = []


def _kur():
    ZINCIR.clear()
    k = lambda x, n=1: ZINCIR.append(('k', x, n))
    c = lambda x, ad: ZINCIR.append(('c', x, ad))
    for e in ('sigorta_k', 'sigorta_m', 'sigorta_s'):
        k('depo.' + e); k('depo.yuva_' + e)
    k('depo.bidon'); k('depo.jen_depo'); k('depo.ip'); k('depo.salter')
    for i in (1, 2, 3):
        k('salon.foto%d' % i); k('salon.cerceve%d' % i)
    k('salon.kontrol'); k('salon.yazi'); c('salon.saat', 'saat'); k('salon.gramofon')
    k('guvenlik.kaset_esya'); k('guvenlik.kaset_yuva'); c('guvenlik.kasa', 'kasa')
    k('cocuk.cizim'); c('cocuk.blok_kilit', 'blok')
    for i in range(3):
        k('cocuk.pim%d' % i); k('cocuk.pim_yuva%d' % i)
    k('cocuk.muzik'); k('cocuk.tren')
    for i in range(3):
        k('yatak.sayfa%d' % i)
    k('yatak.birlestir'); k('yatak.ayna'); c('yatak.sandik', 'melodi')
    for x in ('A', 'B', 'C'):
        k('ofis.dosya' + x)
    c('ofis.tel_kilit', 'telefon'); k('ofis.kibrit')
    for x in ('carki', 'carki_yuva', 'yazi', 'v1', 'v2', 'v3', 'ayna', 'anahtar'):
        k('lavabo.' + x)
    for x in ('varil', 'plaka', 'kol1', 'kol2', 'kilit', 'kapak'):
        k('merdiven.' + x)
    k('mutfak.tarif')
    for i in range(3):
        k('mutfak.malzeme%d' % i); k('mutfak.tencere%d' % i)
    k('mutfak.karistir'); k('mutfak.ocak'); k('mutfak.tabak')
    for i in range(4):
        k('kutuphane.kitap%d' % i)
    k('kutuphane.sira_yazi'); k('kutuphane.yazi'); c('kutuphane.sil_kilit', 'kutuphane'); k('kutuphane.kasa')
    k('tapinak.mum_al'); k('tapinak.kibrit_al'); k('tapinak.yazi'); k('tapinak.mum_yuva'); c('tapinak.mum_kilit', 'mum')
    k('tapinak.kafatasi'); k('tapinak.sunak'); k('tapinak.tas')


def _dunya():
    return u.EditorLevelLibrary.get_pie_worlds(False)[0]


def basla(bekle=2.0, sonra=1.2):
    dur()
    _kur()
    w = _dunya()
    L = lambda cmd: u.SystemLibrary.execute_console_command(w, cmd)
    for ad, uz in (('kanal', 1), ('kasa', 4), ('telefon', 4), ('blok', 4), ('melodi', 3), ('mum', 5), ('kutuphane', 4), ('saat', 1)):
        L('mahzen.gorev.kod %s %d' % (ad, uz))
    time.sleep(1.0)
    logyol = os.path.join(u.SystemLibrary.get_project_directory(), 'Saved', 'Logs', 'MyProject2.log')
    kodlar = {}
    for s in open(logyol, encoding='utf-8', errors='ignore').read().splitlines()[-600:]:
        m = re.search(r'GOREV kod (\w+) = (\d+)', s)
        if m:
            kodlar[m.group(1)] = m.group(2)
    konum = {}
    for a in u.GameplayStatics.get_all_actors_of_class(w, u.Actor):
        if 'GorevNesnesi' in a.get_class().get_name():
            try:
                konum[str(a.get_editor_property('kimlik'))] = a
            except Exception:
                try:
                    konum[str(a.get_editor_property('Kimlik'))] = a
                except Exception:
                    pass
    pc = u.GameplayStatics.get_player_controller(w, 0)
    pw = pc.get_controlled_pawn()
    for l in pw.get_components_by_class(u.SpotLightComponent):
        l.set_visibility(True)
    _S.update(dict(w=w, L=L, kodlar=kodlar, konum=konum, pc=pc, pw=pw, i=0, faz=0, t0=time.time(),
                   bekle=bekle, sonra=sonra, log=[], bitti=False))
    _S['h'] = u.register_slate_post_tick_callback(_tick)
    return {'adim': len(ZINCIR), 'nesne': len(konum), 'kod': kodlar}


def dur():
    h = _S.get('h')
    if h is not None:
        u.unregister_slate_post_tick_callback(h)
        _S['h'] = None


def durum():
    return {'i': _S.get('i'), 'toplam': len(ZINCIR), 'bitti': _S.get('bitti'), 'son': _S.get('log', [])[-3:]}


def _tick(dt):
    try:
        S = _S
        if S['i'] >= len(ZINCIR):
            S['bitti'] = True
            S['L']('mahzen.gorev.durum')
            dur()
            return
        tur, kim, arg = ZINCIR[S['i']]
        t = time.time() - S['t0']
        if S['faz'] == 0:   # nesnenin onune git
            a = S['konum'].get(kim)
            if a is not None:
                p = a.get_actor_location()
                pw = S['pw']
                kb = pw.get_actor_location()
                d = u.Vector(kb.x - p.x, kb.y - p.y, 0.0)
                n = max(d.length(), 1.0)
                hedef = u.Vector(p.x + d.x / n * 140.0, p.y + d.y / n * 140.0, kb.z)
                pw.set_actor_location(hedef, False, False)
                yaw = math.degrees(math.atan2(p.y - hedef.y, p.x - hedef.x))
                pitch = -math.degrees(math.atan2(p.z - (hedef.z + 0.0), 140.0))
                S['pc'].set_control_rotation(u.Rotator(0.0, max(-35.0, min(35.0, pitch)), yaw))
            S['faz'] = 1
            S['t0'] = time.time()
        elif S['faz'] == 1 and t >= S['bekle']:   # kullan
            if tur == 'k':
                S['L']('mahzen.gorev.kullan %s %d' % (kim, arg))
            else:
                S['L']('mahzen.gorev.kodgir %s %s' % (kim, S['kodlar'].get(arg, '0000')))
            S['log'].append((kim, 'bulundu' if kim in S['konum'] else 'NESNE YOK'))
            S['faz'] = 2
            S['t0'] = time.time()
        elif S['faz'] == 2 and t >= S['sonra']:
            S['i'] += 1
            S['faz'] = 0
            S['t0'] = time.time()
    except Exception:
        u.log(traceback.format_exc())
        dur()
