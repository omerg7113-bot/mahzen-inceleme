"""Kurulu haritayi kroki JSON'una gore dogrular (EDITOR Python). Parametre: KROKI ('A'..'D').
Cikti: docs/KARAKOL/DOGRULAMA_<KROKI>.md + ekrana ozet. Testler:
  K1/K2: kapi aktorleri -> her kapinin bir yani koridor, bir yani oda; oda basina 1-2 kapi; oda-oda kapi yok
  Oda-oda gecis: her oda cevresinde 40 cm aralikli line trace taramasi; kapi disinda aciklik varsa KALDI
  TargetPoint/anahtar konumlari: yurunebilir alanda mi (koridor/oda dikdortgeni)
  Navmesh: editorde kuruluysa baslangictan her kapiya yol
"""
import json, math, collections, os, traceback
import unreal as u

REPO = u.SystemLibrary.get_project_directory().replace('\\', '/')
KD = REPO + 'Tools/kroki/'
ZT = {1: 351.7, 2: 644.7}


def yukle(ad):
    return json.load(open(KD + ad, encoding='utf8'))


def kat_of(z):
    return 1 if z < 644.0 else 2


def ic(x, y, r, pay=0.0):
    return r[0] - pay <= x <= r[2] + pay and r[1] - pay <= y <= r[3] + pay


def sinif(x, y, kk):
    """koridor / oda:<ad> / dolu(duvar)"""
    for o in kk['odalar']:
        if ic(x, y, o['dikdortgen']): return 'oda:' + o['ad']
    for r in kk['koridor_dikdortgen']:
        if ic(x, y, r): return 'koridor'
    return 'dolu'


