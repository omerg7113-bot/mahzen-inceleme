# -*- coding: utf-8 -*-
"""Okuma paneli icin yaslanmis kagit dokusu (PNG) uretir: lif/benek gurultusu, kenar kararmasi, kose lekeleri, hafif cizgi.
Saf python (PIL/numpy gerekmez). Cikti: Tools/UI/T_NotKagidi.png (512x512)."""
import math, os, random, struct, zlib

W = H = 512
random.seed(1311)
r0, g0, b0 = 214, 196, 152   # temel kagit rengi


def gurultu(ol, tohum):
    rnd = random.Random(tohum)
    g = [[rnd.random() for _ in range(ol)] for _ in range(ol)]
    def f(x, y):   # bilinear, kareli degil (sarmal)
        x *= ol; y *= ol
        x0, y0 = int(x) % ol, int(y) % ol
        x1, y1 = (x0 + 1) % ol, (y0 + 1) % ol
        fx, fy = x - int(x), y - int(y)
        fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy)
        return (g[y0][x0] * (1 - fx) + g[y0][x1] * fx) * (1 - fy) + (g[y1][x0] * (1 - fx) + g[y1][x1] * fx) * fy
    return f


n1, n2, n3 = gurultu(6, 1), gurultu(24, 2), gurultu(96, 3)
leke = [(random.random(), random.random(), random.uniform(0.04, 0.14), random.uniform(0.05, 0.16)) for _ in range(7)]

satir = []
for y in range(H):
    s = bytearray([0])
    v = y / H
    for x in range(W):
        u = x / W
        t = 0.55 * n1(u, v) + 0.30 * n2(u, v) + 0.15 * n3(u, v)   # 0..1 dokulu
        k = 0.86 + 0.28 * t
        # lifler: ince yatay/dikey cizgisel varyasyon
        k += (n3(u * 0.2, v * 2.0) - 0.5) * 0.05
        # kenar kararmasi (yanik/eskimis)
        dx = min(u, 1 - u); dy = min(v, 1 - v)
        d = min(dx, dy)
        k *= 0.62 + 0.38 * min(1.0, d / 0.14) ** 0.7
        # kahverengi lekeler
        for (lx, ly, rr, kuv) in leke:
            dd = math.hypot(u - lx, v - ly) / rr
            if dd < 1:
                k *= 1 - kuv * (1 - dd) ** 1.5
        # cok ince satir cizgisi (defter kagidi izi)
        if (y % 38) == 0:
            k *= 0.93
        r = max(0, min(255, int(r0 * k)))
        g = max(0, min(255, int(g0 * k * 0.985)))
        b = max(0, min(255, int(b0 * k * 0.93)))
        s += bytes((r, g, b, 255))
    satir.append(bytes(s))


def chunk(tag, data):
    c = struct.pack('>I', len(data)) + tag + data
    return c + struct.pack('>I', zlib.crc32(tag + data) & 0xffffffff)


png = b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', W, H, 8, 6, 0, 0, 0)) + \
    chunk(b'IDAT', zlib.compress(b''.join(satir), 9)) + chunk(b'IEND', b'')
yol = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'T_NotKagidi.png')
open(yol, 'wb').write(png)
print('yazildi', yol, len(png))
