"""Bosluk/delik taramasi (EDITOR Python): koridor merkez cizgisinde her 100 cm + her odada 5 nokta; yatay 360 (30 derece adim) ve yukari/asagi isin.
Hicbir seye carpmayan isin = delik. Cikti: docs/KARAKOL/DELIK_TARAMA.md (ilk 40 bulgu)."""
import json, math, traceback
import unreal as u
REPO = u.SystemLibrary.get_project_directory().replace('\\', '/')
ZT = {'1': 351.7, '2': 644.7}
ADIM = globals().get('ADIM_DERECE', 30)


def calistir():
    k = json.load(open(REPO + 'Tools/kroki/kroki_KARAKOL_son.json', encoding='utf8'))
    w = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    bul = []; say = 0
    def isin(p, d, f, ad):
        nonlocal say
        say += 1
        h = u.SystemLibrary.line_trace_single(w, p, u.Vector(p.x + d[0] * 7000, p.y + d[1] * 7000, p.z + d[2] * 7000), u.TraceTypeQuery.TRACE_TYPE_QUERY1, True, [], u.DrawDebugTrace.NONE, True)
        if h is None: bul.append('kat%s %s (%.0f,%.0f,%.0f) yon %s' % (f, ad, p.x, p.y, p.z, [round(v, 2) for v in d]))
    for f in ('1', '2'):
        kk = k['kat'][f]; z = ZT[f] + 130
        noktalar = []
        for yo in kk['koridor_yollar']:
            n = yo['noktalar']
            for a, b in zip(n[:-1], n[1:]):
                L = math.hypot(b[0] - a[0], b[1] - a[1]); m = max(1, int(L // 100))
                for i in range(m + 1): noktalar.append((a[0] + (b[0] - a[0]) * i / m, a[1] + (b[1] - a[1]) * i / m, 'koridor'))
        for o in kk['odalar']:
            m = o['merkez']; y = o['yari']
            for dx, dy in ((0, 0), (-.5, -.5), (.5, -.5), (-.5, .5), (.5, .5)): noktalar.append((m[0] + dx * y[0], m[1] + dy * y[1], o['ad']))
        for x, y, ad in noktalar:
            p = u.Vector(x, y, z)
            for a in range(0, 360, ADIM): isin(p, (math.cos(math.radians(a)), math.sin(math.radians(a)), 0), f, ad)
            isin(p, (0, 0, 1), f, ad); isin(p, (0, 0, -1), f, ad)
    L = ['# Delik taramasi', '', 'Isin sayisi: %d, nokta basina 360/%d yatay + yukari + asagi. Acik isin (hicbir seye carpmayan): %d' % (say, ADIM, len(bul)), '']
    L += ['- ' + b for b in bul[:40]]
    open(REPO + 'docs/KARAKOL/DELIK_TARAMA.md', 'w', encoding='utf8').write('\n'.join(L) + '\n')
    print(L[2]); [print(b) for b in bul[:12]]


try:
    calistir()
except Exception:
    traceback.print_exc()