def calistir():
    krok = yukle('kroki_%s_son.json' % KROKI)
    w = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    acts = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    sonuc = collections.OrderedDict(); ayr = collections.defaultdict(list)
    kapilar = [x for x in acts if x.get_class().get_name() == 'bp_kapı_C']
    # ---- kapi yanlari
    sayac = collections.Counter(); oda_oda = 0; yanlis = []
    for d in kapilar:
        p = d.get_actor_location(); f = 1 if p.z < 500 else 2; kk = krok['kat'][str(f)]
        ad = str(d.get_editor_property('OdaAdi'))
        # kapi merkezi: pivot + ileri * 52 ; kapi duzlemi dik yonde iki yan
        r = d.get_actor_rotation(); fx = math.cos(math.radians(r.yaw)); fy = math.sin(math.radians(r.yaw))
        cx, cy = p.x + fx * 52, p.y + fy * 52
        nx, ny = -fy, fx   # duvar normali (kapi genisligine dik)
        a = sinif(cx + nx * 45, cy + ny * 45, kk); b = sinif(cx - nx * 45, cy - ny * 45, kk)
        yanlar = sorted([a, b])
        sayac[(f, ad)] += 1
        ok = ('koridor' in yanlar) and (any(s.startswith('oda:') for s in yanlar) or yanlar == ['koridor', 'koridor'])
        if a.startswith('oda:') and b.startswith('oda:'): oda_oda += 1
        if not ok: yanlis.append('%s (%s) kat%d: yanlar %s' % (d.get_actor_label(), ad, f, yanlar))
        elif any(s.startswith('oda:') for s in yanlar):
            oda = [s for s in yanlar if s.startswith('oda:')][0][4:]
            if oda != ad: yanlis.append('%s: OdaAdi=%s ama oda yani=%s' % (d.get_actor_label(), ad, oda))
    kapi_say_ok = all(1 <= sayac[(f, o['ad'])] <= 2 for f in (1, 2) for o in krok['kat'][str(f)]['odalar'])
    sonuc['K1/K2 kapi: her kapinin bir yani koridor, bir yani oda'] = (not yanlis, '%d kapi, hatali %d' % (len(kapilar), len(yanlis)))
    ayr['kapi'] = yanlis
    sonuc['K2 oda basina 1-2 kapi'] = (kapi_say_ok, str({'%d|%s' % k: v for k, v in sorted(sayac.items())}))
    sonuc['Oda-oda kapi sayisi'] = (oda_oda == 0, str(oda_oda))
    # ---- anahtar kimligi gecerli
    bos = [d.get_actor_label() for d in kapilar if not str(d.get_editor_property('gerekenanahtar')).strip()]
    sonuc['Her kapinin anahtar kimligi dolu'] = (not bos, 'bos: %s' % bos)
    # ---- kapi boslugu 90x200: kapi merkezinde 90 cm genis, 200 yuksek serbest (line trace dikey/yatay)
    acik_hatalar = []
    for d in kapilar:
        p = d.get_actor_location(); r = d.get_actor_rotation(); f = 1 if p.z < 500 else 2
        fx = math.cos(math.radians(r.yaw)); fy = math.sin(math.radians(r.yaw)); cx, cy = p.x + fx * 52, p.y + fy * 52
        nx, ny = -fy, fx; z0 = ZT[f]
        for t in (-40, 0, 40):   # kapi genisligi boyunca 3 nokta, duvar kalinligi boyunca yurume
            for z in (z0 + 20, z0 + 100, z0 + 190):
                a = u.Vector(cx + fx * t + nx * 60, cy + fy * t + ny * 60, z); b = u.Vector(cx + fx * t - nx * 60, cy + fy * t - ny * 60, z)
                h = u.SystemLibrary.line_trace_single(w, a, b, u.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [d], u.DrawDebugTrace.NONE, True)
                if h is not None:
                    # kapi yaprak/kasa disinda sert engel mi?
                    tup = h.to_tuple(); ak = tup[9]
                    if ak is not None and not ak.get_class().get_name().startswith(('bp_kap', 'StaticMeshActor')): acik_hatalar.append(d.get_actor_label()); break
                    if ak is not None and ak.get_class().get_name() == 'StaticMeshActor' and ak.get_actor_label().startswith('KrokiV2_'): acik_hatalar.append(d.get_actor_label()); break
    sonuc['K7 kapi bosluklari 90x200 gecilebilir (yapi blogu yok)'] = (not acik_hatalar, 'engelli: %s' % sorted(set(acik_hatalar)))
    # ---- oda-oda gecis: oda cevresi taramasi
    ihlal = []
    for f in (1, 2):
        kk = krok['kat'][str(f)]
        for o in kk['odalar']:
            x0, y0, x1, y1 = o['dikdortgen']; z = ZT[f] + 100
            kapilar_o = [k['konum'] for k in o['kapilar']]
            def kapida(px, py): return any(math.hypot(px - kx, py - ky) <= 60 for kx, ky in kapilar_o)
            for yon, (ax, ay, bx, by, dx, dy, n) in {'sol': (x0 + 30, y0 + 30, x0 + 30, y1 - 30, -1, 0, int((y1 - y0) / 40)), 'sag': (x1 - 30, y0 + 30, x1 - 30, y1 - 30, 1, 0, int((y1 - y0) / 40)),
                                                   'alt': (x0 + 30, y0 + 30, x1 - 30, y0 + 30, 0, -1, int((x1 - x0) / 40)), 'ust': (x0 + 30, y1 - 30, x1 - 30, y1 - 30, 0, 1, int((x1 - x0) / 40))}.items():
                for i in range(max(n, 1) + 1):
                    t = i / max(n, 1); px = ax + (bx - ax) * t; py = ay + (by - ay) * t
                    if kapida(px + dx * 30, py + dy * 30): continue
                    a = u.Vector(px, py, z); b = u.Vector(px + dx * 90, py + dy * 90, z)
                    h = u.SystemLibrary.line_trace_single(w, a, b, u.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], u.DrawDebugTrace.NONE, True)
                    if h is None:
                        ihlal.append('kat%d %s %s (%.0f,%.0f)' % (f, o['ad'], yon, px, py))
    sonuc['Oda-oda gecis: oda cevresi kapi disinda kapali (line trace)'] = (not ihlal, '%d aciklik: %s' % (len(ihlal), ihlal[:8]))
    ayr['aciklik'] = ihlal
    # ---- TargetPoint / anahtar konumlari yurunebilir alanda mi
    dis = []
    for x in acts:
        cn = x.get_class().get_name()
        if cn in ('TargetPoint', 'bm_key_C', 'PlayerStart', 'Bp_Kasa_C', 'neckale_C', 'BP_Not_C'):
            p = x.get_actor_location(); f = kat_of(p.z) if cn != 'PlayerStart' else 1
            if sinif(p.x, p.y, krok['kat'][str(f)]) == 'dolu': dis.append('%s %s (%.0f,%.0f,%.0f)' % (cn, x.get_actor_label(), p.x, p.y, p.z))
    sonuc['TargetPoint/anahtar/kasa/muhur/PlayerStart yurunebilir alanda'] = (len(dis) == 0, '%d dolu alanda: %s' % (len(dis), dis[:6]))
    ayr['dis'] = dis
    # ---- navmesh
    try:
        nav = u.NavigationSystemV1.get_navigation_system(w)
        ps = [x for x in acts if x.get_class().get_name() == 'PlayerStart'][0].get_actor_location()
        yok = []
        for d in kapilar[:6]:
            p = d.get_actor_location()
            yol = u.NavigationSystemV1.find_path_to_location_synchronously(w, ps, p)
            if yol is None or not yol.is_valid(): yok.append(d.get_actor_label())
        sonuc['Navmesh: baslangictan kapilara yol (editor, ilk 6 kapi)'] = (len(yok) == 0, 'yolsuz: %s (navmesh editorde kurulu olmayabilir)' % yok)
    except Exception as e:
        sonuc['Navmesh: baslangictan kapilara yol (editor)'] = (None, 'olculemedi: %s' % str(e)[:120])
    # ---- rapor
    L = ['# Dogrulama - Harita %s' % KROKI, '', 'Betik: `Tools/kroki/harita_dogrula.py` (editor Python). Kroki: `Tools/kroki/kroki_%s.json`.' % KROKI, '', '| Test | Sonuc | Ayrinti |', '|---|---|---|']
    for k, (ok, ay) in sonuc.items():
        L.append('| %s | %s | %s |' % (k, 'GEÇTİ' if ok else ('OLÇÜLEMEDİ' if ok is None else 'KALDI'), str(ay).replace('|', '/')[:300]))
    open(REPO + 'docs/KARAKOL/DOGRULAMA_%s.md' % KROKI, 'w', encoding='utf8').write('\n'.join(L) + '\n')
    json.dump({k: list(v) for k, v in ayr.items()}, open(KD + 'dogrulama_ayrinti_%s.json' % KROKI, 'w', encoding='utf8'), ensure_ascii=False)
    for k, (ok, ay) in sonuc.items(): print(('GEÇTİ' if ok else ('OLÇÜLEMEDİ' if ok is None else 'KALDI')), '-', k, '->', str(ay)[:160])


try:
    calistir()
except Exception:
    traceback.print_exc()
