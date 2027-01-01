"""Baslangictan her odanin kapi onune koridor ici yurume mesafesi (offline, izgara Dijkstra). Cikti: docs/KARAKOL/MESAFELER.md"""
import json, math, heapq, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
KD = os.path.dirname(os.path.abspath(__file__)) + '/'
d = json.load(open(KD + 'kroki_KARAKOL_son.json', encoding='utf8'))
exec(open(KD + 'karakol_uret.py', encoding='utf8').read().split('def yukle_eski')[0].split("K1 = {")[0] if False else '')
PROMPT = {1: {'Merdiven': 4.8, 'Lavabo': 11.8, 'Ofis': 14.5, 'Kütüphane': 16.0, 'Mutfak': 13.5, 'Salon': 15.5, 'Yatak Odası': 11.8, 'Çocuk Odası': 21.8, 'Depo': 30.0, 'Tapınak': 26.8},
          2: {'Merdiven': 4.8, 'Lavabo': 12.8, 'Depo': 0.0, 'Mutfak': 14.5, 'Salon': 16.5, 'Ofis': 15.5, 'Kütüphane': 15.5, 'Yatak Odası': 22.2, 'Çocuk Odası': 21.2, 'Tapınak': 37.2}}
C = 20


def dijk(kat, kaynak):
    rects = [tuple(r) for r in kat['koridor_dikdortgen']]
    def ic(x, y): return any(r[0] <= x <= r[2] and r[1] <= y <= r[3] for r in rects)
    sx, sy = round(kaynak[0] / C), round(kaynak[1] / C)
    dist = {(sx, sy): 0.0}; pq = [(0.0, sx, sy)]
    while pq:
        dd, x, y = heapq.heappop(pq)
        if dd > dist.get((x, y), 1e18): continue
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                if not dx and not dy: continue
                nx, ny = x + dx, y + dy
                if not ic(nx * C, ny * C): continue
                nd = dd + math.hypot(dx, dy) * C
                if nd < dist.get((nx, ny), 1e18): dist[(nx, ny)] = nd; heapq.heappush(pq, (nd, nx, ny))
    return dist


def kapi_onu(o):
    k = o['kapilar'][0]; x, y = k['konum']; e = k['kenar']
    dx, dy = {'ust': (0, -1), 'alt': (0, 1), 'sol': (-1, 0), 'sag': (1, 0)}[e]   # kapidan koridora dogru (odanin disi)
    # 'ust' = odanin ust duvari -> koridor ustte(+y) ; yukaridaki isaretler ters: koridor tarafi
    dx, dy = {'ust': (0, 1), 'alt': (0, -1), 'sol': (-1, 0), 'sag': (1, 0)}[e]
    return (x + dx * 30, y + dy * 30)


def main():
    L = ['# Baslangictan yurume mesafeleri (koridor ici, kapilar acik varsayimiyla)', '', '| Kat | Oda | Gercek (m) | Istemdeki hedef (m) | Sapma (m) |', '|---|---|---|---|---|']
    m1 = None
    for f in ('1', '2'):
        kat = d['kat'][f]
        kaynak = kat['baslangic']   # istem: kat 2 mesafeleri de ayni baslangic XY'sinden
        dist = dijk(kat, kaynak)
        ek = 0.0
        if False:
            kat1 = d['kat']['1']; mo1 = next(o for o in kat1['odalar'] if o['ad'] == 'Merdiven')
            d1 = dijk(kat1, kat1['baslangic']); p = kapi_onu(mo1)
            ek = d1.get((round(p[0] / C), round(p[1] / C)), 1e9) + 450.0   # + merdiven yuruyusu (yaklasik)
        for o in kat['odalar']:
            if o['ad'] == 'Güvenlik Odası': continue
            p = kapi_onu(o); k = (round(p[0] / C), round(p[1] / C))
            best = min((dist[(k[0] + i, k[1] + j)] for i in (-2, -1, 0, 1, 2) for j in (-2, -1, 0, 1, 2) if (k[0] + i, k[1] + j) in dist), default=None)
            if best is None: L.append('| %s | %s | ULASILAMAZ | | |' % (f, o['ad'])); continue
            m = (best + ek) / 100.0; h = PROMPT[int(f)].get(o['ad'])
            L.append('| %s | %s | %.1f | %s | %s |' % (f, o['ad'], m, h, ('%+.1f' % (m - h)) if h is not None else ''))
    open(KD + '../../docs/KARAKOL/MESAFELER.md', 'w', encoding='utf8').write('\n'.join(L) + '\n')
    print('\n'.join(L))

main()
