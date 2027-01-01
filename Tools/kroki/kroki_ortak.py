"""Kroki araclari: raster, iskelet, metrik, mesafe, SVG. Yalniz numpy + PIL gerekir."""
import heapq, math, collections
import numpy as np

CELL = 20  # cm


class Izgara:
    def __init__(self, x0, y0, x1, y1, cell=CELL):
        self.x0, self.y0, self.cell = x0, y0, cell
        self.nx = int(math.ceil((x1 - x0) / cell)); self.ny = int(math.ceil((y1 - y0) / cell))

    def idx(self, x, y):
        return int((x - self.x0) // self.cell), int((y - self.y0) // self.cell)

    def merkez(self, i, j):
        return self.x0 + (i + .5) * self.cell, self.y0 + (j + .5) * self.cell

    def bos(self, v=False):
        return np.full((self.ny, self.nx), v, dtype=bool)

    def dikdortgen(self, m, cx, cy, hx, hy, v=True):
        i0, j0 = self.idx(cx - hx, cy - hy); i1, j1 = self.idx(cx + hx - 1e-6, cy + hy - 1e-6)
        i0 = max(i0, 0); j0 = max(j0, 0); i1 = min(i1, self.nx - 1); j1 = min(j1, self.ny - 1)
        if i1 >= i0 and j1 >= j0:
            m[j0:j1 + 1, i0:i1 + 1] = v


def _bfs(m, baslangic, komsu):
    ny, nx = m.shape
    out = np.zeros_like(m)
    q = collections.deque([baslangic]); out[baslangic[1], baslangic[0]] = True
    while q:
        a, b = q.popleft()
        for da, db in komsu:
            c, d = a + da, b + db
            if 0 <= c < nx and 0 <= d < ny and m[d, c] and not out[d, c]:
                out[d, c] = True; q.append((c, d))
    return out


K4 = ((1, 0), (-1, 0), (0, 1), (0, -1))
K8 = tuple((a, b) for a in (-1, 0, 1) for b in (-1, 0, 1) if (a, b) != (0, 0))


def en_yakin_dolu(m, i, j):
    ny, nx = m.shape
    if 0 <= i < nx and 0 <= j < ny and m[j, i]:
        return i, j
    ys, xs = np.nonzero(m)
    k = int(np.argmin((xs - i) ** 2 + (ys - j) ** 2))
    return int(xs[k]), int(ys[k])


def bagli_bilesen(m, baslangic):
    return _bfs(m, en_yakin_dolu(m, *baslangic), K4)


def bilesenler(m, komsu=K4, kenar_dokunanlari_say=True):
    """[(hucre listesi, kenara_dokunur)]"""
    ny, nx = m.shape; seen = np.zeros_like(m); out = []
    for j in range(ny):
        for i in range(nx):
            if m[j, i] and not seen[j, i]:
                q = collections.deque([(i, j)]); seen[j, i] = True; hs = []; kenar = False
                while q:
                    a, b = q.popleft(); hs.append((a, b))
                    if a in (0, nx - 1) or b in (0, ny - 1): kenar = True
                    for da, db in komsu:
                        c, d = a + da, b + db
                        if 0 <= c < nx and 0 <= d < ny and m[d, c] and not seen[d, c]:
                            seen[d, c] = True; q.append((c, d))
                out.append((hs, kenar))
    return out


def delik_sayisi(m):
    """Koridor maskesinin deligi = bagimsiz halka sayisi (kenara degmeyen bos bilesenler)."""
    pad = np.pad(~m, 1, constant_values=True)
    return sum(1 for hs, kenar in bilesenler(pad) if not kenar)


def inceltme(img):
    """Zhang-Suen incelme."""
    img = img.copy().astype(np.uint8)

    def komsular(I):
        P = np.pad(I, 1)
        return (P[:-2, 1:-1], P[:-2, 2:], P[1:-1, 2:], P[2:, 2:], P[2:, 1:-1], P[2:, :-2], P[1:-1, :-2], P[:-2, :-2])
    degisti = True
    while degisti:
        degisti = False
        for adim in (0, 1):
            p2, p3, p4, p5, p6, p7, p8, p9 = komsular(img)
            B = p2.astype(int) + p3 + p4 + p5 + p6 + p7 + p8 + p9
            seq = [p2, p3, p4, p5, p6, p7, p8, p9, p2]
            A = sum(((seq[k] == 0) & (seq[k + 1] == 1)).astype(int) for k in range(8))
            if adim == 0:
                c = (p2 * p4 * p6 == 0) & (p4 * p6 * p8 == 0)
            else:
                c = (p2 * p4 * p8 == 0) & (p2 * p6 * p8 == 0)
            sil = (img == 1) & (B >= 2) & (B <= 6) & (A == 1) & c
            if sil.any():
                img[sil] = 0; degisti = True
    return img.astype(bool)


def komsu_say(sk):
    P = np.pad(sk.astype(np.uint8), 1)
    s = sum(P[1 + a:P.shape[0] - 1 + a, 1 + b:P.shape[1] - 1 + b].astype(int) for a in (-1, 0, 1) for b in (-1, 0, 1) if (a, b) != (0, 0))
    return s * sk


def _yakin(m):
    P = np.pad(m, 1); y = np.zeros_like(m)
    for a in (-1, 0, 1):
        for b in (-1, 0, 1):
            y |= P[1 + a:P.shape[0] - 1 + a, 1 + b:P.shape[1] - 1 + b]
    return y


def iskelet_buda(sk, k=6):
    """k adimdan kisa dikenleri buda; gercek cikmaz uclari geri buyutur."""
    sk = sk.copy(); silinen = []
    for _ in range(k):
        uc = sk & (komsu_say(sk) <= 1)
        silinen.append(uc); sk = sk & ~uc
    for uc in reversed(silinen):
        ucler = sk & (komsu_say(sk) <= 1)
        sk = sk | (uc & _yakin(ucler))
    return sk


def gecis_say(sk):
    """Her iskelet pikselinde komsu halkadaki 0->1 gecis sayisi (A): A==1 uc, A>=3 kavsak."""
    P = np.pad(sk.astype(np.uint8), 1)
    p = [P[:-2, 1:-1], P[:-2, 2:], P[1:-1, 2:], P[2:, 2:], P[2:, 1:-1], P[2:, :-2], P[1:-1, :-2], P[:-2, :-2]]
    seq = p + [p[0]]
    A = sum(((seq[k] == 0) & (seq[k + 1] == 1)).astype(int) for k in range(8))
    return A * sk


def iskelet_metrik(sk, cell=CELL):
    A = gecis_say(sk)
    uc = int(((A == 1) & sk).sum())
    kum = len(bilesenler(sk & (A >= 3), K8))
    en = 0
    for ekseni in (sk, sk.T):
        for satir in ekseni:
            run = 0
            for v in satir:
                run = run + 1 if v else 0
                en = max(en, run)
    return dict(cikmaz_uc=uc, kavsak=kum, en_uzun_duz_cm=en * cell)


def mesafe_haritasi(m, kaynak, cell=CELL):
    """8-komsu Dijkstra (cm). m: yurunebilir maske, kaynak: (i,j)."""
    ny, nx = m.shape
    D = np.full((ny, nx), np.inf)
    i, j = en_yakin_dolu(m, *kaynak)
    D[j, i] = 0; h = [(0.0, i, j)]
    while h:
        d, a, b = heapq.heappop(h)
        if d > D[b, a]: continue
        for da, db in K8:
            c, e = a + da, b + db
            if 0 <= c < nx and 0 <= e < ny and m[e, c]:
                nd = d + (1.4142 if da and db else 1.0)
                if nd < D[e, c]:
                    D[e, c] = nd; heapq.heappush(h, (nd, c, e))
    return D * cell


def iskelet_kosulari(sk, izg):
    """Iskeletten eksen-hizali kosular (cm koordinat): [[x1,y1,x2,y2]]."""
    out = []
    for j in range(sk.shape[0]):
        i = 0
        while i < sk.shape[1]:
            if sk[j, i]:
                k = i
                while k + 1 < sk.shape[1] and sk[j, k + 1]: k += 1
                if k - i >= 4:
                    x1, y1 = izg.merkez(i, j); x2, _ = izg.merkez(k, j); out.append([round(x1), round(y1), round(x2), round(y1)])
                i = k + 1
            else: i += 1
    for i in range(sk.shape[1]):
        j = 0
        while j < sk.shape[0]:
            if sk[j, i]:
                k = j
                while k + 1 < sk.shape[0] and sk[k + 1, i]: k += 1
                if k - j >= 4:
                    x1, y1 = izg.merkez(i, j); _, y2 = izg.merkez(i, k); out.append([round(x1), round(y1), round(x1), round(y2)])
                j = k + 1
            else: j += 1
    return out


# ------------------------------------------------------------------ SVG
RENKLER = {'Depo': '#b08968', 'Kütüphane': '#7f5539', 'Lavabo': '#8ecae6', 'Merdiven': '#c9b458', 'Mutfak': '#e9a36b',
           'Ofis': '#9aa5b1', 'Salon': '#a7c957', 'Tapınak': '#b56576', 'Yatak Odası': '#9a8cc9', 'Çocuk Odası': '#f2b5d4'}


def svg_kat(yol, baslik, odalar, kapilar, koridor=None, izg=None, baslangic=None, olcek=0.12, sinir=None):
    """odalar: [{ad,merkez,yari}] kapilar: [{konum,tur}] koridor: bool maske (+izg)."""
    xs = []; ys = []
    for o in odalar:
        xs += [o['merkez'][0] - o['yari'][0], o['merkez'][0] + o['yari'][0]]; ys += [o['merkez'][1] - o['yari'][1], o['merkez'][1] + o['yari'][1]]
    if izg is not None:
        xs += [izg.x0, izg.x0 + izg.nx * izg.cell]; ys += [izg.y0, izg.y0 + izg.ny * izg.cell]
    if sinir: xs += [sinir[0], sinir[2]]; ys += [sinir[1], sinir[3]]
    x0, x1, y0, y1 = min(xs) - 150, max(xs) + 150, min(ys) - 150, max(ys) + 150
    W, H = int((x1 - x0) * olcek), int((y1 - y0) * olcek + 60)

    def X(x): return (x - x0) * olcek

    def Y(y): return (y1 - y) * olcek + 40
    s = ['<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d" font-family="sans-serif">' % (W, H, W, H),
         '<rect width="100%%" height="100%%" fill="#1b1b1d"/><text x="10" y="22" fill="#eee" font-size="16">%s</text>' % baslik]
    if koridor is not None and izg is not None:
        c = izg.cell * olcek
        for j in range(izg.ny):
            i = 0
            while i < izg.nx:
                if koridor[j, i]:
                    k = i
                    while k + 1 < izg.nx and koridor[j, k + 1]: k += 1
                    s.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="#5a5a60"/>' % (X(izg.x0 + i * izg.cell), Y(izg.y0 + (j + 1) * izg.cell), (k - i + 1) * c + .4, c + .4))
                    i = k + 1
                else: i += 1
    for o in odalar:
        cx, cy = o['merkez']; hx, hy = o['yari']
        s.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="%s" fill-opacity="0.8" stroke="#222" stroke-width="1"/>' % (X(cx - hx), Y(cy + hy), 2 * hx * olcek, 2 * hy * olcek, RENKLER.get(o['ad'], '#888')))
        s.append('<text x="%.1f" y="%.1f" fill="#111" font-size="11" text-anchor="middle">%s</text>' % (X(cx), Y(cy) + 4, o['ad']))
    for k in kapilar:
        kirmizi = k.get('tur') == 'oda-oda'
        col = '#ff3b30' if kirmizi else ('#ffd60a' if k.get('tur') == 'koridor-kilit' else '#f5f5f5')
        s.append('<circle cx="%.1f" cy="%.1f" r="%d" fill="%s" stroke="#000" stroke-width="1"/>' % (X(k['konum'][0]), Y(k['konum'][1]), 6 if kirmizi else 4, col))
    if baslangic:
        bx, by = X(baslangic[0]), Y(baslangic[1])
        s.append('<polygon points="%.1f,%.1f %.1f,%.1f %.1f,%.1f" fill="#00e676" stroke="#000"/><text x="%.1f" y="%.1f" fill="#00e676" font-size="10">BASLANGIC</text>' % (bx, by - 8, bx - 7, by + 6, bx + 7, by + 6, bx + 9, by))
    s.append('<rect x="10" y="%.1f" width="%.1f" height="5" fill="#eee"/><text x="%.1f" y="%.1f" fill="#eee" font-size="11">10 m</text>' % (H - 18, 1000 * olcek, 1000 * olcek + 16, H - 12))
    s.append('<text x="%.1f" y="%.1f" fill="#aaa" font-size="10" text-anchor="end">kirmizi: oda-arasi kapi | sari: koridor kilit kapisi | beyaz: oda kapisi</text>' % (W - 8, H - 12))
    s.append('</svg>')
    open(yol, 'w', encoding='utf8').write('\n'.join(s))
